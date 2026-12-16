#!/usr/bin/env python3
"""campus_scenarios.py - closed-loop scenarios in the campus digital twin (campus_world.py), NO ROS here (headless
testable; campus_sim_rviz.py only draws them). The decisions are the firmware mirrors that the earlier sims use:
  opensea / opensea_weather / opensea_people : fwmirror.OpenSea (V7 + v12 row offset 7.3 m), end-wall leaky counter
      (sim_open_sea END_INC/DEC/TRIG), front_v8 + front_wall_wide, people rule = STOP and WAIT (never swerve).
      Weather = sim_open_sea.env_noise() models (rain / snow: random near returns + lost beams, low sun: 40 deg blind
      wedge, daylight ghosts 20-34 cm).
  pillar   : leg 1 along the B facade, fwmirror.TurnV9 (structure grid, B-gap anchor + 5.35 m window) with people at the
      turn pillar (sim_people.py scenario types), then the right turn into the open sea.
  corridor : leg 4: fwmirror.Leg4 wall follow, then the v12 walkway rule (sim_l4_walk.py NEW: median heading, edge fit
      0.4-4.5 m, keep 2.1 m, hard clearance 0.9 m), people on the walkway, stop at the KARL glass (END_ASK).
Control: 50 ms motion ticks, the target is rebuilt on every 250 ms scan (like the firmware, see sim_loop_timing.py).
  python3 campus_scenarios.py [scenario ...]      headless run + summary
"""
import math, random, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fwmirror as F, sim_open_sea as SO, campus_world as W
w180 = F.w180
LIDAR_DROP = 0.12
WEATHER = {'clear': {}, 'rain': dict(precip=0.03, drop=0.10), 'snow': dict(precip=0.08, drop=0.25, ghost=0.10),
           'low sun + daylight ghosts': dict(sun=0.30, ghost=0.20)}


class Person:
    def __init__(s, x, y, vx=0.0, vy=0.0, r=0.22, box=None, name='', leave_after=None):
        s.x, s.y, s.vx, s.vy, s.r, s.box, s.name, s.leave_after = x, y, vx, vy, r, box, name, leave_after
        s.leaving = False

    def segs(s): return SO.person_segs(s.x, s.y, s.r)


