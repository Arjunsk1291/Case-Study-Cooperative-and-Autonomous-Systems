// =============================================================================================
//  [v28a 14.12.2026] = 27E + I->K fixes (RouteMission.h V28_*: rail exit, US pane guard, K drift line-up, pole side margin) + IMU re-begin (ImuManager V28_IMU_REINIT) + /setup gyro warning. All pages say v28.
//  [27E 13.12.2026] = 27D + Open Sea Snow mode (SnowKF.h, V27E_SNOW): web "Driving mode: Normal / Snow" (NVS); Normal = exactly 27D.
//  cas_box_mission v20 (2026-11-29, A8 integration: Block I pole any side without distance gates (A1_POLE/a1Pole), H wall reverse park without H pole (v20HPark), IMU/LiDAR safety guards (sg, stip; us45 off), 3 taps in 1.5 s + tap spike log v7 (TAP_WINDOW_MS), start search 6 m (SO_WALL6) + v17A turn fix (V17A_FIX), T3 long pieces (T3_LONG, T3_FWD 1.5), D1 RoverLink + minimal page (CAS_FULL_DASH 0); avoidance unchanged from v19). Was v19 (2026-11-29: no ask at pole, pole avoidance, K glass detector, park, 3-tap start). Was v18 (2026-11-29: start after Finish, box pitch sign, pole while driving, sweep route to K wall, park at H). Was v17 (2026-11-28: box 10, I->K->H landmark route + park at H, T1/start fixes, turn fixes). Was v16 (2026-11-19: smooth car-like turn - all wheels drive, long forward arc, real reverse, 0.6 s standstill, longest-wall start; was v15: 2026-11-19: ONE version, car-like turns only, start-area escape, I->K->H; built from v14.3: 2026-11-19: gentle turn, ultrasound + corner guard, gzip page; 2026-11-18: v13 + Ghanshyam v12.4-v12.7 + v14 turns; NOT flashed, NOT tested). Was: v13 (2026-11-16, built on the user's v12.3) - AUTONOMOUS mission B -> right turn -> open sea -> leg 3 -> T3 -> leg 4 to the KARL glass (Block I), then a
//  prompt to drive MANUALLY to H with the log still recording (2026-11-10). Box ESP32 ("ESP32 Dev Module", partition Default). NO camera.
// =============================================================================================
//  Phone: Wi-Fi CAS-Box-<NN> / CASbox<NN> -> http://192.168.<10+NN>.1  (box 10: CAS-Box-10 / CASbox10 -> 192.168.20.1)
//  Kept from the tested programs: gentle ramps for every command (GentleDrive), pivots only at 0.50,
//  steady 10 Hz rover link with 3 decimals, ultrasonic pings 50 ms apart, checked IMU reads, measured
// [Kethan] trim + Kethan's heading hold + failsafe (DriveStraight). Turns: per-wheel ramps (GentleDrive turn mode).
//  Stop rules of the starter program kept: page heartbeat, RoverLink deadman 0.5 s, rover's own 3 s stop.
//  The rover firmware is not changed and nothing is written to the rover.
// =============================================================================================
#include "BuildConfig.h"     // [v23.1] FIRST: build switches shared by every file (reboot-loop fix)
#include "WebHMI.h"
#include "RoverLink.h"
#include "Sensors.h"
#include "DisplayManager.h"
#include "GentleDrive.h"
#include "RoverCal.h"   // [v25] self-calibration
#include "MissionLog.h"
#include "RouteMission.h"
#if CAS_FULL_DASH
#include "MissionPageGz.h"   // [v14.3] memory: gzip of MissionPage.h (tools/gz_page.py)
#else
#include "MissionPageMinGz.h"   // [v20_A12] minimal page (default), gzip of MissionPageMin.h
#endif
#include "StartTimer.h"
#include "TapStart.h"      // [v19_T] three-tap start
static float lastCmdL = 0, lastCmdR = 0;
#include <esp_wifi.h>
#include <esp_system.h>

#include "BoxSetup.h"   // [27D]
#if V27D_SETUP
int BOX_ID = BOX_NO;         // [27D] from NVS (setup page) at boot; RoverTrim.h BOX_NO = fallback
#else
const int BOX_ID = BOX_NO;   // set in RoverTrim.h
#endif
#define WIFI_TX_START WIFI_POWER_8_5dBm
#define WIFI_TX_RUN WIFI_POWER_15dBm
const float MAX_SPEED = 0.30f;
const uint32_t PAD_TIMEOUT_MS = 400;
// 07.11. (campus run + log_027, two days, two drivers): the LiDAR sits 7 deg rotated in the box. With 90 every wall
// looked 7 deg turned -> "parallel" was 7 deg off (wall distance grew 1.55 -> 2.23 m on leg 1; the team's "crab -7.6").
// Rotating the bearings by 7 deg makes the apparent sideways slide 0.1 deg on both days. 90 - 7 = 83.
const int LIDAR_OFFSET_DEG = 83;

