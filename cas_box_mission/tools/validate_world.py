#!/usr/bin/env python3
"""validate_world.py - checks campus_world.py against the REAL LiDAR of the recorded runs (read-only on the logs).
Per run and leg: the leg's scans are dead-reckoned in the leg frame (leg distance + gyro, like build_pointmap.py), then
registered to the model with a small grid search (along shift +-4 m, lateral +-0.6 m, rotation +-4 deg: the real start
point / start heading differ from run to run) and the distance of every real point (<= 6 m from the rover) to the nearest
model surface is measured. People, bikes and parked things are real points the model does not have, so the median and
the share within 0.3 m are the numbers to read, not the max.
  python3 validate_world.py      -> table + ../../simulation/world_validation.png"""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import decode_mission_log as D, build_pointmap as BP, campus_world as W

RUNS = ['campus6', 'campus9', 'c102_3', 'c102_4', 'c103', 'campus11']
LEGS = {1: (W.L1, 'leg1_follow'), 2: (W.L2, None), 3: (W.L3, None), 4: (W.L4, None)}


def leg_points(R, leg, every=4, rmax=6.0):
    rows = [r for r in R if r['leg'] == leg and 'turn' not in r['state'] and r['state'] not in ('ready',) and r['leg_dist_m'] > 0.05 and not r['manual']]
    if leg == 4: rows = [r for r in rows if r['leg_dist_m'] <= 44]
    if len(rows) < 40: return None
    h0 = sorted(r['yaw'] for r in rows[:30])[15]
    A = []
    for k, (r, x, y, psi) in enumerate(BP.track(rows, h0)):
        if k % every: continue
        for px, py in BP.points(r, x, y, psi, rmax=rmax): A.append((px, py))     # px = along, py = left (leg frame)
    return np.array(A)


def seg_dist(P, S):
    A, Bq = S[:, :2], S[:, 2:]; d = Bq - A; L2 = (d ** 2).sum(1); L2[L2 == 0] = 1e-9
    best = np.full(len(P), 1e9)
    for k in range(0, len(P), 4000):
        Q = P[k:k + 4000, None, :]; u = np.clip(((Q - A) * d).sum(2) / L2, 0, 1)
        best[k:k + 4000] = np.sqrt(((Q - A - u[..., None] * d) ** 2).sum(2)).min(1)
    return best


def to_map(F, A, da, dl, rot, sc=1.0):
    c, s = math.cos(math.radians(rot)), math.sin(math.radians(rot))
    A = A * [sc, 1.0]                                                   # commanded odometry over-reads (no encoders)
    a = A[:, 0] * c - A[:, 1] * s + da; l = A[:, 0] * s + A[:, 1] * c + dl
    cp, sp = math.cos(F.p), math.sin(F.p)
    return np.stack([F.o[0] + a * cp - l * sp, F.o[1] + a * sp + l * cp], 1)


def register(F, A, S):
    sub = A[:: max(1, len(A) // 600)]; best = (1e9, 0, 0, 0)
    for da in np.arange(-4, 4.01, 1.0):
        for dl in (-0.5, 0.0, 0.5):
            for rot in (-3, 0, 3):
                m = np.median(seg_dist(to_map(F, sub, da, dl, rot), S))
                if m < best[0]: best = (m, da, dl, rot)
    _, da, dl, rot = best; b2 = best + (1.0,)                           # refine (+ odometry scale)
    for d2 in np.arange(da - 0.75, da + 0.76, 0.25):
        for l2 in np.arange(dl - 0.3, dl + 0.31, 0.1):
            for r2 in np.arange(rot - 2, rot + 2.1, 1.0):
                for sc in (0.8, 0.87, 0.94, 1.0):
                    m = np.median(seg_dist(to_map(F, sub, d2, l2, r2, sc), S))
                    if m < b2[0]: b2 = (m, d2, l2, r2, sc)
    return b2[1:]


def main():
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    E = W.build(); S = np.array([(a[0], a[1], b[0], b[1]) for a, b in W.segments(E)])
    fig, ax = plt.subplots(figsize=(11, 15)); allr = {}
    print(f"{'run':9s} {'leg':>3s} {'points':>7s} {'shift a/l/rot scale':>24s} {'median':>7s} {'p75':>6s} {'<=0.3 m':>8s}")
    for n in RUNS:
        R = D.decode(BP.B + BP.RUNS[n])
        for leg, (F, _) in LEGS.items():
            A = leg_points(R, leg)
            if A is None: continue
            da, dl, rot, sc = register(F, A, S); M = to_map(F, A, da, dl, rot, sc); d = seg_dist(M, S)
            allr.setdefault(leg, []).append(d)
            print(f"{n:9s} {leg:3d} {len(A):7d} {da:+6.1f} {dl:+5.2f} {rot:+5.1f} x{sc:.2f} {np.median(d):7.2f} {np.percentile(d, 75):6.2f} {100 * (d <= 0.3).mean():7.0f}%")
            ax.scatter(M[:, 0], M[:, 1], s=0.2, alpha=0.25)
    for leg, ds in allr.items():
        d = np.concatenate(ds); print(f"ALL runs  leg {leg}: median {np.median(d):.2f} m, within 0.3 m {100 * (d <= 0.3).mean():.0f} %, within 0.5 m {100 * (d <= 0.5).mean():.0f} %")
    for (x0, y0), (x1, y1) in W.segments(E): ax.plot([x0, x1], [y0, y1], 'k-', lw=1.2)
    for (x, y), t in W.ROUTE: ax.plot(x, y, 'r*', ms=12); ax.text(x + 0.5, y, t, color='r')
    ax.set_aspect('equal'); ax.grid(alpha=.3); ax.set_title('campus_world.py (black) vs real LiDAR of 6 runs (colour, registered per leg)')
    out = os.path.join(BP.OUT, 'world_validation.png'); fig.savefig(out, dpi=70); print('->', out)


if __name__ == '__main__': main()
