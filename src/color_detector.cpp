#include "color_detector.h"
#include <cmath>
#include <algorithm>

void ColorDetector::RGBtoHSV(uint8_t r_in, uint8_t g_in, uint8_t b_in, float& h, float& s, float& v) {
    float r = r_in / 255.0f;
    float g = g_in / 255.0f;
    float b = b_in / 255.0f;

    float maxVal = (std::max)({r, g, b});
    float minVal = (std::min)({r, g, b});
    float delta = maxVal - minVal;

    v = maxVal;

    if (maxVal == 0.0f) {
        s = 0.0f;
        h = 0.0f;
        return;
    }

    s = delta / maxVal;

    if (delta < 0.00001f) {
        h = 0.0f;
        return;
    }

    if (maxVal == r) {
        h = 60.0f * (g - b) / delta;
    } else if (maxVal == g) {
        h = 60.0f * (2.0f + (b - r) / delta);
    } else {
        h = 60.0f * (4.0f + (r - g) / delta);
    }

    if (h < 0.0f) {
        h += 360.0f;
    }
}

bool ColorDetector::DetectTargetInFOV(const RawImage& image, const AppConfig& config) {
    if (image.pixels.empty() || image.width <= 0 || image.height <= 0) {
        return false;
    }

    int centerX = image.width / 2;
    int centerY = image.height / 2;
    int cfgRadius = config.fov_radius.load();
    if (cfgRadius < 0) cfgRadius = 0;
    int radius = (std::min)({cfgRadius, image.width / 2, image.height / 2});
    int radiusSq = radius * radius;

    bool useHsv = config.use_hsv.load();

    // Target RGB & squared tolerance
    int targetR = config.target_r.load();
    int targetG = config.target_g.load();
    int targetB = config.target_b.load();
    float tolerance = config.rgb_tolerance.load();
    float toleranceSq = tolerance * tolerance;

    // HSV thresholds
    float hMin = config.hsv_hue_min.load();
    float hMax = config.hsv_hue_max.load();
    float sMin = config.hsv_sat_min.load();
    float vMin = config.hsv_val_min.load();

    const uint8_t* data = image.pixels.data();
    int pitch = image.pitch;

    // Scan bounding box [-radius, radius]
    for (int dy = -radius; dy <= radius; ++dy) {
        int y = centerY + dy;
        if (y < 0 || y >= image.height) continue;

        int dySq = dy * dy;
        int maxDx = static_cast<int>(std::sqrt(radiusSq - dySq));

        const uint8_t* row = data + y * pitch;

        for (int dx = -maxDx; dx <= maxDx; ++dx) {
            int x = centerX + dx;
            if (x < 0 || x >= image.width) continue;

            // Pixel offset in BGRA format
            const uint8_t* pixel = row + x * 4;
            uint8_t b = pixel[0];
            uint8_t g = pixel[1];
            uint8_t r = pixel[2];

            if (useHsv) {
                float h, s, v;
                RGBtoHSV(r, g, b, h, s, v);

                if (v >= vMin && s >= sMin) {
                    if (hMin <= hMax) {
                        if (h >= hMin && h <= hMax) {
                            return true;
                        }
                    } else { // Red hue wrap-around (e.g. 345 - 15)
                        if (h >= hMin || h <= hMax) {
                            return true;
                        }
                    }
                }
            } else {
                // RGB Euclidean Distance Squared
                float dr = static_cast<float>(r - targetR);
                float dg = static_cast<float>(g - targetG);
                float db = static_cast<float>(b - targetB);
                float distSq = dr * dr + dg * dg + db * db;

                if (distSq <= toleranceSq) {
                    return true;
                }
            }
        }
    }

    return false;
}
