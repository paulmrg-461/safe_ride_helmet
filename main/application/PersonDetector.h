#pragma once

#include "domain/HazardEvent.h"
#include "infrastructure/TFLiteRunner.h"

namespace app {

class PersonDetector {
public:
    explicit PersonDetector(infra::TFLiteRunner& runner);
    bool init();   // loads person detection model into runner
    // is_stationary: true if device not moving (no IMU in v1, caller passes true)
    HazardEvent detect(const int8_t* frame_96x96, bool is_stationary);

private:
    infra::TFLiteRunner& runner_;
    static constexpr float  kThreshold  = 0.75f;
    static constexpr size_t kInputSize  = 96 * 96;
    static constexpr size_t kOutputSize = 2;
};

} // namespace app
