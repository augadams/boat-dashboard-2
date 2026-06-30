#pragma once
// ---------------------------------------------------------------------------
// auto_common.h -- shared band/panel drawing for the Error + Autonomous
// screens, so each screen file only adds its unique middle content.
// ---------------------------------------------------------------------------
#include "ui_common.h"

namespace AutoUi {
  // Top band for ERROR / AUTONOMOUS-checklist screens: SOC, batt temps,
  // battery icon, state name (left box) + time (right box) + a free label.
  void statusBand(UiContext& ui, const char* stateEcu, const char* leftLabel);

  // Top band for the Ready-to-Sail / Finished screens (AUTONOMOUS + subState).
  void headerBand(UiContext& ui, const char* subState);

  // The boat schematic + all temperature zones + icons (RTS / Finished).
  void boatPanel(UiContext& ui);
}
