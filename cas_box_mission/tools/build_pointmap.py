#!/usr/bin/env python3
"""build_pointmap.py - dead-reckoned LiDAR point map of a whole mission log (READ-ONLY on the log).
Map frame like ROUTE_B_to_I.png: start = (0, 0) at Block B, x = east (first heading), y = north.
Pose: commanded leg distance (resets every leg) + gyro yaw. Points: bin i at (i*4+2) deg CLOCKWISE from the heading.
  python3 build_pointmap.py [run ...]     -> ../../simulation/pointmap_<run>.png + .npz
Runs are the keys of RUNS below."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import decode_mission_log as D
HERE = os.path.dirname(os.path.abspath(__file__)); B = os.path.join(HERE, '../../Log_run/'); OUT = os.path.join(HERE, '../../simulation/')
RUNS = {'campus6': 'campus_6/mis_001 14 (1).bin', 'campus9': 'campus_9/mis_001.bin', 'c102_3': 'campus_10.2/mis_001 (3).bin',
        'c102_4': 'campus_10.2/mis_001 (4).bin', 'c103': 'campus_10.3/mis_001 (5).bin', 'campus11': 'campus_11/mis_001 (6).bin'}


def track(rows, yaw0=None):
    """yields (row, x, y, psi_ccw_rad) for every record; psi = 0 = east"""
    h0 = rows[0]['yaw'] if yaw0 is None else yaw0
    x = y = 0.0; pd = rows[0]['leg_dist_m']; pl = rows[0]['leg']
    for r in rows:
        d = r['leg_dist_m'] - pd if r['leg'] == pl else r['leg_dist_m']
        if d < 0: d = 0.0                                            # leg distance reset inside a leg (turn / re-arm)
        pd, pl = r['leg_dist_m'], r['leg']
        psi = math.radians(r['yaw'] - h0)                          # yaw is counter-clockwise (right turn = -90)
        x += d * math.cos(psi); y += d * math.sin(psi)
        yield r, x, y, psi


def points(r, x, y, psi, rmin=0.35, rmax=8.0):
    P = []
    for i in range(90):
        c = r['lidar_%03d' % (i * 4)]
        if 0 < c and rmin * 100 <= c <= rmax * 100:
            a = psi - math.radians(i * 4 + 2); P.append((x + c / 100 * math.cos(a), y + c / 100 * math.sin(a)))
    return P


def build(name, every=1):
    R = D.decode(B + RUNS[name])
    leg1 = [r for r in R if r['leg'] == 1][:40]
    yaw0 = sorted(r['yaw'] for r in leg1)[len(leg1) // 2] if leg1 else None
    T, P, L = [], [], []
    for k, (r, x, y, psi) in enumerate(track(R, yaw0)):
        T.append((x, y, psi, r['leg']))
        if k % every == 0:
            for p in points(r, x, y, psi): P.append(p); L.append(r['leg'])
    return np.array(T), np.array(P), np.array(L)


if __name__ == '__main__':
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    names = sys.argv[1:] or list(RUNS)
    for n in names:
        T, P, L = build(n)
        np.savez(OUT + f'pointmap_{n}.npz', track=T, pts=P, leg=L)
        fig, ax = plt.subplots(figsize=(9, 11))
        ax.scatter(P[:, 0], P[:, 1], s=0.3, c='0.6'); ax.plot(T[:, 0], T[:, 1], 'g-', lw=1.5)
        for lg in sorted(set(T[:, 3])):
            k = np.where(T[:, 3] == lg)[0][0]; ax.text(T[k, 0], T[k, 1], f'L{int(lg)}', color='r')
        ax.set_aspect('equal'); ax.grid(alpha=.3); ax.set_title(f'{n}: dead-reckoned point map'); fig.savefig(OUT + f'pointmap_{n}.png', dpi=80); plt.close(fig)
        print(n, len(T), 'poses', len(P), 'points', 'end', T[-1, :2].round(1))