WebHMI hmi;
RoverLink rover;
Sensors sensors;
DisplayManager disp;
GentleDrive gentle;
RoverCal rcal;            // [v25]
MissionLog mlog;
RouteMission mission;
StartTimer tmr;                                   // [Ghanshyam] v12.5: scheduled mission start
bool oledReady = false;
char boxSsid[16], boxPassword[16];

static const char* resetText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_PANIC: return "CRASH";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "WATCHDOG";
    case ESP_RST_SW: return "software";
    case ESP_RST_EXT: return "reset button";
    default: return "other";
  }
}

void updateOled() {
  static uint32_t lastTry = 0;
  if (!oledReady) {
    if (millis() - lastTry < 5000) return;
    lastTry = millis();
    if (!i2cPresent(0x3C)) return;
    oledReady = disp.begin();
  }
  char tS[24], tB[12];                              // [Ghanshyam] v12.5: countdown screen, alternating with the normal one
  if (tmr.screen(tS, sizeof(tS), tB, sizeof(tB))) { disp.showBig(tS, tB); return; }
  String r = rover.connected() ? "Rover " + String(rover.voltage(), 1) + "V" : "Rover: search";
  disp.show(boxSsid, WiFi.softAPIP().toString().c_str(), r.c_str());
}

#if V27D_SETUP
// [27D] new-rover setup page /setup: box number, level zero, nose-up test, BNO055 calibration status.
static volatile uint8_t suReq = 0;            // 1 = level zero running (done in loop, ~2 s, rover still)
static float suNoseBase = 0; static bool suNoseArmed = false;
static char suMsgBuf[96] = "";            // fixed buffer (web task + loop): no String heap race
struct SuMsg { SuMsg& operator=(const String& v) { strlcpy(suMsgBuf, v.c_str(), sizeof(suMsgBuf)); return *this; } SuMsg& operator=(const char* v) { strlcpy(suMsgBuf, v, sizeof(suMsgBuf)); return *this; } const char* c_str() const { return suMsgBuf; } } suMsg;
static bool suBusy() { return mission.active() || mission.orienting() || lastCmdL != 0 || lastCmdR != 0; }
static String suJson() {
  char b[360]; const BoxSetup& s = boxSetup();
  snprintf(b, sizeof(b), "{\"no\":%d,\"stored\":%s,\"sign\":%.0f,\"poff\":%.2f,\"roff\":%.2f,\"pitch\":%.2f,\"roll\":%.2f,\"cal\":[%u,%u,%u,%u],\"sboff\":%.2f,\"busy\":%s,\"msg\":\"%s\"}",
           BOX_ID, s.fromNvs ? "true" : "false", s.pitchSign, s.pOff, s.rOff, sensors.pitchNowDeg(), sensors.rollNowDeg(),
           sensors.calib(0), sensors.calib(1), sensors.calib(2), sensors.calib(3), mission.snSbOff, suBusy() ? "true" : "false", suMsg.c_str());
  return String(b);
}
static const char kSetupHtml[] PROGMEM = R"SU(<!doctype html><meta name=viewport content="width=device-width"><title>Box setup</title>
<h3>New rover setup</h3><pre id=s></pre>
Box number <input id=n size=3> <button onclick="go('no='+n.value)">save (then restart box)</button><p>
<button onclick="go('level=1')">Level zero (rover still on flat ground, 2 s)</button><p>
<button onclick="go('nose=1')">Nose-up test: 1 start (flat)</button> <button onclick="go('nose=2')">2 done (front lifted ~10 cm)</button><p>
<button onclick="go('clear=1')">clear level offsets</button><p>
Snow start-board offset (m right of the path, 0 = off; default 1.85 not calibrated) <input id=b size=4> <button onclick="go('sboff='+b.value)">save</button>
<p>cal = [sys, gyro, acc, mag]; mag is n/a (IMUPLUS). Start only when gyro = 3.<p id=w style="color:red"></p>
<script>function go(q){fetch('/setup?j=1&'+q).then(r=>r.json()).then(j=>{s.textContent=JSON.stringify(j,null,1);w.textContent=j.cal[1]<3?"gyro not calibrated ("+j.cal[1]+"/3) - keep the rover still":""})}go('');setInterval(()=>go(''),1500)</script>)SU";
static void setupRoutes() {
  hmi.server()->on("/setup", HTTP_GET, [](AsyncWebServerRequest* q) {
    if (!q->hasParam("j")) { q->send_P(200, "text/html", kSetupHtml); return; }
    const bool busy = suBusy();
    if ((q->hasParam("no") || q->hasParam("level") || q->hasParam("nose") || q->hasParam("clear") || q->hasParam("sboff")) && busy) suMsg = "refused: mission running / wheels moving";
    else if (q->hasParam("no")) {
      const int n = q->getParam("no")->value().toInt();
      if (n < 1 || n > 99) suMsg = "box number must be 1-99";
      else { boxSetupPutNo(n); suMsg = "saved box " + String(n) + " - restart box"; }
    } else if (q->hasParam("level")) { suReq = 1; suMsg = "level zero: keep still ..."; }
    else if (q->hasParam("sboff")) {                                 // [v28] Snow start-board offset (m right of the path), 0 = start board not used
      const String sv = q->getParam("sboff")->value(); const float v = sv.toFloat();
      if ((v == 0 && sv != "0" && sv != "0.0") || (v != 0 && (v < 0.8f || v > 2.5f))) suMsg = "start-board offset must be 0 (off) or 0.8-2.5 m";
      else { boxSetupPut("sboff", v); mission.snSbOff = v; suMsg = "Snow start-board offset " + String(v, 2) + " m saved"; }
    }
    else if (q->hasParam("clear")) { boxSetupPut("poff", 0); boxSetupPut("roff", 0); boxSetup().pOff = boxSetup().rOff = 0; suMsg = "level offsets cleared"; }
    else if (q->hasParam("nose")) {
      if (q->getParam("nose")->value() == "1") { suNoseBase = sensors.rawPitchDeg(); suNoseArmed = true; suMsg = "now lift the front, then press 2"; }
      else if (!suNoseArmed) suMsg = "press 1 first";
      else { const float d = sensors.rawPitchDeg() - suNoseBase; suNoseArmed = false;
        if (fabsf(d) < 3.0f) suMsg = "pitch changed only " + String(d, 1) + " deg - lift more, try again";
        else { const float sg = d > 0 ? +1.0f : -1.0f; boxSetupPut("psign", sg); boxSetup().pitchSign = sg; boxSetupPut("poff", 0); boxSetupPut("roff", 0); boxSetup().pOff = boxSetup().rOff = 0; suMsg = "pitch sign " + String(sg, 0) + " saved (+ = nose up), level offsets cleared - redo level zero."; } }
    }
    q->send(200, "application/json", suJson()); });
}
#if V27E_SNOW
// [27E] Driving mode Normal / Snow (NVS "boxsetup"/"snow"); refused while a mission runs or the wheels move.
static void modeRoutes() {
  hmi.server()->on("/mode", HTTP_GET, [](AsyncWebServerRequest* q) {
    const char* m = "";
    if (q->hasParam("snow")) {
      const bool on = q->getParam("snow")->value() == "1";
      if (suBusy() || !mission.setSnowMode(on)) m = "refused: mission running / wheels moving";
      else { Preferences p; p.begin("boxsetup", false); p.putUChar("snowa", on ? 1 : 0); p.end(); m = on ? "Snow: Auto saved (Normal + snow fallback)" : "Snow: Off saved (Normal only)"; }
    }
    char b[96]; snprintf(b, sizeof(b), "{\"snow\":%d,\"msg\":\"%s\"}", mission.snowMode() ? 1 : 0, m);
    q->send(200, "application/json", b); });
}
#endif
static void setupLoop() {                       // level zero: average raw pitch / roll 2 s while still, from loop() (not the web task)
  static uint32_t t0 = 0; static float sp = 0, sr = 0; static int n = 0;
  if (suReq != 1) return;
  if (suBusy() || !sensors.imuReady()) { suReq = 0; suMsg = "level zero refused (busy or no IMU)"; return; }
  const uint32_t ms = millis();
  if (!t0) { t0 = ms ? ms : 1; sp = sr = 0; n = 0; }
  if (sensors.imuAccMag() > 0.4f) { t0 = 0; suReq = 0; suMsg = "moved during level zero - try again"; return; }
  sp += boxSetup().pitchSign * sensors.rawPitchDeg(); sr += sensors.rawRollDeg(); n++;
  if (ms - t0 < 2000) return;
  const float po = sp / n, ro = sr / n; t0 = 0; suReq = 0;
  if (fabsf(po) > 5 || fabsf(ro) > 5) { suMsg = "offset > 5 deg - not flat? not saved"; return; }
  boxSetupPut("poff", po); boxSetupPut("roff", ro); boxSetup().pOff = po; boxSetup().rOff = ro;
  suMsg = "level saved: pitch " + String(po, 2) + ", roll " + String(ro, 2) + " (from " + String(n) + " samples)";
}
#endif

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("[boot] cas_box_mission, reset: %s\n", resetText());
#if V27D_SETUP
  boxSetupLoad(); BOX_ID = boxSetup().no;   // [27D] before WiFi
  Serial.printf("[boot] box %d (%s), pitch sign %+.0f, level offsets p %.2f r %.2f\n", BOX_ID, boxSetup().fromNvs ? "NVS" : "RoverTrim.h", boxSetup().pitchSign, boxSetup().pOff, boxSetup().rOff);
