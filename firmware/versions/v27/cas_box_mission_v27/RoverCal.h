#pragma once
// [v25] RoverCal - self-calibration kept in the ESP32 flash (Preferences, namespace "rovercal"), one firmware for any rover.
//   FIRST RUN on a box (no valid record): the mission runs on the compile defaults; during LEG 1 (corridor, before Open Sea)
//   the firmware already learns the straight-drive wheel trim (DriveStraight) and the LiDAR crab angle against the corridor
//   wall (_crabEst). When leg 1 ends with enough good data (>= minDriveS straight driving, >= minCrabN crab samples, values
//   inside the limits) the record is written ONCE: trim, crab, start pitch (level offset), date (ms since boot + run count).
//   LATER RUNS: setup() loads it -> DriveStraight starts with that trim, the crab prior = stored crab; learning still runs
//   on top (small ground differences). Drift check: |learned on top| > driftTrim at the end of leg 1 -> "recalibrate" flag;
//   the next leg-1 end then overwrites the record. /cal page: GET shows the record, ?reset=1 erases it (recalibrate).
//   Record: version + crc8; a bad crc / version = no record. Keyed by this box's MAC (box = rover pairing).
#ifndef HOST_BUILD
#include <Arduino.h>
#endif
#ifndef HOST_BUILD
#include <Preferences.h>
#include <esp_mac.h>
#include <WiFi.h>
#endif
struct RoverCalRec { uint8_t ver = 0; float trim = 0, crab = 0, pitch0 = 0; uint32_t runs = 0; uint8_t crc = 0; };
class RoverCal {
public:
  static const uint8_t kVer = 1;
  float minDriveS = 20.0f, driftTrim = 0.15f, maxTrim = 0.6f, maxCrab = 12.0f; int minCrabN = 10;
  bool valid() const { return _ok; }
  const RoverCalRec& rec() const { return _r; }
  bool wantRecal() const { return _recal; }
  static uint8_t crc(const RoverCalRec& r) { const uint8_t* p = (const uint8_t*)&r; uint8_t c = 0x5A; for (size_t i = 0; i < offsetof(RoverCalRec, crc); i++) c = (uint8_t)((c << 1) ^ p[i] ^ (c >> 7 ? 0x07 : 0)); return c; }
  void begin() {
#ifndef HOST_BUILD
    { uint8_t mac[6] = {0}; esp_efuse_mac_get_default(mac); char k[8]; snprintf(k, sizeof(k), "c%02x%02x%02x", mac[3], mac[4], mac[5]); _key = k; }   // [v26] factory MAC (WiFi.macAddress() read 00:00:00 before WiFi was up)
    Preferences p; p.begin("rovercal", true); RoverCalRec r; const size_t n = p.getBytes(_key.c_str(), &r, sizeof(r)); p.end();
    _ok = n == sizeof(r) && r.ver == kVer && r.crc == crc(r) && fabsf(r.trim) <= maxTrim && fabsf(r.crab) <= maxCrab;
    if (_ok) _r = r;
    Serial.printf("[cal] %s %s trim %+.3f crab %+.1f pitch0 %+.1f runs %lu\n", _key.c_str(), _ok ? "loaded" : "none -> calibrating on leg 1", _r.trim, _r.crab, _r.pitch0, (unsigned long)_r.runs);
#endif
  }
  // end of leg 1: returns true when a record was written
  bool leg1End(float totalTrim, float learnedOnTop, float crab, int crabN, float driveS, float pitch0) {
    if (_done) return false; _done = true;
    if (_ok && fabsf(learnedOnTop) > driftTrim) { _recal = true; Serial.printf("[cal] drift: learned %+.3f on top of the record -> recalibrating\n", learnedOnTop); }
    if (_ok && !_recal) { _r.runs++; _save(); return false; }
    if (driveS < minDriveS || crabN < minCrabN || fabsf(totalTrim) > maxTrim || fabsf(crab) > maxCrab) { Serial.printf("[cal] not enough leg-1 data (%.0f s, %d crab) - next run\n", driveS, crabN); return false; }
    _r.ver = kVer; _r.trim = totalTrim; _r.crab = crab; _r.pitch0 = pitch0; _r.runs = _ok ? _r.runs + 1 : 1; _ok = true; _recal = false; _save();
    Serial.printf("[cal] SAVED trim %+.3f crab %+.1f pitch0 %+.1f\n", _r.trim, _r.crab, _r.pitch0); return true;
  }
  // [v26] RUN-TO-RUN LEARNING, Open Sea: where the end board was first seen (m right of the rover) vs the wanted ebTarget tells how
  // far the run ended left/right over the Open Sea length. Half of that heading error goes into seaTrim for the next run
  // (bounded +-4 deg, separate key, so a bad run moves it only a little and good runs converge). + = left.
  float seaTrim() const { return _sea; }
  void seaEnd(float missM, float lenM) {
    if (lenM < 15.0f || fabsf(missM) > 4.0f) return;
    const float errDeg = atan2f(missM, lenM) * 57.2958f;          // miss > 0: board further right than wanted = rover went LEFT
    _sea = fmaxf(-4.0f, fminf(4.0f, _sea - 0.5f * errDeg)); _seaN++;
#ifndef HOST_BUILD
    Preferences p; p.begin("rovercal", false); p.putFloat(("s" + _key).c_str(), _sea); p.putUInt(("n" + _key).c_str(), _seaN); p.end();
    Serial.printf("[cal] Open Sea miss %+.2f m over %.0f m -> sea trim %+.2f deg (run %lu)\n", missM, lenM, _sea, (unsigned long)_seaN);
#endif
  }
  void loadSea() {
#ifndef HOST_BUILD
    Preferences p; p.begin("rovercal", true); _sea = p.getFloat(("s" + _key).c_str(), 0.0f); _seaN = p.getUInt(("n" + _key).c_str(), 0); p.end();
    if (!(fabsf(_sea) <= 4.0f)) _sea = 0;
#endif
  }
  void reset() {
#ifndef HOST_BUILD
    Preferences p; p.begin("rovercal", false); p.remove(_key.c_str()); p.remove(("s" + _key).c_str()); p.remove(("n" + _key).c_str()); p.end();
#endif
    _sea = 0; _seaN = 0; _ok = false; _r = RoverCalRec(); _done = false; _recal = false;
  }
  String json() const { char b[200]; snprintf(b, sizeof(b), "{\"sea\":%.2f,\"seaRuns\":%lu,\"calibrated\":%s,\"id\":\"%s\",\"trim\":%.3f,\"crab\":%.1f,\"pitch0\":%.1f,\"runs\":%lu,\"recal\":%s}",
    _sea, (unsigned long)_seaN, _ok ? "true" : "false", _key.c_str(), _r.trim, _r.crab, _r.pitch0, (unsigned long)_r.runs, _recal ? "true" : "false"); return String(b); }
private:
  void _save() {
    _r.crc = crc(_r);
#ifndef HOST_BUILD
    Preferences p; p.begin("rovercal", false); p.putBytes(_key.c_str(), &_r, sizeof(_r)); p.end();
#endif
  }
  float _sea = 0; uint32_t _seaN = 0;
  RoverCalRec _r; bool _ok = false, _done = false, _recal = false; String _key = "host";
};
