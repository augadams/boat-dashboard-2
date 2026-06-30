#pragma once
// ---------------------------------------------------------------------------
// buttons.h
// Debounced reading of the 4 user buttons (GPIO0..3) plus the separate RESET
// button. Exposes both the held level and a one-shot "just pressed" edge.
// The 4 user buttons are wired up now but acted on later -- their edges are
// surfaced (and logged) so you can hook behaviour in when ready.
// ---------------------------------------------------------------------------
#include <stdint.h>

namespace Buttons {
  void begin();
  void poll();                 // call every loop()

  bool pressed(uint8_t i);     // i in 0..3 : currently held (debounced)
  bool justPressed(uint8_t i); // i in 0..3 : rising edge this poll

  bool resetHeld();            // RESET button currently held
  bool resetJustPressed();     // RESET button rising edge this poll
}
