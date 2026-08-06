#ifndef COLOR_DETECTOR_H
#define COLOR_DETECTOR_H

#include "dxgi_capture.h"
#include "config.h"

class ColorDetector {
public:
    ColorDetector() = default;

    // Fast scan of circular FOV inside raw ROI image
    // Returns true if target color is detected within circle radius
    static bool DetectTargetInFOV(const RawImage& image, const AppConfig& config);

    // Fast RGB to HSV helper
    static void RGBtoHSV(uint8_t r, uint8_t g, uint8_t b, float& h, float& s, float& v);
};

#endif // COLOR_DETECTOR_H
