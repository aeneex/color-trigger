#ifndef GUI_OVERLAY_H
#define GUI_OVERLAY_H

#include <windows.h>
#include <d3d11.h>
#include "config.h"

class GuiOverlay {
public:
    GuiOverlay() = default;
    ~GuiOverlay();

    bool Initialize(HINSTANCE hInstance, ID3D11Device* pDevice);
    void Render(AppConfig& config);
    void Cleanup();

    bool IsRunning() const { return m_running; }

private:
    bool CreateD3DResources();
    void CleanupD3DResources();
    void SetupMonochromeStyle();
    void RenderOverlayRing(AppConfig& config);

    // GUI Window (Standalone blocky control panel)
    HWND m_hwndGui = NULL;
    WNDCLASSEXW m_wcGui = {};
    IDXGISwapChain* m_pSwapChainGui = nullptr;
    ID3D11RenderTargetView* m_rtvGui = nullptr;

    // Overlay Window (100% Click-Through GDI Layered Ring)
    HWND m_hwndOverlay = NULL;
    WNDCLASSEXW m_wcOverlay = {};

    ID3D11Device* m_pd3dDevice = nullptr;
    ID3D11DeviceContext* m_pd3dDeviceContext = nullptr;

    int m_screenWidth = 1920;
    int m_screenHeight = 1080;
    bool m_running = false;
};

#endif // GUI_OVERLAY_H
