#include "application/PotholeDetector.h"

#include "models/models.h"
#include "esp_timer.h"

namespace app {

PotholeDetector::PotholeDetector(infra::TFLiteRunner& runner)
    : runner_(runner) {}

bool PotholeDetector::init() {
    return runner_.loadModel(g_pothole_model_data, g_pothole_model_data_len);
}

HazardEvent PotholeDetector::detect(const int8_t* frame_96x96) {
    int8_t output[kOutputSize] = {};

    if (!runner_.runInference(frame_96x96, kInputSize, output, kOutputSize)) {
        return noEvent();
    }

    const float confidence = (output[1] + 128) / 255.0f;

    if (confidence >= kThreshold) {
        const uint32_t ts_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
        return HazardEvent{ HazardType::POTHOLE, confidence, ts_ms, true };
    }

    return noEvent();
}

} // namespace app
