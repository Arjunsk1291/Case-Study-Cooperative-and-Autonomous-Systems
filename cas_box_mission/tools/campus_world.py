#!/usr/bin/env python3
"""campus_world.py - the B -> I campus as ONE geometry model (single source of truth) for the RViz digital twin.
Map frame = ROUTE_B_to_I.png / build_pointmap.py: start at Block B = (0, 0), x = east (leg-1 direction), y = north,
angles counter-clockwise (like the gyro yaw: right turn = -90).

Each leg has a frame (origin, heading); elements are written in LEG coordinates a = along, l = LEFT (+) / right (-),
so the numbers below read like the logs and the landmark tables:
  leg 1  B facade on the LEFT at 1.5 m (landmark_db leg1_wall_m 1.07-1.60), B gap (recess) 9-16 m, B pillars on the RIGHT
         at 1.4 m every ~4.6 m (point maps of campus_6/9/10.2/11), the last one = turn pillar (turn ~20 m).
  leg 2  OPEN SEA = sim_open_sea.world() (B wall behind, LEFT store-front row 6.3-7.35 m -> v12 taught 7.3 m, left building
         front 3 m at 28-37 m, end board RIGHT 0.9-1.2 m 3-5 m before the end wall, end wall 40 m from the B wall).
  leg 3  arcade: the end wall continues as the LEFT wall at ~0.9 m (arcade_wall_m 0.72-1.08), arcade pillars right,
         building corner after 8.5 m (arcade_len_m 8.3-10.5) -> T3 left.
  leg 4  walkway (landmark_leg4_db.json): building wall LEFT 1.0 m for 12 m, then benches/hydrant LEFT ~1.9 m with the
         lawn/mud behind, drain grate, ramp + concrete parapet/railing RIGHT ~1.0 m (17-18 m after the wall end), the grey
         building LEFT ~2.0 m, KARL glass (Block I) ~30 m after the wall end.
Element = dict(cls, shape 'box'|'cyl'|'slab', centre/size in MAP coords, h (height), z0, yaw, ray (LiDAR sees it)).
segments() returns the LiDAR-visible outline segments in the format of sim_open_sea.ray().
DRAW_CUT: buildings are DRAWN cut away at 2.6 m so the follow camera can see the rover (h keeps the real height; the LD20
beam is at ~0.2 m, so the cut changes nothing for the LiDAR)."""
import math

DRAW_CUT = 2.6         # drawn height of building walls (cut-away view)
ROW_OFF = 7.3           # v12 taught row offset (landmark_db: 6.27-7.35 m)
LEG2_LEN = 40.0         # B wall -> end wall (sim_open_sea world)


class Frame:
    def __init__(s, ox, oy, deg): s.o = (ox, oy); s.p = math.radians(deg); s.deg = deg

    def __call__(s, a, l):
        c, sn = math.cos(s.p), math.sin(s.p)
        return (s.o[0] + a * c - l * sn, s.o[1] + a * sn + l * c)


L1 = Frame(0.0, 0.0, 0.0)                      # rover on y = 0 heading east
OS = lambda xs, ys: (22.4 + xs, 1.5 + ys)       # sim_open_sea local (x = LEFT of a south-going rover = east) -> map
L2 = Frame(22.4, 0.5, -90.0)                   # open sea: start after T1, heading south
L3 = Frame(22.4, -37.6, 180.0)                 # arcade: heading west, end wall 0.9 m on the left
L4 = Frame(13.3, -37.6, -90.0)                 # walkway: heading south along the building's west facade

COL = dict(facade=(0.86, 0.62, 0.60), grey_bldg=(0.74, 0.76, 0.79), glass=(0.55, 0.78, 0.95), pillar=(0.80, 0.80, 0.78),
           concrete=(0.72, 0.72, 0.70), board=(0.25, 0.30, 0.38), bench=(0.55, 0.38, 0.22), hydrant=(0.85, 0.12, 0.10),
           trunk=(0.40, 0.28, 0.18), crown=(0.25, 0.55, 0.25), grate=(0.35, 0.35, 0.35), pole=(0.45, 0.45, 0.48),
           paving=(0.93, 0.92, 0.89), strip=(0.50, 0.50, 0.52), lawn=(0.42, 0.62, 0.30), mud=(0.45, 0.36, 0.26),
           railing=(0.75, 0.75, 0.78), ramp=(0.68, 0.62, 0.70), store=(0.90, 0.88, 0.80), steps=(0.62, 0.62, 0.60))


