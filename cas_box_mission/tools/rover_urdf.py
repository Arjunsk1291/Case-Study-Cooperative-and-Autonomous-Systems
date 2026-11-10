#!/usr/bin/env python3
"""rover_urdf.py - URDF of the CAS kit rover for RViz: Waveshare WAVE ROVER (4WD, ~0.26 x 0.20 m) + the ESP32 sensor box
on top + the LD20 LiDAR. Fixed joints only (no joint_state_publisher needed). Frames: base_link (ground centre, x forward),
laser (LD20 optical centre, x forward, REP-103).
  python3 rover_urdf.py > rover.urdf"""


def urdf():
    def box(name, sx, sy, sz, x, y, z, rgba, parent='base_link'):
        return f"""
  <link name="{name}"><visual><origin xyz="0 0 0"/><geometry><box size="{sx} {sy} {sz}"/></geometry>
    <material name="{name}_m"><color rgba="{rgba}"/></material></visual></link>
  <joint name="{name}_j" type="fixed"><parent link="{parent}"/><child link="{name}"/><origin xyz="{x} {y} {z}"/></joint>"""

    def cyl(name, r, l, x, y, z, rgba, roll=0.0, parent='base_link'):
        return f"""
  <link name="{name}"><visual><origin xyz="0 0 0" rpy="{roll} 0 0"/><geometry><cylinder radius="{r}" length="{l}"/></geometry>
    <material name="{name}_m"><color rgba="{rgba}"/></material></visual></link>
  <joint name="{name}_j" type="fixed"><parent link="{parent}"/><child link="{name}"/><origin xyz="{x} {y} {z}"/></joint>"""

    s = '<?xml version="1.0"?>\n<robot name="cas_wave_rover">\n  <link name="base_link"/>'
    s += box('chassis', 0.26, 0.17, 0.065, 0.0, 0.0, 0.075, '0.12 0.12 0.13 1')
    s += box('top_plate', 0.24, 0.16, 0.006, 0.0, 0.0, 0.111, '0.25 0.25 0.27 1')
    for nm, x, y in (('wheel_fl', 0.085, 0.105), ('wheel_fr', 0.085, -0.105), ('wheel_rl', -0.085, 0.105), ('wheel_rr', -0.085, -0.105)):
        s += cyl(nm, 0.04, 0.035, x, y, 0.04, '0.05 0.05 0.05 1', roll=1.5708)
        s += cyl(nm + '_hub', 0.018, 0.037, x, y, 0.04, '0.85 0.55 0.10 1', roll=1.5708)
    s += box('sensor_box', 0.16, 0.12, 0.07, -0.01, 0.0, 0.149, '0.95 0.55 0.12 1')          # ESP32 sensor box (orange)
    s += box('us_front', 0.02, 0.045, 0.02, 0.135, 0.0, 0.085, '0.2 0.5 0.9 1')               # front ultrasonic
    s += cyl('lidar_base', 0.028, 0.012, 0.03, 0.0, 0.190, '0.1 0.1 0.1 1')
    s += cyl('lidar_head', 0.022, 0.022, 0.03, 0.0, 0.207, '0.2 0.2 0.22 1')
    s += '\n  <link name="laser"/>\n  <joint name="laser_j" type="fixed"><parent link="base_link"/><child link="laser"/><origin xyz="0.03 0 0.207"/></joint>'
    return s + '\n</robot>\n'


if __name__ == '__main__': print(urdf())
