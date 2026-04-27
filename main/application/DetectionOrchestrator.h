#pragma once

#include "domain/HazardEvent.h"
#include "application/PotholeDetector.h"
#include "application/PersonDetector.h"
#include "infrastructure/CameraDriver.h"
#include "infrastructure/FramePreprocessor.h"

namespace app {

class DetectionOrchestrator {
public:
    DetectionOrchestrator(infra::CameraDriver& cam,
                          infra::FramePreprocessor& prep,
                          PotholeDetector& pothole,
                          PersonDetector& person);

    bool init();

    // Called each iteration of the detection task loop
    // Returns: HazardEvent (valid=true) or noEvent()
    HazardEvent step();

    bool isLowFpsMode() const { return low_fps_mode_; }

private:
    infra::CameraDriver&      cam_;
    infra::FramePreprocessor& prep_;
    PotholeDetector&          pothole_;
    PersonDetector&           person_;

    uint32_t frame_counter_ = 0;
    bool     low_fps_mode_  = false;

    static constexpr float kBrightnessThreshold = 40.0f;

    int8_t frame_buf_[96 * 96];

    // Reloads the appropriate model before each inference cycle
    bool switchModel(bool use_pothole);

    HazardEvent checkBrightness(camera_fb_t* fb);
    HazardEvent runDetector(const int8_t* frame);
};

} // namespace app
