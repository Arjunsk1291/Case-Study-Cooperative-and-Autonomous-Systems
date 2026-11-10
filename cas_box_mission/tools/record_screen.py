#!/usr/bin/env python3
"""record_screen.py - records the WHOLE laptop screen (eDP-1, 1920x1080 at +0+0 on DISPLAY :1), not a cropped window.
Frames are streamed to an H.264 MP4 (no RAM buffering) at a fixed frame rate; if a grab is late the last frame is
repeated so the video keeps real time.
  python3 record_screen.py out.mp4 --max 120 [--until FILE] [--fps 15] [--bbox 0,0,1920,1080]
Stops after --max seconds or 1.5 s after FILE exists (campus_sim_rviz.py writes it when the scenario ends)."""
import sys, os, time, argparse
import cv2, numpy as np
from PIL import ImageGrab

ap = argparse.ArgumentParser(); ap.add_argument('out'); ap.add_argument('--max', type=float, default=120); ap.add_argument('--until', default=None)
ap.add_argument('--fps', type=float, default=15); ap.add_argument('--bbox', default='0,0,1920,1080'); ap.add_argument('--display', default=':1')
a = ap.parse_args(); bb = tuple(int(v) for v in a.bbox.split(',')); w, h = bb[2] - bb[0], bb[3] - bb[1]
import shutil, subprocess, signal
if shutil.which('gst-launch-1.0') and '--no-gst' not in sys.argv:          # GStreamer: X11 grab + x264 in C (full frame rate)
    fr = int(a.fps)
    cmd = ['gst-launch-1.0', '-e', 'ximagesrc', f'display-name={a.display}', f'startx={bb[0]}', f'starty={bb[1]}', f'endx={bb[2] - 1}', f'endy={bb[3] - 1}',
           'use-damage=false', 'show-pointer=false', '!', f'video/x-raw,framerate={fr}/1', '!', 'videoconvert', '!', 'video/x-raw,format=I420', '!',
           'x264enc', 'speed-preset=veryfast', 'bitrate=8000', 'key-int-max=60', '!', 'video/x-h264,profile=high', '!', 'mp4mux', '!', 'filesink', f'location={a.out}']
    p = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); t0 = time.time(); stop_at = None
    while time.time() - t0 < a.max:
        if a.until and stop_at is None and os.path.exists(a.until): stop_at = time.time() + 1.5
        if stop_at and time.time() >= stop_at: break
        if p.poll() is not None: break
        time.sleep(0.1)
    p.send_signal(signal.SIGINT); p.wait(timeout=60)
    cap = cv2.VideoCapture(a.out); nf = cap.get(cv2.CAP_PROP_FRAME_COUNT); fps = cap.get(cv2.CAP_PROP_FPS)
    print(f'gstreamer: {int(nf)} frames, {nf / max(fps, 1):.1f} s at {fps:g} fps, {int(cap.get(3))}x{int(cap.get(4))} -> {a.out}'); sys.exit()
vw = cv2.VideoWriter(a.out, cv2.VideoWriter_fourcc(*'avc1'), a.fps, (w, h))
if not vw.isOpened(): vw = cv2.VideoWriter(a.out, cv2.VideoWriter_fourcc(*'mp4v'), a.fps, (w, h))
t0 = time.time(); n = 0; last = None; stop_at = None; dup = 0
while True:
    now = time.time() - t0
    if now >= a.max: break
    if a.until and stop_at is None and os.path.exists(a.until): stop_at = now + 1.5
    if stop_at is not None and now >= stop_at: break
    due = int(now * a.fps) + 1                                          # frames that should exist by now
    if n < due:
        f = cv2.cvtColor(np.asarray(ImageGrab.grab(xdisplay=a.display, bbox=bb).convert('RGB')), cv2.COLOR_RGB2BGR)
        while n < int((time.time() - t0) * a.fps):                      # late: repeat the previous frame to keep time
            vw.write(last if last is not None else f); n += 1; dup += 1
        vw.write(f); n += 1; last = f
    else:
        time.sleep(max(0.0, (n / a.fps) - (time.time() - t0)))
vw.release(); print(f'{n} frames ({dup} repeated), {n / a.fps:.1f} s at {a.fps:g} fps, {w}x{h} -> {a.out}')
