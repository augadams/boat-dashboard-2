#pragma once
// ---------------------------------------------------------------------------
// system_data.h
// The decoded contents of one incoming serial frame. Everything the UI needs
// to draw lives here. serial_link.cpp fills this in; the screens read from it.
//
// This struct is pure (no Arduino includes) so it can also be used by the
// host test harness.
// ---------------------------------------------------------------------------
#include <stdint.h>
#include "app_state.h"

struct SystemData {
  // --- Top-level machine state (drives which screen we show) ---
  SystemState state = ST_HV_OFF;

  // --- Telemetry shown on the main / ready-to-sail screens ---
  uint8_t  battPercent = 0;     // 0..100
  float    voltage     = 0.0f;  // pack voltage   [V]
  float    current     = 0.0f;  // pack current   [A]
  float    power       = 0.0f;  // power          [W]
  float    tMotor      = 0.0f;  // motor temp     [degC]
  float    tBattery    = 0.0f;  // battery temp   [degC]
  float    tEsc        = 0.0f;  // ESC/controller temp [degC]

  // --- Autonomous race info ---
  uint8_t  raceNumber   = 0;    // selected race 1..8 (0 = none)
  bool     raceSelected = false;// race selector has confirmed a choice

  // --- Autonomous signal flags (rising edges drive the sub-state machine) ---
  bool systemCheckOk = false;   // system check passed  -> go to race select
  bool raceFinished  = false;   // race finished        -> go to finished
  bool autoError     = false;   // autonomous error     -> go to finished

  // --- Link bookkeeping (set by serial_link, not from the wire) ---
  bool     freshFrame = false;  // a valid frame was parsed this poll
};
