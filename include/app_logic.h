#pragma once
// ---------------------------------------------------------------------------
// app_logic.h
// The brain of the dashboard: a pure state machine that decides WHICH screen
// to show, given the current inputs. No Arduino, no display, no globals --
// just data in, ScreenId out. This is what gets unit-tested on the host.
// ---------------------------------------------------------------------------
#include <stdint.h>
#include "app_state.h"

// Snapshot of everything the FSM needs for one update tick. The screen now
// follows the serial state DIRECTLY: `state` picks main/error/autonomous, and
// `autoSub` (also straight from the serial autonomousState) picks the
// autonomous screen. No local sequencing or latching.
struct FsmInputs {
  SystemState  state      = ST_UNKNOWN; // top-level state from serial
  AutoSubState autoSub    = AS_NONE;    // autonomous sub-state from serial
  uint8_t      raceNumber = 0;          // serial: selected mission 0..7
  bool         resetEdge  = false;      // local RESET button just pressed
  bool         linkAlive  = false;      // a valid frame within the timeout
  uint32_t     nowMs      = 0;          // millis()
};

// Persistent FSM state. Create one of these and keep it for the program's life.
struct FsmState {
  ConnLink     link           = LK_CONNECTING;
  uint32_t     linkTimerStart = 0;
  SystemState  prevState      = ST_UNKNOWN;
  AutoSubState autoSub        = AS_NONE;  // mirrors the serial autonomousState
  uint32_t     raceStartMs    = 0;        // "Executing Race" timer start
  uint32_t     raceEndMs      = 0;        // frozen at "Finished" (0 = running)
};

// Advance the machine by one tick and return the screen to render.
// `t` carries the tunable timings (splash durations, link timeout).
ScreenId fsmUpdate(FsmState& st, const FsmInputs& in, const Timings& t);

// Convenience: elapsed race duration in ms (0 if a race is not running).
uint32_t fsmRaceElapsedMs(const FsmState& st, uint32_t nowMs);
