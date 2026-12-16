#pragma once
// [27E] SnowKF - Open Sea (leg 2) snow localization, port of deliverables/27E_BOX/sim/sim_snow_sea.py class C27E
// (frozen design DESIGN_27E.md s11). Header-only, no Arduino dependency (host-testable: tools in 27E_BOX/work).
// State x = [e, D]: e = lateral offset from the Open Sea path (m, LEFT +), D = heading error of the path direction
// (gyro bias, rad). Joseph-form updates. Inputs per 250 ms scan: 90 LiDAR ranges (cm, index 0 = front, clockwise),
// yaw (deg, CCW +), path direction base (deg, moved here by the rear / end wall), ds = odometry along the path (m).
// Odometry is ONLY the predict input: no distance / time trigger anywhere in this file.
#include <math.h>
#include <stdint.h>

struct SnowKF {
  // ---- frozen parameters (s11) ----
  float sbOff = 1.85f;      // [v28] start-board offset right of the path (m); 0 = start board not used. Set from /setup (NVS 'sboff') via RouteMission
  float lo = 6.0f;          // store-front gate 6.0-9.5 m (also the left snow-line max offset)
  bool gap = true;          // store-front read through a pile gap
  static constexpr float kRsf = .20f, kRsn = .30f, kRgap = .25f, kRb = .12f, kG = 2.5f, kQ = .03f, kQd = .03f, kKp = 10.0f,
                         kSnLen = 2.0f, kSnDir = 6.0f, kCapP = .35f, kRmin = .4f, kRmax = 8.0f, kEbOff = 1.45f, kRow = 6.75f;
  static constexpr uint8_t kBcap = 12, kCapAge = 4;
  // ---- state ----
  float e = 0, D = 0, p00 = .25f, p01 = 0, p11 = 0, rear = -1;   // rear < 0 = not seen yet (python None)
  uint8_t age = 99, nb = 0, neb = 0, rmiss = 0, ph = 0; bool pastok = false;
  bool rearLost = false;   // [v31] one-way: once the B wall behind is lost it is never taken again (log30: the kiosk face became the 'rear wall', +0.5 deg/scan walk)
  struct Line { float pos, last; uint8_t n, miss, rej; bool hasPos, hasLast; } sn[2];
  uint16_t nUpd = 0, nRej = 0;

  void reset() { *this = SnowKF(); }
  SnowKF() { p11 = (3.0f * kD2R) * (3.0f * kD2R); sn[0] = sn[1] = Line{0, 0, 0, 0, 0, false, false}; }
  float sigma() const { return sqrtf(p00); }

  struct Fit { float dir, off, len, ymin, ymax; };
  static constexpr float kD2R = 0.017453293f, kR2D = 57.29578f;
  static float pm(float a, float m) { a = fmodf(a, m); return a < 0 ? a + m : a; }
  static float cl(float v, float a) { return v < -a ? -a : (v > a ? a : v); }

