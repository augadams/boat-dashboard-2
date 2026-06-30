#pragma once
// ---------------------------------------------------------------------------
// rtc_pcf85063.h
// Tiny driver for the onboard PCF85063 RTC (I2C @ 0x51). Kept self-contained
// so there is no external library dependency to chase. Reads the time the UI
// stamps onto every screen.
// ---------------------------------------------------------------------------
#include <stdint.h>

struct RtcTime {
  uint8_t hour = 0;    // 0..23
  uint8_t minute = 0;  // 0..59
  uint8_t second = 0;  // 0..59
  uint8_t day = 1;     // 1..31
  uint8_t month = 1;   // 1..12
  uint16_t year = 2026;
  bool valid = false;  // false if the read failed or oscillator was stopped
};

namespace RtcPcf85063 {
  bool begin();                       // probe the chip on the I2C bus
  RtcTime now();                      // read current time
  bool set(const RtcTime& t);         // set the clock (call once to seed it)
}
