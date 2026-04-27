#pragma once

#include "domain/HazardEvent.h"
#include "infrastructure/TFLiteRunner.h"

namespace app {

class PotholeDetector {
public:
    explicit PotholeDetector(infra::TFLiteRunner& runner);
    bool init();   // loads pothole model into runner
    HazardEvent detect(const int8_t* frame_96x96);

private:
    infra::TFLiteRunner& runner_;
    static constexpr float  kThreshold  = 0.80f;
    static constexpr size_t kInputSize  = 96 * 96;
    static constexpr size_t kOutputSize = 2;
};

} // namespace app
