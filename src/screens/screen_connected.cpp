// screen_connected.cpp -- "connection established" (held ~2 s by the FSM)
#include "screens.h"
#include "config.h"
#include "assets/ugent_sailing_logo.h"

void renderConnected(UiContext& ui) {
  auto& u8g2 = ui.g;
  u8g2.drawFrame(5, 5, 390, 290);
  u8g2.drawXBMP(8, 8, UGENT_SAILING_LOGO_W, UGENT_SAILING_LOGO_H,
                image_UGent_Sailing_logo_bits);
  Ui::drawCentered(u8g2, 224, "EMMA is in the mood", u8g2_font_profont29_tr);
  Ui::drawCentered(u8g2, 264, "and ready to sail!", u8g2_font_profont29_tr);
}
