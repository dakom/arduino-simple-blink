#pragma once

#include "lib/callbacks/event.h"
#include <stdint.h>

typedef enum adc_pin_t : uint8_t {
    ADC_PIN_0,
    ADC_PIN_1,
    ADC_PIN_2,
    ADC_PIN_3,
    ADC_PIN_4,
    ADC_PIN_5,
} adc_pin_t;

void init_adc();
void adc_update();
void adc_enable_pin(adc_pin_t pin);
void adc_disable_pin(adc_pin_t pin);

typedef struct adc_event_data_t {
    adc_pin_t pin;
    uint16_t value;
} adc_event_data_t;

// Executed by adc_update() once per new reading, with an adc_event_data_t as event_data
extern event_t adc_event;