  // points in a sector (python pts): centre c deg (clockwise), half h, rmin < r <= rmax; rover frame x fwd, y LEFT
  static int pts(const uint16_t* cm, float c, float h, float rmin, float rmax, float* X, float* Y) {
    int m = 0;
    for (int i = 0; i < 90; i++) {
      const float a = i * 4 + 2.0f, o = fabsf(pm(a - c + 540.0f, 360.0f) - 180.0f), r = cm[i] / 100.0f;
      if (!(r > rmin && r <= rmax && o <= h)) continue;
      X[m] = r * cosf(a * kD2R); Y[m] = -r * sinf(a * kD2R); m++;
    }
    return m;
  }
  static void pca(const float* X, const float* Y, int n, float& mx, float& my, float& ux, float& uy) {
    mx = my = 0; for (int i = 0; i < n; i++) { mx += X[i]; my += Y[i]; } mx /= n; my /= n;
    float sxx = 0, sxy = 0, syy = 0;
    for (int i = 0; i < n; i++) { const float dx = X[i] - mx, dy = Y[i] - my; sxx += dx * dx; sxy += dx * dy; syy += dy * dy; }
    const float t = 0.5f * atan2f(2 * sxy, sxx - syy); ux = cosf(t); uy = sinf(t);
    if (ux < 0) { ux = -ux; uy = -uy; }
  }
  // python linefit: RANSAC on pairs >= 1 m apart, range-scaled band, PCA; dir deg (LEFT +), signed offset (LEFT +)
  static bool fit(const float* X0, const float* Y0, int n0, float tol, int minN, float minLen, float rmsk, Fit& f) {
    float X[36], Y[36], B[36], QX[36], QY[36]; int n = n0 > 36 ? 36 : n0;
    for (int k = 0; k < n; k++) { const int i = n0 > 36 ? (int)(k * (double)(n0 - 1) / 35.0) : k; X[k] = X0[i]; Y[k] = Y0[i]; }
    if (n < minN) return false;
    for (int k = 0; k < n; k++) { float b = .5f + .1f * sqrtf(X[k] * X[k] + Y[k] * Y[k]); b = b < .6f ? .6f : (b > 1.4f ? 1.4f : b); B[k] = tol * b; }
    int best = 0; float bnx = 0, bny = 0, bc = 0;
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) {
      const float dx = X[j] - X[i], dy = Y[j] - Y[i], L = sqrtf(dx * dx + dy * dy);
      if (L < 1.0f) continue;
      const float nx = -dy / L, ny = dx / L, c = nx * X[i] + ny * Y[i]; int k = 0;
      for (int q = 0; q < n; q++) if (fabsf(nx * X[q] + ny * Y[q] - c) < B[q]) k++;
      if (k > best) { best = k; bnx = nx; bny = ny; bc = c; }
    }
    if (best < minN) return false;
    int k = 0; for (int q = 0; q < n; q++) if (fabsf(bnx * X[q] + bny * Y[q] - bc) < B[q]) { QX[k] = X[q]; QY[k] = Y[q]; k++; }
    float mx, my, ux, uy; pca(QX, QY, k, mx, my, ux, uy);
    float a0 = 1e9f, a1 = -1e9f, sq = 0, y0 = 1e9f, y1 = -1e9f;
    for (int q = 0; q < k; q++) {
      const float dx = QX[q] - mx, dy = QY[q] - my, al = dx * ux + dy * uy, rr = -uy * dx + ux * dy;
      a0 = fminf(a0, al); a1 = fmaxf(a1, al); sq += rr * rr; y0 = fminf(y0, QY[q]); y1 = fmaxf(y1, QY[q]);
    }
    if (a1 - a0 < minLen || sqrtf(sq / k) > rmsk * tol) return false;
    f.dir = atan2f(uy, ux) * kR2D; f.off = -uy * mx + ux * my; f.len = a1 - a0; f.ymin = y0; f.ymax = y1;
    return true;
  }
  static bool sfit(const uint16_t* cm, float c, float h, float rmin, float rmax, float tol, int minN, float minLen, float rmsk, Fit& f, int need = 0) {
    float X[90], Y[90]; const int m = pts(cm, c, h, rmin, rmax, X, Y);
    return m >= need && fit(X, Y, m, tol, minN, minLen, rmsk, f);
  }
  // python boardseg (= _boardAny): an isolated straight run of consecutive beams on the RIGHT 0.3-2.5 m, 0.9-3.6 m long,
  // rms <= 6 cm, parallel +-12 deg; endWall: a wall across the path 0.8-4 m beyond its far end and <= 8 m ahead.
  // Returns the right distance (m) of the closest one, < 0 = none.
  static float board(const uint16_t* cm, bool endWall) {
    float px[90], py[90]; bool ok[90];
    for (int i = 0; i < 90; i++) {
      const float r = cm[i] / 100.0f, a = (i * 4 + 2.0f) * kD2R; px[i] = r * cosf(a); py[i] = -r * sinf(a);
      ok[i] = r >= .3f && r <= 7.0f && px[i] >= -1.0f;
    }
    float wd = -1; Fit w;
    if (endWall) { if (!sfit(cm, 0, 40, 2.0f, 8.0f, .25f, 5, 1.5f, .5f, w, 5) || fabsf(fabsf(w.dir) - 90.0f) > 12.0f) return -1; wd = fabsf(w.off); }
    float best = -1; int i0 = 0;
    while (i0 < 90) {
      if (!ok[i0]) { i0++; continue; }
      int i1 = i0;
      while (i1 + 1 < 90 && ok[i1 + 1] && hypotf(px[i1 + 1] - px[i1], py[i1 + 1] - py[i1]) < .45f) i1++;
      const int a = i0, b = i1, n = b - a + 1; i0 = i1 + 1;
      if (n < 3) continue;
      float mx, my, ux, uy; pca(px + a, py + a, n, mx, my, ux, uy);
      float a0 = 1e9f, a1 = -1e9f, sq = 0;
      for (int q = a; q <= b; q++) { const float dx = px[q] - mx, dy = py[q] - my, al = dx * ux + dy * uy, rr = -uy * dx + ux * dy; a0 = fminf(a0, al); a1 = fmaxf(a1, al); sq += rr * rr; }
      const float L = a1 - a0, rms = sqrtf(sq / n), lat = -uy * mx + ux * my, d = atan2f(uy, ux) * kR2D;
      if (!(L >= .9f && L <= 3.6f && rms <= .06f && lat >= -2.5f && lat <= -.3f && fabsf(d) <= 12.0f)) continue;
      const float far = mx + a1 * ux;
      if (far <= 0 || (wd >= 0 && !(far + .8f <= wd && wd <= far + 4.0f))) continue;
      bool iso = true;
      for (int s = 0; s < 2 && iso; s++) {
        const float e = s ? a1 : a0, ex = mx + e * ux, ey = my + e * uy, sx = e > 0 ? ux : -ux, sy = e > 0 ? uy : -uy;
        for (int o = 0; o < 90; o++) {
          if (!ok[o] || (o >= a && o <= b)) continue;
          const float dx = px[o] - ex, dy = py[o] - ey, al = dx * sx + dy * sy;
          if (al > .05f && al < 1.0f && fabsf(-sy * dx + sx * dy) < .6f) { iso = false; break; }
        }
      }
      if (iso && (best < 0 || -lat < best)) best = -lat;
    }
    return best;
  }
  // python perp(): path direction from a wall across the path, max step 0.5 deg, only within lim of base
  static float perp(float base, float yaw, float fdir, float lim) {
    const float th = pm(90.0f - fdir + 90.0f, 180.0f) - 90.0f, d = pm(yaw - th - base + 180.0f, 360.0f) - 180.0f;
    return fabsf(d) <= lim ? base + cl(d, .5f) : base;
  }
  bool upd(float z, float R, bool abs) {
    const float v = z - e, S = p00 + R * R;
    if (v * v > kG * kG * S) { nRej++; return false; }
    const float k0 = p00 / S, k1 = p01 / S, R2 = R * R;
    e += k0 * v; D += k1 * v;
    const float n00 = (1 - k0) * (1 - k0) * p00 + k0 * k0 * R2;
    const float n01 = -(1 - k0) * k1 * p00 + (1 - k0) * p01 + k0 * k1 * R2;
    const float n11 = k1 * k1 * p00 - 2 * k1 * p01 + p11 + k1 * k1 * R2;
    p00 = n00 < 1e-4f ? 1e-4f : n00; p01 = n01; p11 = n11 < 1e-8f ? 1e-8f : n11;
    if (abs) age = 0;
    nUpd++; return true;
  }
  // strict end-wall check (sensor event, latched): line across the path >= 3 m, <= 8 m ahead, spanning >= 0.6 m each
  // side, >= 5 of the 8 front beams within 0.4 m of it, in 2 of the last 3 scans
  bool past(const uint16_t* cm) {
    if (pastok) return true;
    Fit h; const bool f = sfit(cm, 0, 40, 2.0f, 8.0f, .25f, 5, 3.0f, .5f, h, 5);
    int fc = 0;
    if (f) for (int i = 0; i < 8; i++) { const int b = i < 4 ? i : 82 + i; if (fabsf(cm[b] / 100.0f - fabsf(h.off)) <= .4f) fc++; }
    const bool ok = f && fabsf(fabsf(h.dir) - 90.0f) <= 12.0f && h.ymin <= -.6f && h.ymax >= .6f && fc >= 5;
    ph = (uint8_t)(((ph << 1) | (ok ? 1 : 0)) & 7);
    pastok = ((ph & 1) + ((ph >> 1) & 1) + ((ph >> 2) & 1)) >= 2;
    return pastok;
  }
  // one scan; returns the heading target (deg). base is moved by the rear / end wall.
  float step(const uint16_t* cm, float yaw, float& base, float ds) {
    if (age < 255) age++;
    e += ds * sinf((yaw - base) * kD2R + D);
    { const float q = kQ * kQ, qd = (kQd * kD2R) * (kQd * kD2R);
      p00 += 2 * ds * p01 + ds * ds * p11 + q; p01 += ds * p11; p11 += qd; }
    Fit f;
    const bool rf = !rearLost && sfit(cm, 180, 50, 1.0f, 12.0f, .25f, 5, 3.0f, .5f, f, 5);   // rear B wall ([v31] not after it was lost)
    if (rf && (rear < 0 || rear <= 8.0f)) base = perp(base, yaw, f.dir, 12.0f);
    if (rf && fabsf(fabsf(f.dir) - 90.0f) <= 12.0f) { rear = fabsf(f.off); rmiss = 0; }
    else { if (rmiss < 255) rmiss++; if (rmiss > 8) { rear = 99.0f; rearLost = true; } }
    if (sbOff > 0 && rear >= 0 && rear <= 8.0f && nb < kBcap) { const float d = board(cm, false); if (d >= 0 && upd(d - sbOff, kRb, true)) nb++; }
    if (neb < kBcap) { const float d = board(cm, true); if (d >= 0 && upd(d - kEbOff, kRb, true)) neb++; }
    const bool sf = sfit(cm, 270, 70, 1.5f, 11.0f, .25f, 5, 4.0f, .5f, f) && f.off > 0 && fabsf(f.dir) <= 8.0f && f.off >= lo && f.off <= 9.5f;
    if (sf) upd(kRow - f.off, kRsf, true);
    else if (gap) {   // store front through a pile gap: short fit at the predicted offset +-0.4, parallel +-6
      float X[90], Y[90], GX[90], GY[90]; const int m = pts(cm, 270, 60, 4.5f, 10.0f, X, Y); const float ex = kRow - e; int g = 0;
      for (int i = 0; i < m; i++) if (fabsf(Y[i] - ex) <= .6f) { GX[g] = X[i]; GY[g] = Y[i]; g++; }
      if (g >= 3 && fit(GX, GY, g, .2f, 3, .8f, .5f, f) && fabsf(f.dir) <= 6.0f && fabsf(f.off - ex) <= .4f) upd(kRow - f.off, kRgap, true);
    }
    for (int side = 0; side < 2; side++) {   // snow lines LEFT (270) / RIGHT (90)
      Fit g; const bool gf = sfit(cm, side ? 90.0f : 270.0f, 60, side ? kRmin : 1.0f, side ? kRmax : 6.0f, .35f, 5, kSnLen, .6f, g, 5);
      Line& T = sn[side];
      const float off = gf ? (side == 0 ? g.off : -g.off) : -1.0f;
      if (gf && off > 0 && fabsf(g.dir) <= kSnDir && (side == 1 || off < lo) && (!T.hasLast || fabsf(off - T.last) <= .3f)) {
        if (T.n < 255) T.n++; T.miss = 0; T.last = off; T.hasLast = true;
        const float sg = side == 0 ? 1.0f : -1.0f;
        if (!T.hasPos) { if (T.n >= 2 && sqrtf(p00) <= kCapP && age <= kCapAge) { T.pos = e + sg * off; T.hasPos = true; } }
        else if (!upd(T.pos - sg * off, kRsn, false)) { if (++T.rej >= 2) T = Line{0, 0, 0, 0, 0, false, false}; }
      } else { if (++T.miss >= 2) T = Line{0, 0, 0, 0, 0, false, false}; }
    }
    if (pastok && sfit(cm, 0, 40, 2.5f, 12.0f, .25f, 5, 1.5f, .5f, f, 5)) {   // end wall: heading re-anchor, D x0.9
      const float b0 = base; base = perp(base, yaw, f.dir, 10.0f); if (base != b0) D *= .9f;
    }
    return base - D * kR2D - cl(kKp * e / fmaxf(1.0f, sqrtf(p00) / .3f), 8.0f);
  }
};
