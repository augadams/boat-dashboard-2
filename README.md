# Boat Dashboard — Waveshare ESP32-S3-RLCD-4.2

A PlatformIO firmware skeleton for a self-built boat's dashboard. It runs a
state machine that switches between connection, main, error, and four
autonomous screens, stamps every screen with the current **state** and **time**
(from the onboard PCF85063 RTC), reads a telemetry frame over serial, and reads
four user buttons plus a reset button.

The hard part — deciding *which screen to show when* — lives in one pure,
hardware-independent module (`src/app_logic.cpp`) that is unit-tested on your
Mac. The board-specific bits are isolated so you can drop in your working code.

## Project layout

```
boat-dashboard/
├── platformio.ini                 # board, libs, PSRAM/flash, USB-CDC
├── include/
│   ├── app_state.h                # enums: SystemState, AutoSubState, ScreenId…
│   ├── app_logic.h                # FSM inputs/state + decideScreen API
│   ├── system_data.h              # decoded serial frame
│   ├── config.h                   # ALL pins + timings (edit this)
│   ├── display_manager.h
│   ├── rtc_pcf85063.h
│   ├── serial_link.h
│   ├── buttons.h
│   ├── ui_common.h                # shared header bar + helpers
│   └── screens.h                  # one render fn per screen
├── src/
│   ├── main.cpp                   # setup/loop: inputs → FSM → draw
│   ├── app_logic.cpp              # ← the brain (host-tested)
│   ├── display_manager.cpp        # ← ST7305 flush (integration point #1)
│   ├── rtc_pcf85063.cpp
│   ├── serial_link.cpp            # ← serial frame format (integration point #2)
│   ├── buttons.cpp
│   ├── ui_common.cpp
│   └── screens/
│       ├── screen_connecting.cpp
│       ├── screen_connected.cpp
│       ├── screen_disconnected.cpp
│       ├── screen_main.cpp
│       ├── screen_error.cpp
│       ├── screen_auto_systemcheck.cpp
│       ├── screen_auto_raceselect.cpp
│       ├── screen_auto_readytosail.cpp
│       └── screen_auto_finished.cpp
└── test/
    └── test_logic.cpp             # host FSM test (no hardware needed)
```

## The screen state machine

Two stacked layers (full detail in `src/app_logic.cpp`):

**Connection layer**

```
CONNECTING ──link alive──▶ CONNECTED (2s) ──▶ ONLINE
   ▲                                            │
   └──── CONNECTING ◀──(2s)── DISCONNECTED ◀──link lost
```

**State layer (only while ONLINE)** — driven by the serial `STATE`:

| STATE                              | Screen                         |
|------------------------------------|--------------------------------|
| HV OFF / STARTING / IDLE / MANUAL  | Main                           |
| ERROR                              | Error (until back to IDLE/MANUAL) |
| AUTONOMOUS                         | Autonomous sub-machine ↓       |

**Autonomous sub-machine**

```
enter AUTONOMOUS ─▶ 1 System Check ─(SCHK)▶ 2 Race Select ─(race 1..8 confirmed)▶
3 Ready to Sail ─(race finished | auto error)▶ 4 Finished ─(RESET)▶ Main (manual)
```

Rules baked in and tested:
- Screen 4 is **latched** — it ignores incoming state until the RESET button.
- In screens 1–3, if STATE leaves AUTONOMOUS (e.g. back to IDLE), the UI follows
  the new state immediately (no getting stuck).
- A dropped link clears any autonomous progress.

## You need to fill in two things

The display now works out of the box (ST7305 driven by U8g2; pins for this board
are already set). Two integration points remain, both clearly marked in code.

1. **Serial frame format** — `src/serial_link.cpp`.
   A placeholder `KEY=VALUE;…\n` parser is provided so you can test today.
   Swap it for your real frame; just keep filling the same `SystemData` fields.

2. **Non-display pins** — `include/config.h`.
   The LCD SPI pins are set. Confirm the I²C (RTC), UART (data link), and button
   GPIOs against the board's pin map / schematic. ⚠️ **GPIO0 is the BOOT
   strapping pin** — fine as an input after boot, but it must not be held LOW
   during power-on or the chip enters download mode.

### How the display is driven

Every screen draws with the Adafruit_GFX API into a 300×400 `GFXcanvas1`.
`display_manager.cpp` then blits that canvas into **U8g2's built-in ST7305
driver** (`U8G2_ST7305_300X400_F_4W_HW_SPI`) and pushes it to the panel — so you
get a proven driver while keeping Lopaka's *Adafruit GFX* export pasting in
directly. Pins (already set in `config.h`): SCLK 39, MOSI 38, CS 40, DC 5,
RST 41. If the `_F_` (full-buffer) constructor isn't in your U8g2 version, set
`ST7305_FULL_BUFFER 0` in `display_manager.cpp` to use the page-buffer variant.

## Pasting your Lopaka screens

Lopaka's **Adafruit GFX** export uses calls like `display.drawPixel(...)`,
`display.fillRect(...)`, `display.setCursor(...)`, `display.print(...)`. Each
`render*` function aliases the canvas as `display`, so paste your generated
body straight into the marked block. (Export from Lopaka as *Adafruit GFX*, at a
300×400 canvas to match the panel.)

## Build, flash, monitor (macOS)

Install PlatformIO Core (`brew install platformio` or the VS Code extension), then:

```bash
pio run                 # build
pio run -t upload       # flash over USB-C
pio device monitor      # serial logs @115200
```

If upload doesn't auto-start, hold **BOOT**, tap **PWR/reset**, release BOOT.

## Run the logic test (no board required)

```bash
c++ -std=c++17 -I include src/app_logic.cpp test/test_logic.cpp -o /tmp/t && /tmp/t
```

Covers the connect handshake, error clear, full autonomous run with the
finished-latch + reset, mid-run abort, and link loss/recovery.
```
