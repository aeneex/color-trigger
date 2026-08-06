#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
#include <windows.h>

#include "color_detector.h"
#include "config.h"
#include "dxgi_capture.h"
#include "gui_overlay.h"
#include "input_fire.h"

std::atomic<bool> g_Running{true};

// Dedicated High-Priority Detection & Trigger Loop Thread
void CaptureThreadFunc(DXGICapture *capture) {
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);

  InputFire inputFire;
  RawImage rawRoi;

  auto lastFpsTime = std::chrono::high_resolution_clock::now();
  int frameCounter = 0;

  while (g_Running.load()) {
    if (!g_Config.enabled.load()) {
      g_Config.target_detected = false;
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
      continue;
    }

    int screenW = capture->GetScreenWidth();
    int screenH = capture->GetScreenHeight();
    int centerX = screenW / 2;
    int centerY = screenH / 2;
    int radius = g_Config.fov_radius.load();

    auto t0 = std::chrono::high_resolution_clock::now();

    // 1. Ultra-Low Latency DXGI ROI Screen Capture
    bool capSuccess = capture->CaptureROI(centerX, centerY, radius, rawRoi);

    auto t1 = std::chrono::high_resolution_clock::now();

    if (capSuccess) {
      // 2. High Speed SIMD / Circular ROI Color Scanning
      bool detected = ColorDetector::DetectTargetInFOV(rawRoi, g_Config);

      auto t2 = std::chrono::high_resolution_clock::now();

      // Record microsecond latency timings
      float capUs = std::chrono::duration<float, std::micro>(t1 - t0).count();
      float scanUs = std::chrono::duration<float, std::micro>(t2 - t1).count();

      g_Config.last_capture_time_us = capUs;
      g_Config.last_scan_time_us = scanUs;
      g_Config.target_detected = detected;

      // 3. Process Input Trigger State Machine
      inputFire.ProcessTrigger(detected, g_Config);
    } else {
      g_Config.target_detected = false;
      // Short yield if frame not ready
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    }

    // FPS Tracker
    frameCounter++;
    auto now = std::chrono::high_resolution_clock::now();
    float elapsedSec = std::chrono::duration<float>(now - lastFpsTime).count();
    if (elapsedSec >= 1.0f) {
      g_Config.current_fps = static_cast<int>(frameCounter / elapsedSec);
      frameCounter = 0;
      lastFpsTime = now;
    }
  }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
  // 1. Initialize Color Presets
  ApplyColorPreset(g_Config, PRESET_PURPLE);

  // 2. Initialize DXGI Capture
  DXGICapture capture;
  if (!capture.Initialize()) {
    MessageBoxA(NULL,
                "Failed to initialize DXGI Desktop Duplication API.\nMake sure "
                "your display output supports DirectX 11 Desktop Duplication.",
                "Error", MB_ICONERROR);
    return 1;
  }

  // 3. Launch Capture & Processing Thread
  std::thread capThread(CaptureThreadFunc, &capture);

  // 4. Initialize & Run DirectX 11 ImGui GUI Overlay Loop
  GuiOverlay gui;
  if (gui.Initialize(hInstance, capture.GetDevice())) {
    while (gui.IsRunning()) {
      gui.Render(g_Config);
    }
    gui.Cleanup();
  }

  // 5. Shutdown & Clean Exit
  g_Running = false;
  if (capThread.joinable()) {
    capThread.join();
  }

  capture.Cleanup();
  return 0;
}
