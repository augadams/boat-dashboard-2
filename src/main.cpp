// ---------------------------------------------------------------------------
// main.cpp  -- Boat dashboard entry point.
//
//   1. init hardware: display, RTC, data UART, buttons
//   2. every loop: receive ScreenInfo -> map to FSM inputs -> pick screen
//   3. draw the chosen screen with U8g2 and flush to the ST7305
//
// Telemetry arrives from the boat's ESP over a UART as a packed ScreenInfo
// struct (0xAA 0x55 header + struct + CRC16) -- see screen_info.{h,cpp}. The
// raw struct is handed to every screen via UiContext.info; a small adapter
// also fills the legacy SystemData view (UiContext.data) and the FSM inputs.
// ---------------------------------------------------------------------------
#include <Arduino.h>
#include "config.h"
#include "app_logic.h"
#include "system_data.h"
#include "screen_info.h"
#include "display_manager.h"
#include "rtc_pcf85063.h"
#include "buttons.h"
#include "audio.h"
#include "ui_common.h"
#include "screens.h"

static FsmState   gFsm;
static SystemData gData;                 // legacy mapped view (UiContext.data)
static ScreenInfo gInfo;                 // latest raw telemetry (UiContext.info)
static uint32_t   gLastInfoMs = 0;       // millis() of last valid packet
static bool       gRtcOk = false;        // true only if the RTC ACKed at boot

// Dedicated hardware UART for the telemetry link (USB CDC stays for logs).
static HardwareSerial DataSerial(DATA_UART_NUM);

// ---- adapters: ScreenInfo -> legacy SystemState / SystemData ---------------
static SystemState mapEcuState(ECUState s) {
  switch (s) {
    case ECUState::ECU_STATE_HV_OFF:      return ST_HV_OFF;
    case ECUState::ECU_STATE_PRECHARGING: return ST_STARTING;
    case ECUState::ECU_STATE_PRECHARGED:  return ST_STARTING;
    case ECUState::ECU_STATE_RTS_IDLE:    return ST_IDLE;
    case ECUState::ECU_STATE_RTS:         return ST_MANUAL;   // AMS off -> MANUAL
    case ECUState::ECU_STATE_ERROR:       return ST_ERROR;
    default:                              return ST_UNKNOWN;
  }
}

static void applyScreenInfo(SystemData& d, const ScreenInfo& s) {
  const bool amsOn  = (s.autonomousState != AutonomousState::AUT_STATE_AMS_OFF);
  const bool autErr = (s.autonomousState == AutonomousState::AUT_STATE_ERROR);
  // ERROR (ECU fault OR autonomous fault) wins; otherwise AMS-on routes to the
  // autonomous screens, and with AMS off the ECU state drives the main screen.
  if (s.ecuState == ECUState::ECU_STATE_ERROR || autErr) d.state = ST_ERROR;
  else if (amsOn)                                        d.state = ST_AUTONOMOUS;
  else                                                   d.state = mapEcuState(s.ecuState);

  d.battPercent = (s.soc == 255) ? 0 : s.soc;
  d.voltage     = s.batteryVoltage * 0.1f;   // 0.1 V units
  // batteryCurrent == -10000 (i.e. -1000.0 A) is the boat's ERROR sentinel; the
  // screens render it as "ERR". Otherwise it is plain 0.1 A units.
  d.current     = s.batteryCurrent * 0.1f;
  d.power       = d.voltage * d.current;      // W (screens convert to kW)
  d.tMotor      = (s.motorTemp      == -128) ? 0 : s.motorTemp;
  d.tBattery    = (s.hvBatteryTemp  == -128) ? 0 : s.hvBatteryTemp;
  d.tEsc        = (s.controllerTemp == -128) ? 0 : s.controllerTemp;

  d.raceNumber    = s.selectedMission;        // 0-7, 255 = none
  d.raceSelected  = (s.autonomousState == AutonomousState::AUT_STATE_EXECUTING_MISSION);
  d.systemCheckOk = (s.autonomousState == AutonomousState::AUT_STATE_WAITING_FOR_MISSION) ||
                    (s.autonomousState == AutonomousState::AUT_STATE_EXECUTING_MISSION)  ||
                    (s.autonomousState == AutonomousState::AUT_STATE_MISSION_FINISHED);
  d.raceFinished  = (s.autonomousState == AutonomousState::AUT_STATE_MISSION_FINISHED);
  d.autoError     = (s.autonomousState == AutonomousState::AUT_STATE_ERROR);
}

// Map the serial autonomousState DIRECTLY to its dashboard screen.
static AutoSubState mapAutoSub(AutonomousState a) {
  switch (a) {
    case AutonomousState::AUT_STATE_CHECKING_SYSTEMS:    return AS_SYSTEM_CHECK;
    case AutonomousState::AUT_STATE_WAITING_FOR_MISSION: return AS_RACE_SELECT;
    case AutonomousState::AUT_STATE_EXECUTING_MISSION:   return AS_READY_TO_SAIL;
    case AutonomousState::AUT_STATE_MISSION_FINISHED:    return AS_FINISHED;
    default:                                             return AS_NONE; // AMS_OFF / ERROR
  }
}

