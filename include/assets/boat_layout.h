#pragma once
// Boat schematic overlay (rasterized from paint_27.png). 388x129, 1-bit XBM.
#include <U8g2lib.h>
static const int BOAT_W = 388;
static const int BOAT_H = 129;
static const uint8_t image_boat_layout_bits[] U8X8_PROGMEM = {
#include "boat_layout.inc"
};