class Scenario:
    title = ''
    dt = 0.05

    def __init__(s, seed=1):
        s.rng = random.Random(seed); s.E = W.build(); s.SEG = W.segments(s.E)
        s.t = 0.0; s.last_scan = -1.0; s.L = [0] * 90; s.people = []; s.env = {}; s.env_name = 'clear'
        s.sun_c = None; s.ghosts = 0; s.path = []; s.events = []; s.done = False; s.hold = False; s.state = ''; s.v = 0.0
        s.ext = {}                                                  # extra HUD fields

    # ---------------------------------------------------------------- LiDAR (map frame, bins clockwise from the heading)
    def scan(s):
        psi = math.radians(s.yaw); segs = W.near(s.SEG, s.x, s.y) + [g for p in s.people for g in p.segs()]
        L = []
        for i in range(90):
            d = SO.ray(s.x, s.y, psi - math.radians(i * 4 + 2), segs)
            L.append(0 if d is None or s.rng.random() < LIDAR_DROP else max(20, int(round((d + s.rng.gauss(0, 0.02)) * 100))))
        L = [0 if 0 < c < 35 else c for c in L]                      # LidarScan minMm 350
        return s.weather(L)

    def weather(s, L):
        """= sim_open_sea.env_noise(), also remembers the blinded wedge and the ghost count for the display"""
        E, rng = s.env, s.rng; s.sun_c = None; s.ghosts = 0
        if E.get('ghost') and rng.random() < E['ghost']:
            for _ in range(rng.choice((1, 1, 2))):
                i = rng.choice([rng.randrange(0, 20), rng.randrange(60, 90), rng.randrange(20, 40)]); L[i] = rng.randint(20, 34); s.ghosts += 1
        if E.get('sun') and rng.random() < E['sun']:
            c = rng.randrange(90); s.sun_c = c
            for k in range(-5, 6): L[(c + k) % 90] = 0
        if E.get('precip'):
            for i in range(90):
                q = rng.random()
                if q < E['precip']: L[i] = rng.randint(35, 300)
                elif q < E['precip'] + E.get('drop', 0): L[i] = 0
        return L

    def front(s):
        us = 300; psi = math.radians(s.yaw)
        for p in s.people:
            dx, dy = p.x - s.x, p.y - s.y; f = dx * math.cos(psi) + dy * math.sin(psi); sd = -dx * math.sin(psi) + dy * math.cos(psi)
            fs = f - p.r                                                # front ultrasonic hears the person's SURFACE (+-8 deg cone + body)
            if 0.02 < fs < 1.0 and abs(sd) < 0.12 + p.r: us = min(us, int(fs * 100))
        return F.front_v8(s.L, [us, us, us])[0]

    def people_rule(s, fr):
        """firmware: something within 0.6 m for 0.5 s -> STOP and WAIT, go on after 2 s clear (> 1.0 m). Never swerve."""
        if not s.hold:
            if fr < 0.6:
                s.near_t = s.t if getattr(s, 'near_t', None) is None else s.near_t
                if s.t - s.near_t >= 0.5 - 1e-6:                     # firmware: millis() >= 500
                    s.hold = True; s.clear_t = None; s.holds = getattr(s, 'holds', 0) + 1; s.ev('HOLD: person in front, waiting')
                    s.first_hold = getattr(s, 'first_hold', None) or s.t
            else: s.near_t = None
        else:
            if fr > 1.0:
                s.clear_t = s.t if s.clear_t is None else s.clear_t
                if s.t - s.clear_t >= 2.0 - 1e-6: s.hold = False; s.near_t = None; s.ev('RESUME: path clear 2 s')
            else: s.clear_t = None

    def move_people(s):
        for p in s.people:
            if p.box:
                x0, x1, y0, y1 = p.box
                if p.x < x0 or p.x > x1: p.vx = -p.vx
                if p.y < y0 or p.y > y1: p.vy = -p.vy
            if p.leave_after is not None and s.hold and s.t - s.first_hold > p.leave_after and not p.leaving:
                p.leaving = True; px = -math.sin(math.radians(s.yaw)); py = math.cos(math.radians(s.yaw))
                side = 1 if (p.x - s.x) * px + (p.y - s.y) * py >= 0 else -1; p.vx, p.vy = 0.8 * side * px, 0.8 * side * py
            p.x += p.vx * s.dt; p.y += p.vy * s.dt
            if p.leaving and math.hypot(p.x - s.x, p.y - s.y) > 3.0: p.vx = p.vy = 0.0

    def ev(s, txt): s.events.append((round(s.t, 1), txt)); s.events = s.events[-8:]

    def drive(s, tgt, v):
        if s.hold: v = 0.0
        e = w180(tgt - s.yaw)
        if not s.hold: s.yaw = w180(s.yaw + max(-3, min(3, 0.8 * e)) * s.dt + s.bias * s.dt)
        s.x += v * math.cos(math.radians(s.yaw)) * s.dt; s.y += v * math.sin(math.radians(s.yaw)) * s.dt
        s.v = v; s.dist += v * s.dt

    def step(s):
        if s.done: return
        s.move_people()
        if s.t - s.last_scan >= 0.25 - 1e-9:
            s.last_scan = s.t; s.L = s.scan(); s.on_scan()
        s.on_tick(); s.t += s.dt
        if not s.path or math.hypot(s.x - s.path[-1][0], s.y - s.path[-1][1]) > 0.05: s.path.append((s.x, s.y))


