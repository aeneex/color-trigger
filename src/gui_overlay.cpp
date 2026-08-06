#include "gui_overlay.h"
#include "../third_party/imgui/imgui.h"
#include "../third_party/imgui/imgui_impl_dx11.h"
#include "../third_party/imgui/imgui_impl_win32.h"
#include <dwmapi.h>
#include <iostream>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd,
                                                             UINT msg,
                                                             WPARAM wParam,
                                                             LPARAM lParam);

static bool SliderWithInputInt(const char *label, int *v, int v_min, int v_max) {
  bool changed = false;
  ImGui::PushID(label);

  float sliderW = 160.0f;
  float inputW = 55.0f;

  ImGui::SetNextItemWidth(sliderW);
  if (ImGui::SliderInt("##slider", v, v_min, v_max)) {
    changed = true;
  }

  ImGui::SameLine();
  ImGui::SetNextItemWidth(inputW);
  if (ImGui::InputInt("##input", v, 0, 0)) {
    if (*v < v_min) *v = v_min;
    if (*v > v_max) *v = v_max;
    changed = true;
  }

  ImGui::SameLine();
  ImGui::TextUnformatted(label);

  ImGui::PopID();
  return changed;
}

static bool SliderWithInputFloat(const char *label, float *v, float v_min, float v_max, const char *format = "%.2f") {
  bool changed = false;
  ImGui::PushID(label);

  float sliderW = 160.0f;
  float inputW = 55.0f;

  ImGui::SetNextItemWidth(sliderW);
  if (ImGui::SliderFloat("##slider", v, v_min, v_max, format)) {
    changed = true;
  }

  ImGui::SameLine();
  ImGui::SetNextItemWidth(inputW);
  if (ImGui::InputFloat("##input", v, 0.0f, 0.0f, format)) {
    if (*v < v_min) *v = v_min;
    if (*v > v_max) *v = v_max;
    changed = true;
  }

  ImGui::SameLine();
  ImGui::TextUnformatted(label);

  ImGui::PopID();
  return changed;
}

