#ifndef CONFIG_H
#define CONFIG_H

#include <atomic>
#include <windows.h>

enum ColorPreset {
  PRESET_PURPLE = 0,
  PRESET_YELLOW,
  PRESET_RED,
  PRESET_CUSTOM
};

enum HotkeyMode { HOTKEY_ALWAYS_ON = 0, HOTKEY_HOLD, HOTKEY_TOGGLE };

struct AppConfig {
  // General
  std::atomic<bool> enabled{true};
  std::atomic<bool> show_overlay{true};
  std::atomic<bool> show_gui{true};

  // FOV settings
  std::atomic<int> fov_radius{
      30}; // circle radius in pixels around screen center

  // Color detection settings
  std::atomic<int> color_preset{PRESET_PURPLE};
  std::atomic<bool> use_hsv{true};

  // Target RGB (0 - 255)
  std::atomic<int> target_r{250};
  std::atomic<int> target_g{100};
  std::atomic<int> target_b{250};

  // RGB Tolerance (0 - 255)
  std::atomic<float> rgb_tolerance{60.0f};

  // HSV Ranges (Hue: 0-360, Sat: 0-1, Val: 0-1)
  std::atomic<float> hsv_hue_min{270.0f};
  std::atomic<float> hsv_hue_max{315.0f};
  std::atomic<float> hsv_sat_min{0.35f};
  std::atomic<float> hsv_val_min{0.35f};

  // Fire / Input Settings
  std::atomic<int> trigger_delay_ms{0};
  std::atomic<int> trigger_hold_ms{15};
  std::atomic<int> trigger_cooldown_ms{120};
  std::atomic<int> mouse_freeze_ms{0}; // 0 - 50 ms stabilization lock

  // Hotkey settings
  std::atomic<int> hotkey_mode{HOTKEY_ALWAYS_ON};
  std::atomic<int> hotkey_vk{VK_XBUTTON1}; // Default: Mouse Side Button 1
  std::atomic<bool> hotkey_active{false};

  // Live Diagnostics (Read by UI)
  std::atomic<bool> target_detected{false};
  std::atomic<float> last_capture_time_us{0.0f}; // Microseconds
  std::atomic<float> last_scan_time_us{0.0f};    // Microseconds
  std::atomic<int> current_fps{0};
};

extern AppConfig g_Config;

void ApplyColorPreset(AppConfig &config, ColorPreset preset);

#endif // CONFIG_H