# ======================================================================================== OPEN SEA (leg 2)
class OpenSea(Scenario):
    title = 'OPEN SEA - leg 2, T1 -> end wall (fwmirror.OpenSea V7, row 7.3 m)'

    def __init__(s, seed=1, crowd=(), weather=None, leave_s=12.0, turn_err=4.0, bias_dpm=0.0):
        super().__init__(seed)
        s.x, s.y = W.L2(0, 0); s.yaw = -90.0 + turn_err; s.dist = 0.0; s.bias = bias_dpm / 60.0
        s.C = F.OpenSea(-90.0, **dict(F.OpenSea.V7, leg2=38.0, rowoff=W.ROW_OFF)); s.tgt = -90.0; s.end_cnt = 0
        s.weather_plan = weather; s.result = None; s.leave_s = leave_s; s.state = 'L2_OPEN_SEA'
        rng = random.Random(seed + 77)
        for kind in crowd:
            for q in SO.crowd(rng, kind):
                x, y = W.OS(q[0], q[1]); fixed = len(q) > 5
                box = None if fixed or (q[2] == 0 and q[3] == 0) else (W.OS(-5, 0)[0], W.OS(10, 0)[0], W.OS(0, -38)[1], W.OS(0, -1)[1])
                standing_in_path = q[2] == 0 and q[3] == 0 and abs(q[0]) < 1.7 and not fixed
                s.people.append(Person(x, y, q[2], q[3], q[4], box, kind, leave_after=leave_s if standing_in_path else None))
        s.ev('T1 done - open sea starts (heading error +%.0f deg)' % turn_err)

    def on_scan(s):
        if s.weather_plan:
            name = [n for d0, n in s.weather_plan if s.dist >= d0][-1]
            if name != s.env_name: s.env_name = name; s.env = WEATHER[name]; s.ev('WEATHER: ' + name)
        L = s.L
        if not s.hold: s.tgt = s.C.step(L, s.yaw, s.dist, 0.25)
        fr = s.front(); s.fr = fr
        good = s.dist >= 0.85 * 38 and fr <= 1.5 and F.front_wall_wide(L, 1.8)
        if good: s.end_cnt = min(SO.END_TRIG + 2, s.end_cnt + SO.END_INC)
        elif s.end_cnt > 0: s.end_cnt = max(0, s.end_cnt - SO.END_DEC)
        ywall = W.OS(0, -W.LEG2_LEN)[1]
        if s.end_cnt >= SO.END_TRIG:
            gap = s.y - ywall
            s.result = 'END WALL at %.2f m -> T2 right' % gap if gap < 2.1 else 'FALSE END (%.1f m before the wall)' % gap
            s.ev(s.result); s.done = True; s.state = 'T2_TURN' if gap < 2.1 else 'FALSE_END'; return
        s.people_rule(fr)
        s.state = 'HOLD (person ahead)' if s.hold else 'L2_OPEN_SEA'
        s.ext = {'reference': F.OpenSea.NAMES.get(s.C.type, '?'), 'row offset': f"{s.C.off:.2f} m" if s.C.type in (4, 5) else '-',
                 'end counter': f"{s.end_cnt}/{SO.END_TRIG}", 'side error': f"{(s.x - W.L2(0, 0)[0]):+.2f} m"}

    def on_tick(s):
        s.drive(s.tgt, 0.22)
        if s.t > 600: s.done = True; s.result = 'timeout'


