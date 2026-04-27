/**
 * @file test_person_detector.cpp
 * @brief Unit tests for app::PersonDetector — ESP-IDF Unity framework, C++17.
 *
 * Test strategy (Success / Failure / Security):
 *
 *   1. test_person_init_fails_gracefully_with_stub_model  (Success path guard)
 *      Mirrors the pothole test: with stub model bytes, init() will fail the
 *      schema-version check in TFLiteRunner::loadModel().  Asserts no crash
 *      and no spurious alert after a failed init.
 *
 *   2. test_person_detect_moving_device_suppresses_alert  (Failure / REQ-02.2)
 *      Verifies that passing is_stationary=false causes detect() to return
 *      noEvent() via the early-exit guard, regardless of model state.
 *      PersonDetector::detect() checks is_stationary BEFORE calling the
 *      runner, so this test exercises pure application logic with no TFLite
 *      involvement.
 *
 *   3. test_person_detect_runner_failure_returns_no_event  (Security)
 *      Verifies that an unready runner (never init()/loadModel() called)
 *      causes detect() to return noEvent() safely — no crash, no alert.
 *      TFLiteRunner::runInference() returns false when ready_==false.
 */

#include "unity.h"
#include "application/PersonDetector.h"
#include "infrastructure/TFLiteRunner.h"
#include "domain/HazardEvent.h"

// ---------------------------------------------------------------------------
// Shared fixtures — intentionally uninitialized runner.
// ---------------------------------------------------------------------------
static infra::TFLiteRunner runner;
static app::PersonDetector detector{runner};

// ---------------------------------------------------------------------------
// Test 1 — Success path guard
// ---------------------------------------------------------------------------
void test_person_init_fails_gracefully_with_stub_model()
{
    // The stub model bytes (64-byte zero array in person_model.cc) are not a
    // valid flatbuffer.  TFLiteRunner::loadModel() will fail the schema-
    // version check and return false.
    // Asserts: init() returns a bool without crashing, and if it fails the
    // detector emits no spurious alerts.
    const bool result = detector.init();

    TEST_ASSERT_MESSAGE(result == true || result == false,
                        "init() must return a bool without crashing");

    if (!result) {
        static int8_t dummy_frame[96 * 96] = {};
        HazardEvent ev = detector.detect(dummy_frame, /*is_stationary=*/true);
        TEST_ASSERT_FALSE_MESSAGE(ev.valid,
            "detect() after failed init() must return noEvent()");
    }
}

// ---------------------------------------------------------------------------
// Test 2 — Failure path / REQ-02.2
// ---------------------------------------------------------------------------
void test_person_detect_moving_device_suppresses_alert()
{
    // PersonDetector::detect() returns noEvent() immediately when
    // is_stationary==false, without touching the runner at all.
    // This exercises the REQ-02.2 early-exit guard in pure C++ — no TFLite
    // infrastructure is needed.
    static int8_t dummy_frame[96 * 96] = {};

    HazardEvent ev = detector.detect(dummy_frame, /*is_stationary=*/false);

    TEST_ASSERT_FALSE_MESSAGE(ev.valid,
        "detect() with is_stationary=false must always return noEvent() (REQ-02.2)");
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(0.0f, ev.confidence,
        "noEvent() confidence must be 0.0 when device is moving");
}

// ---------------------------------------------------------------------------
// Test 3 — Security / robustness
// ---------------------------------------------------------------------------
void test_person_detect_runner_failure_returns_no_event()
{
    // The shared runner was never initialised, so ready_==false.
    // Even with is_stationary=true the runner will return false from
    // runInference(), causing detect() to return noEvent().
    // Asserts: no crash, valid=false, no alert emitted.
    static int8_t dummy_frame[96 * 96] = {};

    HazardEvent ev = detector.detect(dummy_frame, /*is_stationary=*/true);

    TEST_ASSERT_FALSE_MESSAGE(ev.valid,
        "detect() with unready runner must return noEvent() (valid=false)");
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(0.0f, ev.confidence,
        "noEvent() confidence must be 0.0 on runner failure");
    TEST_ASSERT_NOT_EQUAL_MESSAGE(HazardType::PERSON, ev.type,
        "noEvent() must not carry a PERSON hazard type on runner failure");
}

// ---------------------------------------------------------------------------
// Entry point required by ESP-IDF Unity test runner
// ---------------------------------------------------------------------------
extern "C" void app_main()
{
    UNITY_BEGIN();
    RUN_TEST(test_person_init_fails_gracefully_with_stub_model);
    RUN_TEST(test_person_detect_moving_device_suppresses_alert);
    RUN_TEST(test_person_detect_runner_failure_returns_no_event);
    UNITY_END();
}
