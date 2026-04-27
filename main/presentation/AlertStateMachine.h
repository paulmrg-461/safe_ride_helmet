#pragma once

#include "domain/HazardEvent.h"
#include "infrastructure/GPIODriver.h"

namespace presentation {

enum class AlertState : uint8_t {
    IDLE          = 0,
    POTHOLE_ALERT = 1,
    PERSON_ALERT  = 2,
};

class AlertStateMachine {
public:
    explicit AlertStateMachine(infra::GPIODriver& gpio);

    void handle(const HazardEvent& event);
    void tick();  // call periodically (~50ms) to manage LED blink + timeouts

    AlertState state()   const { return state_; }
    bool       isLowVis() const { return low_vis_active_; }

private:
    infra::GPIODriver& gpio_;
    AlertState         state_          = AlertState::IDLE;
    bool               low_vis_active_ = false;
    uint32_t           state_start_ms_ = 0;

    static constexpr uint32_t kPotholeTimeout_ms = 1000;
    static constexpr uint32_t kPersonTimeout_ms  = 2000;
    static constexpr uint32_t kBlinkPeriod_ms    = 250;  // 2 Hz = 250 ms half-period

    void enterPotholeAlert();
    void enterPersonAlert();
    void returnToIdle(bool clearRed, bool clearYellow);
    void checkTimeouts();
    void updateBlink();
};

} // namespace presentation
