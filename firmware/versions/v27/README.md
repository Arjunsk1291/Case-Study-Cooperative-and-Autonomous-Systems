# BOX firmware v27

**Summary:** I pole bollard rule (RL/CEM) + B wall at 4-6 m.  
**Base version:** v26.2.  
**Sketch folder (committed):** `firmware/versions/v27/cas_box_mission_v27/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v27 | `firmware/versions/v27` | v26.2 | I pole bollard rule (RL/CEM), B wall 4–6 m | 8 log replays, holdout | `2026-12-06_v27_campus` leg 2 / 33.5 m (tilt pause) | field-tested |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v27/cas_box_mission_v27` then `tools/box.sh flash firmware/versions/v27/cas_box_mission_v27` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v27/cas_box_mission_v27/cas_box_mission_v27.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v27/INSTRUCTIONS.md`


#### v27 BOX (v27b, 06.12.) = v26.2 + I pole "bollard rule" (RL-trained) + B wall at 4-6 m
Flash: `tools/box.sh flash deliverables/v27_BOX/cas_box_mission_v27` or Arduino IDE, 115200, never "Erase All Flash". Legs 1-3 / Open Sea / obstacle avoidance = v26.2 (log replay: identical motor commands).

#### Bollard rule (I pole -> K -> H)
1. FACE: arcs until the I pole is dead ahead (±4.2°) at 1.60 m, pole position re-fitted from the LiDAR every scan.
2. BACK: rest 0.65 s, straight back 0.29 m, rest.
3. TURN: car-like turn to walkway heading − 41.2°.
4. GO 0.79 m, then the existing K glass logic and H parking.
Values found by reinforcement learning (CEM, 17 rounds, real LiDAR map), learning_curve.png.

#### Fixes (switches in RouteMission.h)
- FIX1-4 (training): odometry during turns, face line = walkway direction, clutter tolerance, turn-heading limit −30..+5°.
- FIX5 (log replay 21/26.2): old "object ahead -> back off, 40° from current heading" escape is OFF until the rule is done (bin behind the pole triggered it; this caused the v26/26.2 crash).
- FIX6 (log replay 24/26): stalled approach -> recovery now starts the rule.
- FIX7 (log replay 20): LiDAR loses the pole during the approach -> start the rule (it re-finds the pole). Sensor based, no distance.

#### Sim results
- Replay of every v20+ log (20, 21, 22, 24, 25, 26, 26.2, v23.5) from 2 s before the pole, real map + bin + square column: 8/8 parked at H, 0 contacts, min 0.5 m from the bin, 1.3 m from the column (log_replay_8_runs.json).
- Training hold-out (before FIX5-7): 30/30 ramp-exit, 11/11 real pole moments.

#### v27b: no-mud rule (06.12.), switch `V27B_NOMUD` (RouteMission.h:124)
Rule: after the I-pole TURN, the rover drives to the K glass and follows it to H on the paved strip. The gravel/mud bed west of the drain (x < 0.3 m, y -8.7..-21 m in the I-pole frame, the column's far side included) is never entered. Only the LiDAR is used; there are no distance or time triggers.
- K glass: in phase 22 a left line only counts as K if it runs across the walkway (corridor −90° ±30°). The pole, the bin or the I corner just after the TURN no longer count (RouteMission.cpp:1916). The window ends once K is followed at ≤ 3.0 m (cpp:1934).
- K line on the left more than 2.0 m away → steer left toward it, never away from K (cpp:1967).
- Square column, an optional landmark (`_cbSee`, cpp:1989): an isolated 0.15–0.45 m LiDAR object, more than 4 m from the pole and first seen on the right. Ahead: the rover steers so it passes ≥ 1.9 m left of the column, so the column stays on its RIGHT. If the column shows up on the left (the mud side), the rover makes a car-like turn back toward K, at most 3 times. Near the column, the "object beside" escape turns LEFT (cpp:929).
- The bollard rule and its 7 trained parameters are unchanged. Legs 1–3, Open Sea and leg-1 avoidance are untouched.

#### Ramp-exit evidence (Campus 25, the reference run)
- Video ~482–496 s: ramp, I wall plus handrail on the left, parapet plus railing on the right. The railing ends at ~496–498 s, and from ~500 s the bollard and bin are ahead (ramp_exit_evidence/c25_470.jpg). The pole stop and reverse are at ~520–531 s (c25_517.jpg).
- Log: `railing` event at 492 s (odometry 20.9 m). The pole stop is at 520 s (odometry 28.6 m, front 1.47 m), so the exit is ~7–8 m before the pole. IMU pitch is +4..6° from 458 to 530 s, so pitch does not mark the exit.
- Campus 24 / 26.2 (earlier ground-truth report): railing ends at x −8.0 / −7.7.
- Map: parapet ends at x −8.2, I wall at y 2.6.
- Sim start: x −7.7, y 0.95 ±0.5, heading 0 ±10°.

#### Sim world world_v27b.json
Ghost thin object at (−3.72,−0.37) removed. Bin = 0.3 m cylinder at (0.38,0.10). Column (−1,−8.85) kept. MUD polygons are no-go: any footprint corner inside = failure 'mud'.

#### v27b-2: no escape + K glass bridge (06.12.), switches `V27B_NOESC`, `V27B_KBRIDGE` (RouteMission.h)
- `V27B_NOESC`: the old v23.5 pole-zone escape (back off / turn) is OFF for the rest of leg 4 once the bollard rule has started.
- `V27B_KBRIDGE`: the K glass is partly invisible to the LiDAR (Campus 22: a ~5 m hole, the rover drove through it). After the TURN, LiDAR returns near the expected K line go into a line fit in odometry coordinates relative to the pole, and holes are bridged. Noise filter (checked offline on the real leg-4 logs, 0 false triggers): a return must be seen in >= 3 of 5 scans at the same place (0.25 m). Per 0.5 m strip only the nearest return counts, so things seen through the glass do not. The line needs >= 3 strips over >= 1 m, slope <= 15 deg, and must lie within 0.6 m of the expected line. Before any return, the expected line (4.9 m past the pole, across the walkway) is used. If the straight path would reach the line within 1.2 m, the rover does the normal "K face ahead: arc right, K on the left". When there is no K return beside it, phase 23 keeps the distance band to the bridged line.
- Sim world: the missing K pane is contact-only (`glass_contact`, no LiDAR return) and has 4 thin frame posts (r 4 cm, ~1.1 m apart) that the LiDAR can see.

#### v27b verification (lib ih_kb2 = this source)
- 8 log replays (log_replay_8_runs.json): 8/8 parked (rear-H 0.88-0.93 m), 0 mud, 0 contacts, the pole escape never fired. Campus 22 is fixed (K face seen at 1.7 m).
- Same 8 replays WITHOUT the frame posts: 7/8 parked; Campus 22 = contact at 71 s (open: with a pure invisible hole the noise-filtered bridge relies on the expected line only).
- 3 sim videos from the ramp exit (sim_videos/): 3/3 parked at H.
- Flash 95 %. The 30-start noise set and the CEM were not run (time).

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v27/holdout_final.json`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27/learning_curve.png`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27/log_replay_8_runs.json`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27/ramp_exit_evidence`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27/sim_videos`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27/world_v27b.json`

Simulation videos (local files, not uploaded):
- `firmware/versions/v27/sim_videos/1_far_left_near_I_wall.json`
- `firmware/versions/v27/sim_videos/1_far_left_near_I_wall.mp4`
- `firmware/versions/v27/sim_videos/2_left.json`
- `firmware/versions/v27/sim_videos/2_left.mp4`
- `firmware/versions/v27/sim_videos/3_right_of_pole.json`
- `firmware/versions/v27/sim_videos/3_right_of_pole.mp4`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-06_v27_campus` | `mis_001 (20).bin` | 2026-12-06 | v27 | ? | ? | 2/33.5 | 359 s | pause_tilt paused | - |
| `2026-12-06_v27_campus` | `v25 test run/mis_003 (2).bin` | 2026-12-06 | v27 | ? | ? | 4/38.5 | 612 s | ar_try recover | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-12-06_v27_campus/v27.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
