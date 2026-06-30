// ---------------------------------------------------------------------------
// rtc_pcf85063.cpp
// Minimal PCF85063 driver over Wire. Register map (relevant part):
//   0x00 Control_1   (bit7 EXT_TEST, bit5 STOP, ...)
//   0x04 Seconds     (bit7 = OS oscillator-stop flag; bits6..0 = BCD seconds)
//   0x05 Minutes     (BCD)
//   0x06 Hours       (BCD, 24h mode)
//   0x07 Days        (BCD)
//   0x08 Weekdays
//   0x09 Months      (BCD)
//   0x0A Years        (BCD, 00..99 => 2000..2099)
// ---------------------------------------------------------------------------
#include "rtc_pcf85063.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

namespace {
  constexpr uint8_t REG_CTRL1   = 0x00;
  constexpr uint8_t REG_SECONDS = 0x04;

  inline uint8_t bcd2dec(uint8_t v) { return (uint8_t)((v >> 4) * 10 + (v & 0x0F)); }
  inline uint8_t dec2bcd(uint8_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

  bool writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(PCF85063_ADDR);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission() == 0;
  }
}

namespace RtcPcf85063 {

bool begin() {
  if (!Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL)) return false; // bus failed to init
  Wire.setClock(100000);
  Wire.beginTransmission(PCF85063_ADDR);
  if (Wire.endTransmission() != 0) return false; // chip not ACKing
  // Make sure the clock is running (STOP bit cleared).
  return writeReg(REG_CTRL1, 0x00);
}

RtcTime now() {
  RtcTime t;
  Wire.beginTransmission(PCF85063_ADDR);
  Wire.write(REG_SECONDS);
  if (Wire.endTransmission(false) != 0) return t; // keep valid=false

  const uint8_t n = 7; // seconds..years
  if (Wire.requestFrom((int)PCF85063_ADDR, (int)n) != n) return t;

  uint8_t raw[7];
  for (uint8_t i = 0; i < n; i++) raw[i] = Wire.read();

  // Oscillator-stop flag in seconds register bit7 => time not trustworthy.
  if (raw[0] & 0x80) return t;

  t.second = bcd2dec(raw[0] & 0x7F);
  t.minute = bcd2dec(raw[1] & 0x7F);
  t.hour   = bcd2dec(raw[2] & 0x3F);
  t.day    = bcd2dec(raw[3] & 0x3F);
  // raw[4] = weekday (unused)
  t.month  = bcd2dec(raw[5] & 0x1F);
  t.year   = 2000 + bcd2dec(raw[6]);
  t.valid  = true;
  return t;
}

bool set(const RtcTime& t) {
  Wire.beginTransmission(PCF85063_ADDR);
  Wire.write(REG_SECONDS);
  Wire.write(dec2bcd(t.second) & 0x7F); // clear OS flag
  Wire.write(dec2bcd(t.minute));
  Wire.write(dec2bcd(t.hour));
  Wire.write(dec2bcd(t.day));
  Wire.write(0x00);                     // weekday
  Wire.write(dec2bcd(t.month));
  Wire.write(dec2bcd((uint8_t)(t.year % 100)));
  return Wire.endTransmission() == 0;
}

} // namespace RtcPcf85063
