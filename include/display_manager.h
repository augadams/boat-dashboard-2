#pragma once
// ---------------------------------------------------------------------------
// display_manager.h
// Thin wrapper around U8g2's built-in ST7305 driver for the Waveshare
// ESP32-S3-RLCD-4.2 (400x300 mono reflective panel).
//
// Screens draw DIRECTLY with U8g2 -- which is exactly what Lopaka's "U8g2"
// export produces -- so designs paste in almost verbatim and keep their real
// fonts (profont29, profont17, ...). The panel's natural state is dark ink on
// a light/silver background (draw color 1 = black), i.e. NOT inverted.
//
// begin()/clear()/flush() are the only board-specific bits; everything else is
// portable U8g2 drawing done by the individual screens.
// ---------------------------------------------------------------------------
#include <U8g2lib.h>

class DisplayManager {
public:
  bool begin();        // init SPI + panel
  U8G2& g();           // draw target for screens (U8g2 base reference)
  void clear();        // wipe the frame buffer
  void flush();        // push the frame buffer -> ST7305 panel
};

extern DisplayManager Display; // single global instance
