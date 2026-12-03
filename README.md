# Youdao USB Matrix Keyboard

This PlatformIO project turns a 40-key matrix keyboard into a USB HID keyboard using an ATmega32U4 board (tested with the Arduboy). The original matrix calibration program is kept in `calibration/main.cpp`.

## Features

- Sends 26 letters and mapped function keys as USB keyboard input.
- Supports Caps Lock, Backspace, Shift, Space, Escape, Enter, and arrow keys.
- Sends Ctrl+Space for the language-switch key.
- Uses the former Volume Up key as a held Ctrl modifier; Volume Down remains a Consumer Control key.
- Scans the matrix in both directions and debounces key transitions.
- Holds keys until release so the operating system can repeat letters, Backspace, arrows, and other repeatable keys. Caps Lock sends a single tap.
- Provides Shift symbol and language-key function-key layers.
- Prints detected key row/column events to the USB serial port at 115200 baud.

## Build and upload

Open the project in VS Code with PlatformIO installed, then build and upload:

```sh
pio run
pio run -t upload
```

If more than one serial device is connected, specify the board's port, for example:

```sh
pio run -t upload --upload-port COM20
```

The project targets the Arduino Leonardo board definition in `platformio.ini`. This provides the ATmega32U4/USB HID configuration used by the firmware.

To see key scan diagnostics:

```sh
pio device monitor -b 115200
```

Click a text field on the computer before testing; key presses are sent as USB keyboard input to the currently focused application.

## Key combinations

Press and hold the modifier first, then press the mapped key. The modified key stays held until released, so host key repeat applies where supported.

| Modifier + key | Output |
|---|---|
| Shift + Q/W/E/R/T/Y/U/I/O/P | 1/2/3/4/5/6/7/8/9/0 |
| Shift + A/S/D/F/G/H/J/K/L | `~` / `@` / `#` / `$` / `%` / `&` / `*` / `(` / `)` |
| Shift + Z/X/C/V/B/N/M/Comma | `` ` `` / `/` / `-` / `_` / `:` / `;` / `?` / `.` |
| Language + Q/W/E/R/T/Y/U/I/O/P | F1/F2/F3/F4/F5/F6/F7/F8/F9/F10 |

Tap the Language key by itself to send Ctrl+Space. Its action is deferred until release so the firmware can distinguish a tap from a combination. These custom Shift mappings replace normal uppercase letters for the listed keys.

## Matrix wiring

The firmware uses these logical groups, in array order:

| Index | Drive / row pin | Read / column pin |
|---:|---|---|
| 0 | PB0 | PB4 |
| 1 | PB1 | PB5 |
| 2 | PB2 | PB6 |
| 3 | PB3 | PD3 |
| 4 | PB7 | PD5 |
| 5 | PD0 | PD7 |
| 6 | PD1 | PC6 |
| 7 | PD2 | PC7 |

These are firmware scan groups, not labels printed on the keyboard. For example, `a` is mapped to the PB2–PC6 switch contact (row 2, column 6).

The key-to-wire pairs used by the current mapping are:

| Key | Wire pair | Key | Wire pair |
|---|---|---|---|
| a | PB2–PC6 | n | PB0–PB5 |
| b | PB3–PB5 | o | PD1–PD3 |
| c | PB2–PB6 | p | PD2–PD3 |
| d | PB2–PC7 | q | PB2–PD7 |
| e | PB2–PB4 | r | PB3–PB4 |
| f | PB3–PC7 | s | PB1–PC7 |
| g | PB3–PC6 | t | PB3–PD7 |
| h | PB0–PC6 | u | PB0–PB4 |
| i | PD0–PD3 | v | PB3–PB6 |
| j | PB0–PC7 | w | PB1–PB4 |
| k | PD0–PC7 | x | PB1–PB6 |
| l | PD1–PC7 | y | PB0–PD7 |
| m | PB0–PB6 | z | PB2–PB5 |
| Caps Lock | PB1–PD7 | Backspace | PB4–PD0 |
| Language | PD2–PC7 | Shift | PB7–PC6 |
| Ctrl (former Volume +) | PB6–PD2 | Volume - | PD2–PC6 |
| Space | PD2–PD7 | Esc | PD1–PD5 |
| Enter | PB6–PD1 | Up | PD1–PC6 |
| Down | PB5–PD0 | Left | PB5–PD1 |
| Right | PB5–PD2 | Comma | PB6–PD0 |

## Electrical notes

The firmware enables the ATmega32U4's internal pull-ups for matrix inputs and drives one line low at a time. The scan runs in both directions because the calibration report identifies wire pairs but does not record their electrical direction.

The firmware scan behavior does not establish whether the keyboard has per-key anti-ghosting diodes. Check the keyboard PCB or use a multimeter's diode-test mode to confirm. Without per-key diodes, pressing multiple keys at once may produce ghost or ambiguous readings.

## Project files

- `src/main.cpp` — USB keyboard firmware and key map.
- `calibration/main.cpp` — standalone matrix calibration sketch; it is not built by the default PlatformIO environment.
- `keyboard_test/main.cpp` — simple USB Keyboard example kept for reference.
