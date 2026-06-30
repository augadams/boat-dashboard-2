#pragma once
// ---------------------------------------------------------------------------
// app_state.h
// Pure type definitions shared by the firmware AND the host-side unit test.
// IMPORTANT: keep this file free of any Arduino / hardware includes so the
// state-machine logic can be compiled and tested on your Mac with plain g++.
// ---------------------------------------------------------------------------
#include <stdint.h>

// The 6 top-level machine states. These come from the serial message.
// ST_UNKNOWN is an internal sentinel (never sent over the wire).
enum SystemState : uint8_t {
  ST_HV_OFF = 0,
  ST_STARTING,
  ST_IDLE,
  ST_MANUAL,
  ST_AUTONOMOUS,
  ST_ERROR,
  ST_UNKNOWN
};

// The 4 AUTONOMOUS sub-states (+ NONE when we are not in autonomous mode).
// These are tracked LOCALLY on the dashboard, advanced by serial signals and
// the local RESET button.
enum AutoSubState : uint8_t {
  AS_NONE = 0,
  AS_SYSTEM_CHECK,   // autonomous screen 1
  AS_RACE_SELECT,    // autonomous screen 2
  AS_READY_TO_SAIL,  // autonomous screen 3
  AS_FINISHED        // autonomous screen 4
};

// Connection link layer. Sits ABOVE the system state and decides whether we
// show a connection splash or the real, state-driven UI.
enum ConnLink : uint8_t {
  LK_CONNECTING = 0,        // powered, looking for a connection
  LK_CONNECTED_SPLASH,      // connection just established, hold 2 s
  LK_ONLINE,                // live, show the state-driven screen
  LK_DISCONNECTED_SPLASH    // connection lost, hold 2 s, then back to CONNECTING
};

// Every concrete screen the UI can show.
enum ScreenId : uint8_t {
  SC_CONNECTING = 0,
  SC_CONNECTED,
  SC_DISCONNECTED,
  SC_MAIN,
  SC_ERROR,
  SC_AUTO_SYSCHECK,    // autonomous 1
  SC_AUTO_RACESELECT,  // autonomous 2
  SC_AUTO_READY,       // autonomous 3
  SC_AUTO_FINISHED     // autonomous 4
};

// Tunable timings (ms). Defaults match the spec (2 s splashes).
struct Timings {
  uint32_t connectedSplashMs    = 2000;  // CONNECTED screen hold time
  uint32_t disconnectedSplashMs = 2000;  // DISCONNECTED screen hold time
  uint32_t connTimeoutMs        = 1000;  // no valid frame for this long => link down
};
