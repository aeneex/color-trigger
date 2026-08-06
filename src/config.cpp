#include "config.h"

AppConfig g_Config;

void ApplyColorPreset(AppConfig& config, ColorPreset preset) {
    config.color_preset = preset;
    switch (preset) {
        case PRESET_PURPLE: // Purple / Magenta (common in games like Valorant)
            config.target_r = 250;
            config.target_g = 100;
            config.target_b = 250;
            config.use_hsv = true;
            config.hsv_hue_min = 270.0f;
            config.hsv_hue_max = 315.0f;
            config.hsv_sat_min = 0.35f;
            config.hsv_val_min = 0.35f;
            config.rgb_tolerance = 60.0f;
            break;
        case PRESET_YELLOW: // Yellow highlight
            config.target_r = 250;
            config.target_g = 250;
            config.target_b = 50;
            config.use_hsv = true;
            config.hsv_hue_min = 50.0f;
            config.hsv_hue_max = 70.0f;
            config.hsv_sat_min = 0.40f;
            config.hsv_val_min = 0.40f;
            config.rgb_tolerance = 65.0f;
            break;
        case PRESET_RED: // Bright Red
            config.target_r = 250;
            config.target_g = 30;
            config.target_b = 30;
            config.use_hsv = true;
            config.hsv_hue_min = 345.0f; // Wrap-around high end
            config.hsv_hue_max = 15.0f;  // Wrap-around low end
            config.hsv_sat_min = 0.50f;
            config.hsv_val_min = 0.40f;
            config.rgb_tolerance = 55.0f;
            break;
        case PRESET_CUSTOM:
        default:
            break;
    }
}
