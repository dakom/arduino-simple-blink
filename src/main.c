/*
 * Blinks an LED while a switch is on, at a speed set by a dial, and reports each
 * change over serial.
 *
 *   D11 -- 180 ohm -- LED anode, LED cathode -- GND
 *   D9  -- switch -- GND (uses the internal pull-up)
 *   A5  -- potentiometer wiper, its ends to 5V and GND
 *
 * Nothing here waits: the millisecond clock, serial output and analog readings all
 * run on interrupts, so the main loop just runs whatever's due, checks the switch
 * and hands on new readings as fast as it can go round.
 */
#include "buttons.h"
#include "dial.h"
#include "lib/all.h"
#include "lights.h"
#include <avr/interrupt.h>

int main(void) {
    // Library init
    init_timer();
    init_uart();
    init_adc();
    init_callbacks_time();

    // Application init
    init_buttons();
    init_lights();
    init_dial();

    // Interrupts are off after every reset. Turn them on only once everything
    // they use is set up.
    sei();

    // Handle the case where we start off with the button pressed
    // after this, it's all callback-driven
    if (button_get(BUTTON_ID_LIGHT_SWITCH)->state.pressed) {
        lights_update(true, timer_now());
    }

    while (true) {
        millis_t now = timer_now();
        callbacks_time_execute(now);
        buttons_debounce(now);
        adc_update();
    }
}
