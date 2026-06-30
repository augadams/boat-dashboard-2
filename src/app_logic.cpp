// ---------------------------------------------------------------------------
// app_logic.cpp
// Pure implementation of the screen-selection state machine. No Arduino deps.
//
// Two layers stacked on top of each other:
//
//   1. CONNECTION LAYER (ConnLink)
//        CONNECTING --(link alive)--> CONNECTED_SPLASH --(2s)--> ONLINE
//        ONLINE / CONNECTED_SPLASH --(link lost)--> DISCONNECTED_SPLASH
//        DISCONNECTED_SPLASH --(2s)--> CONNECTING
//
//   2. STATE LAYER (only while ONLINE), driven by SystemState:
//        ERROR                              -> error screen
//        HV_OFF/STARTING/IDLE/MANUAL        -> main screen
//        AUTONOMOUS                         -> autonomous sub-FSM (screens 1-4)
//
//   The AUTONOMOUS sub-FSM:
//        enter AUTONOMOUS            -> SYSTEM_CHECK   (screen 1)
//        systemCheckOk              -> RACE_SELECT     (screen 2)
//        race confirmed (1..8)      -> READY_TO_SAIL   (screen 3, starts timer)
//        raceFinished || autoError  -> FINISHED        (screen 4, LATCHED)
//        RESET on screen 4          -> leave autonomous, back to main (manual)
//
//   Latch rule: screen 4 ignores incoming state until RESET is pressed.
//   Abort rule: in sub-states 1-3, if the state leaves AUTONOMOUS, we follow
//   the new state immediately (e.g. AUTONOMOUS -> IDLE shows the main screen).
// ---------------------------------------------------------------------------
#include "app_logic.h"

static ScreenId autoSubToScreen(AutoSubState s) {
  switch (s) {
    case AS_SYSTEM_CHECK:   return SC_AUTO_SYSCHECK;
    case AS_RACE_SELECT:    return SC_AUTO_RACESELECT;
    case AS_READY_TO_SAIL:  return SC_AUTO_READY;
    case AS_FINISHED:       return SC_AUTO_FINISHED;
    default:                return SC_AUTO_SYSCHECK;
  }
}

uint32_t fsmRaceElapsedMs(const FsmState& st, uint32_t nowMs) {
  if (st.raceStartMs == 0) return 0;
  uint32_t end = (st.raceEndMs != 0) ? st.raceEndMs : nowMs;  // freeze when done
  return end - st.raceStartMs;
}

ScreenId fsmUpdate(FsmState& st, const FsmInputs& in, const Timings& t) {
  // ---------------------------------------------------------------------
  // 1) CONNECTION LAYER
  // ---------------------------------------------------------------------
  switch (st.link) {
    case LK_CONNECTING:
      if (in.linkAlive) {
        st.link = LK_CONNECTED_SPLASH;
        st.linkTimerStart = in.nowMs;
      }
      break;

    case LK_CONNECTED_SPLASH:
      if (!in.linkAlive) {
        st.link = LK_DISCONNECTED_SPLASH;
        st.linkTimerStart = in.nowMs;
      } else if (in.nowMs - st.linkTimerStart >= t.connectedSplashMs) {
        st.link = LK_ONLINE;
        st.prevState = ST_UNKNOWN; // force "fresh entry" detection below
      }
      break;

    case LK_ONLINE:
      if (!in.linkAlive) {
        st.link = LK_DISCONNECTED_SPLASH;
        st.linkTimerStart = in.nowMs;
      }
      break;

    case LK_DISCONNECTED_SPLASH:
      if (in.nowMs - st.linkTimerStart >= t.disconnectedSplashMs) {
        st.link = LK_CONNECTING;
        // A dropped link invalidates any autonomous progress.
        st.autoSub = AS_NONE;
        st.raceStartMs = 0;
        st.raceEndMs = 0;
        st.prevState = ST_UNKNOWN;
      }
      break;
  }

  // Splash / searching screens short-circuit the state layer.
  if (st.link == LK_CONNECTING)            return SC_CONNECTING;
  if (st.link == LK_CONNECTED_SPLASH)      return SC_CONNECTED;
  if (st.link == LK_DISCONNECTED_SPLASH)   return SC_DISCONNECTED;

  // ---------------------------------------------------------------------
  // 2) STATE LAYER (LK_ONLINE) -- follows the serial state DIRECTLY.
  //      in.state == ST_ERROR        -> error screen
  //      in.state == ST_AUTONOMOUS   -> the screen for in.autoSub
  //      otherwise                   -> main screen
  //    The only thing tracked locally is the race duration timer, which starts
  //    when "Executing Race" first appears and freezes when "Finished" appears.
  // ---------------------------------------------------------------------
  if (in.state == ST_ERROR) {
    st.autoSub = AS_NONE;
    st.prevState = in.state;
    return SC_ERROR;
  }

  if (in.state == ST_AUTONOMOUS) {
    // start the timer the first tick we see "Executing Race"
    if (in.autoSub == AS_READY_TO_SAIL && st.autoSub != AS_READY_TO_SAIL) {
      st.raceStartMs = in.nowMs;
      st.raceEndMs   = 0;
    }
    // freeze the timer the first tick we see "Finished" (if a race was running)
    if (in.autoSub == AS_FINISHED && st.raceStartMs != 0 && st.raceEndMs == 0) {
      st.raceEndMs = in.nowMs;
    }
    st.autoSub   = in.autoSub;
    st.prevState = in.state;
    // We ARE in autonomous mode, so always show an autonomous screen. If the
    // boat's autonomousState value isn't one we recognize, mapAutoSub gives
    // AS_NONE -> default to the system-check screen rather than dropping to MAIN.
    return autoSubToScreen(in.autoSub);
  }

  // Not autonomous, not error -> main. Clear the autonomous timer.
  st.autoSub     = AS_NONE;
  st.raceStartMs = 0;
  st.raceEndMs   = 0;
  st.prevState   = in.state;
  return SC_MAIN;
}
