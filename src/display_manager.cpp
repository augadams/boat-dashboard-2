// ---------------------------------------------------------------------------
// display_manager.cpp
//
// Drives the Waveshare ESP32-S3-RLCD-4.2 (ST7305, 400x300 mono reflective)
// using U8g2's built-in ST7305 driver. Screens draw straight onto this U8g2
// object (see display_manager.h), so Lopaka "U8g2" exports drop in directly
// and render in the panel's natural black-on-light state.
//
// Pin map (verified for this board): SCLK=11, MOSI=12, CS=40, DC=5, RST=41.
// ---------------------------------------------------------------------------
#include "display_manager.h"
#include "config.h"
#include <Arduino.h>
#include <SPI.h>

DisplayManager Display;

// Full-buffer ST7305, landscape (U8G2_R1 -> 400x300). Hardware SPI 4-wire.
static U8G2_ST7305_300X400_F_4W_HW_SPI u8g2(
    U8G2_R1, /* cs=*/ PIN_LCD_CS, /* dc=*/ PIN_LCD_DC, /* reset=*/ PIN_LCD_RST);

U8G2& DisplayManager::g() { return u8g2; }

bool DisplayManager::begin() {
  SPI.begin(PIN_LCD_SCLK, -1 /* MISO unused */, PIN_LCD_MOSI, PIN_LCD_CS);
  u8g2.begin();
  u8g2.setBusClock(8000000);   // 8 MHz: a safe, fast start for the ST7305
  u8g2.setFontMode(1);         // transparent text (don't paint the glyph box)
  u8g2.setBitmapMode(1);       // transparent XBMs (only the "1" bits draw)
  u8g2.clearBuffer();
  u8g2.sendBuffer();
  return true;
}

void DisplayManager::clear() {
  u8g2.clearBuffer();
}

void DisplayManager::flush() {
  u8g2.sendBuffer();
}
