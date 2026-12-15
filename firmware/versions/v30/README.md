# BOX firmware v30

**Summary:** end board any side (V30_EB_ANY), start-align window, log29 fixes.  
**Base version:** v29.  
**Sketch folder (committed):** `firmware/versions/v30/cas_box_mission_30/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v30 | `firmware/versions/v30` | v29 | `V30_EB_ANY` end board, start-align window | compiled only | `2026-12-15_v30_campus` leg 2 / 20.9 m (Snow mode on dry tiles) | field-tested, failed |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v30/cas_box_mission_30` then `tools/box.sh flash firmware/versions/v30/cas_box_mission_30` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v30/cas_box_mission_30/cas_box_mission_30.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v30/INSTRUCTIONS.md`


#### v30: flash folder cas_box_mission_30 (Arduino IDE or tools/box.sh flash deliverables/30_BOX/cas_box_mission_30). Page/tab say **Mission v30**. v30 = v29 (as flashed) + 7 log29 fixes, each behind a V30_* switch in RouteMission.h (set to 0 to fall back to v29). See REPORT_30.md.

#### v30 field checks
1. Start align: place the rover up to 8 m from the B wall (either side). No wall -> message "no wall line within 8 m (left X.X m)": move the rover, it does not wander.
2. Open Sea: watch for "end board ... correcting" even when "past the store front" never appears; the end wall (long line ahead <= 8 m) should straighten the heading near the end and trigger the right turn.
3. Front ultrasonic stuck (LiDAR clear) while not in HOLD: after 4 s standing it creeps 25 cm to test it.
4. No corner stops on legs 1-3 while the front is clear beyond 3 m; Open Sea people stop at 1.0 m again.

The v29 text below still applies.

#### v29: flash folder cas_box_mission_29 (Arduino IDE or tools/box.sh). New: "Calibrate IMU" button + live wheel speeds on the page; faster speeds; obstacle stop 15-20 cm short (ramped). See REPORT_29.md. The text below is from 28a and still applies.

#### v28a – instructions (field)

v28 = 27E (Snow mode unchanged, behind its web switch; default Normal) + the I→K fixes of NEW_PLAN §4 ("27F") + the IMU review items. Not flashed, not field-tested.

#### Flash
Open `cas_box_mission_28a/cas_box_mission_28a.ino` in the Arduino IDE (ESP32 Dev Module, Default partition), or `tools/box.sh flash deliverables/28a_BOX/cas_box_mission_28a`. No .bin files. The phone page, the full page and the browser tab all say **v28a** – check this after flashing.

#### New rover: setup and IMU (bench, before any driving)
Open `http://192.168.(10+NN).1/setup` (rover on the bench, wheels free, no mission running – the page refuses changes otherwise).
1. **Box number**: enter, save, restart the box. SSID `CAS-Box-NN`, password `CASboxNN`, IP, channel and start trim follow from it.
2. **Wait for the gyro**: keep the rover completely still after power-on. The page shows `cal = [sys, gyro, acc, mag]`. Start nothing while the red line "gyro not calibrated" is shown (gyro must be 3; usually 1–2 s). **mag is n/a** (IMUPLUS mode, the magnetometer is not used) – ignore it, also sys.
3. **Nose-up test**: rover flat, press 1; lift the front ~10 cm; press 2. The page stores the pitch sign (+ = nose up) and clears the level offsets.
4. **Level zero**: rover still on flat ground, press "Level zero" (~2 s). Offsets are capped at ±5°.
5. **Check by hand**: tilt nose up → pitch positive; tilt right side down → roll positive; flat → both within ±1°. Restart the box and check the values are still there (NVS).
6. No BNO055 offset save/restore is used (not needed in IMUPLUS; see PRAKASH_IMU.md). New in v28: if the IMU gives no good sample for 1.5 s, the box restarts the BNO055 by itself (at most every 10 s), keeps the yaw, and waits for gyro cal ≥ 1. Serial shows `[imu] no good sample 1.5 s - BNO055 begin() again`. If you see that line in a log, report it.

#### Field-test order (from NEW_PLAN §5, with the v28 checks)
Each step only after the previous one passed. One person walks beside the rover with the stop ready. Every run: `Log_run` + video, new run number.

