// screen_connecting.cpp -- "looking for a connection" (no telemetry yet)
#include "screens.h"
#include "config.h"
#include "assets/ugent_sailing_logo.h"

void renderConnecting(UiContext& ui) {
  auto& u8g2 = ui.g;
  u8g2.drawFrame(5, 5, 390, 290);
  u8g2.drawXBMP(8, 8, UGENT_SAILING_LOGO_W, UGENT_SAILING_LOGO_H,
                image_UGent_Sailing_logo_bits);

  u8g2.setFont(u8g2_font_profont29_tr);
  const char* t = "Connecting";
  int tw = u8g2.getStrWidth(t);
  const int r = 5, gap = 18;
  int total = tw + 16 + 3 * gap;
  int sx = (400 - total) / 2;
  u8g2.drawStr(sx, 222, t);
  int dx = sx + tw + 18, dy = 217;
  int lit = (int)((ui.nowMs / 350) % 4);
  for (int i = 0; i < 3; i++) {
    if (i < lit) u8g2.drawDisc(dx + i * gap, dy, r);
    else         u8g2.drawCircle(dx + i * gap, dy, r);
  }
  Ui::drawCentered(u8g2, 262, "Please turn EMMA on", u8g2_font_profont29_tr);
}
