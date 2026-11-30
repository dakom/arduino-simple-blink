#include "lib/hardware/adc.h"
#include "lib/callbacks/event.h"
#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

static uint8_t enabled_pins = 0;

// Whether a conversion is in flight, or finished with its ISR not yet run. Only the
// kickoff in adc_enable_pin sets it, and only the ISR clears it (when no pins are left),
// so it says exactly whether the ISR chain is alive. enabled_pins can't tell you that: a
// pin can be disabled while its conversion is still going.
static volatile bool running = false;

// The pin the in-flight conversion was started for. Only changed while nothing is in
// flight (the kickoff) or by the ISR itself, so it always names the pin the result is for.
static volatile adc_pin_t current_pin = ADC_PIN_0;

typedef struct pin_value {
    uint16_t value;
    bool updated;
} pin_value;

static constexpr uint8_t MAX_PINS = ADC_PIN_5 + 1;
static pin_value pin_values[MAX_PINS] = {};

event_t adc_event = {};

void init_adc() {
    // Set the ADC Multiplexer's reference voltage for AVcc (the power pin, e.g. 5V)
    // That's REFS0 = 1 and REFS1 = 0
    ADMUX |= (1 << REFS0);
    ADMUX &= (uint8_t)~(1 << REFS1);

    // Set the prescaler to option 7, which is a divider of 128, giving us 16Mhz / 128 = 125Khz
    ADCSRA |= ((1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0));

    // Enable the interrupt
    ADCSRA |= (1 << ADIE);

    // Enable the adc altogether
    ADCSRA |= (1 << ADEN);
}

void adc_enable_pin(adc_pin_t pin) {
    // All in one atomic block: between a conversion finishing and its ISR running, ADSC is
    // already clear but running is still true, so checking running with interrupts off is
    // the only way to know the ISR won't still deliver a result for the old pin.
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        enabled_pins |= (uint8_t)(1 << pin);

        // Already running: the ISR finds the new pin itself when it moves on to the next one
        if (!running) {
            current_pin = pin;
            // Select the pin (set in lower 4 bits only, preserve upper 4 for settings)
            ADMUX = (ADMUX & 0xF0) | pin;
            // Kickoff the first conversion, the rest will be via ISR
            ADCSRA |= (1 << ADSC);
            running = true;
        }
    }
}

void adc_disable_pin(adc_pin_t pin) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        enabled_pins &= (uint8_t)~(1 << pin);
    }
}

void adc_update() {
    uint16_t value;
    bool updated;
    for (adc_pin_t pin = 0; pin < MAX_PINS; pin++) {
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
            updated = pin_values[pin].updated;
            value = pin_values[pin].value;
            pin_values[pin].updated = false;
        }

        if (updated) {
            adc_event_data_t event_data = {.pin = pin, .value = value};
            event_execute(&adc_event, &event_data);
        }
    }
}

ISR(ADC_vect) {
    // The ADC stores the value as a 10-bit integer spread across these registers
    uint8_t low = ADCL;
    uint8_t high = ADCH;

    uint16_t value = (uint16_t)high << 8 | low;

    // Stash it, unless its pin was disabled while the conversion was running
    if (enabled_pins & (1 << current_pin)) {
        pin_values[current_pin].updated = true;
        pin_values[current_pin].value = value;
    }

    // Nothing left to read: let the chain end. The next adc_enable_pin kicks it off again.
    if (!enabled_pins) {
        running = false;
        return;
    }

    // Advance to the next enabled pin
    do {
        current_pin = (current_pin + 1) % MAX_PINS;
    } while ((enabled_pins & (1 << current_pin)) == 0);

    // Select the next input (set in lower 4 bits only, preserve upper 4 for settings)
    ADMUX = (ADMUX & 0xF0) | current_pin;

    // Start another conversion.
    ADCSRA |= (1 << ADSC);
}
