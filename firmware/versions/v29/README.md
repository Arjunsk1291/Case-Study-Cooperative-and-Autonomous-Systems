# BOX firmware v29

**Summary:** log28 fixes, IMU calibrate button, faster speeds, late ramped stop.  
**Base version:** v28a.  
**Sketch folder (committed):** `firmware/versions/v29/cas_box_mission_29/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v29 | `firmware/versions/v29` | v28a | log28 fixes, speed, late ramped stop | replays | `2026-12-15_v29_campus` leg 2 / 37.6 m | field-tested |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v29/cas_box_mission_29` then `tools/box.sh flash firmware/versions/v29/cas_box_mission_29` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v29/cas_box_mission_29/cas_box_mission_29.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v29/INSTRUCTIONS.md`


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

### `firmware/versions/v29/REPORT_29.md`


#### v29 (from 28a) - log28 fixes + speed + late ramped stop

#### log28 (mis_001 (23).bin, build v28)
- False obstacle at Open Sea 24.6 m (248-350 s): the front ultrasonic held 32-40 cm while the LiDAR front was clear (4.2 m); pitch +6-7 deg on a bump = ground/kerb echo. The US <35 cm and v24 <45 cm rules kept HOLD going indefinitely. Lifting it 1 cm right moved the reading to 52 cm (> 45), so it drove on. The same artefact caused 444 s (37 cm, wall at 2.1 m) and the T1-end ultrasound_block.
- Drift: heading held within +-1 deg. Rover 8 needs a total trim of about +0.17 (right wheel +0.07), but the start trim was -0.046, so it pulled after every start/resume until the learning caught up. GPS was unusable (hdop 255).
- IMU: yaw changed 0.06 deg over 20 s standing still, so no separate calibration is needed (the v28a gyro-cal start gate is enough). A button was added anyway.
- Speed: cruise 0.22 (0.23 m/s); 90 deg turns took 25-29 s (reverse 0.20/0.40 cap, 5.5 s pieces).

#### Changes (each behind a define / marked [v29] or [28a-L28])
| item | old | new |
|---|---|---|
| cruise legs 1-3 / Open Sea (`speed`) | 0.22 | 0.30 |
| leg 4 (`l4Speed`) / look mode | 0.30 / 0.22 | 0.36 / 0.26 |
| cruise cap | 0.45 | 0.50 |
| turn rate / forward / reverse speed | 11 deg/s / 0.20 / 0.20 | 16 / 0.30 / 0.30 |
| reverse outer cap | 0.40 | 0.50 |
| forward piece | 0.70 m | 0.90 m |
| bypass still-time `avoidS` | 7 s | 3 s |
| box 8 start trim | -0.046 | +0.17 |
| obstacle stop `holdM` / Open Sea `seaHoldM` | 0.60 / 1.00 m | speed-based 0.40-0.60 m (V29_STOP_LATE) |
- V29_STOP_LATE (computed from the cruise speed, not the momentary output, so there is no stop-go when restarting from a hold): the ramp start is computed from the current speed: 0.18 m + 0.6 s reaction + soft ramp (GentleDrive vSoft 0.30/s, unchanged) = 0.53 m at 0.30, so the rover stands 15-20 cm short. Every stop still ramps; there is no step to 0. Floor 0.40 m because the LiDAR is blind below 0.35 m.
- V28B_US_ART: a block seen only by the US, with the LiDAR clear >= 1.2 m, the rover still and the reading steady for 4 s, starts a creep probe of up to 25 cm at <= 0.15 (the LiDAR still guards).
  - If the reading comes >= 10 cm closer, the object is real and it stops as before.
  - If it does not, the US front is ignored only while its reading stays within ±10 cm of the artefact value AND the LiDAR front stays clear (>= 1.2 m); re-enabled at once when the US changes by > 10 cm either way or the LiDAR sees something < 1.2 m ahead (sensor events only, no distance rule). The turn US block is muted too.
  - New log events: 105 us_artefact, 106 us_real, 107 us_probe.
- LiDAR: navigation uses <= 8 m (Sensors::lidarCm); the log keeps the full 12 m (lidarRawCm). Record size is unchanged, so there is no load on the ESP32.
- Dashboard (main + min, gz regenerated):
  - live wheel line: commanded L/R and output L/R in m/s, plus gyro cal x/3. The rover has no encoders, so the output is the ramped command sent.
  - "Calibrate IMU" button: runs /setup level zero, then shows gyro cal, pitch and roll. /setup is kept.
- Not touched: parking, I->K logic, turn geometry rules (same-sign wheels, inner >= 0.05, 0.6 s rest before reversing).
- Verification: compile only plus a diff review. No simulations, at the user's request.
- Risk: Open Sea now stops at ~0.53 m instead of 1.0 m, so the bypass has less room to arc around (set seahold via /mis/set if needed; it is recomputed each tick while V29_STOP_LATE=1).
- Compile: 1262288 bytes, 96.3 %.

### `firmware/versions/v29/STATUS.txt`


11:50 v29 step0: folder from 28a + L28 US-artefact probe; 28a restored untouched
11:53 v29: changes done, docs written, compiling
11:55 v29 DONE: compile 96.3%, zip built, no sims (user)
11:56 v29: US mute now sensor-based (+-10 cm, LiDAR clear), recompiled 96.3%, rezipped

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v29/work`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-15_v29_campus` | `mis_001 (24).bin` | 2026-12-15 | v29 | ? | Snow (per REPORT_31) | 1/1.0 | 53 s | lidar_ghost_ignored paused | - |
| `2026-12-15_v29_campus` | `mis_002 (4).bin` | 2026-12-15 | v29 | ? | Snow (per REPORT_31) | 2/37.6 | 588 s | pause_stop_button paused | - |

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
