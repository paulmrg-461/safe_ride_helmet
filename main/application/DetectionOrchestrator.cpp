#include "application/DetectionOrchestrator.h"

#include "esp_timer.h"

namespace app {

DetectionOrchestrator::DetectionOrchestrator(infra::CameraDriver& cam,
                                             infra::FramePreprocessor& prep,
                                             PotholeDetector& pothole,
                                             PersonDetector& person)
    : cam_(cam), prep_(prep), pothole_(pothole), person_(person) {}

bool DetectionOrchestrator::init() {
    // Pre-load pothole model first; person model loaded on first odd-frame step()
    if (!pothole_.init()) return false;
    if (!person_.init())  return false;
    // Re-load pothole so the runner is primed for frame 0 (even)
    return pothole_.init();
}

bool DetectionOrchestrator::switchModel(bool use_pothole) {
    return use_pothole ? pothole_.init() : person_.init();
}

HazardEvent DetectionOrchestrator::step() {
    camera_fb_t* fb = cam_.captureFrame();
    if (!fb) return noEvent();

    const HazardEvent vis = checkBrightness(fb);
    if (vis.valid) {
        low_fps_mode_ = true;
        cam_.returnFrame(fb);
        return vis;
    }

    low_fps_mode_ = false;
    prep_.process(fb, frame_buf_);
    cam_.returnFrame(fb);

    return runDetector(frame_buf_);
}

HazardEvent DetectionOrchestrator::checkBrightness(camera_fb_t* fb) {
    const float brightness = prep_.computeMeanBrightness(fb);
    if (brightness < kBrightnessThreshold) {
        const uint32_t ts_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
        return HazardEvent{ HazardType::LOW_VIS, brightness / 255.0f, ts_ms, true };
    }
    return noEvent();
}

HazardEvent DetectionOrchestrator::runDetector(const int8_t* frame) {
    ++frame_counter_;
    const bool use_pothole = (frame_counter_ % 2 == 0);

    if (!switchModel(use_pothole)) return noEvent();

    return use_pothole
        ? pothole_.detect(frame)
        : person_.detect(frame, true);  // is_stationary=true (no IMU in v1)
}

} // namespace app
