// screen_auto_raceselect.cpp -- AUTONOMOUS 2 / Race Select.
// Rows are missions 0..7 (labelled 1..8); ">" points at selectedMission.
#include "screens.h"
#include "config.h"
#include "auto_common.h"

void renderAutoRaceSelect(UiContext& ui) {
  auto& g = ui.g;
  const ScreenInfo& s = ui.info;

  AutoUi::statusBand(ui, "AUTONOMOUS", "Select race");

  g.setFont(u8g2_font_profont29_tr);
  static const int rowY[8] = {118, 142, 167, 191, 215, 240, 264, 289};
  static const char* nums[8] = {"1:","2:","3:","4:","5:","6:","7:","8:"};
  for (int i = 0; i < 8; i++) {
    g.drawStr(27, rowY[i], nums[i]);
    g.drawStr(64, rowY[i] - 1, Ui::raceName((uint8_t)i));
  }
  if (s.selectedMission <= 7)
    g.drawStr(4, rowY[s.selectedMission], ">");
}
