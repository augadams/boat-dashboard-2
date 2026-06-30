// screen_auto_systemcheck.cpp -- AUTONOMOUS 1 / System Check
#include "screens.h"
#include "config.h"
#include "auto_common.h"

void renderAutoSystemCheck(UiContext& ui) {
  auto& g = ui.g;
  AutoUi::statusBand(ui, "AUTONOMOUS", "System Check");

  g.setFont(u8g2_font_profont29_tr);
  g.drawStr(12, 120, "Checking:");
  g.drawStr(11, 155, "- GPS connected");
  g.drawStr(11, 181, "- Cameras working");
  g.drawStr(11, 207, "- Rudder angle at zero");
  g.drawStr(11, 235, "- RPM at zero");
}
