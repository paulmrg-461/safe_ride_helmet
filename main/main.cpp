#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_task_wdt.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "infrastructure/GPIODriver.h"
#include "infrastructure/CameraDriver.h"
#include "infrastructure/FramePreprocessor.h"
#include "infrastructure/TFLiteRunner.h"
#include "application/PotholeDetector.h"
#include "application/PersonDetector.h"
#include "application/DetectionOrchestrator.h"
#include "presentation/AlertStateMachine.h"

static const char* TAG = "SafeRide";

// Global singletons (static storage, no heap)
static infra::GPIODriver          gpio;
static infra::CameraDriver        camera;
static infra::FramePreprocessor   preprocessor;
static infra::TFLiteRunner        runner;
static app::PotholeDetector       pothole_det{runner};
static app::PersonDetector        person_det{runner};
static app::DetectionOrchestrator orchestrator{camera, preprocessor, pothole_det, person_det};
static presentation::AlertStateMachine alert_sm{gpio};

static void errorBlink() {
    for (int i = 0; i < 5; ++i) {
        gpio.setLed(PIN_LED_RED, true);
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio.setLed(PIN_LED_RED, false);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    ESP_LOGE(TAG, "Camera init failed — halting");
    esp_restart();
}

static void safeMode() {
    gpio.setLed(PIN_LED_WHITE, true);
    ESP_LOGW(TAG, "SAFE MODE");
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void detection_task(void*) {
    while (true) {
        esp_task_wdt_reset();
        HazardEvent ev = orchestrator.step();
        alert_sm.handle(ev);
        alert_sm.tick();
        const TickType_t delay = orchestrator.isLowFpsMode()
            ? pdMS_TO_TICKS(1000)
            : pdMS_TO_TICKS(100);
        vTaskDelay(delay);
    }
}

extern "C" void app_main() {
    const int64_t start = esp_timer_get_time();

    gpio.init();

    if (!camera.init()) {
        errorBlink();
    }

    if (!runner.init()) {
        safeMode();
    }

    if (!orchestrator.init()) {
        safeMode();
    }

    const esp_task_wdt_config_t wdt = {
        .timeout_ms    = 5000,
        .idle_core_mask = 0,
        .trigger_panic = true,
    };
    esp_task_wdt_init(&wdt);

    xTaskCreatePinnedToCore(detection_task, "detect", 8192, nullptr, 5, nullptr, 0);

    const uint64_t elapsed = static_cast<uint64_t>(esp_timer_get_time() - start) / 1000ULL;
    ESP_LOGI(TAG, "Boot: %llu ms", elapsed);
}