#endif
  snprintf(boxSsid, sizeof(boxSsid), "CAS-Box-%02d", BOX_ID);
  snprintf(boxPassword, sizeof(boxPassword), "CASbox%02d", BOX_ID);
  const uint8_t channel = (BOX_ID % 2) ? 1 : 11;
  hmi.setTitle(String("CAS Box ") + BOX_ID + " - mission v29");
  hmi.enableDrivePad(MAX_SPEED);                 // limits /drive (manual buttons)
#if CAS_FULL_DASH
  hmi.setCustomPageGz(kMissionPageGz, kMissionPageGzLen);
#else
  hmi.setCustomPageGz(kMissionPageMinGz, kMissionPageMinGzLen);   // [v20_A12]
#endif
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_TX_START);
  hmi.begin(boxSsid, boxPassword, IPAddress(192, 168, 10 + BOX_ID, 1), channel);
  wifi_config_t apCfg;
  if (esp_wifi_get_config(WIFI_IF_AP, &apCfg) == ESP_OK) { apCfg.ap.dtim_period = 1; esp_wifi_set_config(WIFI_IF_AP, &apCfg); }
  WiFi.setTxPower(WIFI_TX_RUN);
  mlog.begin(hmi.server());
  mission.begin(hmi.server(), &mlog);