# ======================================================================================== PILLAR (leg 1 + T1)
class Pillar(Scenario):
    title = 'LEG 1 - B facade, turn pillar with people (fwmirror.TurnV9)'

    def __init__(s, seed=1):
        super().__init__(seed)
        s.x, s.y = W.L1(0.0, 0.0); s.yaw = 0.0; s.dist = 0.0; s.bias = 0.0; s.tgt = 0.0
        s.T = F.TurnV9(turn_at=20.0); s.turning = False; s.result = None; s.state = 'L1_FOLLOW'; s.wall_d = None
        P = lambda a, lat, **k: Person(*W.L1(a, -lat), **k)              # leg-1 frame, lat = metres to the RIGHT
        s.people = [P(21.6 - 0.4, 0.8, r=0.25, name='standing at the turn pillar'),
                    P(21.6 + 1.0, 2.2, r=0.22, name='beyond the turn pillar'), P(21.6 + 1.5, 2.7, r=0.22, name='beyond the turn pillar'),
                    P(17.0 + 0.5, 1.0, r=0.22, name='at the pillar before'), P(17.0 + 0.5, 1.5, r=0.22, name='at the pillar before'),
                    P(26.0, 1.5, vx=-1.1, r=0.22, name='walking towards the rover', box=(-6, 30, -6, 2)),
                    P(4.0, 3.5, vy=0.0, vx=0.0, r=0.22, name='crossing', box=(-6, 30, -6, 0.9))]
        s.people[-1].vy = 0.6
        s.ev('leg 1 starts: follow the B facade on the left')

    def on_scan(s):
        if s.turning: return
        a = s.dist
        s.T.ingap = 9.0 <= a <= 16.0                                    # firmware: wall_lost .. wall_found = inside the B gap
        if a >= 16.0 and s.T.anchor is None: s.T.set_anchor(16.0); s.ev('B gap end -> anchor 16.0 m, turn window 19.4-23.4 m')
        r = F.wallfit(s.L, True)
        if r and not s.T.ingap: s.wall_d = r[1] if isinstance(r, tuple) else None
        res = s.T.step(s.L, a, s.yaw)
        fr = s.front(); s.people_rule(fr)
        lock = s.T.lock
        s.ext = {'B gap': 'inside (no sightings)' if s.T.ingap else ('passed' if a > 16 else 'ahead'),
                 'structure lock': f"{lock:.1f} m" if lock is not None else '-', 'candidates': str(len(s.T.cand)),
                 'leg distance': f"{a:.1f} m"}
        if res:
            s.result = f"TURN ({res[0]}) at {res[1]:.2f} m (turn pillar at 21.6 m)"; s.ev(s.result); s.turning = True; s.state = 'T1_TURN (full power)'

    def on_tick(s):
        if s.turning:
            s.yaw = w180(s.yaw - 45.0 * s.dt); s.v = 0.0                # pivot right, full power
            if s.yaw <= -90.0: s.yaw = -90.0; s.done = True; s.state = 'T1 done -> OPEN SEA'
            return
        s.state = 'HOLD (person ahead)' if s.hold else 'L1_FOLLOW'
        lat = s.y; s.drive(w180(max(-4, min(4, -12 * lat))), 0.22)       # wall follow keeps the track (the turn decision is the test)
        if s.t > 300: s.done = True; s.result = 'timeout'


