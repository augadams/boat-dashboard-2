#pragma once
// ---------------------------------------------------------------------------
// ui_common.h
// Shared drawing context + helpers. Screens now draw DIRECTLY with U8g2, so
// ui.g is a U8G2 reference and Lopaka "U8g2" exports paste in as-is (rename
// their global `u8g2` to `ui.g`, or alias `auto& u8g2 = ui.g;`).
// ---------------------------------------------------------------------------
#include <U8g2lib.h>
#include "system_data.h"
#include "screen_info.h"
#include "rtc_pcf85063.h"
#include "app_logic.h"

// Everything a screen needs to render one frame, bundled together.
struct UiContext {
  U8G2&             g;     // draw here (Lopaka "U8g2" target)
  const SystemData& data;  // mapped telemetry (legacy convenience view)
  const ScreenInfo& info;  // RAW telemetry as received over serial (preferred)
  const RtcTime&    time;  // current RTC time
  const FsmState&   fsm;   // race number, duration timer, etc.
  uint32_t          nowMs; // millis() at frame start
};

namespace Ui {
  const char* stateName(SystemState s);          // "IDLE", "AUTONOMOUS", ...
  void formatClock(const RtcTime& t, char* out9); // "HH:MM:SS" (needs >=9 bytes)
  void formatHM   (const RtcTime& t, char* out6); // "HH:MM"    (needs >=6 bytes)
  void formatDuration(uint32_t ms, char* out9);   // "MM:SS" / "HH:MM:SS"

  // Format an int8 temperature (ScreenInfo convention: -128 = invalid -> "--").
  void tempC(int8_t v, char* out6);
  // Autonomous mission name for selectedMission (0..7); 255/other -> "--".
  const char* raceName(uint8_t mission);

  // Precise ECU-state label for the main screen's state box.
  const char* ecuStateName(ECUState s);

  // "LoRa" / "CAN" / "--" from ScreenInfo ConnectionType (0 none,1 CAN,2 LoRa).
  const char* connLabel(uint8_t connectionType);
  // Draw 4 ascending signal bars; bottom-left at (x,yBottom).
  //   CAN  -> all 4 filled; LoRa -> by strength (0-25:1, 26-50:2, 51-75:3,
  //   76-100:4; 255 invalid -> 0); NONE -> 0.
  void drawConnSignal(U8G2& g, int x, int yBottom, uint8_t connectionType,
                      uint8_t strength);

  // Draw a battery glyph at (x,y) of size w x h, filled in 5 steps from soc:
  //   0-20 ->1, 21-40 ->2, 41-60 ->3, 61-80 ->4, 81-100 ->5 (255/invalid ->0).
  void drawBatteryIcon(U8G2& g, int x, int y, int w, int h, uint8_t soc);

  // Draw the standard battery icon immediately followed by "NN%", left x at
  // (x), text on baseline yBaseline. Uses the currently selected font. Same
  // glyph on every screen so the battery indicator is consistent.
  void drawBatteryPct(U8G2& g, int x, int yBaseline, uint8_t soc);

  // Same as drawBatteryPct but RIGHT-aligned: the "%" ends at rightX and the
  // icon sits to the left of the number.
  void drawBatteryPctRight(U8G2& g, int rightX, int yBaseline, uint8_t soc);

  // Centered text at a given BASELINE row, using a u8g2 font.
  void drawCentered(U8G2& g, int yBaseline, const char* text, const uint8_t* font);

  // Optional minimal STATE (left) + TIME (right) bar for the simple screens
  // that don't carry their own. The full Lopaka screens draw their own header.
  void drawStateTimeBar(UiContext& ui);
}
