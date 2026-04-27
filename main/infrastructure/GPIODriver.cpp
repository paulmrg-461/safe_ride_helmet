#include "GPIODriver.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace infra {

// LEDC configuration constants
static constexpr ledc_timer_t   BUZZER_TIMER   = LEDC_TIMER_0;
static constexpr ledc_channel_t BUZZER_CHANNEL = LEDC_CHANNEL_0;
static constexpr uint32_t       BUZZER_FREQ_HZ = 2000;
static constexpr ledc_timer_bit_t BUZZER_DUTY_RES = LEDC_TIMER_13_BIT;
static constexpr uint32_t       BUZZER_DUTY_50PCT = (1u << 13) / 2; // 4096

static void configureOutputPin(gpio_num_t pin) {
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = (1ULL << pin);
    cfg.mode         = GPIO_MODE_OUTPUT;
    cfg.pull_up_en   = GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    cfg.intr_type    = GPIO_INTR_DISABLE;
    gpio_config(&cfg);
    gpio_set_level(pin, 0);
}

void GPIODriver::init() {
    // Configure LED output pins
    configureOutputPin(PIN_LED_RED);
    configureOutputPin(PIN_LED_YELLOW);
    configureOutputPin(PIN_LED_WHITE);

    // Configure LEDC timer for buzzer PWM
    ledc_timer_config_t timer_cfg = {};
    timer_cfg.speed_mode      = LEDC_LOW_SPEED_MODE;
    timer_cfg.timer_num       = BUZZER_TIMER;
    timer_cfg.duty_resolution = BUZZER_DUTY_RES;
    timer_cfg.freq_hz         = BUZZER_FREQ_HZ;
    timer_cfg.clk_cfg         = LEDC_AUTO_CLK;
    ledc_timer_config(&timer_cfg);

    // Configure LEDC channel for buzzer
    ledc_channel_config_t ch_cfg = {};
    ch_cfg.gpio_num   = PIN_BUZZER;
    ch_cfg.speed_mode = LEDC_LOW_SPEED_MODE;
    ch_cfg.channel    = BUZZER_CHANNEL;
    ch_cfg.timer_sel  = BUZZER_TIMER;
    ch_cfg.duty       = 0;
    ch_cfg.hpoint     = 0;
    ledc_channel_config(&ch_cfg);
}

void GPIODriver::setLed(gpio_num_t pin, bool on) {
    gpio_set_level(pin, on ? 1 : 0);
}

void GPIODriver::buzz(uint32_t duration_ms) {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL, BUZZER_DUTY_50PCT);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL);

    vTaskDelay(pdMS_TO_TICKS(duration_ms));

    ledc_set_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL);
}

void GPIODriver::doubleBuzz() {
    buzz(150);
    vTaskDelay(pdMS_TO_TICKS(100));
    buzz(150);
}

void GPIODriver::allOff() {
    gpio_set_level(PIN_LED_RED,    0);
    gpio_set_level(PIN_LED_YELLOW, 0);
    gpio_set_level(PIN_LED_WHITE,  0);

    ledc_set_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL);
}

} // namespace infra
