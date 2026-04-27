#pragma once

#include <cstdint>
#include "driver/gpio.h"
#include "driver/ledc.h"

namespace infra {

class GPIODriver {
public:
    static constexpr gpio_num_t PIN_BUZZER     = GPIO_NUM_12;
    static constexpr gpio_num_t PIN_LED_RED    = GPIO_NUM_13;
    static constexpr gpio_num_t PIN_LED_YELLOW = GPIO_NUM_2;
    static constexpr gpio_num_t PIN_LED_WHITE  = GPIO_NUM_14;

    void init();
    void setLed(gpio_num_t pin, bool on);
    void buzz(uint32_t duration_ms);
    void doubleBuzz();  // two 150ms pulses, 100ms gap
    void allOff();
};

} // namespace infra
