#pragma once
#include "lib/all.h"

///////// App-specific config /////////////
[[maybe_unused]] constexpr gpio_pin_t PIN_LED = GPIO_PIN_DIGITAL_11;
[[maybe_unused]] constexpr gpio_pin_t PIN_SWITCH = GPIO_PIN_DIGITAL_9;
[[maybe_unused]] constexpr millis_t BUTTON_SWITCH_DEBOUNCE_THRESHOLD_MS = 20;

// The potentiometer's wiper. Its reading sets the blink speed.
[[maybe_unused]] constexpr adc_pin_t PIN_DIAL = ADC_PIN_5;
// How often the dial's reading is printed over serial.
[[maybe_unused]] constexpr millis_t DIAL_PRINT_INTERVAL_MS = 200;

// Time between toggles (so a full on-off cycle takes twice this), with the dial all the
// way down and all the way up. 30 ms on + 30 ms off is ~16 flashes a second: still a clear
// strobe. Much faster and the eye blurs it into a dim, flickery glow.
[[maybe_unused]] constexpr millis_t BLINK_SPEED_MIN_MS = 30;
[[maybe_unused]] constexpr millis_t BLINK_SPEED_MAX_MS = 1000;

///////// Library config comes from compiler flags set in Taskfile.yml ///////////
// That is:
//
// F_CPU
// BAUD_RATE
