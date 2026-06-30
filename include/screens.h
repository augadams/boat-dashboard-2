#pragma once
// ---------------------------------------------------------------------------
// screens.h
// One render function per screen. Each lives in its own .cpp under src/screens/
// and receives the shared UiContext. The header bar (state + time) is already
// drawn by the dispatcher before these run, so each screen only draws its body.
//
//   >>> PASTE YOUR LOPAKA "Adafruit GFX" CODE INSIDE THESE FUNCTIONS <<<
//   Use ui.g as the display object (rename Lopaka's `display`/`u8g2`/`gfx`
//   to `ui.g`, or add `auto& display = ui.g;` at the top of the function).
// ---------------------------------------------------------------------------
#include "ui_common.h"

void renderConnecting     (UiContext& ui); // looking for a connection
void renderConnected      (UiContext& ui); // connection established (2 s)
void renderDisconnected   (UiContext& ui); // connection lost (2 s)
void renderMain           (UiContext& ui); // HV OFF / STARTING / IDLE / MANUAL
void renderError          (UiContext& ui); // ERROR state
void renderAutoSystemCheck(UiContext& ui); // autonomous 1
void renderAutoRaceSelect (UiContext& ui); // autonomous 2
void renderAutoReadyToSail(UiContext& ui); // autonomous 3
void renderAutoFinished   (UiContext& ui); // autonomous 4
