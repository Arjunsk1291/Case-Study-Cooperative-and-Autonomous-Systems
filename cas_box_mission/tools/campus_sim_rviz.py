#!/usr/bin/env python3
"""campus_sim_rviz.py - the campus DIGITAL TWIN live in RViz 2: campus_world.py (3D campus), the rover model
(rover_urdf.py via robot_state_publisher), the simulated LD20 LiDAR, people, weather and the firmware decisions of
campus_scenarios.py. A HUD window (Tk) beside RViz shows state, events and the scan. Laptop-only: nothing is sent to
the box or the rover.
  source /opt/ros/jazzy/setup.bash
  python3 campus_sim_rviz.py --scenario opensea_weather --speed 3        (run_campus_videos.sh starts everything)
Topics: /world /people /weather (MarkerArray), /scan (LaserScan, frame laser), /path, /taught, tf map -> base_link."""
import sys, os, math, time, json, argparse, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, DurabilityPolicy
from sensor_msgs.msg import LaserScan
from nav_msgs.msg import Path
from geometry_msgs.msg import PoseStamped, TransformStamped, Point
from visualization_msgs.msg import Marker, MarkerArray
from std_msgs.msg import ColorRGBA, String
from tf2_ros import TransformBroadcaster
import campus_world as W, campus_scenarios as CS

LATCH = QoSProfile(depth=1, durability=DurabilityPolicy.TRANSIENT_LOCAL)


def col(rgb, a=1.0): c = ColorRGBA(); c.r, c.g, c.b = (float(v) for v in rgb); c.a = float(a); return c


def yawq(m, yaw): m.pose.orientation.z = math.sin(yaw / 2); m.pose.orientation.w = math.cos(yaw / 2)


