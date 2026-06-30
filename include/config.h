#pragma once
// ---------------------------------------------------------------------------
// config.h
// All board-specific wiring and tunables in ONE place. Adjust pin numbers to
// match how you actually wired the 2x8 GPIO header.
//
// Board: Waveshare ESP32-S3-RLCD-4.2 (ESP32-S3-WROOM-1-N16R8)
// Panel: 4.2" RLCD, 300 x 400, 1-bit mono, SPI, driver IC ST7305
// RTC  : PCF85063 on I2C @ 0x51
// ---------------------------------------------------------------------------
#include "app_state.h"

// ----- Display geometry -----------------------------------------------------
// Match these to the canvas size you designed your Lopaka screens at.
// The panel is 300 x 400 native (portrait). Set rotation in the flush routine.
static constexpr int DISP_W = 400;
static constexpr int DISP_H = 300;

// Monochrome draw-color convention (U8g2: 1 = ink/black, 0 = erase).
static constexpr uint8_t COLOR_FG = 1; // "ink" (black on the silver panel)
static constexpr uint8_t COLOR_BG = 0; // "paper"

// ----- ST7305 SPI pins ------------------------------------------------------
// Verified pin map for the Waveshare ESP32-S3-RLCD-4.2 (from the official
// waveshareteam ST7305 reference driver). The panel is driven by U8g2's
// built-in ST7305 300x400 driver -- see display_manager.cpp.
#define PIN_LCD_SCLK   11
#define PIN_LCD_MOSI   12
#define PIN_LCD_CS     40
#define PIN_LCD_DC      5
#define PIN_LCD_RST    41
#define PIN_LCD_BUSY   -1   // ST7305 has no busy line; leave -1

// ----- I2C (RTC + SHTC3 + ES8311/ES7210 audio codecs share this bus) -------
// Per the board schematic the I2C bus is GPIO13/14 (NOT 1/2). Putting it here
// frees GPIO1/2 for the user buttons and lets the PCF85063 RTC be found.
#define PIN_I2C_SDA    13
#define PIN_I2C_SCL    14
static constexpr uint8_t PCF85063_ADDR = 0x51;

// ----- Data serial link -----------------------------------------------------
// The telemetry frame arrives on a hardware UART. USB CDC (Serial) is kept for
// debug logs. Set these to the header pins you route the data cable to.
#define DATA_UART_NUM  1
#define PIN_DATA_RX    44   // U0RXD (from schematic) <- boat TX
#define PIN_DATA_TX    43   // U0TXD (from schematic) -> boat RX

// Debug: set to 1 to print RAW incoming UART bytes (hex) instead of parsing
// frames -- use this to confirm bytes arrive / the RX pin + baud are correct.
// Leave at 0 for normal operation (decoded packets are dumped to USB serial).
#define DATA_RAW_SNIFF 0

// Debug: set to 1 to auto-scan candidate RX GPIOs and report which one receives
// bytes from the boat. Use when bytesRX stays 0. Set back to 0 once found.
#define DATA_RX_SCAN 0
static constexpr uint32_t DATA_BAUD = 115200;

// ----- The 4 user buttons (GPIO0..GPIO3) -----------------------------------
// NOTE: GPIO0 is the ESP32-S3 BOOT strapping pin. It works fine as a normal
// input AFTER boot, but it must NOT be held LOW during power-on/reset or the
// chip enters download mode. Wire it active-low with the internal pull-up.
#define PIN_BTN_0      0
#define PIN_BTN_1      1
#define PIN_BTN_2      2
#define PIN_BTN_3      3
// If you wired any of these to other header pins, just change the numbers.
static constexpr int USER_BUTTON_PINS[4] = { PIN_BTN_0, PIN_BTN_1, PIN_BTN_2, PIN_BTN_3 };

// Which of the 4 user buttons is the physical "KEY" button. Pressing it forces
// the dashboard to the MAIN screen (held until RESET is pressed). If the wrong
// button responds, watch the "[btn] user button N pressed" serial log to see
// which index your KEY button actually is, and set this to that N.
static constexpr int KEY_BTN_INDEX = 0;

// ----- The RESET button (separate from the 4 user buttons) -----------------
// Used to leave autonomous screen 4. Pick any free GPIO and wire active-low.
#define PIN_BTN_RESET  4    // <-- set to your reset button's GPIO

// Buttons are active-low (pressed = LOW) with INPUT_PULLUP, and debounced.
static constexpr uint32_t BTN_DEBOUNCE_MS = 25;

// ----- Audio (WAV playback from microSD on buttons 1/2/3) ------------------
// This board plays sound through an ES8311 codec (configured over I2C @13/14)
// into the onboard speaker, with audio data sent over I2S. The microSD slot is
// SDMMC. Set the pins below from the schematic / Waveshare demo, add a WAV +
// ES8311 driver to platformio.ini, then flip AUDIO_ENABLED to 1. Until then the
// triggers are wired and logged, but no sound is produced.
#define AUDIO_ENABLED 0

// I2S pins to the ES8311 (fill from schematic):
#define PIN_I2S_MCLK  -1
#define PIN_I2S_BCLK  -1
#define PIN_I2S_LRCLK -1
#define PIN_I2S_DOUT  -1   // ESP32 -> codec (playback)
// microSD (SDMMC) pins (fill from schematic):
#define PIN_SD_CLK    -1
#define PIN_SD_CMD    -1
#define PIN_SD_D0     -1
#define AUDIO_GAIN    0.6f

// ----- Timings --------------------------------------------------------------
static constexpr Timings UI_TIMINGS = {
  /*connectedSplashMs   =*/ 2000,
  /*disconnectedSplashMs=*/ 2000,
  /*connTimeoutMs       =*/ 1000
};

// How often we redraw the screen (ms). The RLCD is happiest at a modest rate.
static constexpr uint32_t UI_REFRESH_MS = 250;