| # | Test | Log | Pass |
|---|---|---|---|
| 0 | Bench: flash v28, `/setup` as above, tilt by hand | pitch/roll, NVS after reboot | pitch sign right; level ±1°; tilt stop at 15°; values survive reboot; pages say v28 |
| 1 | Parked at the I pole, 3 headings, wheels off | LiDAR, wall fit, K line bits | I wall fit in ≥ 40 % of scans; K line never set at the pole |
| 2 | Pole manoeuvre only ×3 (stop when phase 32 starts) | events, wheel commands | no opposite-sign wheels; clearance ≥ 0.3 m |
| 3 | Rail to K ×5 | wall distance, K gate source, messages | rail 3.0–3.9 m; K turn starts within 2 m of the face; 0 ramp2 entries; if the message is "v28: end of the I wall …" or "v28: glass right ahead (front US) …", note where it fired |
| 3b | **Pane check** ×2: drive the rail toward the hidden K pane (LiDAR does not see it) | front US, messages | the rover turns onto K or stops (front US ≤ 0.45 m); **never touches the glass** |
| 4 | Ramp guard: start 30° left ×2 | pitch, guard messages | arcs right before the ramp edge |
| 5 | Full I→H ×3 | everything | K reached, no gravel/glass contact, parked or a clean stop; along K the rover should keep ~1.2 m from the glass; "v28: drifting right of K - lining up" is allowed, more than 3 per run = report |

Stop the session at once on any contact, any opposite-sign wheel tick, or any saw-like piece (forward/back < 0.5 s).

#### Switches (RouteMission.h / BuildConfig.h; each `#ifndef`, so a build flag `-DV28_X=0` also works)
| switch | default | what |
|---|---|---|
| `V28_RAIL_EXIT` | **0** | phase-32 K turn when the I wall ends + front US < 0.6 m; **v28 fix: only on a real rail (last wall fit 3.0-3.9 m, driving along it)** |
| `V28_PANE_GUARD` | **0** | front US <= 0.45 m on 3 scans, LiDAR clear, pole behind -> K turn (phase 32) |
| `V28_POLE_SIDE` | 1 | pole / bin front-right < 0.8 m: ease left, ramp-guard right arc waits |
| `V28_K_CENTER` | **0** | K follow to band centre 1.2 m + drift line-up |
| `V28_PANE23` | 0 | phase-23 US HOLD (off: stops the K follow on ground echoes) |
| `V28_IMU_REINIT` | 1 | BNO055 begin() again after 1.5 s without a good sample (fault guard) |
| `V28_SNOW_RAIL` | **0** | **Snow mode only**: I rail keeps the farthest parallel left line; snow line at the captured offset |
| `V28_SNOW_KGATE` | **0** | **Snow mode only**: a K-face line counts only within 1.2 m of the map K (4.8 m past the pole, odometry) |
| `V28_SNOW_L4` | **0** | **Snow mode only**: leg-4 walkway (after the wall) keeps the farthest parallel left line; snow line at the captured offset |

Why each default: REPORT_28.md §2. Shipped I→K = 27E/27D plus `V28_POLE_SIDE`; it is identical to 27D on all 176 sim starts. Field-test messages "v28: end of the I wall …", "v28: glass right ahead …" and "v28: drifting right of K …" cannot appear with these defaults.

Normal mode does not use any `V28_SNOW_*` code (every branch is gated by the Snow latch).

#### Snow start-board offset (new /setup field)
The Snow filter uses the start sign board at a fixed offset right of the path. It could not be calibrated from the logs. 27E: the calib run hung; only the end board (1.45 m) was calibrated.
- It is now a `/setup` value "Snow start-board offset", stored in NVS `boxsetup/sboff`. Default **1.85 m** (the 27E design value).
- **0 = start board not used.** This is the safe choice if the first Snow run shows an early correction of about 5° near the start.
- Allowed values: 0.8-2.5 m. Refused while a mission runs.
- To calibrate it: in a Normal-mode run, note the board's distance right of the rover where the store-front path starts.

#### New in v28a
- `V28A_SNOW_EW` = 1. **Snow mode only, Open Sea leg 2:**
  - A long (≥ 4 m) wall ahead and roughly perpendicular to the path, within 12 m, slowly corrects the path direction (0.5° per scan). This counters gyro drift near pile P4.
  - Field check: in Snow runs the rover should reach the end wall within 0.6 m of the path.
  - Note in the log if the rover turns toward a snow pile instead.