static LRESULT WINAPI WndProcGui(HWND hWnd, UINT msg, WPARAM wParam,
                                 LPARAM lParam) {
  if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
    return true;

  switch (msg) {
  case WM_SYSCOMMAND:
    if ((wParam & 0xfff0) == SC_KEYMENU)
      return 0;
    break;
  case WM_CLOSE:
  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static LRESULT WINAPI WndProcOverlay(HWND hWnd, UINT msg, WPARAM wParam,
                                     LPARAM lParam) {
  switch (msg) {
  case WM_DESTROY:
    return 0;
  }
  return DefWindowProcW(hWnd, msg, wParam, lParam);
}

GuiOverlay::~GuiOverlay() { Cleanup(); }

void GuiOverlay::CleanupD3DResources() {
  if (m_rtvGui) {
    m_rtvGui->Release();
    m_rtvGui = nullptr;
  }
  if (m_pSwapChainGui) {
    m_pSwapChainGui->Release();
    m_pSwapChainGui = nullptr;
  }
  if (m_pd3dDeviceContext) {
    m_pd3dDeviceContext->Release();
    m_pd3dDeviceContext = nullptr;
  }
  if (m_pd3dDevice) {
    m_pd3dDevice->Release();
    m_pd3dDevice = nullptr;
  }
}

void GuiOverlay::Cleanup() {
  if (!m_running)
    return;

  ImGui_ImplDX11_Shutdown();
  ImGui_ImplWin32_Shutdown();
  ImGui::DestroyContext();

  CleanupD3DResources();

  if (m_hwndGui) {
    DestroyWindow(m_hwndGui);
    UnregisterClassW(m_wcGui.lpszClassName, m_wcGui.hInstance);
    m_hwndGui = NULL;
  }

  if (m_hwndOverlay) {
    DestroyWindow(m_hwndOverlay);
    UnregisterClassW(m_wcOverlay.lpszClassName, m_wcOverlay.hInstance);
    m_hwndOverlay = NULL;
  }

  m_running = false;
}

void GuiOverlay::SetupMonochromeStyle() {
  ImGuiStyle &style = ImGui::GetStyle();

  // 0px Radius - Blocky Corners
  style.WindowRounding = 0.0f;
  style.ChildRounding = 0.0f;
  style.FrameRounding = 0.0f;
  style.PopupRounding = 0.0f;
  style.ScrollbarRounding = 0.0f;
  style.GrabRounding = 0.0f;
  style.TabRounding = 0.0f;

  style.WindowBorderSize = 1.0f;
  style.FrameBorderSize = 1.0f;
  style.TabBorderSize = 1.0f;

  style.WindowPadding = ImVec2(12, 12);
  style.FramePadding = ImVec2(8, 6);
  style.ItemSpacing = ImVec2(8, 8);

  ImVec4 *colors = style.Colors;

  // Tactical High-Contrast Monochrome Palette
  colors[ImGuiCol_Text] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f); // Pure White
  colors[ImGuiCol_TextDisabled] =
      ImVec4(0.45f, 0.45f, 0.45f, 1.00f);                         // Mid Gray
  colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.06f, 1.00f); // Void Black
  colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.09f, 0.09f, 1.00f);
  colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.08f, 1.00f);
  colors[ImGuiCol_Border] =
      ImVec4(0.25f, 0.25f, 0.25f, 1.00f); // Blocky Sharp Borders
  colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
  colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
  colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
  colors[ImGuiCol_FrameBgActive] = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
  colors[ImGuiCol_TitleBg] = ImVec4(0.04f, 0.04f, 0.04f, 1.00f);
  colors[ImGuiCol_TitleBgActive] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
  colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.04f, 0.04f, 0.04f, 1.00f);
  colors[ImGuiCol_MenuBarBg] = ImVec4(0.08f, 0.08f, 0.08f, 1.00f);
  colors[ImGuiCol_ScrollbarBg] = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
  colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
  colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);
  colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);
  colors[ImGuiCol_CheckMark] =
      ImVec4(1.00f, 1.00f, 1.00f, 1.00f); // Solid White Checkmark
  colors[ImGuiCol_SliderGrab] = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
  colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
  colors[ImGuiCol_Button] = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
  colors[ImGuiCol_ButtonHovered] = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
  colors[ImGuiCol_ButtonActive] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
  colors[ImGuiCol_Header] = ImVec4(0.16f, 0.16f, 0.16f, 1.00f);
  colors[ImGuiCol_HeaderHovered] = ImVec4(0.24f, 0.24f, 0.24f, 1.00f);
  colors[ImGuiCol_HeaderActive] = ImVec4(0.32f, 0.32f, 0.32f, 1.00f);
  colors[ImGuiCol_Separator] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
  colors[ImGuiCol_Tab] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
  colors[ImGuiCol_TabHovered] = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
  colors[ImGuiCol_TabActive] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
  colors[ImGuiCol_TabUnfocused] = ImVec4(0.08f, 0.08f, 0.08f, 1.00f);
  colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
}

bool GuiOverlay::Initialize(HINSTANCE hInstance, ID3D11Device *pDevice) {
  m_screenWidth = GetSystemMetrics(SM_CXSCREEN);
  m_screenHeight = GetSystemMetrics(SM_CYSCREEN);

  // 1. Create Control Window Class & Window
  m_wcGui = {sizeof(WNDCLASSEXW),
             CS_CLASSDC,
             WndProcGui,
             0L,
             0L,
             hInstance,
             NULL,
             NULL,
             NULL,
             NULL,
             L"ColorTriggerbotGuiClass",
             NULL};
  RegisterClassExW(&m_wcGui);

  int guiW = 450;
  int guiH = 600;
  int guiX = (m_screenWidth - guiW) / 2;
  int guiY = (m_screenHeight - guiH) / 2;

  m_hwndGui = CreateWindowExW(
      0, m_wcGui.lpszClassName, L"COLOR TRIGGERBOT [MONOCHROME]",
      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, guiX, guiY,
      guiW, guiH, NULL, NULL, hInstance, NULL);

  if (!m_hwndGui)
    return false;

  // 2. Create FOV Overlay Window (100% Click-Through GDI Layered Window)
  m_wcOverlay = {sizeof(WNDCLASSEXW),
                 CS_CLASSDC,
                 WndProcOverlay,
                 0L,
                 0L,
                 hInstance,
                 NULL,
                 NULL,
                 NULL,
                 NULL,
                 L"ColorTriggerbotOverlayClass",
                 NULL};
  RegisterClassExW(&m_wcOverlay);

  m_hwndOverlay = CreateWindowExW(
      WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE,
      m_wcOverlay.lpszClassName, L"Color Triggerbot Overlay", WS_POPUP, 0, 0,
      m_screenWidth, m_screenHeight, NULL, NULL, hInstance, NULL);

  if (!m_hwndOverlay)
    return false;

  // Use RGB(0,0,0) as colorkey for 100% transparent pass-through
  SetLayeredWindowAttributes(m_hwndOverlay, RGB(0, 0, 0), 255, LWA_COLORKEY);

  // 3. Create DirectX 11 Swap Chain for Control Window
  if (!CreateD3DResources()) {
    CleanupD3DResources();
    return false;
  }

  ShowWindow(m_hwndGui, SW_SHOWDEFAULT);
  UpdateWindow(m_hwndGui);

  ShowWindow(m_hwndOverlay, SW_SHOWDEFAULT);
  UpdateWindow(m_hwndOverlay);

  // 4. Setup ImGui for Control Window ONLY
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  (void)io;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

  SetupMonochromeStyle();

  ImGui_ImplWin32_Init(m_hwndGui);
  ImGui_ImplDX11_Init(m_pd3dDevice, m_pd3dDeviceContext);

  m_running = true;
  return true;
}

