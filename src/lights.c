#include "lights.h"
#include "config.h"
#include "dial.h"
#include "lib/all.h"

// The blink is a chain of timed callbacks: each toggle_light flips the LED and schedules
// the next one, blink_speed() later. Stopping cancels whichever toggle is pending, which ends
// the chain. The blink owns its one timed_callback_t, so it can never run out of room.

typedef struct blink_state_t {
    bool active;             ///< active, as of the previous call (to spot changes).
    bool light_on;           ///< Whether the LED is on right now.
    timed_callback_t toggle; ///< The next toggle. Its deadline is when it's (or was last) due.
} blink_state_t;

// Turn the LED on or off, and remember which.
static void set_light(blink_state_t *blink, bool light_on) {
    blink->light_on = light_on;
    gpio_set_flag(PIN_LED, light_on ? GPIO_FLAG_HIGH : GPIO_FLAG_LOW);
}

// 30ms on + 30ms off is ~16 flashes a second: still a clear strobe. Much faster and the eye
// blurs it into a dim, flickery glow.
constexpr millis_t MIN_SPEED = 30;
constexpr millis_t MAX_SPEED = 1000;
constexpr uint16_t DIAL_MAX = 1023; // the ADC is 10-bit: readings are 0..1023

// How long each half of the blink lasts, from the dial: all the way down is MIN_SPEED,
// all the way up is MAX_SPEED.
//
// The dial is squared before the lerp. We judge blink speed by ratios (30 -> 60ms looks
// like "twice as fast", 900 -> 930ms looks the same), so a straight line would cram all
// the fast blinks into the first sliver of the dial. Squaring gives the fast end more room.
// In 32 bits: 1023^2 * (MAX_SPEED - MIN_SPEED) is ~1 billion, under lerp's ~4.29 billion limit.
static millis_t blink_speed() {
    // dial_value is UINT16_MAX until the first reading, so clamp it into range
    uint32_t dial = dial_value > DIAL_MAX ? DIAL_MAX : dial_value;
    return lerp(MIN_SPEED, MAX_SPEED, dial * dial, (uint32_t)DIAL_MAX * DIAL_MAX);
}

// Runs every blink_speed() while blinking: flip the LED, then schedule the next flip.
//
// The next deadline is the previous one + blink_speed(), not timer_now() + blink_speed(): the
// callback runs a little after its deadline (whenever the main loop gets to it), and
// counting from the deadline stops that delay adding up, so the blink keeps a steady rhythm.
//
// It isn't pending while it runs, so it can schedule itself again; toggle.deadline still
// holds the deadline it just ran for.
//
// context is the blink_state_t it belongs to (&state), so this function doesn't depend on
// there being only one blink: a second LED would be a second blink_state_t (plus a pin
// field), with no new functions.
static void toggle_light(void *context, [[maybe_unused]] millis_t now) {
    blink_state_t *blink = context;
    set_light(blink, !blink->light_on);
    callbacks_time_schedule(&blink->toggle, blink->toggle.deadline + blink_speed());
}

// toggle's context points back at the state it belongs to
static blink_state_t state = {.toggle = {.fn = toggle_light, .context = &state}};

void init_lights() {
    gpio_set_config(PIN_LED, GPIO_DIR_OUTPUT, GPIO_FLAG_LOW);
}

void lights_update(bool active, millis_t now) {
    // Nothing to do unless active changed: while blinking, the callbacks do the toggling
    if (state.active != active) {
        state.active = active;
        if (!active) {
            uart_write_string("Stopping blink!\r\n");
            set_light(&state, false);
            callbacks_time_cancel(&state.toggle); // ends the chain
        } else {
            uart_write_string("Starting blink!\r\n");
            // On straight away, then start the chain: first toggle (to off) blink_speed() later
            set_light(&state, true);
            callbacks_time_schedule(&state.toggle, now + blink_speed());
        }
    }
}
