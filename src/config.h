#pragma once
#include "lib/all.h"

///////// App-specific config /////////////
[[maybe_unused]] constexpr gpio_pin_t PIN_LED = GPIO_PIN_DIGITAL_11;
[[maybe_unused]] constexpr gpio_pin_t PIN_SWITCH = GPIO_PIN_DIGITAL_9;
[[maybe_unused]] constexpr millis_t BUTTON_SWITCH_DEBOUNCE_THRESHOLD_MS = 20;

///////// Library config comes from compiler flags set in Taskfile.yml ///////////
// That is:
//
// F_CPU
// BAUD_RATE