bool GuiOverlay::CreateD3DResources() {
  D3D_FEATURE_LEVEL featureLevels[] = {D3D_FEATURE_LEVEL_11_0,
                                       D3D_FEATURE_LEVEL_10_0};
  D3D_FEATURE_LEVEL featureLevel;

  HRESULT hr = D3D11CreateDevice(
      nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, featureLevels, 2,
      D3D11_SDK_VERSION, &m_pd3dDevice, &featureLevel, &m_pd3dDeviceContext);
  if (FAILED(hr))
    return false;

  IDXGIDevice *dxgiDevice = nullptr;
  m_pd3dDevice->QueryInterface(__uuidof(IDXGIDevice), (void **)&dxgiDevice);
  IDXGIAdapter *dxgiAdapter = nullptr;
  dxgiDevice->GetParent(__uuidof(IDXGIAdapter), (void **)&dxgiAdapter);
  IDXGIFactory *dxgiFactory = nullptr;
  dxgiAdapter->GetParent(__uuidof(IDXGIFactory), (void **)&dxgiFactory);

  DXGI_SWAP_CHAIN_DESC sdGui = {};
  sdGui.BufferCount = 2;
  sdGui.BufferDesc.Width = 0;
  sdGui.BufferDesc.Height = 0;
  sdGui.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sdGui.BufferDesc.RefreshRate.Numerator = 60;
  sdGui.BufferDesc.RefreshRate.Denominator = 1;
  sdGui.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sdGui.OutputWindow = m_hwndGui;
  sdGui.SampleDesc.Count = 1;
  sdGui.Windowed = TRUE;
  sdGui.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

  hr = dxgiFactory->CreateSwapChain(m_pd3dDevice, &sdGui, &m_pSwapChainGui);

  dxgiFactory->Release();
  dxgiAdapter->Release();
  dxgiDevice->Release();

  if (FAILED(hr))
    return false;

  ID3D11Texture2D *pBackBufferGui = nullptr;
  m_pSwapChainGui->GetBuffer(0, IID_PPV_ARGS(&pBackBufferGui));
  m_pd3dDevice->CreateRenderTargetView(pBackBufferGui, nullptr, &m_rtvGui);
  pBackBufferGui->Release();

  return true;
}

void GuiOverlay::RenderOverlayRing(AppConfig &config) {
  HDC hdc = GetDC(m_hwndOverlay);
  if (!hdc)
    return;

  // Clear whole screen overlay buffer to Black RGB(0,0,0) (Colorkey
  // transparent)
  HBRUSH hBlack = CreateSolidBrush(RGB(0, 0, 0));
  RECT rect = {0, 0, m_screenWidth, m_screenHeight};
  FillRect(hdc, &rect, hBlack);
  DeleteObject(hBlack);

  if (config.show_overlay.load()) {
    int cx = m_screenWidth / 2;
    int cy = m_screenHeight / 2;
    int r = config.fov_radius.load();
    bool detected = config.target_detected.load();

    COLORREF circleColor = detected ? RGB(255, 255, 255) : RGB(160, 160, 160);

    int penWidth = (r <= 5) ? 1 : 2;
    HPEN hPen = CreatePen(PS_SOLID, penWidth, circleColor);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    // Draw central FOV circle
    Ellipse(hdc, cx - r, cy - r, cx + r + 1, cy + r + 1);

    // Draw center crosshair dot (scaled so it doesn't obscure small FOV circles)
    if (r > 3) {
      HBRUSH hDot = CreateSolidBrush(circleColor);
      SelectObject(hdc, hDot);
      Ellipse(hdc, cx - 1, cy - 1, cx + 2, cy + 2);
      DeleteObject(hDot);
    } else if (r > 0) {
      SetPixel(hdc, cx, cy, circleColor);
    }

    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hPen);
  }

  ReleaseDC(m_hwndOverlay, hdc);
}