def _box_from(F, a0, a1, l0, l1, h, cls, ray=True, z0=0.0, name=''):
    """axis-aligned box in a leg frame (a0..a1 along, l0..l1 lateral) -> map element"""
    c = F((a0 + a1) / 2, (l0 + l1) / 2)
    return dict(cls=cls, shape='box', c=c, sx=abs(a1 - a0), sy=abs(l1 - l0), h=h, z0=z0, yaw=F.p, ray=ray, name=name)


def _box_map(x0, x1, y0, y1, h, cls, ray=True, z0=0.0, name=''):
    return dict(cls=cls, shape='box', c=((x0 + x1) / 2, (y0 + y1) / 2), sx=abs(x1 - x0), sy=abs(y1 - y0), h=h, z0=z0, yaw=0.0, ray=ray, name=name)


def _cyl(c, r, h, cls, ray=True, z0=0.0, name=''):
    return dict(cls=cls, shape='cyl', c=c, sx=2 * r, sy=2 * r, h=h, z0=z0, yaw=0.0, ray=ray, name=name)


def build(row_off=ROW_OFF):
    E = []
    # ---------------------------------------------------------------- Block B (north of leg 1 / behind the open sea)
    wall_t = 0.4
    for a0, a1 in ((-6.0, 9.0), (16.0, 48.0)):                          # facade line l = 1.5, B gap 9-16 m
        E.append(_box_from(L1, a0, a1, 1.5, 1.5 + wall_t, 9.0, 'facade', name='Block B facade'))
    E.append(_box_from(L1, 9.0, 16.0, 7.0, 7.4, 9.0, 'facade', name='B gap (recessed entrance)'))
    E.append(_box_from(L1, 8.6, 9.0, 1.5, 7.0, 9.0, 'facade')); E.append(_box_from(L1, 16.0, 16.4, 1.5, 7.0, 9.0, 'facade'))
    E.append(_box_from(L1, -6.0, 48.0, 1.9, 14.0, 9.0, 'facade', ray=False, name='Block B'))        # building body (visual)
    E.append(_box_from(L1, 23.0, 23.4, 1.1, 1.5, 2.2, 'board', name='sign pillar'))
    for a in (3.2, 7.8, 12.4, 17.0, 21.6, 28.4, 32.9):                  # B pillars (21.6 = turn pillar = gap end 16.3 + 5.35; 28.4/32.9 east of the strip)
        E.append(_box_from(L1, a - 0.18, a + 0.18, -1.58, -1.22, 3.6, 'pillar', name='turn pillar' if a == 21.6 else 'B pillar'))
    # ---------------------------------------------------------------- OPEN SEA (leg 2), sim_open_sea.world() geometry
    y = -9.5; k = 0
    while y > -24:                                                       # store-front row: tree grate + trunk + stakes + pole
        x0, y0 = OS(row_off, y)
        E.append(_box_map(x0 - 0.05, x0 + 0.05, y0 - 0.6, y0 + 0.6, 0.25, 'grate', name='tree grate'))
        E.append(_cyl(OS(row_off + 0.6, y), 0.13, 3.0, 'trunk', name='tree'))
        E.append(_cyl(OS(row_off + 0.6, y), 1.6, 2.4, 'crown', ray=False, z0=2.6))
        E.append(_cyl(OS(row_off + 0.95, y + 0.2), 0.05, 1.2, 'pole')); E.append(_cyl(OS(row_off + 0.3, y + 0.25), 0.05, 1.2, 'pole'))
        E.append(_cyl(OS(row_off, y - 2.0), 0.06, 3.5, 'pole', name='lamp pole'))
        y -= 4.0; k += 1
    E.append(_box_map(OS(row_off + 2.6, 0)[0], OS(row_off + 9, 0)[0], OS(0, -25)[1], OS(0, -8)[1], 4.5, 'store', name='store front (behind the row)'))
    for yy in (-12.0, -20.0): E.append(_cyl(OS(3.0, yy), 0.07, 3.0, 'pole', name='store pole (left ~3 m)'))   # real left returns 2.5-4 m
    xb = OS(3.0, 0)[0]; E.append(_box_map(xb, xb + 4.5, OS(0, -37)[1], OS(0, -28)[1], 6.0, 'grey_bldg', name='left building front'))
    xe = OS(-1.0, 0)[0]; E.append(_box_map(xe - 0.06, xe + 0.06, OS(0, -37.5)[1], OS(0, -35.0)[1], 1.6, 'board', name='END BOARD (right)'))
    ye = OS(0, -LEG2_LEN)[1]
    E.append(_box_map(14.3, 30.8, ye - 0.4, ye, 8.0, 'facade', name='end wall (building north facade)'))
    E.append(_box_map(14.3, 30.8, ye - 12.0, ye - 0.4, 8.0, 'facade', ray=False, name='building'))
    E.append(_box_map(22.25, 22.55, ye, 1.5, 0.01, 'strip', ray=False, name='tactile strip'))
    # ---------------------------------------------------------------- leg 3 arcade (wall = end wall), arcade pillars right
    for a in (1.5, 5.5): E.append(_box_from(L3, a - 0.18, a + 0.18, -2.7, -2.34, 3.5, 'pillar', name='arcade pillar'))
    # ---------------------------------------------------------------- leg 4 walkway
    E.append(_box_from(L4, -1.0, 12.0, 1.0, 1.4, 8.0, 'facade', name='leg-4 wall (building west facade)'))
    for a in (14.0, 17.6, 21.2, 24.8):
        E.append(_box_from(L4, a, a + 1.6, 1.9, 2.3, 0.45, 'bench', name='bench'))
    E.append(_cyl(L4(19.6, 2.0), 0.15, 0.8, 'hydrant', name='hydrant'))
    E.append(_box_from(L4, 12.5, 29.0, 2.4, 9.0, 0.02, 'lawn', ray=False, name='lawn / mud (left)'))
    E.append(_box_from(L4, 12.5, 29.0, 1.6, 2.4, 0.015, 'mud', ray=False))
    E.append(_box_from(L4, 26.0, 26.4, -1.0, 1.4, 0.012, 'grate', ray=False, name='drain grate'))
    E.append(_box_from(L4, 28.0, 36.0, -0.9, 1.4, 0.12, 'ramp', ray=False, name='ramp'))
    E.append(_box_from(L4, 28.0, 42.0, -1.15, -0.95, 0.75, 'concrete', name='parapet'))
    E.append(_box_from(L4, 28.0, 42.0, -1.07, -1.03, 0.25, 'railing', ray=False, z0=0.9, name='railing'))
    for k in range(6): E.append(_box_from(L4, 28.0, 42.0, -1.2 - 0.6 * k, -1.8 - 0.6 * k, 0.05, 'steps', ray=False, z0=-0.15 * (k + 1), name='steps (drop, right)'))
    E.append(_box_from(L4, 30.0, 44.0, 2.0, 2.4, 9.0, 'grey_bldg', name='grey building'))
    E.append(_box_from(L4, 30.0, 44.0, 2.4, 14.0, 9.0, 'grey_bldg', ray=False))
    E.append(_box_from(L4, 43.0, 43.25, -6.0, 2.0, 4.0, 'glass', name='KARL glass (Block I)'))
    E.append(_box_from(L4, 43.25, 52.0, -14.0, 2.0, 7.0, 'grey_bldg', ray=False, name='Block I'))
    return E


