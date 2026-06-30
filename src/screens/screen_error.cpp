// screen_error.cpp -- ERROR state. error_code is derived from errorFlags.
#include "screens.h"
#include "config.h"
#include "auto_common.h"

void renderError(UiContext& ui) {
  auto& g = ui.g;
  const ScreenInfo& s = ui.info;

  AutoUi::statusBand(ui, "ERROR", "CODE:");

  // error_code: 1=SDC, 2=Motor, 3=Servo (first set flag wins)
  const char* code = "-";
  if      (s.errorFlags & (1u << 12)) code = "1";   // ERROR_SDC
  else if (s.errorFlags & (1u << 10)) code = "2";   // ERROR_MOTOR
  else if (s.errorFlags & (1u << 11)) code = "3";   // ERROR_SERVO

  g.setFont(u8g2_font_profont29_tr);
  g.drawStr(96, 73, code);
  g.drawStr(11, 118, "1) SDC not closed");
  g.drawStr(11, 147, "2) Motor problem");
  g.drawStr(11, 177, "3) Servo problem");
}
