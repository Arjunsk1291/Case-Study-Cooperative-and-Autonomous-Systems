#pragma once
// [27D] BoxSetup - per-box settings kept in the ESP32 flash (Preferences namespace "boxsetup"), set from the phone page.
//   no     box number 1-99 -> SSID CAS-Box-NN, password CASboxNN, IP 192.168.(10+NN).1, channel, start trim, default pitch sign.
//          RoverTrim.h BOX_NO is only the fallback when nothing is stored. A change needs a box restart.
//   psign  pitch sign (+1 / -1, after it + = nose up), from the "nose-up test"; 0 stored = default from the box number.
//   poff / roff  level offsets (deg) from "level zero" on flat ground; subtracted from pitch / roll (offsets 0 = old behaviour).
#include "BuildConfig.h"
#include "RoverTrim.h"
#if V27D_SETUP && !defined(HOST_BUILD)
#include <Preferences.h>
#endif
struct BoxSetup { int no = BOX_NO; float pitchSign = PITCH_SIGN; float pOff = 0, rOff = 0; bool fromNvs = false; };
inline BoxSetup& boxSetup() { static BoxSetup b; return b; }
inline float boxDefaultSign(int no) { return no == BOX_NO ? PITCH_SIGN : (no == 10 ? -1.0f : +1.0f); }   // compile box: exactly RoverTrim.h PITCH_SIGN
inline float boxStartTrim(int no) { return no == 7 ? +0.25f : (no == 8 ? +0.17f : -0.046f); }   // [v29] box/rover 8: log28 steady total trim +0.15..+0.24 (learned +0.20 on -0.046)  // as RoverTrim.h kTrimIndoor025
#if V27D_SETUP && !defined(HOST_BUILD)
inline void boxSetupLoad() {
  BoxSetup& b = boxSetup(); Preferences p;
  if (!p.begin("boxsetup", true)) return;
  const int n = p.getInt("no", 0); if (n >= 1 && n <= 99) { b.no = n; b.fromNvs = true; }
  const float ps = p.getFloat("psign", 0); b.pitchSign = (ps == 1.0f || ps == -1.0f) ? ps : boxDefaultSign(b.no);
  b.pOff = p.getFloat("poff", 0); b.rOff = p.getFloat("roff", 0);
  if (!(fabsf(b.pOff) <= 5.0f)) b.pOff = 0; if (!(fabsf(b.rOff) <= 5.0f)) b.rOff = 0;   // max 5 deg: keeps the absolute roll tilt stop (15 deg) meaningful
  p.end();
}
inline void boxSetupPut(const char* k, float v) { Preferences p; p.begin("boxsetup", false); p.putFloat(k, v); p.end(); }
inline void boxSetupPutNo(int n) { Preferences p; p.begin("boxsetup", false); p.putInt("no", n); p.end(); }
#endif
