#ifndef SCREEN_INFO_STRUCT_H
#define SCREEN_INFO_STRUCT_H

#include <Arduino.h>
#include <HardwareSerial.h>

#define SCREEN_UART_SPEED 38400

// The boat transmits a FIXED-size payload. Its struct does NOT pack to the same
// size as a naive 1-byte-enum layout: connectionType is a 4-byte enum (+3) and
// mahiTemp adds one byte, so the wire payload is 36 bytes. The framer must use
// this exact length (NOT a guess) or the CRC never lines up.
#define SCREEN_INFO_WIRE_SIZE 36

// NOTE: enums are declared BEFORE the struct (the boat's original header had
// them after, which does not compile in C++). Struct member order is byte-for
// -byte identical to the boat firmware, so the wire layout is unchanged.

// NOTE: connectionType is a 4-BYTE enum on the boat (its ConnectionType has no
// 1-byte underlying type), which is why the wire payload is 35 bytes, not 32.
// Matching that here makes the struct pack to 35 and every field line up.
enum class ConnectionType : uint32_t {
    CONNECTION_NONE = 0,
    CONNECTION_CAN  = 1,
    CONNECTION_LORA = 2
};

enum class ErrorFlags : uint32_t {
    AUT_ERROR_GNSS   = 1 << 0,
    AUT_ERROR_CAMERA = 1 << 1,
    AUT_ERROR_OTHER  = 1 << 2,
    ERROR_ECU_STATE  = 1 << 8,
    ERROR_BATTERY    = 1 << 9,
    ERROR_MOTOR      = 1 << 10,
    ERROR_SERVO      = 1 << 11,
    ERROR_SDC        = 1 << 12,
    ERROR_JOYSTICK   = 1 << 13,
    ERROR_TEMPERATURE= 1 << 14,
    ERROR_OTHER      = 1 << 15,
};

enum class ECUState : uint8_t {
    ECU_STATE_HV_OFF      = 0,
    ECU_STATE_PRECHARGING = 1,
    ECU_STATE_PRECHARGED  = 2,
    ECU_STATE_RTS_IDLE    = 3,   // operational - idle/standby
    ECU_STATE_RTS         = 4,   // operational - MANUAL or AUTONOMOUS (AMS on)
    ECU_STATE_ERROR       = 255,
};

enum class AutonomousState : uint8_t {
    AUT_STATE_AMS_OFF           = 0,
    AUT_STATE_CHECKING_SYSTEMS  = 1,
    AUT_STATE_WAITING_FOR_MISSION = 2,
    AUT_STATE_EXECUTING_MISSION = 3,
    AUT_STATE_MISSION_FINISHED  = 4,
    AUT_STATE_ERROR             = 255,
};

typedef struct __attribute__((packed)) {
    // temperatures (°C, -128 = invalid) and humidity (%, 255 = invalid)
    int8_t ecuTemp = -128;
    int8_t hvTemp = -128;
    int8_t frontTemp = -128;
    int8_t motorTemp = -128;
    int8_t controllerTemp = -128;
    int8_t hvBatteryTemp = -128;
    int8_t servoTemp = -128;
    int8_t lvBatteryTemp = -128;
    int8_t dashboardTemp = -128;
    int8_t general1Temp = -128;
    int8_t general2Temp = -128;
    int8_t mahiTemp = -128;             // NEW: between general2Temp and ecuHumidity
    uint8_t ecuHumidity = 255;
    uint8_t hvHumidity = 255;
    uint8_t frontHumidity = 255;

    // battery
    uint8_t soc = 255;                  // 0-100%, 255 = invalid
    unsigned short batteryVoltage = 0;  // 0.1 V, 0 = invalid
    short batteryCurrent = 0;           // 0.1 A, 0 = invalid

    // control
    signed short rpm = 0;
    int8_t rudderAngle = 0;             // degrees

    // general
    bool sdcReady = false;
    unsigned int errorFlags = 0;
    ECUState ecuState = ECUState::ECU_STATE_HV_OFF;

    // autonomous
    AutonomousState autonomousState = AutonomousState::AUT_STATE_AMS_OFF;
    uint8_t selectedMission = 0;        // 0-7, 255 = none

    // connection
    ConnectionType connectionType = ConnectionType::CONNECTION_NONE;
    uint8_t connectionSignalStrength = 255; // 0-100%, 255 = invalid
} ScreenInfo;

void screen_info_init(HardwareSerial &serial);
void screen_info_send(const ScreenInfo *packet);
bool screen_info_receive(ScreenInfo *out);

// Debug: pointer to the last CRC-valid raw frame (SCREEN_INFO_WIRE_SIZE bytes).
const uint8_t *screen_info_last_frame();

// Debug: link counters (bytes pulled off UART, CRC-OK frames, CRC-fail frames).
void screen_info_stats(uint32_t *bytes, uint32_t *ok, uint32_t *fail);

#endif
