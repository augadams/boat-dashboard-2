// screen_auto_finished.cpp -- AUTONOMOUS 4 / Finished (latched until RESET)
#include "screens.h"
#include "config.h"
#include "auto_common.h"
#include <Arduino.h>

void renderAutoFinished(UiContext& ui) {
  auto& g = ui.g;

  AutoUi::headerBand(ui, "Finished");

  g.setFont(u8g2_font_profont29_tr);
  g.drawStr(12, 116, "PRESS RESET BUTTON");
  g.drawStr(12, 148, "Duration:");
  char dur[9]; Ui::formatDuration(fsmRaceElapsedMs(ui.fsm, ui.nowMs), dur);
  g.drawStr(163, 148, dur);
  g.drawLine(12, 120, 297, 120);

  AutoUi::boatPanel(ui);
}