// ---- debug: dump a received ScreenInfo to the USB serial log ---------------
static const char* autName(AutonomousState a) {
  switch (a) {
    case AutonomousState::AUT_STATE_AMS_OFF:            return "AMS_OFF";
    case AutonomousState::AUT_STATE_CHECKING_SYSTEMS:   return "CHECKING";
    case AutonomousState::AUT_STATE_WAITING_FOR_MISSION:return "WAITING";
    case AutonomousState::AUT_STATE_EXECUTING_MISSION:  return "EXECUTING";
    case AutonomousState::AUT_STATE_MISSION_FINISHED:   return "FINISHED";
    default:                                            return "ERROR";
  }
}

static void printScreenInfo(const ScreenInfo& s) {
  Serial.println(F("---- ScreenInfo ----"));
  const uint8_t* raw = screen_info_last_frame();
  Serial.printf("raw[%d]: ", SCREEN_INFO_WIRE_SIZE);
  for (int i = 0; i < SCREEN_INFO_WIRE_SIZE; i++) Serial.printf("%02X ", raw[i]);
  Serial.println();
  Serial.printf("temps C : ecu=%d hv=%d front=%d motor=%d ctrl=%d hvBatt=%d "
                "servo=%d lvBatt=%d dash=%d gen1=%d gen2=%d mahi=%d\n",
                s.ecuTemp, s.hvTemp, s.frontTemp, s.motorTemp, s.controllerTemp,
                s.hvBatteryTemp, s.servoTemp, s.lvBatteryTemp, s.dashboardTemp,
                s.general1Temp, s.general2Temp, s.mahiTemp);
  Serial.printf("humid %% : ecu=%u hv=%u front=%u\n",
                (unsigned)s.ecuHumidity, (unsigned)s.hvHumidity,
                (unsigned)s.frontHumidity);
  Serial.printf("battery : soc=%u%%  V=%.1f (raw %u)  A=%.1f (raw %d%s)\n",
                (unsigned)s.soc, s.batteryVoltage * 0.1f,
                (unsigned)s.batteryVoltage, s.batteryCurrent * 0.1f,
                (int)s.batteryCurrent,
                (s.batteryCurrent == -10000) ? " ERROR" : "");
  Serial.printf("control : rpm=%d  rudder=%d deg\n",
                (int)s.rpm, (int)s.rudderAngle);
  Serial.printf("general : sdcReady=%d  errorFlags=0x%08X  ecuState=%u (%s)\n",
                (int)s.sdcReady, (unsigned)s.errorFlags,
                (unsigned)s.ecuState, Ui::ecuStateName(s.ecuState));
  Serial.printf("auto    : state=%u (%s)  mission=%u\n",
                (unsigned)s.autonomousState, autName(s.autonomousState),
                (unsigned)s.selectedMission);
  Serial.printf("conn    : type=%u (%s)  signal=%u%%\n",
                (unsigned)s.connectionType,
                Ui::connLabel((uint8_t)s.connectionType),
                (unsigned)s.connectionSignalStrength);
}

// Map a ScreenId to its render function and draw it.
static void drawScreen(ScreenId id, UiContext& ui) {
  switch (id) {
    case SC_CONNECTING:      renderConnecting(ui);      break;
    case SC_CONNECTED:       renderConnected(ui);       break;
    case SC_DISCONNECTED:    renderDisconnected(ui);    break;
    case SC_MAIN:            renderMain(ui);            break;
    case SC_ERROR:           renderError(ui);           break;
    case SC_AUTO_SYSCHECK:   renderAutoSystemCheck(ui); break;
    case SC_AUTO_RACESELECT: renderAutoRaceSelect(ui);  break;
    case SC_AUTO_READY:      renderAutoReadyToSail(ui); break;
    case SC_AUTO_FINISHED:   renderAutoFinished(ui);    break;
  }
}

void setup() {
  Serial.begin(115200);          // USB CDC: debug logs
  // Don't let Serial.print block the loop when no monitor is attached: with the
  // native USB CDC, writes otherwise wait for the host to drain the buffer,
  // which stalls telemetry/display updates. 0 ms timeout = drop instead of wait.
  Serial.setTxTimeoutMs(0);
  delay(200);
  Serial.println("\n[boot] boat dashboard");

  if (!Display.begin()) Serial.println("[err] display init failed");
  gRtcOk = RtcPcf85063::begin();
  if (!gRtcOk) Serial.println("[warn] RTC not found - clock disabled, time will show --:--");

  // Telemetry UART from the boat ESP (verify PIN_DATA_RX/TX in config.h).
  DataSerial.begin(SCREEN_UART_SPEED, SERIAL_8N1, PIN_DATA_RX, PIN_DATA_TX);
  screen_info_init(DataSerial);

  Buttons::begin();
  Audio::begin();
}