#if V27D_SETUP
  if (BOX_ID != BOX_NO) mission.setStartTrim(boxStartTrim(BOX_ID));   // [27D] start trim of the stored box number
  setupRoutes();
#if V27E_SNOW
  { Preferences p; if (p.begin("boxsetup", true)) { mission.setSnowMode(p.getUChar("snowa", 1) == 1);   /* [v31] new key: default Auto; the old "snow" key (Normal/Snow) is ignored = Auto */ mission.snSbOff = p.getFloat("sboff", 1.85f); p.end(); } }   // [27E] default Normal; [v28] start-board offset   // [27E] default Normal
  modeRoutes();
  Serial.printf("[boot] driving mode %s\n", mission.snowMode() ? "Auto (Normal + snow fallback)" : "Snow Off");
#endif
#endif
  rcal.begin(); if (rcal.valid()) mission.applyCal(rcal.rec().trim, rcal.rec().crab);   // [v25] stored values, else compile defaults
  hmi.server()->on("/cal", HTTP_GET, [](AsyncWebServerRequest* q) {           // [v25] show / reset (= recalibrate on the next leg 1)
    if (q->hasParam("reset")) rcal.reset();
    q->send(200, "application/json", rcal.json()); });
  tmr.begin(hmi.server());   // [v25] timer start on the default page too (GPS clock -> Europe time)
  Serial.println("[boot] web ready, starting sensors (LiDAR motor) in 0.5 s");
  delay(500);
  sensors.begin(LIDAR_OFFSET_DEG);   // also starts I2C (Wire.begin(21, 22))
  if (i2cPresent(0x3C)) oledReady = disp.begin();   // [v23.1] OLED on right at boot (was: first loop pass only)
  Serial.printf("[boot] OLED %s\n", oledReady ? "ok" : "not found at 0x3C (check SDA 21 / SCL 22 / power)");
  if (oledReady) disp.show(boxSsid, "booting ...", "");
  rover.begin(100);
  Serial.println("[boot] setup done");
}

