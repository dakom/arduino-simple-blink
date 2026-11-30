# arduino-simple-blink

A switch-controlled blinking LED, with a dial for its speed, on an Arduino Uno R3, written in bare-metal C23: no Arduino IDE
and no Arduino libraries. It's a small learning project that runs both on a real board and in
[SimulIDE](https://simulide.com/).

While the switch is on, the LED blinks. A potentiometer (the dial) sets how fast: each half of the
blink lasts from 30 ms (dial all the way down) to 1000 ms (all the way up). Each time the switch
changes, the board says so over serial (`Starting blink!` / `Stopping blink!`), and it prints the
dial's reading (`pot: 512`) every 200 ms. You can watch it all in the browser with
`task monitor`. The switch is debounced: a change only counts once the pin has been steady for
20 ms.

## How it works

| Part | How |
| --- | --- |
| GPIO | `lib/hardware/gpio` maps board labels (D0–D13, A0–A5) to the DDRx / PORTx / PINx registers |
| Time | Hardware Timer0 interrupts once per millisecond (16 MHz ÷ 64 ÷ 250) and counts up; `timer_now()` reads the count atomically. The count is 64-bit, so it never wraps |
| Main loop | Reads the time once per pass, runs the timed callbacks that are due, checks the buttons, then hands on any new analog readings. Everything else happens in callbacks |
| Blink | `lights.c` is a chain of timed callbacks: each toggle flips the LED and schedules the next one after the last deadline (not after now), so the rhythm doesn't drift. Stopping cancels the pending toggle |
| Blink speed | Each toggle asks the dial how long to wait. The reading (0–1023) is squared, then `lerp()` maps it onto 30–1000 ms. We see speed as ratios (30 → 60 ms looks twice as fast, 900 → 930 ms looks the same), so squaring gives the fast end more of the dial |
| Analog input | `lib/hardware/adc` reads any of A0–A5 in turn: each conversion's interrupt stores the result and starts the next enabled pin, so the CPU never waits. `adc_update()` in the main loop then executes `adc_event` once per new reading. `dial.c` listens for A5 and keeps the latest value |
| Buttons | `lib/input/switch` debounces a switch on any pin: a pin-change interrupt counts every change in its level (ignoring other pins that share the interrupt), and each change cancels the pending 20 ms timer and starts a fresh one, so the switch only changes state after 20 ms without changes. `buttons.c` keeps a table of them, one per `button_id_t`; the light switch on D9 is the only one so far |
| Timed callbacks | `lib/callbacks/time` runs a function once at a set time, handing it the context stored with it (so one function can serve many LEDs or buttons) and the current time. Each callback is a `timed_callback_t` its owner keeps (the blink has one, each switch has one), and the pending ones are linked in deadline order through those structs, so there's no capacity to set and no "queue full". Scheduling is O(1) when the new deadline is the latest (the usual case), cancelling is always O(1) |
| Events | `lib/callbacks/event` calls every `listener_t` subscribed to an `event_t`, such as a switch's `on_press` or `adc_event`, handing each its own context and the event's data. Like timed callbacks, listeners and events are structs their owners keep, linked together, so any number can subscribe |
| Serial | `uart_write_string()` (`lib/hardware/uart`) queues text in a 128-byte ring buffer and returns at once; the "data register empty" interrupt sends it a byte at a time at 9600 baud |
| Ring buffer | When full, it overwrites the oldest unsent bytes. It's plain C, so it's unit tested on the Mac |

Values shared between the main loop and an interrupt are `volatile`, so every read really
reads memory. Multi-byte ones (the clock, the serial queue) are also read or written inside
`ATOMIC_BLOCK` in the main loop, so an interrupt can never see, or cause, a half-finished update.
Single bytes, like the switch's edge count, can't be half-written, so `volatile` is enough.

## Circuit

<a href="simulide-screenshot.png">
  <img src="simulide-screenshot.png" width="360"
       alt="Uno Rev3 in SimulIDE: pin 11 goes through a 180 ohm resistor and an LED to GND, pin 9 goes through a switch to the same GND, and a 1 kilohm potentiometer has its ends on 5V and GND and its wiper on A5">
</a>

*Click the image to see it full size.*

- **LED polarity:** the screenshot doesn't mark it. The anode (+) connects to the resistor and the
  cathode (−) to GND.
- **Resistor:** for an LED with a 2.4 V forward voltage, 180 Ω gives about
  `(5 V − 2.4 V) / 180 Ω ≈ 14 mA`, comfortably under a 20 mA per-pin design limit. Recalculate
  for other LEDs.
- **Switch:** it needs no resistor of its own. The chip's internal pull-up holds D9 HIGH, and
  closing the switch pulls it LOW.
- **Dial:** a potentiometer (1 kΩ in the circuit; anything from 1 kΩ to 10 kΩ works) with one end on
  5V, the other on GND, and its wiper (middle pin) on A5. Turning it moves A5 between 0 V and
  5 V.

If you change pins, flash the new firmware *before* moving wires, and move them with the power
off. Old firmware could drive a pin HIGH that is now wired to GND.

## Requirements

The build has been tested on macOS (Apple silicon) with [Homebrew](https://brew.sh/):

```sh
brew tap osx-cross/avr
brew install avr-gcc@16 avrdude go-task watchexec
export PATH="$(brew --prefix avr-gcc@16)/bin:$PATH"  # avr-gcc@16 is keg-only
```

- `task test` and `task fmt` also need Xcode, for its bundled `clang` and `clang-format`.
- `task monitor` needs Python 3 (for a tiny local web server) and a Chromium-based browser:
  Chrome, Edge or Brave. Firefox and Safari don't support WebSerial.

## Usage

| Command           | What it does                                          |
| ----------------- | ----------------------------------------------------- |
| `task`            | List the available tasks                              |
| `task build`      | Compile to `build/release/simple-blink.hex`           |
| `task debug`      | Debug build in `build/debug/`                         |
| `task dev`        | Rebuild whenever a source file changes                |
| `task test`       | Run the unit tests in `test/` on your Mac             |
| `task test:watch` | Re-run the unit tests whenever a source file changes  |
| `task test -- ring_buffer` | Run only the tests whose path contains `ring_buffer` (works with `test:watch` too) |
| `task flash`      | Build and upload to an Uno over USB                   |
| `task monitor`    | Serial monitor in the browser (Chrome, Edge or Brave) |
| `task monitor:terminal` | Serial monitor in the terminal (quit: Ctrl-A, K, Y) |
| `task fmt`        | Format the C sources and tests                        |
| `task clean`      | Delete build output                                   |

Unit tests run on the Mac, not the chip, so they can only test code that doesn't touch the
hardware registers. Each test sits at the same path as the code it tests:
`test/lib/callbacks/time_test.c` tests `src/lib/callbacks/time.c`. Each is a small program with
its own `main()`, linked with its source file plus every file in `src/lib/` that doesn't include
`<avr/...>` or `<util/...>` (so a test of one `lib/` file can use the others). The linker drops whatever a test doesn't use, so a file that calls
hardware code (like `input/switch`, which calls `hardware/gpio`) can sit in that list as long as
no test uses it. Code shared between tests goes in `test/test_helpers/`, included by its path from
`test/` (`#include "test_helpers/assert.h"`); any `.c` files there are available to every test.

To run only some tests, put part of their path after `--`: `task test -- ring_buffer` runs
`test/lib/collections/ring_buffer_test.c`, and `task test -- collections` runs every test in that
folder. The same works with `task test:watch -- ring_buffer`, which re-runs them whenever anything in
`src/` or `test/` changes.

### Configuration

| Where | What | Examples |
| --- | --- | --- |
| `src/config.h` | Choices for this app: which pins, how fast, how long | `PIN_LED`, `PIN_DIAL`, `BLINK_SPEED_MIN_MS`, `BUTTON_SWITCH_DEBOUNCE_THRESHOLD_MS` |
| `Taskfile.yml` | Settings that tools, system headers or `src/lib/` also need, passed to the compiler as `-D...` | `F_CPU`, `BAUD_RATE` |

`src/lib/` never includes `config.h`, so it stays reusable in other projects. Taskfile
settings can be overridden per run, e.g. `task build BAUD_RATE=115200`.

To add a button: give it a `BUTTON_ID_...` in `src/buttons.h`, an entry in the table at the top
of `src/buttons.c`, and, if it's not on D8–D13, an interrupt for its port (see the comment on
the ISR there). Each switch has its own `on_press` and `on_release` events: subscribe a
`listener_t` to `button_get(BUTTON_ID_...)->on_press` (see `init_buttons` in `src/buttons.c`),
and read its current level with `button_get(BUTTON_ID_...)->state.pressed`. Each switch brings
its own debounce timer, so there's nothing to resize.

### On a real board

```sh
task flash
```

This finds official Uno boards by their USB ID (macOS only). For a clone, or if several boards are
plugged in, name the port:

```sh
ls /dev/cu.*
task flash UNO_PORT=/dev/cu.xxx
```

### Watching serial output

```sh
task monitor
```

This serves `frontend/` at `http://127.0.0.1:8765` and opens it in Chrome (or Edge or Brave).
Press **Connect** and pick the board. Ctrl-C in the terminal stops the server.

- Only one program can use the port at a time: press **Disconnect** before `task flash`.
- Connecting resets the Uno, so its output starts again from the top.
- The first connect after flashing or plugging in may show a few old lines first. They were sent
  while nothing was listening and waited in the USB chip until the port opened.
- Characters that can't be printed show up highlighted (for example `\x00`), and invalid bytes as
  `�`. Lots of `�` usually means the baud rates don't match.

`task monitor:terminal` shows the same output in the terminal instead, using `screen`.

### In SimulIDE

Run `task build`, then open `circuit/simple-blink.sim2` in SimulIDE 2.0. The circuit loads the
release `.hex` by itself. To see serial output, right-click the Uno, open its serial monitor, and
restart the simulation.

## Layout

| Path | Contents |
| --- | --- |
| `src/main.c` | Sets everything up, then runs the main loop |
| `src/config.h` | App settings: pins, timings and blink speeds |
| `src/lights.*` | Non-blocking blink, driven by timed callbacks, at the dial's speed |
| `src/dial.*` | The potentiometer: its latest reading, printed over serial |
| `src/buttons.*` | The app's buttons: a table of `input_switch_t`s by `button_id_t`, and their interrupt |
| `src/lib/all.h` | Includes every `lib/` header at once |
| `src/lib/hardware/adc.*` | Analog readings from A0–A5, taken by interrupts and handed on as events |
| `src/lib/hardware/gpio.*` | Digital I/O over the DDRx / PORTx / PINx registers, and pin-change interrupts |
| `src/lib/hardware/uart.*` | Interrupt-driven serial output |
| `src/lib/hardware/timer.*` | Millisecond clock from Timer0 |
| `src/lib/input/switch.*` | Debounced switch on any pin, with or without the internal pull-up |
| `src/lib/callbacks/time.*` | Timed callbacks: one queue, in deadline order, of structs their owners keep |
| `src/lib/callbacks/event.*` | Events with any number of subscribed listeners |
| `src/lib/collections/ring_buffer.*` | Fixed-size byte queue used by the UART |
| `src/lib/math/utils.*` | Integer rounding division and linear interpolation (`lerp`) |
| `test/` | Unit tests that run on the Mac, at the same paths as the code they test |
| `frontend/` | Browser serial monitor (WebSerial), served by `task monitor` |
| `scripts/find-uno-port.sh` | Finds the Uno's serial port, for `flash` and `monitor:terminal` |
| `circuit/simple-blink.sim2` | SimulIDE circuit |
| `simulide-screenshot.png` | Picture of the circuit |
| `Taskfile.yml` | Build, test, upload and monitor commands |
| `.clang-format`, `.zed/` | Code style and [Zed](https://zed.dev/) settings |

`.clangd` and `compile_commands.json` are generated by `task build` and `task test` (or
`task clangd` on its own), because they contain paths specific to your machine. `.clangd` tells the
editor to read `src/` the way avr-gcc compiles it, and `test/` the way the Mac's clang does.
`compile_commands.json` lists every `.c` file so the editor indexes them all, and go-to-definition
lands on the implementation, not just the declaration in the header.

## References

- [Uno R3 pinout](https://docs.arduino.cc/resources/pinouts/A000066-full-pinout.pdf)
- [ATmega328P datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/MCU08/ProductDocuments/DataSheets/ATmega48A-PA-88A-PA-168A-PA-328-P-DS-DS40002061B.pdf)
- [avr-libc manual](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/)

## License

[MIT](LICENSE)
