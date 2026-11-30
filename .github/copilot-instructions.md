# Project Mushroom Copilot Instructions

## Repository purpose

Project Mushroom is a hardware prototype for a custom mushroom-themed bike computer inspired by Seth Alvo's mushroom mode. The current implementation is an Arduino Uno coin-counter demo. `README.md` contains the project summary, and `design.pdf` is the visual design reference.

## Toolchain and validation

- This repository has no package manifest, build script, test framework, or linter.
- Open `prototyping/coin-counter-demo-uno/coin-counter-demo-uno.ino` in the Arduino IDE.
- Select **Arduino Uno** under **Tools > Board** and select the Uno's serial port under **Tools > Port**.
- Use **Verify** to compile and **Upload** to flash the board. Arduino Uno support is built into the Arduino IDE; no extra board package is required.
- After upload, open **Serial Monitor** at `9600` baud. Pressing the button should increment the coin count and print `COINS: <count>`.
- There is no automated single-test command. Validate behavior manually with the Uno, a push button on D2, a passive buzzer on D3, and Serial Monitor.
- The sketch is currently specific to an Arduino Uno. Preserve or explicitly replace its Uno pin, board, and `tone()` assumptions when adapting it for another board.

## Hardware architecture

- `setup()` configures the push button with `INPUT_PULLUP`, starts serial at 9600 baud, and initializes the displayed count.
- `loop()` edge-detects presses from D2 and maintains the coin total. The button is active-low (`LOW` when pressed).
- `coinDing()` plays the normal coin sound on the passive buzzer connected to D3.
- `itemBox()` plays the milestone fanfare when `coins` is divisible by 10 and announces it over serial.
- Serial Monitor is the temporary screen; the sketch comments describe future OLED/16x2 display work, but no display implementation is present in this repository.

## Code conventions

- Keep hardware pin assignments as named `uint8_t` constants near the top of the sketch (`BUTTON_PIN`, `BUZZER_PIN`).
- Use debouncing with `millis()` rather than relying only on `delay()` or introducing blocking state in `loop()`.
- Preserve `HIGH`/`LOW` semantics for an `INPUT_PULLUP` button; the code checks for a press by reading `LOW`.
- Every successful press increments `coins` once, invokes `coinDing()`, and prints the updated count through Serial.
- Every 10th coin triggers `itemBox()` and a separate serial milestone message.
- Comments in sketches document the exact board, wiring, and passive-buzzer requirement. Keep that documentation synchronized when pins or hardware change.
- Add or rename prototype sketches under `prototyping/<demo-name>/` and keep demo-specific hardware instructions next to the sketch.
