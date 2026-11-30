#include "dial.h"
#include "lib/all.h"
#include "lib/callbacks/event.h"
#include "lib/callbacks/time.h"
#include "lib/hardware/adc.h"
#include "lib/hardware/timer.h"
#include "lib/hardware/uart.h"
#include <stdio.h>

constexpr millis_t DISPLAY_DELAY = 200;

uint16_t dial_value = UINT16_MAX;

static void display_value([[maybe_unused]] void *context, [[maybe_unused]] millis_t now);

static timed_callback_t on_display_value = {.fn = display_value};

static void display_value([[maybe_unused]] void *context, [[maybe_unused]] millis_t now) {
    char buffer[16];

    snprintf(buffer, sizeof buffer, "pot: %u\r\n", dial_value);

    uart_write_string(buffer);

    callbacks_time_schedule(&on_display_value, timer_now() + DISPLAY_DELAY);
}

void on_adc_data([[maybe_unused]] void *context, void *data) {
    adc_event_data_t *event_data = data;
    if (event_data->pin == ADC_PIN_5) {
        dial_value = event_data->value;
    }
}

static listener_t adc_event_listener = {.fn = on_adc_data};
void init_dial() {
    event_subscribe(&adc_event, &adc_event_listener);
    callbacks_time_schedule(&on_display_value, timer_now() + DISPLAY_DELAY);
    adc_enable_pin(ADC_PIN_5);
}