class Twin(Node):
    def __init__(s, a):
        super().__init__('campus_digital_twin')
        s.a = a; s.S = CS.SCEN[a.scenario](a.seed); s.nid = 0
        s.pw = s.create_publisher(MarkerArray, '/world', LATCH); s.pp = s.create_publisher(MarkerArray, '/people', 10)
        s.pwx = s.create_publisher(MarkerArray, '/weather', 10); s.ps = s.create_publisher(LaserScan, '/scan', 10)
        s.ppath = s.create_publisher(Path, '/path', 10); s.phud = s.create_publisher(String, '/hud', 10); s.tf = TransformBroadcaster(s)
        s.prd = s.create_publisher(String, '/robot_description', LATCH)
        import rover_urdf; m = String(); m.data = rover_urdf.urdf(); s.prd.publish(m)
        s.publish_world(); s.last_scan_t = -1; s.rng = random.Random(5)
        s.rain = [(s.rng.uniform(-9, 9), s.rng.uniform(-9, 9), s.rng.uniform(0, 4)) for _ in range(450)]
        s.done_at = None

    # ------------------------------------------------------------------------------------------------ static world
    def mk(s, ns, typ, frame='map'):
        m = Marker(); m.header.frame_id = frame; m.ns = ns; m.id = s.nid; s.nid += 1; m.type = typ; m.action = Marker.ADD
        m.pose.orientation.w = 1.0; return m

    def publish_world(s):
        M = MarkerArray(); s.nid = 0
        g = s.mk('ground', Marker.CUBE); g.pose.position.x, g.pose.position.y, g.pose.position.z = 18.0, -40.0, -0.03
        g.scale.x, g.scale.y, g.scale.z = 90.0, 120.0, 0.04; g.color = col(W.COL['paving']); M.markers.append(g)
        for e in s.S.E:
            m = s.mk(e['cls'], Marker.CYLINDER if e['shape'] == 'cyl' else Marker.CUBE)
            hh = min(e['h'], W.DRAW_CUT) if e['cls'] in ('facade', 'grey_bldg', 'store', 'glass') else e['h']   # cut-away buildings
            m.pose.position.x, m.pose.position.y = e['c']; m.pose.position.z = e['z0'] + hh / 2; yawq(m, e['yaw'])
            m.scale.x, m.scale.y, m.scale.z = e['sx'], e['sy'], max(0.005, hh)
            alpha = 0.55 if e['cls'] in ('glass',) else 1.0
            if e['cls'] == 'crown': m.type = Marker.SPHERE; m.scale.z = 2.4; alpha = 0.9
            m.color = col(W.COL[e['cls']], alpha); M.markers.append(m)
        for e in s.S.E:                                                   # labels of the landmarks the logic uses
            if e['name'] in ('turn pillar', 'END BOARD (right)', 'end wall (building north facade)', 'KARL glass (Block I)', 'B gap (recessed entrance)',
                             'parapet', 'grey building', 'Block B facade', 'store front (behind the row)', 'left building front', 'ramp', 'hydrant'):
                t = s.mk('labels', Marker.TEXT_VIEW_FACING); t.pose.position.x, t.pose.position.y = e['c']; t.pose.position.z = min(e['h'] + e['z0'], W.DRAW_CUT) + 0.5
                t.scale.z = 0.32; t.color = col((0.1, 0.1, 0.1)); t.text = e['name'].split(' (')[0]; M.markers.append(t)
        for (x, y), txt in W.ROUTE:
            t = s.mk('route', Marker.TEXT_VIEW_FACING); t.pose.position.x, t.pose.position.y, t.pose.position.z = x, y, 2.8
            t.scale.z = 0.5; t.color = col((0.8, 0.1, 0.1)); t.text = txt; M.markers.append(t)
        ln = s.mk('route', Marker.LINE_STRIP); ln.scale.x = 0.06; ln.color = col((0.85, 0.15, 0.15), 0.6)
        for (x, y), _ in W.ROUTE: p = Point(); p.x, p.y, p.z = x, y, 0.02; ln.points.append(p)
        M.markers.append(ln); s.pw.publish(M)

    # ------------------------------------------------------------------------------------------------ dynamic
    def tick(s, nsteps):
        S = s.S
        for _ in range(nsteps):
            if S.done: break
            S.step()
        now = s.get_clock().now().to_msg()
        t = TransformStamped(); t.header.stamp = now; t.header.frame_id = 'map'; t.child_frame_id = 'base_link'
        t.transform.translation.x, t.transform.translation.y = S.x, S.y; psi = math.radians(S.yaw)
        t.transform.rotation.z, t.transform.rotation.w = math.sin(psi / 2), math.cos(psi / 2); s.tf.sendTransform(t)
        if S.last_scan != s.last_scan_t:
            s.last_scan_t = S.last_scan
            sc = LaserScan(); sc.header.stamp = now; sc.header.frame_id = 'laser'
            sc.angle_min = -math.radians(358); sc.angle_max = -math.radians(2); sc.angle_increment = math.radians(4)
            sc.range_min = 0.35; sc.range_max = 12.0; sc.scan_time = 0.25
            sc.ranges = [(S.L[89 - k] / 100.0 if 35 <= S.L[89 - k] <= 1200 else float('inf')) for k in range(90)]
            s.ps.publish(sc)
        P = Path(); P.header.frame_id = 'map'; P.header.stamp = now
        for x, y in S.path[::3] + S.path[-1:]:
            q = PoseStamped(); q.header.frame_id = 'map'; q.pose.position.x, q.pose.position.y = x, y; q.pose.orientation.w = 1.0; P.poses.append(q)
        s.ppath.publish(P); s.people(now); s.weather(now)
        h = String(); h.data = json.dumps(s.hud()); s.phud.publish(h)

    def people(s, now):
        M = MarkerArray(); s.nid = 0
        d = s.mk('people', Marker.DELETEALL); M.markers.append(d)
        for p in s.S.people:
            moving = abs(p.vx) + abs(p.vy) > 0.01
            near = math.hypot(p.x - s.S.x, p.y - s.S.y) < 1.2
            c = (0.85, 0.1, 0.1) if near else ((0.15, 0.4, 0.85) if moving else (0.95, 0.6, 0.1))
            b = s.mk('people', Marker.CYLINDER); b.header.stamp = now; b.pose.position.x, b.pose.position.y, b.pose.position.z = p.x, p.y, 0.6
            b.scale.x = b.scale.y = 2 * p.r; b.scale.z = 1.2; b.color = col(c); M.markers.append(b)
            hd = s.mk('people', Marker.SPHERE); hd.pose.position.x, hd.pose.position.y, hd.pose.position.z = p.x, p.y, 1.38
            hd.scale.x = hd.scale.y = hd.scale.z = 0.24; hd.color = col((0.93, 0.78, 0.65)); M.markers.append(hd)
            lg = s.mk('people', Marker.CYLINDER); lg.pose.position.x, lg.pose.position.y, lg.pose.position.z = p.x, p.y, 0.0
            lg.scale.x = lg.scale.y = 2 * p.r + 0.5; lg.scale.z = 0.01; lg.color = col(c, 0.25); M.markers.append(lg)
        S = s.S; psi = math.radians(S.yaw)                                # rover halo + heading arrow (the real model is only 0.26 m)
        hl = s.mk('rover', Marker.CYLINDER); hl.pose.position.x, hl.pose.position.y, hl.pose.position.z = S.x, S.y, 0.01
        hl.scale.x = hl.scale.y = 0.9; hl.scale.z = 0.01; hl.color = col((1.0, 0.5, 0.05), 0.45); M.markers.append(hl)
        ar = s.mk('rover', Marker.ARROW); ar.pose.position.x, ar.pose.position.y, ar.pose.position.z = S.x, S.y, 0.03; yawq(ar, psi)
        ar.scale.x, ar.scale.y, ar.scale.z = 0.8, 0.08, 0.04; ar.color = col((1.0, 0.45, 0.0), 0.9); M.markers.append(ar)
        if s.S.hold:
            t = s.mk('people', Marker.TEXT_VIEW_FACING); t.pose.position.x, t.pose.position.y, t.pose.position.z = s.S.x, s.S.y, 1.0
            t.scale.z = 0.4; t.color = col((0.85, 0.05, 0.05)); t.text = 'STOP - waiting'; M.markers.append(t)
        s.pp.publish(M)

    def weather(s, now):
        S = s.S; M = MarkerArray(); s.nid = 0; M.markers.append(s.mk('wx', Marker.DELETEALL)); name = S.env_name
        if name in ('rain', 'snow'):
            snow = name == 'snow'; m = s.mk('wx', Marker.POINTS if snow else Marker.LINE_LIST)
            m.scale.x = 0.05 if snow else 0.01; m.scale.y = 0.06; m.color = col((1, 1, 1) if snow else (0.35, 0.5, 0.85), 0.9 if snow else 0.7)
            fall = (0.08 if snow else 0.9); out = []
            for (dx, dy, z) in s.rain:
                z -= fall
                if z < 0: z += 4.0
                if snow: dx += s.rng.uniform(-0.02, 0.02)
                out.append((dx, dy, z))
                a = Point(); a.x, a.y, a.z = S.x + dx, S.y + dy, z; m.points.append(a)
                if not snow: b = Point(); b.x, b.y, b.z = S.x + dx + 0.02, S.y + dy, z + 0.22; m.points.append(b)
            s.rain = out; M.markers.append(m)
            g = s.mk('wx', Marker.CYLINDER); g.pose.position.x, g.pose.position.y, g.pose.position.z = S.x, S.y, 0.005
            g.scale.x = g.scale.y = 26.0; g.scale.z = 0.01; g.color = col((1, 1, 1) if snow else (0.3, 0.38, 0.5), 0.45 if snow else 0.25); M.markers.append(g)
        if S.sun_c is not None:                                         # low sun: the blinded 40 deg wedge
            c = math.radians(S.yaw) - math.radians(S.sun_c * 4 + 2); m = s.mk('wx', Marker.TRIANGLE_LIST); m.scale.x = m.scale.y = m.scale.z = 1.0
            m.color = col((1.0, 0.85, 0.1), 0.45)
            for k in range(-5, 5):
                for ang in (None,):
                    a0, a1 = c + math.radians(k * 4), c + math.radians((k + 1) * 4)
                    for (px, py) in ((S.x, S.y), (S.x + 8 * math.cos(a0), S.y + 8 * math.sin(a0)), (S.x + 8 * math.cos(a1), S.y + 8 * math.sin(a1))):
                        p = Point(); p.x, p.y, p.z = px, py, 0.25; m.points.append(p)
            M.markers.append(m)
            sun = s.mk('wx', Marker.SPHERE); sun.pose.position.x, sun.pose.position.y, sun.pose.position.z = S.x + 20 * math.cos(c), S.y + 20 * math.sin(c), 2.0
            sun.scale.x = sun.scale.y = sun.scale.z = 2.5; sun.color = col((1.0, 0.8, 0.1)); M.markers.append(sun)
        gh = [i for i in range(90) if 0 < S.L[i] < 35]
        if gh:                                                          # daylight ghosts (20-34 cm, filtered by minMm 350)
            m = s.mk('wx', Marker.SPHERE_LIST); m.scale.x = m.scale.y = m.scale.z = 0.09; m.color = col((1, 0, 0.6))
            for i in gh:
                a = math.radians(S.yaw) - math.radians(i * 4 + 2); p = Point(); p.x, p.y, p.z = S.x + S.L[i] / 100 * math.cos(a), S.y + S.L[i] / 100 * math.sin(a), 0.21; m.points.append(p)
            M.markers.append(m)
        s.pwx.publish(M)

    def hud(s):
        S = s.S
        return dict(title=S.title, scenario=s.a.scenario, t=round(S.t, 1), speed=s.a.speed, state=S.state, weather=S.env_name,
                    ghosts=S.ghosts, sun=S.sun_c is not None, hold=S.hold, people=len(S.people), events=S.events, ext=S.ext,
                    result=getattr(S, 'result', None), L=S.L, done=S.done, dist=round(S.dist, 2))


