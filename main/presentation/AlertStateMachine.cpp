#include "presentation/AlertStateMachine.h"
#include "esp_timer.h"

namespace presentation {

// ---------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------

static inline uint32_t now_ms() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000ULL);
}

// ---------------------------------------------------------------------------
// ctor
// ---------------------------------------------------------------------------

AlertStateMachine::AlertStateMachine(infra::GPIODriver& gpio)
    : gpio_(gpio) {}

// ---------------------------------------------------------------------------
// public API
// ---------------------------------------------------------------------------

void AlertStateMachine::handle(const HazardEvent& event) {
    if (!event.valid) {
        tick();
        return;
    }

    // LOW_VIS clears when a non-LOW_VIS valid event arrives
    if (event.type != HazardType::LOW_VIS && low_vis_active_) {
        gpio_.setLed(infra::GPIODriver::PIN_LED_WHITE, false);
        low_vis_active_ = false;
    }

    switch (event.type) {
        case HazardType::POTHOLE:
            if (state_ != AlertState::POTHOLE_ALERT) { enterPotholeAlert(); }
            break;

        case HazardType::PERSON:
            if (state_ != AlertState::PERSON_ALERT) { enterPersonAlert(); }
            break;

        case HazardType::LOW_VIS:
            low_vis_active_ = true;
            gpio_.setLed(infra::GPIODriver::PIN_LED_WHITE, true);
            break;
    }
}

void AlertStateMachine::tick() {
    checkTimeouts();
    updateBlink();
}

// ---------------------------------------------------------------------------
// private — state transitions
// ---------------------------------------------------------------------------

void AlertStateMachine::enterPotholeAlert() {
    state_          = AlertState::POTHOLE_ALERT;
    state_start_ms_ = now_ms();
    gpio_.setLed(infra::GPIODriver::PIN_LED_RED, true);
    gpio_.buzz(300);
}

void AlertStateMachine::enterPersonAlert() {
    state_          = AlertState::PERSON_ALERT;
    state_start_ms_ = now_ms();
    gpio_.doubleBuzz();
}

void AlertStateMachine::returnToIdle(bool clearRed, bool clearYellow) {
    state_ = AlertState::IDLE;
    if (clearRed)    { gpio_.setLed(infra::GPIODriver::PIN_LED_RED,    false); }
    if (clearYellow) { gpio_.setLed(infra::GPIODriver::PIN_LED_YELLOW, false); }
}

// ---------------------------------------------------------------------------
// private — periodic logic
// ---------------------------------------------------------------------------

void AlertStateMachine::checkTimeouts() {
    const uint32_t elapsed = now_ms() - state_start_ms_;

    if (state_ == AlertState::POTHOLE_ALERT && elapsed >= kPotholeTimeout_ms) {
        returnToIdle(true, false);
    } else if (state_ == AlertState::PERSON_ALERT && elapsed >= kPersonTimeout_ms) {
        returnToIdle(false, true);
    }
}

void AlertStateMachine::updateBlink() {
    if (state_ != AlertState::PERSON_ALERT) { return; }

    // Toggle YELLOW every kBlinkPeriod_ms based on absolute time bucket
    const bool led_on = ((now_ms() / kBlinkPeriod_ms) % 2) == 0;
    gpio_.setLed(infra::GPIODriver::PIN_LED_YELLOW, led_on);
}

} // namespace presentation
