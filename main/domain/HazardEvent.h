#pragma once

#include <cstdint>
#include "HazardType.h"

struct HazardEvent {
    HazardType type;
    float      confidence;
    uint32_t   timestamp_ms;
    bool       valid;  // false = no event this frame
};

inline HazardEvent noEvent() {
    return HazardEvent{ HazardType::POTHOLE, 0.0f, 0, false };
}
