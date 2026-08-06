#ifndef DXGI_CAPTURE_H
#define DXGI_CAPTURE_H

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <vector>
#include <cstdint>

struct RawImage {
    std::vector<uint8_t> pixels; // BGRA bytes
    int width = 0;
    int height = 0;
    int pitch = 0;
};

class DXGICapture {
public:
    DXGICapture();
    ~DXGICapture();

    bool Initialize();
    void Cleanup();

    // Captures a square region of interest (ROI) centered at (centerX, centerY) with specified radius
    // Returns true on success
    bool CaptureROI(int centerX, int centerY, int radius, RawImage& outImage);

    int GetScreenWidth() const { return m_screenWidth; }
    int GetScreenHeight() const { return m_screenHeight; }
    ID3D11Device* GetDevice() const { return m_pDevice; }

private:
    bool EnsureStagingTexture(int width, int height);

    ID3D11Device* m_pDevice = nullptr;
    ID3D11DeviceContext* m_pContext = nullptr;
    IDXGIOutputDuplication* m_pDuplication = nullptr;
    ID3D11Texture2D* m_pStagingTexture = nullptr;

    int m_screenWidth = 1920;
    int m_screenHeight = 1080;
    int m_stagingWidth = 0;
    int m_stagingHeight = 0;

    bool m_initialized = false;
};

#endif // DXGI_CAPTURE_H