void GuiOverlay::Render(AppConfig &config) {
  MSG msg;
  while (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
    if (msg.message == WM_QUIT) {
      m_running = false;
      return;
    }
  }

  // --- 1. ImGui Dashboard Render on Control Window ---
  ImGui_ImplDX11_NewFrame();
  ImGui_ImplWin32_NewFrame();
  ImGui::NewFrame();

  RECT clientRect;
  GetClientRect(m_hwndGui, &clientRect);
  float w = static_cast<float>(clientRect.right - clientRect.left);
  float h = static_cast<float>(clientRect.bottom - clientRect.top);

  ImGui::SetNextWindowPos(ImVec2(0, 0));
  ImGui::SetNextWindowSize(ImVec2(w, h));

  ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                           ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                           ImGuiWindowFlags_NoCollapse;

  ImGui::Begin("Dashboard", nullptr, flags);

  // Header Badge
  ImGui::TextColored(ImVec4(1.00f, 1.00f, 1.00f, 1.00f), "COLOR TRIGGERBOT");
  ImGui::SameLine();
  ImGui::TextColored(ImVec4(0.50f, 0.50f, 0.50f, 1.00f), "[MONOCHROME BUILD]");

  ImGui::Separator();
  ImGui::Spacing();

  bool enabled = config.enabled.load();
  if (ImGui::Checkbox("ENABLE TRIGGERBOT", &enabled)) {
    config.enabled = enabled;
  }

  ImGui::SameLine(260);
  bool detected = config.target_detected.load();
  if (!enabled) {
    ImGui::TextColored(ImVec4(0.40f, 0.40f, 0.40f, 1.00f), "[ INACTIVE ]");
  } else if (detected) {
    ImGui::TextColored(ImVec4(1.00f, 1.00f, 1.00f, 1.00f),
                       "[ TARGET DETECTED ]");
  } else {
    ImGui::TextColored(ImVec4(0.70f, 0.70f, 0.70f, 1.00f), "[ SCANNING ]");
  }

  ImGui::Spacing();

  if (ImGui::BeginTabBar("Tabs")) {

    // TAB 1: FOV & OVERLAY
    if (ImGui::BeginTabItem("FOV & OVERLAY")) {
      ImGui::Spacing();
      int radius = config.fov_radius.load();
      if (SliderWithInputInt("FOV RADIUS (PX)", &radius, 1, 120)) {
        config.fov_radius = radius;
      }

      bool showOverlay = config.show_overlay.load();
      if (ImGui::Checkbox("SHOW FOV RING OVERLAY", &showOverlay)) {
        config.show_overlay = showOverlay;
      }
      ImGui::EndTabItem();
    }

    // TAB 2: COLOR TARGET
    if (ImGui::BeginTabItem("COLOR TARGET")) {
      ImGui::Spacing();
      int currentPreset = config.color_preset.load();
      const char *presets[] = {"PURPLE / MAGENTA", "YELLOW OUTLINE",
                               "BRIGHT RED", "CUSTOM RGB"};
      if (ImGui::Combo("PRESET TARGET", &currentPreset, presets,
                       IM_ARRAYSIZE(presets))) {
        ApplyColorPreset(config, static_cast<ColorPreset>(currentPreset));
      }

      bool useHsv = config.use_hsv.load();
      if (ImGui::Checkbox("USE HSV MATCHING", &useHsv)) {
        config.use_hsv = useHsv;
      }

      if (useHsv) {
        float hMin = config.hsv_hue_min.load();
        float hMax = config.hsv_hue_max.load();
        float sMin = config.hsv_sat_min.load();
        float vMin = config.hsv_val_min.load();

        if (SliderWithInputFloat("HUE MIN", &hMin, 0.0f, 360.0f, "%.0f"))
          config.hsv_hue_min = hMin;
        if (SliderWithInputFloat("HUE MAX", &hMax, 0.0f, 360.0f, "%.0f"))
          config.hsv_hue_max = hMax;
        if (SliderWithInputFloat("SATURATION MIN", &sMin, 0.0f, 1.0f, "%.2f"))
          config.hsv_sat_min = sMin;
        if (SliderWithInputFloat("BRIGHTNESS MIN", &vMin, 0.0f, 1.0f, "%.2f"))
          config.hsv_val_min = vMin;
      } else {
        float rgbCol[3] = {config.target_r.load() / 255.0f,
                           config.target_g.load() / 255.0f,
                           config.target_b.load() / 255.0f};
        if (ImGui::ColorEdit3("TARGET RGB", rgbCol)) {
          config.target_r = static_cast<int>(rgbCol[0] * 255.0f);
          config.target_g = static_cast<int>(rgbCol[1] * 255.0f);
          config.target_b = static_cast<int>(rgbCol[2] * 255.0f);
          config.color_preset = PRESET_CUSTOM;
        }

        float tol = config.rgb_tolerance.load();
        if (SliderWithInputFloat("RGB TOLERANCE", &tol, 5.0f, 150.0f, "%.1f")) {
          config.rgb_tolerance = tol;
        }
      }
      ImGui::EndTabItem();
    }

    // TAB 3: TRIGGER & HOTKEYS
    if (ImGui::BeginTabItem("TRIGGER & HOTKEYS")) {
      ImGui::Spacing();
      int delay = config.trigger_delay_ms.load();
      if (SliderWithInputInt("FIRE DELAY (MS)", &delay, 0, 150)) {
        config.trigger_delay_ms = delay;
      }

      int hold = config.trigger_hold_ms.load();
      if (SliderWithInputInt("CLICK HOLD TIME (MS)", &hold, 5, 100)) {
        config.trigger_hold_ms = hold;
      }

      int cooldown = config.trigger_cooldown_ms.load();
      if (SliderWithInputInt("COOLDOWN (MS)", &cooldown, 10, 400)) {
        config.trigger_cooldown_ms = cooldown;
      }

      int freeze = config.mouse_freeze_ms.load();
      if (SliderWithInputInt("MOUSE FREEZE (MS)", &freeze, 0, 50)) {
        config.mouse_freeze_ms = freeze;
      }

      ImGui::Separator();

      int hkMode = config.hotkey_mode.load();
      const char *modes[] = {"ALWAYS ACTIVE", "HOLD HOTKEY", "TOGGLE HOTKEY"};
      if (ImGui::Combo("ACTIVATION MODE", &hkMode, modes,
                       IM_ARRAYSIZE(modes))) {
        config.hotkey_mode = hkMode;
      }

      if (hkMode != HOTKEY_ALWAYS_ON) {
        int currentVk = config.hotkey_vk.load();
        const char *keys[] = {"MOUSE SIDE 1 (XBUTTON1)",
                              "MOUSE SIDE 2 (XBUTTON2)", "LEFT ALT",
                              "LEFT SHIFT"};
        int vkValues[] = {VK_XBUTTON1, VK_XBUTTON2, VK_MENU, VK_SHIFT};
        int selectedIdx = 0;
        for (int i = 0; i < 4; ++i) {
          if (vkValues[i] == currentVk) {
            selectedIdx = i;
            break;
          }
        }
        if (ImGui::Combo("TRIGGER HOTKEY", &selectedIdx, keys, 4)) {
          config.hotkey_vk = vkValues[selectedIdx];
        }
      }
      ImGui::EndTabItem();
    }

    // TAB 4: DIAGNOSTICS
    if (ImGui::BeginTabItem("DIAGNOSTICS")) {
      ImGui::Spacing();
      ImGui::Text("PIPELINE SPEED:      %d FPS", config.current_fps.load());
      ImGui::Text("DXGI GPU CAPTURE:    %.2f US (%.3f MS)",
                  config.last_capture_time_us.load(),
                  config.last_capture_time_us.load() / 1000.0f);
      ImGui::Text("COLOR SCAN TIME:     %.2f US (%.3f MS)",
                  config.last_scan_time_us.load(),
                  config.last_scan_time_us.load() / 1000.0f);
      ImGui::EndTabItem();
    }

    ImGui::EndTabBar();
  }

  ImGui::End();

  // Render ImGui Frame
  ImGui::Render();
  const float bgClear[4] = {0.06f, 0.06f, 0.06f, 1.0f};
  m_pd3dDeviceContext->OMSetRenderTargets(1, &m_rtvGui, nullptr);
  m_pd3dDeviceContext->ClearRenderTargetView(m_rtvGui, bgClear);
  ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
  m_pSwapChainGui->Present(1, 0);

  // --- 2. Render Screen Overlay Ring ---
  RenderOverlayRing(config);
}
