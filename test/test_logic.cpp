// ---------------------------------------------------------------------------
// test/test_logic.cpp
// Host-side test for the pure screen-selection FSM. Builds with plain g++:
//   c++ -std=c++17 -I include src/app_logic.cpp test/test_logic.cpp -o /tmp/t && /tmp/t
//
// The dashboard now follows the serial state DIRECTLY: `state` chooses
// main/error/autonomous and `autoSub` (straight from the serial
// autonomousState) chooses the autonomous screen. No local sequencing/latch.
// ---------------------------------------------------------------------------
#include "app_logic.h"
#include <cstdio>

static int failures = 0;
static const char* scName(ScreenId s) {
  switch (s) {
    case SC_CONNECTING:      return "CONNECTING";
    case SC_CONNECTED:       return "CONNECTED";
    case SC_DISCONNECTED:    return "DISCONNECTED";
    case SC_MAIN:            return "MAIN";
    case SC_ERROR:           return "ERROR";
    case SC_AUTO_SYSCHECK:   return "AUTO1_SYSCHECK";
    case SC_AUTO_RACESELECT: return "AUTO2_RACESELECT";
    case SC_AUTO_READY:      return "AUTO3_READY";
    case SC_AUTO_FINISHED:   return "AUTO4_FINISHED";
  }
  return "?";
}

#define EXPECT(got, want, label)                                              \
  do {                                                                        \
    ScreenId g = (got);                                                       \
    if (g != (want)) {                                                        \
      printf("  FAIL %-30s got %s, want %s\n", label, scName(g), scName(want));\
      failures++;                                                             \
    } else { printf("  ok   %-30s %s\n", label, scName(g)); }                 \
  } while (0)

#define CHECK(cond, label)                                                    \
  do { if (!(cond)) { printf("  FAIL %s\n", label); failures++; }             \
       else { printf("  ok   %s\n", label); } } while (0)

static FsmInputs mk(SystemState s, uint32_t now, bool alive = true) {
  FsmInputs in; in.state = s; in.nowMs = now; in.linkAlive = alive; return in;
}
static FsmInputs mkA(AutoSubState sub, uint32_t now, bool alive = true) {
  FsmInputs in; in.state = ST_AUTONOMOUS; in.autoSub = sub; in.nowMs = now;
  in.linkAlive = alive; return in;
}

int main() {
  Timings t; // 2000 / 2000 / 1000 defaults

  printf("A: connect handshake\n");
  {
    FsmState st;
    EXPECT(fsmUpdate(st, mk(ST_UNKNOWN, 0, false), t), SC_CONNECTING, "powered, no link");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 100, true), t),   SC_CONNECTED,  "first frame -> splash");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 1900, true), t),  SC_CONNECTED,  "splash <2s");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 2100, true), t),  SC_MAIN,       "splash done -> main");
  }

  printf("B: main screen states\n");
  {
    FsmState st; st.link = LK_ONLINE; st.prevState = ST_UNKNOWN;
    EXPECT(fsmUpdate(st, mk(ST_HV_OFF, 10), t),   SC_MAIN, "HV_OFF -> main");
    EXPECT(fsmUpdate(st, mk(ST_STARTING, 20), t), SC_MAIN, "STARTING -> main");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 30), t),     SC_MAIN, "IDLE -> main");
    EXPECT(fsmUpdate(st, mk(ST_MANUAL, 40), t),   SC_MAIN, "MANUAL -> main");
  }

  printf("C: error follows serial\n");
  {
    FsmState st; st.link = LK_ONLINE; st.prevState = ST_UNKNOWN;
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 10), t),  SC_MAIN,  "idle");
    EXPECT(fsmUpdate(st, mk(ST_ERROR, 20), t), SC_ERROR, "error -> error screen");
    EXPECT(fsmUpdate(st, mk(ST_ERROR, 30), t), SC_ERROR, "error persists");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 40), t),  SC_MAIN,  "cleared -> main");
  }

  printf("D: autonomous follows serial + race timer\n");
  {
    FsmState st; st.link = LK_ONLINE; st.prevState = ST_MANUAL;
    EXPECT(fsmUpdate(st, mkA(AS_SYSTEM_CHECK, 100), t),  SC_AUTO_SYSCHECK,   "checking");
    EXPECT(fsmUpdate(st, mkA(AS_RACE_SELECT, 150), t),   SC_AUTO_RACESELECT, "waiting");
    EXPECT(fsmUpdate(st, mkA(AS_READY_TO_SAIL, 300), t), SC_AUTO_READY,      "executing race");
    CHECK(st.raceStartMs == 300, "timer started at 300");
    EXPECT(fsmUpdate(st, mkA(AS_READY_TO_SAIL, 5300), t), SC_AUTO_READY,     "still executing");
    CHECK(fsmRaceElapsedMs(st, 5300) == 5000, "elapsed 5000 while running");
    EXPECT(fsmUpdate(st, mkA(AS_FINISHED, 6000), t), SC_AUTO_FINISHED,       "finished");
    CHECK(st.raceEndMs == 6000, "timer frozen at 6000");
    EXPECT(fsmUpdate(st, mkA(AS_FINISHED, 9000), t), SC_AUTO_FINISHED,       "still finished");
    CHECK(fsmRaceElapsedMs(st, 9000) == 5700, "elapsed frozen at 5700");
    EXPECT(fsmUpdate(st, mk(ST_MANUAL, 9100), t), SC_MAIN, "AMS off -> main (no latch)");
    CHECK(fsmRaceElapsedMs(st, 9200) == 0, "timer cleared off autonomous");
  }

  printf("E: direct jump straight to executing\n");
  {
    FsmState st; st.link = LK_ONLINE; st.prevState = ST_MANUAL;
    EXPECT(fsmUpdate(st, mkA(AS_READY_TO_SAIL, 10), t), SC_AUTO_READY, "jump -> executing race");
    CHECK(st.raceStartMs == 10, "timer started on jump");
  }

  printf("F: autonomous fault -> error screen\n");
  {
    FsmState st; st.link = LK_ONLINE; st.prevState = ST_MANUAL;
    EXPECT(fsmUpdate(st, mkA(AS_SYSTEM_CHECK, 10), t), SC_AUTO_SYSCHECK, "enter autonomous");
    // an autonomous fault is surfaced by the caller as ST_ERROR
    EXPECT(fsmUpdate(st, mk(ST_ERROR, 20), t), SC_ERROR, "fault -> error screen");
  }

  printf("G: abort by state change\n");
  {
    FsmState st; st.link = LK_ONLINE; st.prevState = ST_MANUAL;
    EXPECT(fsmUpdate(st, mkA(AS_RACE_SELECT, 10), t), SC_AUTO_RACESELECT, "race select");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 20), t), SC_MAIN, "AUTONOMOUS->IDLE shows main");
    EXPECT(fsmUpdate(st, mkA(AS_SYSTEM_CHECK, 30), t), SC_AUTO_SYSCHECK, "re-enter -> sys check");
  }

  printf("H: link loss + recovery\n");
  {
    FsmState st; st.link = LK_ONLINE; st.prevState = ST_UNKNOWN;
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 100, true), t),  SC_MAIN,         "online");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 200, false), t), SC_DISCONNECTED, "link lost");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 1900, false), t),SC_DISCONNECTED, "splash <2s");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 2300, false), t),SC_CONNECTING,   "splash done -> connecting");
    EXPECT(fsmUpdate(st, mk(ST_IDLE, 2400, true), t), SC_CONNECTED,    "reconnect -> splash");
  }

  printf("\n%s (%d failure%s)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED",
         failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
