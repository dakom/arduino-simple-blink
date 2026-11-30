#pragma once
/**
 * @file dial.h
 * @brief The potentiometer on PIN_DIAL (config.h): keeps its latest reading in dial_value.
 *
 * Also prints the reading over serial every DIAL_PRINT_INTERVAL_MS. Needs init_adc(),
 * init_uart() and init_callbacks_time() to have run, and adc_update() and
 * callbacks_time_execute() in the main loop.
 */

#include <stdint.h>

/** @brief Start reading the dial and printing it. Call once at startup, after init_adc(). */
void init_dial();

/**
 * @brief The latest reading, 0 to ADC_VALUE_MAX.
 *
 * UINT16_MAX until the first reading arrives (a few hundred microseconds after sei()).
 */
extern uint16_t dial_value;
