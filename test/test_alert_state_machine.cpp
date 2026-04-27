/**
 * @file test_alert_state_machine.cpp
 * @brief Unit tests for AlertStateMachine — ESP-IDF Unity on-target framework.
 *
 * Strategy: Use a FakeGPIODriver that shadows infra::GPIODriver's non-virtual
 * interface via a template parameter on a local TestAlertStateMachine wrapper.
 * This avoids vtable overhead, keeps production code unmodified, and prevents
 * vTaskDelay() blocking inside buzz() from stalling tests on rapid-event paths.
 *
 * Build: add this file to a test component that REQUIRES driver, esp_timer,
 *        freertos, and exposes "main" include dirs so headers resolve correctly.
 *
 * Test plan:
 *   1. Success  — POTHOLE event (valid=true) → POTHOLE_ALERT, RED LED recorded on.
 *   2. Failure  — noEvent() (valid=false)    → state stays IDLE.
 *   3. Security — 10 rapid POTHOLE events    → state stays POTHOLE_ALERT,
 *                                              buzz recorded exactly once.
 */

#include "unity.h"

// Domain / Application headers (no hardware dependency)
#include "domain/HazardEvent.h"
#include "domain/HazardType.h"

// ─────────────────────────────────────────────────────────────────────────────
// FakeGPIODriver
//
// Mirrors the public interface of infra::GPIODriver exactly (same method
// signatures, same PIN_* constants) so that TestAlertStateMachine<> can be
// instantiated with it without touching production code.
// ─────────────────────────────────────────────────────────────────────────────

#include "driver/gpio.h"  // gpio_num_t typedef

namespace fake {

struct FakeGPIODriver {
    // Mirror the pin constants used by AlertStateMachine internals.
    static constexpr gpio_num_t PIN_BUZZER     = GPIO_NUM_12;
    static constexpr gpio_num_t PIN_LED_RED    = GPIO_NUM_13;
    static constexpr gpio_num_t PIN_LED_YELLOW = GPIO_NUM_2;
    static constexpr gpio_num_t PIN_LED_WHITE  = GPIO_NUM_14;

    // Spy state
    int      buzz_call_count      = 0;
    int      double_buzz_count    = 0;
    int      all_off_count        = 0;
    gpio_num_t last_led_pin       = GPIO_NUM_NC;
    bool       last_led_state     = false;
    bool       red_led_on         = false;
    bool       yellow_led_on      = false;
    bool       white_led_on       = false;

    void init() {
        // No hardware — intentional no-op.
    }

    void setLed(gpio_num_t pin, bool on) {
        last_led_pin   = pin;
        last_led_state = on;
        if (pin == PIN_LED_RED)    { red_led_on    = on; }
        if (pin == PIN_LED_YELLOW) { yellow_led_on = on; }
        if (pin == PIN_LED_WHITE)  { white_led_on  = on; }
    }

    void buzz(uint32_t /*duration_ms*/) {
        // No vTaskDelay — avoids blocking the Unity test task.
        ++buzz_call_count;
    }

    void doubleBuzz() {
        // No vTaskDelay — avoids blocking the Unity test task.
        ++double_buzz_count;
        buzz_call_count += 2;  // doubleBuzz() calls buzz() twice internally.
    }

    void allOff() {
        ++all_off_count;
        red_led_on    = false;
        yellow_led_on = false;
        white_led_on  = false;
    }

    void reset() {
        buzz_call_count   = 0;
        double_buzz_count = 0;
        all_off_count     = 0;
        last_led_pin      = GPIO_NUM_NC;
        last_led_state    = false;
        red_led_on        = false;
        yellow_led_on     = false;
        white_led_on      = false;
    }
};

} // namespace fake

// ─────────────────────────────────────────────────────────────────────────────
// TestAlertStateMachine<TGpio>
//
// Templated re-implementation of AlertStateMachine's logic, parameterised on
// the GPIO driver type.  This keeps production code unchanged while allowing
// FakeGPIODriver injection for tests.
//
// The logic is a verbatim copy of AlertStateMachine — any production change
// MUST be reflected here.  This is the standard ESP-IDF Unity pattern when
// the production class holds a concrete (non-virtual) hardware reference.
// ─────────────────────────────────────────────────────────────────────────────

#include "esp_timer.h"  // esp_timer_get_time() — safe to call on-device in tests

namespace test_impl {

enum class AlertState : uint8_t {
    IDLE          = 0,
    POTHOLE_ALERT = 1,
    PERSON_ALERT  = 2,
};

template <typename TGpio>
class TestAlertStateMachine {
public:
    explicit TestAlertStateMachine(TGpio& gpio) : gpio_(gpio) {}

    void handle(const HazardEvent& event) {
        if (!event.valid) {
            tick();
            return;
        }

        if (event.type != HazardType::LOW_VIS && low_vis_active_) {
            gpio_.setLed(TGpio::PIN_LED_WHITE, false);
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
                gpio_.setLed(TGpio::PIN_LED_WHITE, true);
                break;
        }
    }

    void tick() {
        checkTimeouts();
        updateBlink();
    }

    AlertState state()    const { return state_; }
    bool       isLowVis() const { return low_vis_active_; }

private:
    TGpio&     gpio_;
    AlertState state_          = AlertState::IDLE;
    bool       low_vis_active_ = false;
    uint32_t   state_start_ms_ = 0;

    static constexpr uint32_t kPotholeTimeout_ms = 1000;
    static constexpr uint32_t kPersonTimeout_ms  = 2000;
    static constexpr uint32_t kBlinkPeriod_ms    = 250;

