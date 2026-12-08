# DTMF decoder for PC / PlayStation emulator control - Maxihra

A USB keyboard controlled by DTMF tones.

An **MT8870** decoder converts tones (e.g. from a phone) into a 4-bit code, and a microcontroller with native USB HID turns them into key presses on a PC. 

Inspired by Maxihra, a 1990s TV show also broadcast in Slovakia, this project is designed mainly for playing PlayStation games in DuckStation (D-Pad, face buttons, L1/L2/R1/R2), while profiles P3 and P4 work as a plain numeric keyboard.

The **+pass versions** (`pulse+pass.ino`, `hold+pass.ino`) add a DTMF password lock and a P3 layout for a radio with a 3×4 keypad, see [Versions](#versions).


## Contents

- [Features](#features)
- [Versions](#versions)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [Profiles and mapping](#profiles-and-mapping)
- [Lock and password](#lock-and-password)
- [Configuration](#configuration)
- [Debug](#debug)
- [Known limitations](#known-limitations)
- [Repository structure](#repository-structure)

## Features

- Decodes all 16 DTMF symbols (`0-9`, `*`, `#`, `A-D`).
- 4 profiles, switched with tones `A`, `B`, `C`, `D`.
- Active profile indicated by the LED (number of blinks = profile number).
- **+pass versions only:**
  - Password lock: the keyboard stays locked until a DTMF password is received.
  - Auto-lock after 1 minute without any DTMF tone, and lock on request by a DTMF code.
  - Short LED flash every 2 s while locked.
  - P3 laid out for a radio keypad.
- Supports special keys (arrow keys) as well as regular characters.
- Debouncing of the StD signal.
- Non-blocking LED (state machine).
- Optional serial debug output (115200 baud).

## Versions

| | **pulse** | **hold** |
|---|---|---|
| Key press length | fixed 80 ms (`KEY_TIME`) | key stays pressed while the tone lasts |
| Release | after `KEY_TIME` expires | when there is no StD activity for 60 ms (`RELEASE_TIMEOUT`) |
| Repeated same tone | every tone = a new key press | tone is just held, nothing is resent |
| Best for | menus, single hits | movement in games (holding a direction) |

**Note on the hold version:** holding works only if the source actually keeps playing the tone while the button is pressed. Some phones play only a fixed ~100-150 ms tone when dialing.

### +pass versions

`pulse+pass.ino` and `hold+pass.ino` are `pulse.ino` and `hold.ino` with these additions, everything else is identical:

- password lock, auto-lock and lock on request (see [Lock and password](#lock-and-password)),
- P3 laid out for a radio with a 3×4 keypad (in `pulse.ino` and `hold.ino` P3 is a numeric keyboard).

## Hardware

| Part | Note |
|---|---|
| **Arduino Pro Micro** (ATmega32U4, 5 V / 16 MHz) | recommended; Leonardo / Micro work as well |
| **MT8870 module** | Q1-Q4 and StD outputs, 3.5 mm jack input; OE must be tied HIGH |
| 3.5 mm audio cable | from the phone / source to the module |

Boards without native USB (Uno, Nano) **do not work**, because `Keyboard.h` does not support them.

Boards with 3.3 V logic (Raspberry Pi Pico, ESP32-S3) are possible if you add a voltage divider or level shifter between the MT8870 (5 V) and the GPIO pins.

## Wiring

| MT8870 | Pro Micro |
|---|---|
| Q1 | D2 |
| Q2 | D3 |
| Q3 | D4 |
| Q4 | D5 |
| StD/StQ | D6 |
| VCC | 5 V |
| GND | GND |

The LED uses `LED_BUILTIN`. Pin numbers can be changed in the `CONFIGURATION` section of the code.

### MT8870 table (Q4 Q3 Q2 Q1)

The code is converted using the `mt8870Map` array:

| Raw (Q4Q3Q2Q1) | DTMF | Internal code |
|---|---|---|
| 0001-1001 | 1-9 | 1-9 |
| 1010 | 0 | 0 |
| 1011 | * | 10 |
| 1100 | # | 11 |
| 1101 | A | 12 |
| 1110 | B | 13 |
| 1111 | C | 14 |
| 0000 | D | 15 |

Profile switching: `A` = P1, `B` = P2, `C` = P3, `D` = P4.

A source without `A-D` keys (e.g. a radio with a 3×4 keypad) cannot switch profiles. It stays on the profile set by `activeProfile` in the code (`0` = P1 ... `3` = P4). In the +pass versions profile switching works only while the keyboard is unlocked.


## Profiles and mapping

DuckStation may not have these keys assigned by default. Set them in *Settings → Controllers → Keyboard bindings* according to the tables below.

### P1 (DuckStation)

| DTMF | PS button | Key |
|---|---|---|
| 0 | D-Pad Down | ↓ |
| 1 | L2 | `1` |
| 2 | Triangle | `a` |
| 3 | R2 | `3` |
| 4 | L1 | `q` |
| 5 | Circle | `z` |
| 6 | R1 | `e` |
| 7 | D-Pad Left | ← |
| 8 | D-Pad Up | ↑ |
| 9 | D-Pad Right | → |
| * | Cross | `x` |
| # | Square | `s` |

### P2 (DuckStation, alternative Maxihra layout)

Compared to P1: `1` = D-Pad Left, `2` = D-Pad Right, `9` = Cross, Triangle is on `7`, L2 is on `*`.

| DTMF | PS button | Key |
|---|---|---|
| 0 | D-Pad Down | ↓ |
| 1 | D-Pad Left | ← |
| 2 | D-Pad Right | → |
| 3 | R2 | `3` |
| 4 | L1 | `q` |
| 5 | Circle | `z` |
| 6 | R1 | `e` |
| 7 | Triangle | `a` |
| 8 | D-Pad Up | ↑ |
| 9 | Cross | `x` |
| * | L2 | `1` |
| # | Square | `s` |

### P3 (DuckStation, radio keypad, +pass versions)

Made for a radio with a 3×4 keypad and no `A-D` keys:

```
1 = L1          2 = Triangle   3 = R1           * = Cross
4 = D-Pad Left  5 = D-Pad Up   6 = D-Pad Right  0 = Circle
7 = L2          8 = D-Pad Down 9 = R2           # = Square
```

Compared to P1: the D-Pad keeps its P1 shape (Left Up Right, Down below Up) shifted up one row, `*` = Cross and `#` = Square stay as in P1, `0` = Circle.

| DTMF | PS button | Key |
|---|---|---|
| 0 | Circle | `z` |
| 1 | L1 | `q` |
| 2 | Triangle | `a` |
| 3 | R1 | `e` |
| 4 | D-Pad Left | ← |
| 5 | D-Pad Up | ↑ |
| 6 | D-Pad Right | → |
| 7 | L2 | `1` |
| 8 | D-Pad Down | ↓ |
| 9 | R2 | `3` |
| * | Cross | `x` |
| # | Square | `s` |

### P4

Numeric keyboard: `0-9`, `*`, `#` are sent as the same characters. Tones A-D are used for profile switching, so they are not mapped.

In `pulse.ino` and `hold.ino` P3 is the same numeric keyboard.

### Custom profile

A profile is an array of 16 `KeyAction {key, special}` entries. For special keys (arrows, Enter, ...) set `special = true`, for characters `false`. An entry `{0,false}` means "do nothing".

```cpp
KeyAction profileP3[16] =
{
  {KEY_UP_ARROW, true},   // 0
  {'w', false},           // 1
  ...
};
```

## Lock and password

Available in `pulse+pass.ino` and `hold+pass.ino` only.

After power-up the keyboard is **locked**: no key is sent and tones `A-D` do not switch profiles. The built-in LED gives a short flash every 2 s (there is no profile blink at power-up).

- **Unlock:** send the password (`PASSWORD`, default `1234`). The last received characters are compared with the password, so extra tones before it do not matter. A pause longer than `PASS_DIGIT_TIMEOUT` (5 s) between two characters starts the entry over. After unlocking, the LED blinks the active profile number. The tones of the password send no keys.
- **Auto-lock:** after `LOCK_TIMEOUT` (1 min) without any DTMF tone the keyboard locks again and a pressed key is released. A tone that is being held counts as activity.
- **Lock on request:** send `LOCK_CODE` (default `*0#`) while unlocked. The characters must follow each other within `LOCK_CODE_TIMEOUT` (3 s).
- The **active profile is kept** after both kinds of locking.
- Both codes may contain `0-9 * # A B C D`.

**Lock code and key presses:** the code cannot be recognised in advance, so its tones are executed as normal keys until the code is complete. With `*0#` in P3 that means Cross and Circle are pressed before `#` locks (the last tone is consumed). A code made only of `A-D` tones (e.g. `DDD`) sends no keys: it only switches profiles, and the profile is restored on lock. A source without `A-D` keys has to use `0-9 * #`.

## Configuration

| Constant | Default | Meaning |
|---|---|---|
| `DEBUG` | `true` | enables serial output |
| `PIN_Q1`-`PIN_Q4`, `PIN_STD` | 2-6 | MT8870 pins |
| `STD_FILTER` | 20 ms | minimum spacing between valid StD edges |
| `KEY_TIME` | 80 ms | key press length (**pulse** only) |
| `RELEASE_TIMEOUT` | 60 ms | end of tone without StD activity (**hold** only) |
| `LED_INTERVAL` | 120 ms | LED blink speed |
| `PASSWORD` | `"1234"` | unlock password (`0-9 * # A-D`) |
| `LOCK_TIMEOUT` | 60000 ms | auto-lock after this time without any DTMF |
| `PASS_DIGIT_TIMEOUT` | 5000 ms | max pause between password characters |
| `LOCK_CODE` | `"*0#"` | lock-on-request code |
| `LOCK_CODE_TIMEOUT` | 3000 ms | max pause between lock code characters |
| `LOCK_BLINK_PERIOD` / `LOCK_BLINK_ON` | 2000 / 50 ms | LED flash period / length while locked |

The rows from `PASSWORD` to `LOCK_BLINK_ON` exist in the +pass versions only.

## Debug

With `DEBUG = true` the sketch waits for the serial port for up to 3 s, then prints:

```
MT8870 DTMF Keyboard
Active profile: P1
Key: z
DTMF=5
Profile: P2
DTMF=13
```

The +pass versions additionally print the lock state, and print `DTMF=` before the action it triggers:

```
MT8870 DTMF Keyboard
Active profile: P1
Keyboard LOCKED - waiting for password
DTMF=1
DTMF=2
DTMF=3
DTMF=4
UNLOCKED
DTMF=5
Key: z
DTMF=13
Profile: P2
LOCKED
```

While locked, tones are only printed as `DTMF=<code>` (0-15) and no key is sent.

The hold version additionally prints `Key DOWN` and `Key released`.

If you don't need the serial monitor, set `DEBUG = false` to skip the startup wait.

## Known limitations

- **Only one key at a time.** DTMF carries a single tone pair, so you cannot hold e.g. a direction and a button simultaneously. Combined codes (one tone = multiple keys) would be a solution.
- **Hold version:** when the same key is tapped very quickly, the second tap may be lost (state is reset only after `RELEASE_TIMEOUT`). Release is delayed by `RELEASE_TIMEOUT`.
- **Latency** over a call is 100 ms or more. A direct audio cable is much better.
- Too high a source volume can distort the signal and worsen detection.
- **+pass versions: the lock is a convenience, not security.** The password and the lock code are plain text in the source, and DTMF tones sent over a radio or a call can be heard or recorded by others.
- **+pass versions: lock code tones act as keys** until the code is complete (see [Lock and password](#lock-and-password)).

### Incompatible call technologies

DTMF must arrive as a **real audio tone** (in-band) at the MT8870 audio input. Modern call technologies often transmit it as signaling (RFC 4733, telephone-event) rather than audio, so the tone may not appear on the output at all.

| Technology | Status |
|---|---|
| **VoLTE** | does not work |
| **Wi-Fi Calling** (VoWiFi) | does not work |

Recommendation: disable VoLTE (and Wi-Fi Calling) in the phone settings so the call goes over 2G/3G or CS fallback, or play tones directly from a generator/app over the audio cable without a call.

## Repository structure

```
.
├── pulse/
│   ├── pulse.ino
│   └── pulse+pass.ino
├── hold/
│   ├── hold.ino
│   └── hold+pass.ino
└── README.md
```

The +pass versions are stored next to the originals. The Arduino IDE builds all `.ino` files of a folder together, so to use a variant in the IDE, copy only the wanted file into its own folder with the same name. The IDE accepts only letters, numbers, `_`, `-` and `.` in sketch names, so use e.g. `pulse-pass/pulse-pass.ino`.

## MIT license

 [LICENSE](LICENSE)