# ======================================================================================== CORRIDOR (leg 4)
class Corridor(Scenario):
    title = 'LEG 4 - walkway to the KARL glass (Leg4 wall + v12 walkway rule)'

    def __init__(s, seed=1):
        super().__init__(seed)
        s.x, s.y = W.L4(0.0, 0.0); s.yaw = -90.0; s.dist = 0.0; s.bias = 0.0
        s.wall = F.Leg4(-90.0, dset=1.0); s.phase = 'wall'; s.l4dir = -90.0 + s.rng.gauss(0, 0.3); s.keep = None; s.tgt = -90.0
        s.result = None; s.state = 'L4_WALL'; s.lost_t = None; s.endc = 0
        P = lambda a, l, **k: Person(*W.L4(a, l), **k)
        bx = (W.L4(0, 0)[0] - 1.0, W.L4(0, 0)[0] + 0.6, W.L4(46, 0)[1], W.L4(-2, 0)[1])
        s.people = [P(24.0, 0.0, r=0.24, name='standing on the walkway', leave_after=8.0),
                    P(40.0, -0.3, vy=1.1, r=0.22, name='walking towards the rover', box=bx),
                    P(33.0, 0.4, vy=0.9, r=0.22, name='walking towards the rover', box=bx),
                    P(18.4, 2.0, r=0.22, name='sitting on a bench'), P(21.9, 2.0, r=0.22, name='sitting on a bench')]
        s.ev('T3 done - leg 4: follow the building wall on the left')

    def on_scan(s):
        L, yaw = s.L, s.yaw
        fr = s.front(); s.people_rule(fr)
        a = (W.L4.o[1] - s.y)                                           # along the walkway (south)
        if s.phase == 'wall':
            s.tgt = s.wall.step(L, yaw, s.t)
            if not s.wall.ok and a > 10.0:
                s.phase = 'walk'; s.l4dir = w180(s.wall.wdir + s.rng.gauss(0, 0.3)); s.ev('wall ended at %.1f m -> walkway (median heading)' % a)
        else:
            want = s.l4dir
            fit = F.row_fit(L, 270, 60, 0.4, 4.5, 0.12, 4, 0.6, 0.3)
            if fit and fit[1] < 0:
                d = w180(yaw - fit[0])
                if abs(w180(d - s.l4dir)) <= 12.0:
                    if s.keep is None: s.keep = 2.1; s.ev('left edge found -> keep 2.1 m (v12 taught)')
                    s.l4dir = w180(s.l4dir + max(-0.5, min(0.5, w180(d - s.l4dir))))
                    want = w180(s.l4dir + max(-6.0, min(6.0, 10.0 * (-fit[1] - s.keep))))
            minL = 9.0
            for i in range(55, 81):
                cm = L[i]
                if not cm or cm < 35: continue
                an = math.radians(i * 4 + 2); sd = -cm / 100 * math.sin(an); f = cm / 100 * math.cos(an)
                if abs(f) <= 0.9 and sd >= 0.3: minL = min(minL, sd)
            if minL < 0.9: want = w180(want - max(0.0, min(8.0, 15.0 * (0.9 - minL))))
            want = yaw + max(-10.0, min(10.0, w180(want - yaw))); s.tgt = w180(s.tgt + max(-2.0, min(2.0, w180(want - s.tgt))))
            s.ext['left clearance'] = f"{minL:.2f} m" if minL < 9 else '-'
            if a > 36 and fr <= 1.5 and F.front_wall_wide(L, 1.8) and not s.hold:
                s.endc += 2
                if s.endc >= 6:
                    s.result = 'STOP at the KARL glass (%.2f m) -> END_ASK: drive MANUALLY to H' % fr; s.ev(s.result); s.done = True; s.state = 'END_ASK'
            elif s.endc: s.endc -= 1
        if not s.done: s.state = 'HOLD (person ahead)' if s.hold else ('L4_WALL' if s.phase == 'wall' else 'L4_WALKWAY')
        s.ext.update({'phase': s.phase, 'wall dist': f"{s.wall.d:.2f} m" if s.wall.d else '-', 'along': f"{a:.1f} m", 'side': f"{s.x - W.L4.o[0]:+.2f} m"})

    def on_tick(s):
        s.drive(s.tgt, 0.22)                                            # forward driving ~0.22 m/s (hard rule)
        if s.t > 400: s.done = True; s.result = 'timeout'


SCEN = {
    'opensea': lambda seed=3: OpenSea(seed),
    'opensea_weather': lambda seed=3: OpenSea(seed, weather=[(0, 'rain'), (12, 'snow'), (25, 'low sun + daylight ghosts')]),
    'opensea_people': lambda seed=3: OpenSea(seed, crowd=('walking 20', 'people standing at the store poles (2-4 m left)', 'group of 3 standing in the path (last 30 %)')),
    'pillar': lambda seed=3: Pillar(seed),
    'corridor': lambda seed=3: Corridor(seed),
}

if __name__ == '__main__':
    names = sys.argv[1:] or list(SCEN)
    for n in names:
        for seed in (3, 4, 5):
            S = SCEN[n](seed)
            while not S.done: S.step()
            print(f"{n:16s} seed {seed}: {S.result}  ({S.t:.0f} s sim, holds {getattr(S, 'holds', 0)}, end ({S.x:.2f}, {S.y:.2f}) yaw {S.yaw:.0f})")
            for e in S.events: print('      ', e)