class HUD:
    """Tk side panel beside RViz (same process)."""
    def __init__(s, geom):
        import tkinter as tk
        s.tk = tk; s.r = tk.Tk(); s.r.title('CAS rover digital twin - HUD'); s.r.geometry(geom); s.r.configure(bg='#FBFBFA')
        W_, H_ = [int(v) for v in geom.split('+')[0].split('x')]; s.W = W_
        s.c = tk.Canvas(s.r, width=W_, height=H_, bg='#FBFBFA', highlightthickness=0); s.c.pack(fill='both', expand=True)

    def draw(s, h):
        c = s.c; c.delete('all'); W_ = s.W; y = 16
        c.create_text(14, y, anchor='nw', text='CAS ROVER - CAMPUS DIGITAL TWIN', font=('Arial', 11, 'bold'), fill='#E07B1A'); y += 24
        c.create_text(14, y, anchor='nw', text=h['title'], font=('Arial', 13, 'bold'), fill='#1F6FB2', width=W_ - 28); y += 64
        c.create_text(14, y, anchor='nw', text=f"sim time {h['t']:6.1f} s   x{h['speed']:g} real time   driven {h['dist']:.1f} m", font=('Arial', 11), fill='#333'); y += 28
        st = h['state']; bg = '#D93025' if ('HOLD' in st or 'FALSE' in st) else ('#188038' if h['done'] else '#1F6FB2')
        c.create_rectangle(14, y, W_ - 14, y + 46, fill=bg, outline=''); c.create_text(W_ / 2, y + 23, text=st, font=('Arial', 16, 'bold'), fill='white'); y += 60
        wx = h['weather']; wtxt = {'clear': 'clear', 'rain': 'RAIN: 3 % random near returns + 10 % lost beams', 'snow': 'SNOW: 8 % near returns + 25 % lost beams + ghosts',
                                    'low sun + daylight ghosts': 'LOW SUN: 40 deg blind wedge (30 % of scans) + daylight ghosts 20-34 cm'}.get(wx, wx)
        c.create_text(14, y, anchor='nw', text='weather', font=('Arial', 10, 'bold'), fill='#777'); y += 18
        c.create_text(14, y, anchor='nw', text=wtxt + (f"   | this scan: {'SUN WEDGE ' if h['sun'] else ''}{h['ghosts']} ghost(s)" if wx != 'clear' else ''), font=('Arial', 11), fill='#222', width=W_ - 28); y += 44
        c.create_text(14, y, anchor='nw', text='firmware logic', font=('Arial', 10, 'bold'), fill='#777'); y += 18
        for k, v in h['ext'].items():
            c.create_text(24, y, anchor='nw', text=f"{k}", font=('Arial', 11), fill='#444'); c.create_text(W_ - 24, y, anchor='ne', text=str(v), font=('Arial', 11, 'bold'), fill='#111'); y += 21
        c.create_text(24, y, anchor='nw', text='people in the scene', font=('Arial', 11), fill='#444'); c.create_text(W_ - 24, y, anchor='ne', text=str(h['people']), font=('Arial', 11, 'bold')); y += 30
        # scan (top view, rover-centred, 4 m), front window +-16 deg
        R = (W_ - 110) / 2; cx, cy = W_ / 2, y + R + 10; sc = R / 4.0
        c.create_oval(cx - R, cy - R, cx + R, cy + R, outline='#ccc'); c.create_oval(cx - R / 2, cy - R / 2, cx + R / 2, cy + R / 2, outline='#e2e2e2')
        for sgn in (-1, 1): a = math.radians(16) * sgn; c.create_line(cx, cy, cx + R * math.sin(a), cy - R * math.cos(a), fill='#f0b070')
        c.create_text(cx + R - 4, cy - 6, anchor='e', text='4 m', font=('Arial', 8), fill='#999'); c.create_text(cx + R / 2 - 4, cy - 6, anchor='e', text='2 m', font=('Arial', 8), fill='#999')
        for i, cm in enumerate(h['L']):
            if not cm: continue
            a = math.radians(i * 4 + 2); d = cm / 100 * sc
            if cm / 100 > 4.0: d = R
            px, py = cx + d * math.sin(a), cy - d * math.cos(a)
            colr = '#e0218a' if cm < 35 else ('#D93025' if cm < 60 and (i < 4 or i > 85) else '#1F6FB2')
            c.create_oval(px - 3, py - 3, px + 3, py + 3, fill=colr, outline='')
        c.create_rectangle(cx - 8, cy - 10, cx + 8, cy + 10, fill='#E07B1A', outline=''); c.create_polygon(cx - 6, cy - 10, cx + 6, cy - 10, cx, cy - 18, fill='#E07B1A')
        y = cy + R + 18
        c.create_text(14, y, anchor='nw', text='LiDAR (LD20, 90 beams, 4 Hz) - blue: returns, red: in the stop window, pink: daylight ghost', font=('Arial', 9), fill='#666', width=W_ - 28); y += 34
        c.create_text(14, y, anchor='nw', text='events', font=('Arial', 10, 'bold'), fill='#777'); y += 18
        for t, e in h['events'][-6:]:
            c.create_text(14, y, anchor='nw', text=f"{t:6.1f} s  {e}", font=('Arial', 10), fill='#222', width=W_ - 28); y += 22 if len(e) < 52 else 36
        c.create_text(14, s.c.winfo_height() - 70, anchor='nw', text='Rules: people in front -> STOP and WAIT (never swerve), gentle stops, full-power turns.\nPython closed loop (fwmirror = firmware logic) in campus_world.py; laptop only.',
                      font=('Arial', 9), fill='#777', width=W_ - 28)
        s.r.update()


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--scenario', default='opensea'); ap.add_argument('--speed', type=float, default=3.0)
    ap.add_argument('--seed', type=int, default=3); ap.add_argument('--hud', default='440x1048+1480+32'); ap.add_argument('--linger', type=float, default=6.0)
    ap.add_argument('--start-delay', type=float, default=0.0)
    a = ap.parse_args(); rclpy.init(); n = Twin(a); hud = HUD(a.hud) if a.hud != 'none' else None
    per = 0.05; t_end = None; t0 = time.time()                        # sim clock = (wall - start delay) x speed (catches up if a frame was slow)
    while rclpy.ok():
        t1 = time.time(); want = max(0.0, (t1 - t0 - a.start_delay) * a.speed)
        n.tick(min(40, max(0, int((want - n.S.t) / n.S.dt))))
        if hud: hud.draw(n.hud())
        if n.S.done and t_end is None: t_end = time.time(); n.get_logger().info(f'RESULT: {n.S.result}')
        if t_end and time.time() - t_end > a.linger: break
        time.sleep(max(0.0, per - (time.time() - t1)))
    open(os.environ.get('SIM_DONE_FILE', '/dev/null'), 'w').write(str(n.S.result))
    n.destroy_node(); rclpy.shutdown()


if __name__ == '__main__': main()
