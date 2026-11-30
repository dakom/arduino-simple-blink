#pragma once
/**
 * @file lights.h
 * @brief A non-blocking blink, driven by timed callbacks: call lights_update() every time round
 * the main loop.
 *
 * Needs init_timer(), init_uart(), init_callbacks_time() and init_dial() to have run, and
 * interrupts enabled.
 */

#include "lib/all.h"

/** @brief Set the LED pin up as an output, off. Call once at startup. */
void init_lights();

/**
 * @brief Blink the LED while active, keep it off otherwise.
 *
 * Only acts when active changes, and says so over serial. Starting turns the LED on
 * straight away and schedules a toggle every BLINK_SPEED_MIN_MS to BLINK_SPEED_MAX_MS (config.h),
 * depending on the dial, through callbacks_time; stopping cancels it and turns the LED off. So the
 * blink needs callbacks_time_execute() in the main loop too.
 *
 * @param active  Whether the LED should be blinking.
 * @param now     The current time, from timer_now().
 */
void lights_update(bool active, millis_t now);