void loop() {
  const uint32_t now = millis();

  // --- 1. Inputs --------------------------------------------------------
#if DATA_RX_SCAN
  // Auto-find the RX pin: listen on each candidate GPIO ~1s and report byte
  // counts. Whichever GPIO shows a nonzero count is wired to the boat's TX.
  // Set PIN_DATA_RX to that pin and turn DATA_RX_SCAN back to 0.
  static const int kRx[] = {18, 17, 16, 15, 13, 14, 21, 38, 39, 42, 9, 10, 8, 3};
  static const int kRxN = sizeof(kRx) / sizeof(kRx[0]);
  static int      rxIdx = -1;
  static uint32_t rxSwitch = 0;
  static uint32_t rxCount = 0;
  if (rxIdx < 0 || now - rxSwitch >= 1000) {
    if (rxIdx >= 0)
      Serial.printf("[rxscan] GPIO%-2d saw %lu bytes%s\n", kRx[rxIdx],
                    (unsigned long)rxCount, rxCount ? "  <== THIS ONE" : "");
    rxIdx = (rxIdx + 1) % kRxN;
    DataSerial.end();
    DataSerial.begin(SCREEN_UART_SPEED, SERIAL_8N1, kRx[rxIdx], -1);
    rxCount = 0;
    rxSwitch = now;
    Serial.printf("[rxscan] listening on GPIO%d ...\n", kRx[rxIdx]);
  }
  while (DataSerial.available()) { DataSerial.read(); rxCount++; }
#elif DATA_RAW_SNIFF
  // Raw link debug: print every byte arriving on the data UART as hex.
  while (DataSerial.available()) Serial.printf("%02X ", (uint8_t)DataSerial.read());
#else
  ScreenInfo pkt;
  if (screen_info_receive(&pkt)) {       // CRC-valid packet?
    gInfo = pkt;
    gLastInfoMs = now;
    printScreenInfo(pkt);                // dump decoded telemetry to USB serial
  }
#endif
  applyScreenInfo(gData, gInfo);
  Buttons::poll();
  Audio::loop();

  // --- heartbeat: prove we're alive + show whether data is arriving --------
  static uint32_t lastHb = 0;
  if (now - lastHb >= 1000) {
    lastHb = now;
    uint32_t bs = 0, ok = 0, fa = 0;
    screen_info_stats(&bs, &ok, &fa);
    Serial.printf("[hb] up=%lus bytesRX=%lu framesOK=%lu crcFail=%lu waiting=%d\n",
                  (unsigned long)(now / 1000), (unsigned long)bs,
                  (unsigned long)ok, (unsigned long)fa, (int)DataSerial.available());
  }
  RtcTime t;                       // default valid=false -> UI shows "--:--"
  if (gRtcOk) t = RtcPcf85063::now();  // only touch I2C if the chip ACKed at boot

  // "Connected" = recent CRC-valid packet AND the boat reports an actual link
  // (LoRa or CAN). connectionType NONE -> stay on the connecting screen.
  const bool pktRecent =
      gLastInfoMs != 0 && (now - gLastInfoMs) <= UI_TIMINGS.connTimeoutMs;
  const bool linkAlive =
      pktRecent && (gInfo.connectionType != ConnectionType::CONNECTION_NONE);

  FsmInputs in;
  in.state      = gData.state;
  in.autoSub    = mapAutoSub(gInfo.autonomousState);   // follow serial directly
  in.raceNumber = gData.raceNumber;
  in.resetEdge  = Buttons::resetJustPressed();
  in.linkAlive  = linkAlive;
  in.nowMs      = now;

  // --- 2. Decide --------------------------------------------------------
  ScreenId screen = fsmUpdate(gFsm, in, UI_TIMINGS);

  // GPIO0: while held, show the ERROR screen -- but ONLY when the boat is in
  // HV OFF, IDLE, or MANUAL, and the main screen is the one showing. Releasing
  // the button returns to the normal screen.
  const bool errStateOk = (gData.state == ST_HV_OFF ||
                           gData.state == ST_IDLE   ||
                           gData.state == ST_MANUAL);
  if (screen == SC_MAIN && errStateOk && Buttons::pressed(0)) {
    screen = SC_ERROR;
  }

  // GPIO1/2/3: play 1.wav / 2.wav / 3.wav from the SD card on each press.
  if (Buttons::justPressed(1)) Audio::play("/1.wav");
  if (Buttons::justPressed(2)) Audio::play("/2.wav");
  if (Buttons::justPressed(3)) Audio::play("/3.wav");

  // --- 3. Render (rate-limited; the RLCD likes a steady, modest refresh) -
  static uint32_t lastDraw = 0;
  static ScreenId lastScreen = (ScreenId)0xFF;
  if (screen != lastScreen || (now - lastDraw) >= UI_REFRESH_MS) {
    lastDraw = now;
    lastScreen = screen;

    Display.clear();
    UiContext ui{ Display.g(), gData, gInfo, t, gFsm, now };
    drawScreen(screen, ui);   // each screen draws its full design
    Display.flush();
  }
}
