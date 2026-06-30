// ---------------------------------------------------------------------------
// buttons.cpp
// Active-low debounced buttons with rising-edge ("just pressed") detection.
// Index 0..3 are the user buttons; the RESET button is tracked separately.
// ---------------------------------------------------------------------------
#include "buttons.h"
#include "config.h"
#include <Arduino.h>

namespace {
  struct Btn {
    uint8_t  pin;
    bool     stable;        // debounced level: true = pressed
    bool     lastRaw;       // last raw sample (pressed = LOW -> we invert)
    bool     edge;          // rising edge captured this poll
    uint32_t lastChangeMs;
  };

  Btn user_[4];
  Btn reset_;

  void initBtn(Btn& b, uint8_t pin) {
    b.pin = pin;
    pinMode(pin, INPUT_PULLUP);
    b.stable = false;
    b.lastRaw = false;
    b.edge = false;
    b.lastChangeMs = 0;
  }

  void pollBtn(Btn& b, uint32_t nowMs) {
    b.edge = false;
    bool raw = (digitalRead(b.pin) == LOW); // active-low
    if (raw != b.lastRaw) {
      b.lastRaw = raw;
      b.lastChangeMs = nowMs;
    } else if ((nowMs - b.lastChangeMs) >= BTN_DEBOUNCE_MS && raw != b.stable) {
      b.stable = raw;
      if (b.stable) b.edge = true; // pressed edge
    }
  }
}

namespace Buttons {

void begin() {
  for (int i = 0; i < 4; i++) initBtn(user_[i], (uint8_t)USER_BUTTON_PINS[i]);
  initBtn(reset_, (uint8_t)PIN_BTN_RESET);
}

void poll() {
  uint32_t now = millis();
  for (int i = 0; i < 4; i++) pollBtn(user_[i], now);
  pollBtn(reset_, now);

  // User buttons are reserved for later -- log their edges for now.
  for (int i = 0; i < 4; i++) {
    if (user_[i].edge) Serial.printf("[btn] user button %d pressed\n", i);
  }
}

bool pressed(uint8_t i)     { return i < 4 && user_[i].stable; }
bool justPressed(uint8_t i) { return i < 4 && user_[i].edge; }
bool resetHeld()            { return reset_.stable; }
bool resetJustPressed()     { return reset_.edge; }

} // namespace Buttons
