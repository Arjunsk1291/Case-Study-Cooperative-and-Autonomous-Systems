# R07 simulation workspace — TH Deggendorf Block B → Block H

This is an isolated simulation branch; it does not change the firmware on `main`.

## University terrain and route
The outdoor terrain is based on the official TH Deggendorf campus block diagram and building index:
- [Official THD campus map](https://www.th-deg.de/Hochschule/anfahrt)
- [Map Deggendorf and building index (PDF)](https://www.th-deg.de/Fakult%C3%A4ten/agw/Guide-LSI.pdf)

The public drawing labels the buildings and their relative positions, but it is not a metric survey with exact coordinates, footprints, entrance positions or pedestrian path centerlines. The terrain `terrain/dit_deggendorf_b_to_h.json` therefore has status `SCHEMATIC_APPROXIMATION_NOT_SURVEYED`. It is useful for path-planner tests, not for claiming precise campus navigation. The Block B → H approach is only a candidate until checked against actual walkways and entrances on site.

## Known robot geometry and simulated hardware
- Known rover planform from supplied project context: 0.30 m long × 0.20 m total width.
- Box enclosure size, wheel track/radius, caster layout and several sensor mounting angles are editable estimates; measure these to improve geometric fidelity.
- Five ultrasonic sensors are represented in firmware order: front, left, right, back, front angled.
- LiDAR is modeled as 90 bins at 4° spacing and up to 3.5 m.
- BNO055 yaw is simulated. The physical rover has no wheel encoders; any Gazebo odometry topic is simulator-only.

## Start now: standalone 2D simulator
```bash
cd simulation/tools
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python3 r07_campus_sim.py
```
Controls: **A** run route B→H, **P** pause, **Space** stop, **R** reset, **WASD/arrows** manual drive, **+/- or mouse wheel** zoom, **Esc** quit. The route planner inflates buildings by the rover's circumscribed radius plus a margin. On reaching the H approach point, the simulator latches `FINISHED` and holds both commands at zero.

Run a headless planner check:
```bash
python3 r07_campus_sim.py --self-test
```

## ROS 2 / Gazebo Classic 3D model
`ros2_ws/src/r07_description` contains a URDF/Xacro model with chassis, separate CAS Box enclosure, differential-drive wheels, LiDAR, five ultrasound rays and IMU sensor. `ros2_ws/src/r07_simulation` contains an outdoor campus world with schematic building prisms. Building heights are placeholders.

```bash
cd simulation/ros2_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build --symlink-install
source install/setup.bash
ros2 launch r07_simulation r07_world.launch.py
```
This optional launch targets ROS 2 + Gazebo Classic `gazebo_ros_pkgs`. ROS/Gazebo compatibility depends on your Ubuntu/ROS distribution. If unavailable, use the standalone 2D simulator first.

## LiDAR signature plotting
```bash
python3 simulation/tools/scan_to_polar_map.py --label END_SCAN_entrance
```
This creates a polar plot and CSV from the final inside-washroom signature as confirmed by the operator. A single-pose scan is not a map and does not estimate x/y. The indoor washroom signature and outdoor Block B→H campus terrain are separate simulation assets.

## Before using the route on real hardware
Measure the real walkable path, entrance coordinates, building offsets and route width; verify ramps/steps/roads/access restrictions. Confirm R07 sensor orientation, mounting heights, wheel track/radius, and box enclosure dimensions. Simulation success alone does not validate hardware safety or navigation performance.


## Photo-derived campus terrain details

The photo-enrichment inventory is in [`terrain/photo_detail_overlay.json`](terrain/photo_detail_overlay.json). It records the features visible in the user-provided stills/video: small cobbles, a transverse raised curb/threshold, slab-paving transitions, a covered colonnade with columns, tactile guide rails and dot pads, circular flush ground covers, linear drainage grates, wet-surface zones, Campus Store pavilion cues, D/E signs and optional pedestrian stop/yield scenarios.

**Important coordinate note:** the feature inventory is descriptive and does not provide a surveyed campus coordinate transform. The fully photo-enriched package generated in this conversation contains the detailed mesh and Gazebo SDF with representative model-local positions. The simpler branch terrain JSON uses a different, smaller coordinate frame; do not copy the photo detail coordinates into it without transforming/re-aligning them first.

The curb's lower centre crossing is a simulation hypothesis. The images show a raised transverse edge, but not the exact height or proof of a lowered crossing. Dimensions, route alignment, wet-friction settings and ramp grades remain estimates and must be surveyed before considering real-world use.

---

## Strip simulation - "position once, then drive straight" (2026-11-07)

`strip_sim.py` = model + strategies + policy search. `plot_paths.py` -> `paths.png`.
Results: `sim_output.txt`, `sim_results.json`, `sim_good_start.json`, `sim_mount_cal.json`.

## Model (numbers from our measurements)
| part | value | source |
|---|---|---|
| heading hold | Kethan PD, max turn 2.8 deg/s at v 0.20, ~1 s response | log3 (34.4 deg/s per unit wheel difference) |
| crab (slides sideways while pointing straight) | outdoor -6.5 +-1.5 deg, indoor 0 +-1.5 (guess) | logs 026-028 |
| gyro bias drift | 0.02-0.03 deg/s | BNO055 standing tests |
| camera snapshot | detect 90 % indoor / 80 % dark strip / 20 % grooved; 5-10 % false alarms; 3 px / 2 deg noise; scale 150-600 px/m (unknown); mounting angle +-2 deg; 5 % link loss | route video, bench tests |
| pivot (align turn) | +-2 deg | trim runs |
| view | camera sees only a narrow floor band: strip must be within ~10-40 cm sideways | 120 px wide image |

Scenarios: indoor 2 m belt to a wall; outdoor plaza 1 (36 m, dark strip); final straight (24 m, grooved strip).
"On strip" = within 10 cm (indoor) / 50 cm (outdoor) at the end. The rover NEVER stops because of the camera.

## Results (1000 random episodes each)
Good start = strip in view (<= 6 cm off) and < 10 deg off (the page can require "Strip FOUND" before a start).

| strategy | indoor 2 m on strip | plaza 36 m on strip | plaza: reach facade within 2 m | snapshots |
|---|---|---|---|---|
| A gyro only (camera dead) | 36 % | 8 % | 29 % | 0 |
| B align once (1 snapshot) + straight | 61 % | 5 % | 21 % | 1 |
| F align 3 snapshots + verify + outdoor crab prior | 80 % | 15 % | 59 % | 6 |
| BEST (policy search) | 82 % (median 4.9 cm) | 45 % (median 81 cm) | 69 % | 8 indoor / 34 plaza |
| BEST + camera angle calibrated | **88 % (3.8 cm)** | **52 % (39 cm)** | - | same |

BEST policy (cross-entropy method, 12 x 30 policies x 450 episodes): align with 4 snapshots + verify, merge to the
strip over 1.4 m, outdoor crab prior on, check every 2.6 m with 2 snapshots, small corrections (angle gain 0.1,
offset gain 0.4, max 7.8 deg per check), ignore implausible snapshots (angle > 18 deg, offset > 0.7 m),
crab learning 0.35.

Stress tests of BEST (normal start): camera dead -> indoor 15 % / plaza 4 %; link 50 % lost -> 46 % / 19 %;
pixel scale 2.5x wrong -> 51 % / 18 %; camera mounted 8 deg off -> 12 % / 5 %; crab x2 -> 50 % / 15 %;
**camera sign reversed -> 4 % / 1 %** (corrections push the wrong way).

## What this means
1. **Biggest failure = the start**: if the strip is not in view (or a false detection is trusted), the align never
   happens and the rover leaves at its start angle (the steep red lines in paths.png).
   -> start only with "Strip FOUND" in 2 of 3 snapshots; otherwise search (small pivots) or refuse. Never trust 1 snapshot.
2. **Indoors (2 m) "align once + straight" works** (80-88 %). No checks needed: 1 deg error = 3.5 cm over 2 m.
3. **Outdoors (36 m) one alignment is not enough**: 1 deg = 0.63 m, a snapshot is +-2 deg, and the crab (6.5 deg,
   invisible to the gyro) adds metres. Needed: measured crab prior + a few check snapshots (every ~2.5 m, 2 each).
   Even then the strip itself is reached in ~half the runs; the facade (big target) within 2 m in ~70 %.
4. **Calibrate the camera once**: "Set centre" (sideways offset) AND "Set straight" (angle zero) - halves outdoor error.
5. **Verify the direction once** (strip to the right -> page says RIGHT): a reversed sign is the worst failure.
6. **Grooved strip (final straight)**: the camera finds it only ~20 % -> do not rely on it; use the left wall / LiDAR there.
7. Camera on demand: each snapshot reuses the same frame buffer (nothing piles up); idle otherwise.

Limits: the scale (px/m), look distance and indoor crab are guesses until measured (test step 2 of
cas_box_drive/README.md); the outdoor detection rates come from a phone video, not the rover camera.
