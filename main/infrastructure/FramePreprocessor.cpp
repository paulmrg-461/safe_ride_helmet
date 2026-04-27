#include "FramePreprocessor.h"

namespace infra {

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

uint8_t FramePreprocessor::rgb565ToGray(const uint8_t* buf, int pixel_index) const
{
    const uint16_t px = (static_cast<uint16_t>(buf[pixel_index * 2]) << 8)
                      |  static_cast<uint16_t>(buf[pixel_index * 2 + 1]);

    const uint8_t r8 = ((px >> 11) & 0x1Fu) * 255u / 31u;
    const uint8_t g8 = ((px >>  5) & 0x3Fu) * 255u / 63u;
    const uint8_t b8 = ( px        & 0x1Fu) * 255u / 31u;

    // Integer luminance: Y = (77*R + 150*G + 29*B) >> 8
    return static_cast<uint8_t>((77u * r8 + 150u * g8 + 29u * b8) >> 8);
}

uint8_t FramePreprocessor::samplePixelGray(const uint8_t* buf, int cx, int cy) const
{
    // Map crop-local (cx, cy) → absolute pixel index in the source frame
    const int abs_x      = kCropX + cx;
    const int abs_y      = kCropY + cy;
    const int pixel_idx  = abs_y * kSrcW + abs_x;
    return rgb565ToGray(buf, pixel_idx);
}

// ---------------------------------------------------------------------------
// Public interface
// ---------------------------------------------------------------------------

void FramePreprocessor::process(camera_fb_t* fb, int8_t* out)
{
    const uint8_t* buf = fb->buf;

    for (int oy = 0; oy < kOutSize; ++oy) {
        // Nearest-neighbour mapping: output row → crop row
        const int cy = oy * kCropSize / kOutSize;

        for (int ox = 0; ox < kOutSize; ++ox) {
            const int    cx    = ox * kCropSize / kOutSize;
            const uint8_t gray = samplePixelGray(buf, cx, cy);

            // Normalize uint8 [0,255] → int8 [-128,127]
            out[oy * kOutSize + ox] = static_cast<int8_t>(static_cast<int>(gray) - 128);
        }
    }
}

float FramePreprocessor::computeMeanBrightness(camera_fb_t* fb)
{
    const uint8_t* buf        = fb->buf;
    const int      total_px   = kSrcW * kSrcH;
    uint32_t       acc        = 0u;
    int            count      = 0;

    for (int i = 0; i < total_px; i += 4) {
        acc += rgb565ToGray(buf, i);
        ++count;
    }

    return (count > 0) ? static_cast<float>(acc) / static_cast<float>(count) : 0.0f;
}

} // namespace infra
