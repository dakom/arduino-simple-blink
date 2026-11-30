#include "dial.h"
#include "config.h"
#include "lib/all.h"
#include <stdio.h>

uint16_t dial_value = UINT16_MAX;

// Prints dial_value, then schedules itself again DIAL_PRINT_INTERVAL_MS later
static void print_value([[maybe_unused]] void *context, millis_t now);
static timed_callback_t print_timer = {.fn = print_value};

static void print_value([[maybe_unused]] void *context, millis_t now) {
    char buffer[16];
    snprintf(buffer, sizeof buffer, "pot: %u\r\n", dial_value);
    uart_write_string(buffer);

    callbacks_time_schedule(&print_timer, now + DIAL_PRINT_INTERVAL_MS);
}

// Every ADC reading arrives here; keep the ones from the dial's pin
static void on_adc_reading([[maybe_unused]] void *context, void *event_data) {
    const adc_event_data_t *reading = event_data;
    if (reading->pin == PIN_DIAL) {
        dial_value = reading->value;
    }
}

static listener_t adc_listener = {.fn = on_adc_reading};

void init_dial() {
    event_subscribe(&adc_event, &adc_listener);
    callbacks_time_schedule(&print_timer, timer_now() + DIAL_PRINT_INTERVAL_MS);
    adc_enable_pin(PIN_DIAL);
}