void loop() {
  const uint32_t t0 = micros();
  hmi.tick();
  sensors.update();
#if V27D_SETUP
  setupLoop();
#endif
  { static uint8_t calLeg = 0; const uint8_t lg = mission.leg();                 // [v25] leg 1 -> 2 (Open Sea entry): store calibration
    if (calLeg == 1 && lg == 2) rcal.leg1End(mission.calTrimTotal(), mission.calLearned(), mission.calCrab(), mission.calCrabN(), mission.calDriveS(), mission.calPitch0());
    calLeg = lg; }

  float padL, padR; uint32_t age;
  hmi.getDrive(padL, padR, age);
  if (age > PAD_TIMEOUT_MS) padL = padR = 0;
  const bool padActive = padL != 0 || padR != 0;

  {                                                 // [Ghanshyam] v12.5: start timer (clock from the GPS); true once = start the mission now
    uint32_t gpsEpoch = 0, gpsAge = 0;
    const bool gpsOk = sensors.gpsUtc(gpsEpoch, gpsAge);
    tmr.setSats(sensors.gpsSats());
    if (tmr.update(gpsOk, gpsEpoch, gpsAge, !mission.active() && !mission.orienting(), rover.connected(), sensors.imuOk() && sensors.lidarOk())) mission.startRequest();
  }
  {                                                 // [v19_T] three-tap start (TapStart.h): knocks on the lid -> 3 s -> START
    static TapStart tap; static uint32_t seq = 0, moveMs = 0;
    const uint32_t ms = millis(), sq = sensors.imuSeq();
    if (lastCmdL != 0 || lastCmdR != 0 || padActive || moveMs == 0) moveMs = ms ? ms : 1;
    const bool ok = !mission.active() && !mission.orienting() && !tmr.armed() && sensors.imuOk() && ms - moveMs >= 1000;
    const bool cancel = mission.tapCancel; mission.tapCancel = false;
    tap.thrG = mission.tapG; mission.tapThr = tap.threshold();
    if (tap.update(ms, sq != seq, sensors.imuAccMag(), ok, cancel)) mission.tapStartRequest();
    if (tap.spikeDone() && (ok || tap.phase() == TapStart::COUNT)) { mlog.spike(tap.spikeMs(), tap.spikePeak(), tap.spikeWidthMs()); mission.tapPk = tap.spikePeak(); }   // [v20_A11] tap spike log (standing only)
    seq = sq; mission.tapPh = tap.phase(); mission.tapN = tap.taps(); mission.tapLeft = tap.leftS(ms);
  }
  sensors.setLidarNearMinInten((uint8_t)mission.nearMinInten);   // v8: LiDAR near-point intensity filter (0 = off)
  float l = 0, r = 0; bool emergency = false, wheels = false;
#if V28A_GYRO_CAL
  mission.gyroCal = sensors.imuOk() ? sensors.calib(1) : 0;   // [v28a] Start waits for gyro cal 3/3 + still (automatic, no user step)
#endif
  mission.update(sensors, rover, padL, padR, padActive, l, r, emergency, wheels);
  const float cmdL = l, cmdR = r;
#if V17A_FIX
  gentle.turnCtx = mission.gdTurn();             // [v20 A8] v17A fast rises only in turns / manoeuvres
#endif
  gentle.wheelFloor = mission.wheelFloorNow();   // [v23.3] v20 drive until the Block I pole is detected, v23 after it
  gentle.apply(l, r, emergency, wheels);         // every command ramped (gearbox rule); turns: per wheel
  rover.setDrive(l, r);
  mission.wCmdL = cmdL; mission.wCmdR = cmdR;   // [v29] live per-wheel speeds on the page
  lastCmdL = l; lastCmdR = r;   // [v19_T] tap start: wheel commands (after the ramps) 0 for >= 1 s
  static uint32_t lastUs = 0;
  const float dt = lastUs ? (micros() - lastUs) / 1e6f : 0; lastUs = micros();
  mission.noteOutput(l, r, dt);

  static float loopMaxMs = 0;
  MissionLog::Sample smp;
  mission.fillLog(smp, sensors, rover);
  smp.cmdL = cmdL; smp.cmdR = cmdR; smp.outL = l; smp.outR = r; smp.loopMaxMs = loopMaxMs;
  mlog.update(sensors, smp);

  const uint32_t now = millis();
  static uint32_t lastOled = 0, lastRep = 0, lastWin = 0;
  if (now - lastOled >= (tmr.armed() ? 250u : 1000u)) { lastOled = now; updateOled(); }
  loopMaxMs = fmaxf(loopMaxMs * 0.999f, (micros() - t0) / 1000.0f);
  if (now - lastRep >= 10000) {
    lastRep = now;
    Serial.printf("[sys] heap %u kB (min %u), rover %s %.2f V, loop max %.1f ms\n",
                  (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024), rover.connected() ? "ok" : "searching",
                  rover.voltage(), loopMaxMs);
  }
  (void)lastWin;
  delay(2);
}
