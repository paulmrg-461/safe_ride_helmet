#pragma once

#include <cstdint>
#include "esp_camera.h"

namespace infra {

class FramePreprocessor {
public:
    // Converts QVGA RGB565 frame to 96x96 INT8 grayscale in-place into out buffer
    // out must be pre-allocated: 96*96 bytes
    void process(camera_fb_t* fb, int8_t* out);

    // Returns mean brightness [0.0, 255.0] from RGB565 frame (sampled every 4th pixel for speed)
    float computeMeanBrightness(camera_fb_t* fb);

private:
    static constexpr int kSrcW     = 320;
    static constexpr int kSrcH     = 240;
    static constexpr int kCropSize = 240;
    static constexpr int kOutSize  = 96;
    static constexpr int kCropX    = (kSrcW - kCropSize) / 2; // 40
    static constexpr int kCropY    = 0;

    // Unpack one RGB565 pixel from byte buffer (big-endian) and convert to grayscale [0,255]
    uint8_t rgb565ToGray(const uint8_t* buf, int pixel_index) const;

    // Sample grayscale of the source crop pixel at crop-local (cx, cy)
    uint8_t samplePixelGray(const uint8_t* buf, int cx, int cy) const;
};

} // namespace infra
