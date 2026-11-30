#pragma once
/**
 * @file adc.h
 * @brief Analog readings from pins A0-A5, taken in the background by ADC interrupts.
 *
 * Enable the pins you want and the ADC reads them in turn, over and over: each finished
 * conversion's interrupt stores the result and starts the next enabled pin. adc_update()
 * in the main loop then executes adc_event once for each pin with a new reading:
 *
 *     static void on_reading(void *context, void *event_data) {
 *         const adc_event_data_t *reading = event_data;
 *         if (reading->pin == ADC_PIN_5) { ... reading->value ... }
 *     }
 *
 *     static listener_t listener = {.fn = on_reading};
 *     event_subscribe(&adc_event, &listener);
 *     adc_enable_pin(ADC_PIN_5);
 *
 * Readings are 10-bit, 0 (GND) to ADC_VALUE_MAX (AVcc, the 5 V pin). Only the latest
 * reading per pin is kept: if adc_update() falls behind, older ones are dropped.
 *
 * Uses the ADC and its conversion-complete interrupt, so don't use the ADC elsewhere.
 */

#include "lib/callbacks/event.h"
#include <stdint.h>

/** @brief The analog pins, by board label (A0-A5). The value is the ADC channel number. */
typedef enum adc_pin_t : uint8_t {
    ADC_PIN_0,
    ADC_PIN_1,
    ADC_PIN_2,
    ADC_PIN_3,
    ADC_PIN_4,
    ADC_PIN_5,
} adc_pin_t;

/** @brief The highest reading: the pin is at AVcc. The ADC is 10-bit. */
[[maybe_unused]] constexpr uint16_t ADC_VALUE_MAX = 1023;

/**
 * @brief Set the ADC up: AVcc reference, 125 kHz clock (16 MHz / 128), interrupt on.
 *
 * Call once at startup, before sei(). Nothing is read until a pin is enabled.
 */
void init_adc();

/**
 * @brief Execute adc_event for every pin with a reading it hasn't reported yet.
 *
 * Call every time round the main loop. Listeners run here, in the main loop, not in the
 * interrupt.
 */
void adc_update();

/**
 * @brief Start reading pin (if it isn't being read already).
 *
 * Starts the conversions if no other pin was enabled; otherwise the pin joins the rotation.
 */
void adc_enable_pin(adc_pin_t pin);

/**
 * @brief Stop reading pin. A conversion already running for it is thrown away.
 *
 * When no pins are left, the ADC stops after the conversion in progress.
 */
void adc_disable_pin(adc_pin_t pin);

/** @brief What adc_event hands its listeners as event_data. */
typedef struct adc_event_data_t {
    adc_pin_t pin;  ///< Which pin the reading is from.
    uint16_t value; ///< 0 (GND) to ADC_VALUE_MAX (AVcc).
} adc_event_data_t;

/** @brief Executed by adc_update() once per new reading, with an adc_event_data_t. */
extern event_t adc_event;
