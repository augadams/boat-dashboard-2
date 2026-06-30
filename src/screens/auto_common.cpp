// ---------------------------------------------------------------------------
// auto_common.cpp -- shared bands/panel for Error + Autonomous screens.
// Temperature zones are mapped to ScreenInfo fields; a few labels (second
// battery / "mahi" / pump sensors) are best-guess mappings -- see comments,
// adjust if the boat ESP assigns them differently.
// ---------------------------------------------------------------------------
#include "auto_common.h"
#include "config.h"
#include "assets/main_assets.h"
#include "assets/boat_layout.h"
#include "assets/status_icons.h"
#include <Arduino.h>

namespace AutoUi {

void statusBand(UiContext& ui, const char* stateEcu, const char* leftLabel) {
  auto& g = ui.g; const ScreenInfo& s = ui.info; char b[8];
  g.drawFrame(3, 3, 394, 84);
  g.drawFrame(5, 5, 175, 36);
  g.drawFrame(181, 5, 87, 36);
  g.drawLine(269, 4, 269, 85);
  g.drawXBMP(319, 66, 18, 14, image_arrow_for_sec_batt_bits);

  g.setFont(u8g2_font_profont29_tr);
  g.drawStr(14, 33, stateEcu);
  char hm[6]; Ui::formatHM(ui.time, hm); g.drawStr(185, 33, hm);
  Ui::drawBatteryPctRight(g, 390, 33, s.soc);             // dynamic icon + %, right
  Ui::tempC(s.hvBatteryTemp, b); g.drawStr(319, 58, b);   // primary battery
  g.drawStr(13, 73, leftLabel);

  g.setFont(u8g2_font_profont17_tr);
  Ui::tempC(s.lvBatteryTemp, b); g.drawStr(343, 78, b);   // secondary battery

  g.setFont(u8g2_font_profont29_tf); g.drawUTF8(354, 59, "\xc2\xb0""C");
  g.setFont(u8g2_font_profont17_tf); g.drawUTF8(366, 78, "\xc2\xb0""C");
}

void headerBand(UiContext& ui, const char* subState) {
  auto& g = ui.g; const ScreenInfo& s = ui.info; char b[8];
  g.drawFrame(3, 3, 394, 84);
  g.drawFrame(5, 5, 175, 36);
  g.drawFrame(181, 5, 87, 36);
  g.drawLine(269, 4, 269, 85);

  g.setFont(u8g2_font_profont29_tr);
  g.drawStr(14, 33, "AUTONOMOUS");
  char hm[6]; Ui::formatHM(ui.time, hm); g.drawStr(185, 33, hm);
  Ui::drawBatteryPctRight(g, 390, 36, s.soc);             // dynamic icon + %, right
  g.drawStr(13, 74, subState);

  // power (kW), V * I -- a current of -10000 (-1000.0A) is the boat's error flag
  if (s.batteryCurrent == -10000) {
    g.drawStr(273, 73, "ERR");
  } else {
    float kw = (s.batteryVoltage * 0.1f) * (s.batteryCurrent * 0.1f) / 1000.0f;
    snprintf(b, sizeof b, "%+.1f", kw);
    g.drawStr(273, 73, b);
  }
  g.drawStr(357, 73, "kW");
}

void boatPanel(UiContext& ui) {
  auto& g = ui.g; const ScreenInfo& s = ui.info; char b[8];

  g.drawXBMP(5, 163, BOAT_W, BOAT_H, image_boat_layout_bits);
  g.drawEllipse(58, 261, 13, 13);
  g.drawEllipse(40, 224, 21, 21);
  g.drawFrame(81, 176, 62, 35);
  g.drawFrame(81, 214, 24, 30);
  g.drawFrame(81, 248, 29, 26);
  g.drawFrame(114, 252, 27, 19);
  g.drawFrame(153, 205, 65, 47);
  g.drawFrame(230, 201, 27, 56);
  g.drawFrame(230, 261, 27, 19);
  g.drawFrame(12, 255, 27, 19);
  g.drawFrame(12, 181, 43, 19);
  g.drawLine(61, 225, 70, 256);
  g.drawLine(26, 239, 47, 268);

  g.drawXBMP(155, 207, 61, 5,  image_paint_47_bits);
  g.drawXBMP(234, 205, 19, 11, image_External_ant_1_bits);
  g.drawXBMP(83, 250, 25, 3,   image_paint_53_bits);
  g.drawXBMP(85, 171, 16, 31,  image_Voltage_bits);
  g.drawXBMP(14, 183, 15, 16,  image_weather_frost_copy_1_bits);
  g.drawXBMP(261, 204, 109, 46, image_UGS_bits);
  g.drawXBMP(236, 238, 15, 16, image_choice_bullet_off_copy_1_bits);

  // big temps (profont29): motor, HV, primary battery
  g.setFont(u8g2_font_profont29_tr);
  Ui::tempC(s.motorTemp, b);     g.drawStr(26, 234, b);
  Ui::tempC(s.hvTemp, b);        g.drawStr(103, 203, b);
  Ui::tempC(s.hvBatteryTemp, b); g.drawStr(170, 238, b);

  // small temps (profont17)
  g.setFont(u8g2_font_profont17_tr);
  Ui::tempC(s.servoTemp, b);      g.drawStr(50, 267, b);   // servo
  Ui::tempC(s.controllerTemp, b); g.drawStr(85, 235, b);   // controller
  Ui::tempC(s.lvBatteryTemp, b);  g.drawStr(87, 267, b);   // LV battery (moved here)
  Ui::tempC(s.ecuTemp, b);        g.drawStr(119, 267, b);  // ECU (moved here)
  Ui::tempC(s.mahiTemp, b);       g.drawStr(235, 233, b);  // Mahi (new field)
  Ui::tempC(s.frontTemp, b);      g.drawStr(235, 276, b);  // frontbox
  Ui::tempC(s.general1Temp, b);   g.drawStr(17, 270, b);   // primary pump
  Ui::tempC(s.general2Temp, b);   g.drawStr(33, 196, b);   // secondary pump

  // degree label
  g.setFont(u8g2_font_profont29_tf);
  g.drawUTF8(358, 288, "\xc2\xb0""C");

  // Dashboard (environment) temperature -- its own box OUTSIDE the boat view,
  // antenna icon at left, temperature centered in the space to its right.
  const int bx = 342, by = 162, bw = 54, bh = 22;
  g.drawFrame(bx, by, bw, bh);
  g.drawXBMP(bx + 4, by + (bh - 11) / 2, 19, 11, image_External_ant_1_bits);
  g.setFont(u8g2_font_profont17_tr);
  Ui::tempC(s.dashboardTemp, b);
  int remX = bx + 4 + 19 + 2;             // left of the remaining space
  int remW = (bx + bw) - remX;            // width of the remaining space
  int tw = g.getStrWidth(b);
  g.drawStr(remX + (remW - tw) / 2, by + 16, b);   // centered in that space
}

} // namespace AutoUi