- `V28A_KEV` = 0 and `V28A_KDRIFT` = 0: test switches, off (REPORT_28a.md §2).
- Everything else is as in v28. Normal mode is bit-identical to v28.
- **Box 8 is the default.** Connect to `CAS-Box-08` / `CASbox08`, then open http://192.168.18.1. The dashboard shows "Box number", and its link opens /setup. Do the nose-up test once: the box-8 pitch sign is unverified.
- **Gyro calibration is automatic.** After you press Start, the rover waits (max 30 s) until gyro cal is 3 and it stands still. Keep it still.
- **Auto-resume:** nothing waits for Resume except your own STOP. A US_BLIND that does not clear in 10 s triggers a gentle reverse arc.
- **Stall guard:** on the whole route, a stuck rover speeds up gently, by at most +0.15.

#### Dashboard (v30)
- Speed dial: shows the commanded/ramped rover speed (no wheel encoders) and L/R wheels.
- Manual drive (open the "Manual drive" box): pick speed, hold a button. Up = straight, curved arrows = arc left/right (forward), bottom corners = reverse arcs, down = straight back. Release = gentle stop.
- RAMP 3 s: hold - the rover speeds up smoothly to the chosen speed in 3 s; release - it slows down over 3 s.
- Changing forward <-> reverse: the rover stops gently and waits 0.6 s first.

### `firmware/versions/v30/REPORT_30.md`


#### REPORT v30 (from log29: mis_002 (4).bin, mis_001 (24).bin)

Base: v29 exactly as flashed (29_BOX untouched). Compiled (flash 96 %), not simulated, not field-tested. Parking and I->K logic unchanged.

#### Findings (log29)
- End board search never armed: it required "past store" (`_cp >= 2`), which never became true -> no board align, rover did not see the end of Open Sea.
- Start align "can't see wall": wall search window 4-6 m; rover placed further away -> "Not started".

#### Fixes (RouteMission.h switches, 1 = on)
| Switch | Change |
|---|---|
| V30_EB_ANY | End board check armed in the whole Open Sea (sensors only, no distance gate). Before "past store" only with strict gates: right line 0.7-2.5 m, >= 0.9 m long, parallel +-12 deg, end wall ahead <= 8 m. |
| V30_END_WALL | Normal mode: long (>= 4 m) end-wall line ahead <= 8 m pulls the heading 0.5 deg/scan (28a snow logic), also pulls a wrong board alignment; a disagreeing (>5 deg) board ref is dropped. Seen wall or board arms the end-wall stop/turn even without the checkpoint. |
| V30_US_ART_GO | US artefact probe also outside HOLD (cmd 0 >= 4 s, steady US-only block, LiDAR clear >= 1.2 m); curve US block muted during the 25 cm probe. |
| V30_CORNER_CLR | Legs 1-3: no corner stop while the front LiDAR is clear > 3 m. |
| V30_SEA_HOLD | Open Sea seaHoldM 1.0 m (not 0.53 m). |
| V30_EB_FAST | Board accepted after 3 fits 150 ms apart (was 4 x 250 ms). |
| V30_SO_HINT | Start align wall search to 8 m (nav range, any side); "no wall" messages show the left LiDAR distance. Orient turn only after a wall is confirmed (unchanged rule). |

Kept: ramped stops, same-sign wheels, inner >= 0.05, rest >= 0.6 s, no saw/pivot, sensor-event triggers.

#### Dashboard update (v30)
- Speedometer dial (main + min page): needle + m/s = average of the L/R wheel outputs (commanded + ramped, no encoders), per-wheel L/R output and command readout under it. Updates with the 500 ms status poll.
- Manual pad: speed selector (0.15-0.30). Left/Right = forward curved arc (inner = 0.4 x outer); reverse-left/right arcs (same sign negative). Never an in-place pivot: the ESP32 also converts any opposite-sign pad command into a forward arc, inner wheel >= 0.05.
- RAMP 3 s button (hold): `/mis/ramp?v=` - ESP32 ramps 0 -> selected speed in 3 s; release = 3 s ramped stop.
- ESP32 manual shaper (RouteMission MANUAL): pad commands ramp in over 1 s and out over 1 s (never a step to 0); a direction change ramps down, rests >= 0.6 s, then starts. GentleDrive ramps on top. Autonomous route, parking and I->K untouched.
- Min page now shows the manual pad (was FULL-only). Flash 96 % (1,264,280 B).

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v30/work`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-15_v30_campus` | `mis_001 (25).bin` | 2026-12-15 | v30 | ? | ? | 2/20.9 | 193 s | pause_stop_button paused | analysis/2026-12-15_v30/ |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-12-15_v30_campus/WhatsApp Video 2026-12-15 at 13.16.22.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
