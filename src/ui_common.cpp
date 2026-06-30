// ---------------------------------------------------------------------------
// ui_common.cpp  -- shared helpers, drawn with U8g2.
// ---------------------------------------------------------------------------
#include "ui_common.h"
#include "config.h"
#include <Arduino.h>

namespace Ui {

const char* stateName(SystemState s) {
  switch (s) {
    case ST_HV_OFF:     return "HV OFF";
    case ST_STARTING:   return "STARTING";
    case ST_IDLE:       return "IDLE";
    case ST_MANUAL:     return "MANUAL";
    case ST_AUTONOMOUS: return "AUTONOMOUS";
    case ST_ERROR:      return "ERROR";
    default:            return "---";
  }
}

void formatClock(const RtcTime& t, char* out9) {
  if (!t.valid) { strcpy(out9, "--:--:--"); return; }
  snprintf(out9, 9, "%02u:%02u:%02u", t.hour, t.minute, t.second);
}

void formatHM(const RtcTime& t, char* out6) {
  if (!t.valid) { strcpy(out6, "--:--"); return; }
  snprintf(out6, 6, "%02u:%02u", t.hour, t.minute);
}

void formatDuration(uint32_t ms, char* out9) {
  uint32_t s = ms / 1000;
  uint32_t h = s / 3600; s %= 3600;
  uint32_t m = s / 60;   s %= 60;
  if (h > 0) snprintf(out9, 9, "%02u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)s);
  else       snprintf(out9, 9, "%02u:%02u", (unsigned)m, (unsigned)s);
}

void tempC(int8_t v, char* out6) {
  if (v == -128) { strcpy(out6, "--"); return; }
  // Pad 0..9 to two digits so values stay centered in their boxes (matches
  // the design, which was laid out for two-digit readouts).
  if (v >= 0 && v <= 9) snprintf(out6, 6, "0%d", (int)v);
  else                  snprintf(out6, 6, "%d", (int)v);
}

const char* raceName(uint8_t mission) {
  static const char* names[8] = {
    "Figure 8", "Slalom", "Docking", "Fleet",
    "Extra 1", "Extra 2", "Extra 3", "Extra 4"
  };
  return (mission <= 7) ? names[mission] : "--";
}

const char* ecuStateName(ECUState s) {
  switch (s) {
    case ECUState::ECU_STATE_HV_OFF:      return "HV OFF";
    case ECUState::ECU_STATE_PRECHARGING: return "P-CHARGED";
    case ECUState::ECU_STATE_PRECHARGED:  return "P-CHARGING";
    case ECUState::ECU_STATE_RTS_IDLE:    return "IDLE";
    case ECUState::ECU_STATE_RTS:         return "MANUAL";
    case ECUState::ECU_STATE_ERROR:       return "ERROR";
    default:                              return "--";
  }
}

const char* connLabel(uint8_t connectionType) {
  switch (connectionType) {
    case 2:  return "LoRa";
    case 1:  return "CAN";
    default: return "--";
  }
}

void drawConnSignal(U8G2& g, int x, int yBottom, uint8_t connectionType,
                    uint8_t strength) {
  const int bw = 6, gap = 2;
  const int h[4] = {7, 12, 17, 22};
  int filled;
  if (connectionType == 1) {            // CAN -> all bars
    filled = 4;
  } else if (connectionType == 2) {     // LoRa -> by strength interval
    if      (strength == 255) filled = 0;
    else if (strength <= 25)  filled = 1;
    else if (strength <= 50)  filled = 2;
    else if (strength <= 75)  filled = 3;
    else                      filled = 4;
  } else {                              // NONE
    filled = 0;
  }
  for (int i = 0; i < 4; i++) {
    int bx = x + i * (bw + gap);
    int by = yBottom - h[i];
    if (i < filled) g.drawBox(bx, by, bw, h[i]);
    else            g.drawFrame(bx, by, bw, h[i]);
  }
}

void drawBatteryIcon(U8G2& g, int x, int y, int w, int h, uint8_t soc) {
  int level;
  if      (soc == 255) level = 0;        // invalid
  else if (soc <= 20)  level = 1;
  else if (soc <= 40)  level = 2;
  else if (soc <= 60)  level = 3;
  else if (soc <= 80)  level = 4;
  else                 level = 5;

  const int nub = 2;                     // terminal nub on the right
  const int bodyW = w - nub;
  g.drawFrame(x, y, bodyW, h);
  g.drawBox(x + bodyW, y + h / 3, nub, h - 2 * (h / 3));

  // 5 internal segments; fill the first `level` of them.
  const int pad = 2;
  int innerX = x + pad, innerY = y + pad;
  int innerW = bodyW - 2 * pad, innerH = h - 2 * pad;
  if (innerW <= 0 || innerH <= 0) return;
  int seg = innerW / 5;
  for (int i = 0; i < level; i++)
    g.drawBox(innerX + i * seg, innerY, seg > 1 ? seg - 1 : seg, innerH);
}

void drawBatteryPct(U8G2& g, int x, int yBaseline, uint8_t soc) {
  const int iw = 26, ih = 14;
  drawBatteryIcon(g, x, yBaseline - ih, iw, ih, soc);   // icon sits on baseline
  char buf[8];
  snprintf(buf, sizeof buf, "%u%%", (soc == 255) ? 0u : (unsigned)soc);
  g.drawStr(x + iw + 6, yBaseline, buf);
}

void drawBatteryPctRight(U8G2& g, int rightX, int yBaseline, uint8_t soc) {
  const int iw = 26, ih = 14, gap = 6;
  char buf[8];
  snprintf(buf, sizeof buf, "%u%%", (soc == 255) ? 0u : (unsigned)soc);
  int tw = g.getStrWidth(buf);
  int textX = rightX - tw;                 // "%" ends at rightX
  int iconX = textX - gap - iw;            // icon to the left of the number
  drawBatteryIcon(g, iconX, yBaseline - ih, iw, ih, soc);
  g.drawStr(textX, yBaseline, buf);
}

void drawCentered(U8G2& g, int yBaseline, const char* text, const uint8_t* font) {
  g.setFont(font);
  int w = g.getStrWidth(text);
  g.drawStr((DISP_W - w) / 2, yBaseline, text);
}

void drawStateTimeBar(UiContext& ui) {
  U8G2& g = ui.g;
  char clk[9];
  formatClock(ui.time, clk);
  g.setFont(u8g2_font_profont17_tr);
  g.drawStr(4, 14, stateName(ui.data.state));            // STATE, left
  g.drawStr(DISP_W - g.getStrWidth(clk) - 4, 14, clk);   // TIME, right
  g.drawHLine(0, 20, DISP_W);
}

} // namespace Ui
