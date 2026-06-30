// screen_auto_readytosail.cpp -- AUTONOMOUS 3 / Ready to Sail
#include "screens.h"
#include "config.h"
#include "auto_common.h"
#include <Arduino.h>

void renderAutoReadyToSail(UiContext& ui) {
  auto& g = ui.g;
  const ScreenInfo& s = ui.info;

  AutoUi::headerBand(ui, "Executing Race");

  g.setFont(u8g2_font_profont29_tr);
  g.drawStr(13, 116, "Race:");
  g.drawStr(99, 116, Ui::raceName(s.selectedMission));
  g.drawStr(13, 146, "Duration:");
  char dur[9]; Ui::formatDuration(fsmRaceElapsedMs(ui.fsm, ui.nowMs), dur);
  g.drawStr(164, 146, dur);

  AutoUi::boatPanel(ui);
}