def _outline(e):
    if e['shape'] == 'cyl':
        r = e['sx'] / 2; n = 8 if r > 0.1 else 4; cx, cy = e['c']
        P = [(cx + r * math.cos(2 * math.pi * k / n), cy + r * math.sin(2 * math.pi * k / n)) for k in range(n)]
    else:
        c, sn = math.cos(e['yaw']), math.sin(e['yaw']); hx, hy = e['sx'] / 2, e['sy'] / 2; cx, cy = e['c']
        P = [(cx + px * c - py * sn, cy + px * sn + py * c) for px, py in ((-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy))]
    return [(P[k], P[(k + 1) % len(P)]) for k in range(len(P))]


def segments(E=None):
    """LiDAR-visible outline segments; things lower than the LD20 beam (~0.2 m) are not hit"""
    E = E or build()
    return [s for e in E if e['ray'] and e['h'] + e['z0'] >= 0.2 and e['z0'] <= 0.3 for s in _outline(e)]


def near(segs, x, y, r=12.5):
    out = []
    for s in segs:
        (ax, ay), (bx, by) = s
        if min(ax, bx) - r <= x <= max(ax, bx) + r and min(ay, by) - r <= y <= max(ay, by) + r: out.append(s)
    return out


ROUTE = [(L1(-1.0, 0), 'B start'), (L1(22.2, 0), 'T1 right'), (L2(37.4, 0), 'T2 right (end wall)'), (L3(9.3, 0), 'T3 left'),
         (L4(42.0, 0), 'stop at the KARL glass (I)')]
