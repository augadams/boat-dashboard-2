#pragma once
// UGent Sailing speedboat logo (rasterized from Boat_Red_NoBackground.svg).
// 384x163, 1-bit XBM for drawXBMP. Set bit = ink.
#include <U8g2lib.h>
static const int UGENT_SAILING_LOGO_W = 384;
static const int UGENT_SAILING_LOGO_H = 163;
static const uint8_t image_UGent_Sailing_logo_bits[] U8X8_PROGMEM = {
#include "ugent_sailing_logo.inc"
};
