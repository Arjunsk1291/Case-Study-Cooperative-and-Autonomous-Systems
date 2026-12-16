#pragma once
// TapStart - [v19_T] THREE-TAP START: knock 3 times on the box lid -> 3 s countdown -> the same start as the phone START.
// Header-only, plain C++ (no Arduino calls) so the host test (v19_tests/tap_test.cpp) runs the same code.
//
//   INPUT   |linear acceleration| (BNO055 0x28..0x2D, gravity removed), one value per new IMU sample (100 Hz).
//   ARMED   only when `allowed` (sketch: mission IDLE/DONE, no start orient, no start timer, wheels commanded 0 for >= 1 s).
//   TAP     |a| rises above thrG and falls back below it within kMaxTapMs (80 ms). Longer = shake / lift, not a tap.
//   COUNT   3 taps, each >= kMinGapMs (150 ms) after the previous one, first to third within kWindowMs
//           ([v20_A11] 1.5 s, TAP_WINDOW_MS; v19 = 2000).
//           A tap closer than 150 ms to the previous one (counted or not) = vibration -> count 0. Older than 2 s -> the count starts again at this tap.
//   COUNTDOWN 3 s; cancelled by cancel (STOP / Cancel button), by `allowed` going false, or by another tap.
//   update() returns true ONCE when the countdown ends -> the sketch makes the START request.
#include <stdint.h>
#ifndef TAP_WINDOW_MS
#define TAP_WINDOW_MS 1500   // [v20_A11] plan goal 7: 3 taps within 1.5 s (v19: 2000)
#endif
// [v20_A11] SPIKE LOG: every excursion of |a| above kLogThr (2.5 m/s^2, below the tap threshold on purpose, so taps
//   that were too soft are seen too) gives one spike: rise time, peak, width. spikeDone() true once per finished spike.

class TapStart {
public:
  static const uint32_t kMaxTapMs = 80, kMinGapMs = 150, kWindowMs = TAP_WINDOW_MS, kCountMs = 3000;
  enum Phase : uint8_t { OFF = 0, LISTEN = 1, COUNT = 2 };

  float thrG = 6.0f;   // m/s^2 (/mis/set?tapg=)

  // ms: time now; newSample: amag is a new IMU sample; allowed: see above; cancel: STOP / Cancel pressed.
  bool update(uint32_t ms, bool newSample, float amag, bool allowed, bool cancel) {
    _spkDone = false;
    if (newSample) {                                   // [v20_A11] spike log, independent of allowed / phase
      if (amag > kLogThr) { if (!_spk) { _spk = true; _spkMs = ms; _spkPk = 0; } if (amag > _spkPk) _spkPk = amag; }
      else if (_spk) { _spk = false; _spkDone = true; _spkW = ms - _spkMs; }
    }
    if (!allowed || cancel) { _reset(); _ph = OFF; return false; }
    if (_ph == OFF) { _reset(); _ph = LISTEN; }
    bool tap = false;
    if (newSample) {
      if (amag > thrG) { if (!_high) { _high = true; _riseMs = ms; } }
      else if (_high) { _high = false; tap = ms - _riseMs <= kMaxTapMs; }
      if (_high && ms - _riseMs > kMaxTapMs) _n = 0;   // long spike: not a tap, forget the count
    }
    if (_ph == COUNT) {
      if (tap || _high) { _reset(); return false; }   // more knocking / shaking during the countdown: cancel
      if (ms - _cntMs >= kCountMs) { _reset(); _ph = OFF; return true; }
      return false;
    }
    if (_n && ms - _firstMs > kWindowMs) _n = 0;      // too slow: show 0/3 again
    if (tap) {
      if (_riseMs - _lastMs < kMinGapMs) { _n = 0; _lastMs = _riseMs; }   // vibration: taps too close
      else {
        if (!_n || _riseMs - _firstMs > kWindowMs) { _n = 0; _firstMs = _riseMs; }
        _lastMs = _riseMs; _n++;
        if (_n >= 3) { _ph = COUNT; _cntMs = ms; }
      }
    }
    return false;
  }

  static constexpr float kLogThr = 2.5f;
  bool spikeDone() const { return _spkDone; }   // [v20_A11] a spike ended in this update()
  uint32_t spikeMs() const { return _spkMs; }   // rise time
  float spikePeak() const { return _spkPk; }    // m/s^2
  uint32_t spikeWidthMs() const { return _spkW; }
  uint8_t phase() const { return _ph; }
  uint8_t taps() const { return _ph == COUNT ? 3 : _n; }
  uint8_t leftS(uint32_t ms) const { return _ph == COUNT ? (uint8_t)((kCountMs - (ms - _cntMs) + 999) / 1000) : 0; }

private:
  void _reset() { _n = 0; _high = false; if (_ph == COUNT) _ph = LISTEN; }
  uint8_t _ph = OFF, _n = 0;
  bool _high = false;
  bool _spk = false, _spkDone = false; float _spkPk = 0; uint32_t _spkMs = 0, _spkW = 0;   // [v20_A11]
  uint32_t _riseMs = 0, _firstMs = 0, _lastMs = 0x80000000UL, _cntMs = 0;   // _lastMs: last tap (any), far in the past at boot
};
