// ---------------------------------------------------------------------------
// screen_main.cpp  -- HV OFF / STARTING / IDLE / MANUAL dashboard.
// Top status band + power block are unique to this screen; the boat schematic
// and all temperature zones are shared with Ready-to-Sail / Finished via
// AutoUi::boatPanel(), so they stay identical and update from ScreenInfo.
// ---------------------------------------------------------------------------
#include "screens.h"
#include "config.h"
#include "assets/main_assets.h"
#include "auto_common.h"
#include <Arduino.h>

void renderMain(UiContext& ui) {
  auto& u8g2 = ui.g;
  const SystemData& d = ui.data;
  const ScreenInfo& s = ui.info;
  char buf[16];

  u8g2.setFontMode(1);
  u8g2.setBitmapMode(1);

  // ---- top status band -----------------------------------------------------
  u8g2.drawFrame(3, 3, 394, 84);
  u8g2.drawFrame(5, 5, 175, 36);     // state box
  u8g2.drawFrame(181, 5, 87, 36);    // time box
  u8g2.drawLine(269, 4, 269, 85);

  u8g2.setFont(u8g2_font_profont29_tr);
  u8g2.drawStr(14, 33, Ui::ecuStateName(s.ecuState));
  char hm[6]; Ui::formatHM(ui.time, hm);
  u8g2.drawStr(185, 33, hm);

  // battery icon + percentage, right-aligned to the band edge
  Ui::drawBatteryPctRight(u8g2, 390, 34, s.soc);

  // SDC on the left; LoRa/CAN label + signal bars on the RIGHT (bars end at 390,
  // matching where the battery % used to sit), baseline-aligned with the label.
  u8g2.drawStr(13, 72, "SDC:");
  u8g2.drawStr(78, 72, s.sdcReady ? "ready" : "open");
  const char* cl = Ui::connLabel((uint8_t)s.connectionType);
  const int barsW = 4 * 6 + 3 * 2;            // 4 bars (bw=6, gap=2) = 30 px
  const int barsX = 390 - barsW;              // bars finish at x=390
  int clw = u8g2.getStrWidth(cl);
  u8g2.drawStr(barsX - 8 - clw, 72, cl);      // label just left of the bars
  Ui::drawConnSignal(u8g2, barsX, 72, (uint8_t)s.connectionType,
                     s.connectionSignalStrength);

  // ---- power block ---------------------------------------------------------
  u8g2.drawXBMP(9, 107, 42, 42, image_power_logo_bits);
  const bool currErr = (s.batteryCurrent == -10000);   // boat current-error flag
  snprintf(buf, sizeof(buf), "%.1f", d.voltage); u8g2.drawStr(74, 123, buf);
  if (currErr) u8g2.drawStr(74, 150, "ERR");
  else { snprintf(buf, sizeof(buf), "%.1f", d.current); u8g2.drawStr(74, 150, buf); }
  if (currErr) u8g2.drawStr(192, 137, "ERR");
  else { snprintf(buf, sizeof(buf), "%+.1f", d.power / 1000.0f); u8g2.drawStr(192, 137, buf); }
  u8g2.drawStr(142, 123, "V");
  u8g2.drawStr(142, 150, "A");
  u8g2.drawStr(277, 137, "kW");
  u8g2.drawStr(171, 137, "}");

  // ---- boat schematic + temperature zones (shared) -------------------------
  AutoUi::boatPanel(ui);
}
