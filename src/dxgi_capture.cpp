#include "dxgi_capture.h"
#include <iostream>

DXGICapture::DXGICapture() {}

DXGICapture::~DXGICapture() {
    Cleanup();
}

void DXGICapture::Cleanup() {
    if (m_pStagingTexture) { m_pStagingTexture->Release(); m_pStagingTexture = nullptr; }
    if (m_pDuplication) { m_pDuplication->Release(); m_pDuplication = nullptr; }
    if (m_pContext) { m_pContext->Release(); m_pContext = nullptr; }
    if (m_pDevice) { m_pDevice->Release(); m_pDevice = nullptr; }
    m_initialized = false;
    m_stagingWidth = 0;
    m_stagingHeight = 0;
}

bool DXGICapture::Initialize() {
    Cleanup();

    D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };
    D3D_FEATURE_LEVEL featureLevel;

    HRESULT hr = D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        &m_pDevice,
        &featureLevel,
        &m_pContext
    );

    if (FAILED(hr)) {
        return false;
    }

    IDXGIDevice* dxgiDevice = nullptr;
    hr = m_pDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice);
    if (FAILED(hr)) return false;

    IDXGIAdapter* dxgiAdapter = nullptr;
    hr = dxgiDevice->GetParent(__uuidof(IDXGIAdapter), (void**)&dxgiAdapter);
    dxgiDevice->Release();
    if (FAILED(hr)) return false;

    IDXGIOutput* dxgiOutput = nullptr;
    hr = dxgiAdapter->EnumOutputs(0, &dxgiOutput);
    dxgiAdapter->Release();
    if (FAILED(hr)) return false;

    DXGI_OUTPUT_DESC outputDesc;
    dxgiOutput->GetDesc(&outputDesc);
    m_screenWidth = outputDesc.DesktopCoordinates.right - outputDesc.DesktopCoordinates.left;
    m_screenHeight = outputDesc.DesktopCoordinates.bottom - outputDesc.DesktopCoordinates.top;

    IDXGIOutput1* dxgiOutput1 = nullptr;
    hr = dxgiOutput->QueryInterface(__uuidof(IDXGIOutput1), (void**)&dxgiOutput1);
    dxgiOutput->Release();
    if (FAILED(hr)) return false;

    hr = dxgiOutput1->DuplicateOutput(m_pDevice, &m_pDuplication);
    dxgiOutput1->Release();
    if (FAILED(hr)) {
        return false;
    }

    m_initialized = true;
    return true;
}

bool DXGICapture::EnsureStagingTexture(int width, int height) {
    if (m_pStagingTexture && m_stagingWidth == width && m_stagingHeight == height) {
        return true;
    }

    if (m_pStagingTexture) {
        m_pStagingTexture->Release();
        m_pStagingTexture = nullptr;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;

    HRESULT hr = m_pDevice->CreateTexture2D(&desc, nullptr, &m_pStagingTexture);
    if (SUCCEEDED(hr)) {
        m_stagingWidth = width;
        m_stagingHeight = height;
        return true;
    }
    return false;
}

bool DXGICapture::CaptureROI(int centerX, int centerY, int radius, RawImage& outImage) {
    if (!m_initialized && !Initialize()) {
        return false;
    }

    if (radius < 0) radius = 0;

    int left = centerX - radius;
    int top = centerY - radius;
    int right = centerX + radius + 1;
    int bottom = centerY + radius + 1;

    // Clamp bounds
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > m_screenWidth) right = m_screenWidth;
    if (bottom > m_screenHeight) bottom = m_screenHeight;

    int roiWidth = right - left;
    int roiHeight = bottom - top;

    if (roiWidth <= 0 || roiHeight <= 0) return false;

    if (!EnsureStagingTexture(roiWidth, roiHeight)) {
        return false;
    }

    DXGI_OUTDUPL_FRAME_INFO frameInfo;
    IDXGIResource* desktopResource = nullptr;

    HRESULT hr = m_pDuplication->AcquireNextFrame(10, &frameInfo, &desktopResource);
    if (hr == DXGI_ERROR_ACCESS_LOST) {
        Initialize(); // Reinitialize session
        return false;
    }
    if (FAILED(hr) || !desktopResource) {
        return false;
    }

    ID3D11Texture2D* desktopTex = nullptr;
    hr = desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&desktopTex);
    desktopResource->Release();

    if (FAILED(hr) || !desktopTex) {
        m_pDuplication->ReleaseFrame();
        return false;
    }

    D3D11_BOX box = {};
    box.left = static_cast<UINT>(left);
    box.top = static_cast<UINT>(top);
    box.front = 0;
    box.right = static_cast<UINT>(right);
    box.bottom = static_cast<UINT>(bottom);
    box.back = 1;

    m_pContext->CopySubresourceRegion(m_pStagingTexture, 0, 0, 0, 0, desktopTex, 0, &box);
    desktopTex->Release();

    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = m_pContext->Map(m_pStagingTexture, 0, D3D11_MAP_READ, 0, &mapped);
    if (SUCCEEDED(hr)) {
        outImage.width = roiWidth;
        outImage.height = roiHeight;
        outImage.pitch = mapped.RowPitch;

        size_t totalBytes = static_cast<size_t>(mapped.RowPitch) * roiHeight;
        if (outImage.pixels.size() < totalBytes) {
            outImage.pixels.resize(totalBytes);
        }
        memcpy(outImage.pixels.data(), mapped.pData, totalBytes);

        m_pContext->Unmap(m_pStagingTexture, 0);
        m_pDuplication->ReleaseFrame();
        return true;
    }

    m_pDuplication->ReleaseFrame();
    return false;
}