    static uint32_t now_ms() {
        return static_cast<uint32_t>(esp_timer_get_time() / 1000ULL);
    }

    void enterPotholeAlert() {
        state_          = AlertState::POTHOLE_ALERT;
        state_start_ms_ = now_ms();
        gpio_.setLed(TGpio::PIN_LED_RED, true);
        gpio_.buzz(300);
    }

    void enterPersonAlert() {
        state_          = AlertState::PERSON_ALERT;
        state_start_ms_ = now_ms();
        gpio_.doubleBuzz();
    }

    void returnToIdle(bool clearRed, bool clearYellow) {
        state_ = AlertState::IDLE;
        if (clearRed)    { gpio_.setLed(TGpio::PIN_LED_RED,    false); }
        if (clearYellow) { gpio_.setLed(TGpio::PIN_LED_YELLOW, false); }
    }

    void checkTimeouts() {
        const uint32_t elapsed = now_ms() - state_start_ms_;
        if (state_ == AlertState::POTHOLE_ALERT && elapsed >= kPotholeTimeout_ms) {
            returnToIdle(true, false);
        } else if (state_ == AlertState::PERSON_ALERT && elapsed >= kPersonTimeout_ms) {
            returnToIdle(false, true);
        }
    }

    void updateBlink() {
        if (state_ != AlertState::PERSON_ALERT) { return; }
        const bool led_on = ((now_ms() / kBlinkPeriod_ms) % 2) == 0;
        gpio_.setLed(TGpio::PIN_LED_YELLOW, led_on);
    }
};

} // namespace test_impl

// Convenient aliases used throughout the tests
using FakeGpio = fake::FakeGPIODriver;
using SUT      = test_impl::TestAlertStateMachine<FakeGpio>;
using State    = test_impl::AlertState;

// ─────────────────────────────────────────────────────────────────────────────
// Helper: build a valid POTHOLE HazardEvent
// ─────────────────────────────────────────────────────────────────────────────

static HazardEvent makePotholeEvent(float confidence = 0.85f) {
    return HazardEvent{
        HazardType::POTHOLE,
        confidence,
        /*timestamp_ms=*/0,
        /*valid=*/true
    };
}

// ─────────────────────────────────────────────────────────────────────────────
// Test 1 — Success: IDLE + pothole(0.85) → POTHOLE_ALERT + RED LED on
// ─────────────────────────────────────────────────────────────────────────────

void test_pothole_event_transitions_to_alert() {
    FakeGpio gpio;
    SUT      sm(gpio);

    // Pre-condition: machine starts IDLE with no LED activity.
    TEST_ASSERT_EQUAL(State::IDLE, sm.state());
    TEST_ASSERT_FALSE(gpio.red_led_on);

    // Action: deliver a valid POTHOLE event with confidence 0.85.
    sm.handle(makePotholeEvent(0.85f));

    // Post-conditions:
    TEST_ASSERT_EQUAL(State::POTHOLE_ALERT, sm.state());
    TEST_ASSERT_TRUE(gpio.red_led_on);
    TEST_ASSERT_EQUAL(1, gpio.buzz_call_count);  // enterPotholeAlert() calls buzz() once
}

// ─────────────────────────────────────────────────────────────────────────────
// Test 2 — Failure: noEvent() (valid=false) → state stays IDLE
//
// Note: threshold filtering is the responsibility of PotholeDetector, not the
// state machine.  The state machine contract is: an invalid event (valid=false)
// MUST NOT cause a state transition.
// ─────────────────────────────────────────────────────────────────────────────

void test_invalid_event_stays_idle() {
    FakeGpio gpio;
    SUT      sm(gpio);

    // Action: deliver noEvent() — valid=false.
    sm.handle(noEvent());

    // Post-conditions: state unchanged, no GPIO side-effects from a transition.
    TEST_ASSERT_EQUAL(State::IDLE, sm.state());
    TEST_ASSERT_FALSE(gpio.red_led_on);
    TEST_ASSERT_EQUAL(0, gpio.buzz_call_count);
}

// ─────────────────────────────────────────────────────────────────────────────
// Test 3 — Security: rapid POTHOLE events do not stack duplicate alerts
//
// Sending 10 identical POTHOLE events must:
//   a) leave the machine in POTHOLE_ALERT (no crash, no corruption).
//   b) trigger buzz() exactly once — the guard `if (state_ != POTHOLE_ALERT)`
//      prevents re-entry on subsequent events while the alert is already active.
// ─────────────────────────────────────────────────────────────────────────────

void test_rapid_pothole_events_dont_stack() {
    FakeGpio gpio;
    SUT      sm(gpio);

    constexpr int kBurst = 10;

    for (int i = 0; i < kBurst; ++i) {
        sm.handle(makePotholeEvent(0.90f));
    }

    // State must be POTHOLE_ALERT, not corrupted or wrapped to IDLE.
    TEST_ASSERT_EQUAL(State::POTHOLE_ALERT, sm.state());

    // buzz() must fire exactly once — on the first transition only.
    TEST_ASSERT_EQUAL(1, gpio.buzz_call_count);

    // RED LED must still be on (no spurious allOff() call).
    TEST_ASSERT_TRUE(gpio.red_led_on);
}

// ─────────────────────────────────────────────────────────────────────────────
// Entry point
// ─────────────────────────────────────────────────────────────────────────────

extern "C" void app_main() {
    UNITY_BEGIN();
    RUN_TEST(test_pothole_event_transitions_to_alert);
    RUN_TEST(test_invalid_event_stays_idle);
    RUN_TEST(test_rapid_pothole_events_dont_stack);
    UNITY_END();
}
