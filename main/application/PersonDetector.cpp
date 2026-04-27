#include "application/PersonDetector.h"

#include "models/models.h"
#include "esp_timer.h"

namespace app {

PersonDetector::PersonDetector(infra::TFLiteRunner& runner)
    : runner_(runner) {}

bool PersonDetector::init() {
    return runner_.loadModel(g_person_detect_model_data,
                             g_person_detect_model_data_len);
}

HazardEvent PersonDetector::detect(const int8_t* frame_96x96,
                                   bool is_stationary) {
    if (!is_stationary) {
        return noEvent();  // REQ-02.2: detection only when stationary
    }

    int8_t output[kOutputSize] = {};
    if (!runner_.runInference(frame_96x96, kInputSize, output, kOutputSize)) {
        return noEvent();
    }

    // Dequantize: int8 [-128..127] → [0..1]
    const float confidence = (static_cast<float>(output[1]) + 128.0f) / 255.0f;

    if (confidence >= kThreshold) {
        const uint32_t ts_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000ULL);
        return HazardEvent{ HazardType::PERSON, confidence, ts_ms, true };
    }

    return noEvent();
}

} // namespace app
