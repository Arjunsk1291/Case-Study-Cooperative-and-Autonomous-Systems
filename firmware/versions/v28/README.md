# BOX firmware v28

**Summary:** I->K fixes, IMU fault guard, snow extensions off.  
**Base version:** 27E.  
**Sketch folder (committed):** `firmware/versions/v28/cas_box_mission_28/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v28 | `firmware/versions/v28` | 27E | I→K fixes (NEW_PLAN §4), IMU fault guard, snow extensions off | regression set | `2026-12-15_v28_campus` leg 2 / 46.3 m (Snow mode, US false obstacle) | field-tested |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v28/cas_box_mission_28` then `tools/box.sh flash firmware/versions/v28/cas_box_mission_28` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v28/cas_box_mission_28/cas_box_mission_28.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v28/INSTRUCTIONS.md`


#### v28 – instructions (field)

v28 = 27E (Snow mode unchanged, behind its web switch; default Normal) + the I→K fixes of NEW_PLAN §4 ("27F") + the IMU review items. Not flashed, not field-tested.

#### Flash
Open `cas_box_mission_28/cas_box_mission_28.ino` in the Arduino IDE (ESP32 Dev Module, Default partition), or `tools/box.sh flash deliverables/28_BOX/cas_box_mission_28`. No .bin files. The phone page, the full page and the browser tab all say **v28** – check this after flashing.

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

### `firmware/versions/v28/REPORT_28.md`


#### v28 – report (14 Dec 2026, takeover)

v28 is 27E plus the I→K fixes of NEW_PLAN §4, the IMU fault guard, a Snow start-board setup value, and Snow-mode extensions (I rail, K gate, leg 4). The Snow-mode extensions are built but OFF. Not flashed, not field-tested.

**Flash:** 1 259 244 B = **96.07 %** (`work/compile_final.log`; limit 97 %).

#### 1. I→K regression (details: REGRESSION.md)
- **The harness was fine.** 27D rebuilt in the v28 harness reproduces 27D start by start.
- **The 24–37 % came from stale libs.** They were built from an early v28 source in which the front-US pane / rail-end guards had no "pole behind" gate. Those guards fired at the pole and bin, and the rover turned onto "K" 5 m early, into gravel. Re-running that lib gives 3/18.
- The predecessor's later source was never scored. It still lost starts, because the `V28_RAIL_EXIT` / `V28_PANE_GUARD` US-triggered K turns fired 4–6 m before K.
  - Cases: after a wrong near "I wall" fit, after heading-failsafe line-ups, and on an object beside the pole zone.
  - Partly fixed, sensor-only: the rail exit now needs a real rail (last wall fit 3.0–3.9 m, driving along it).
  - Full set: each of RAIL_EXIT and PANE_GUARD alone still loses one 27D start (27C any54, 46 "D3 right 20"; both fired 4–6 m before K).
  - An odometry "≥ 3 m past the pole" veto fixed both. The supervisor ruled it a distance gate, so it was removed.
  - **RAIL_EXIT and PANE_GUARD therefore ship 0.**
  - A sensor-only K-side evidence gate (opaque K concrete y < −5 / I-wall end, see K_LIDAR_RESEARCH.md) is the next step; it is not built.

#### 2. Each fix, by the numbers (ON only if ≥ 27D on every set with no start lost)
| switch | default | evidence | decision |
|---|---|---|---|
| `V28_RAIL_EXIT` (rail 3.0–3.9 m fix kept in code) | **0** | full 176: loses 27C any54 (fires at x≈0.7, 4 m before K, false front-US echo after line-ups) | OFF: loses a start; the odometry veto that fixed it is a distance gate |
| `V28_PANE_GUARD` | **0** | full 176: loses 46 "D3 right 20" (fires at x≈−0.9 on an object beside the pole zone) | OFF: same reason |
| `V28_POLE_SIDE` | **1** | subset identical to 27D; kept both lost starts in the attribution runs | ON |
| `V28_K_CENTER` | **0** | subset 17/18 vs 16 and gravel 4→1, but parks 10→8 (2 parking timeouts + 1 gravel while parking at H; parking code untouched) | OFF: loses parks |
| `V28_PANE23` | 0 | phase-23 US HOLD: 15/18, 6 parks | OFF |
| `V28_IMU_REINIT` | 1 | fault guard only (PRAKASH_IMU rec. 1) | ON |
| `V28_SNOW_RAIL` + `V28_SNOW_KGATE` | **0** | I→K with snow lines (27C/4): 11/18 with them vs 12/18 without (−Campus 19, −any49, +any13) | OFF: not a pure win |
| `V28_SNOW_L4` | **0** | leg 4 closed loop in snow: 22/24 with or without it, identical runs | OFF: no effect |
| Snow start-board offset (`/setup` sboff) | 1.85 m | not calibratable from the logs (27E calib hung); 0 = board not used | setup value, default = 27E |

#### 3. Final I→K result (27D vs v28 default, 176 starts, same seeds)
Final config = 27E I→K + `V28_POLE_SIDE` (+ IMU fault guard). See REGRESSION.md §4 for the per-start table.

| set | n | 27D reached K | v28 reached K | 27D parked | v28 parked |
|---|---|---|---|---|---|
| 27C | 71 | 63 (88.7 %) | 63 (88.7 %) | 42 | 42 |
| 46 | 45 | 37 (82.2 %) | 37 (82.2 %) | 29 | 29 |
| HO | 60 | 55 (91.7 %) | 55 (91.7 %) | 39 | 39 |

LOST: []

Zero starts lost or gained. Held-out set (60 new starts, seeds 50000+): identical to 27D.

#### 4. Snow mode
### Open Sea, CLOSED LOOP with the real firmware (`work/snow/snow_cl.py`; seeds 30000+, 120 runs)
- World and LiDAR are those of the 27E design sim. Snow mode is forced on in a scratch build.
- ok = the firmware ended leg 2 ≤ 3.7 m before the end wall with |e| ≤ 0.6 m.

| firmware | snow | no snow |
|---|---|---|
| v28 Snow mode | **90.0 %** (0 hits; 6 stuck HOLD/recover near P4, 3 off, 3 ramp) | **100 %** |
| 27E Snow mode | 90.0 % (identical runs) | 100 % |
| Normal mode | 73.3 % | – |

- v28 = 27E on the Open Sea, and Snow mode beats Normal by 16.7 points.
- **Snow mode is 2.5 points below the 27E Python design sim (92.5 %).** Not fixed: in the 6 P4 cases the rover is 1.5–1.9 m left of the path at the end wall.
- Findings on the 27E design claims:
  1. **`V24_LM_CP` = 0.** The "strict Snow end-wall check" (`SnowKF::past`) is therefore dead code. Both modes end after `0.85 × leg2ExpM` (36 m) of odometry. The sim world is 30.5 m, so the sim builds use `leg2ExpM` 29 (scratch copies only).
  2. In closed loop the heading failsafe ("turning back") fires in Snow, then the rover realigns and finishes. It is not the 0/38 dead end that the open-loop replay suggested.

### I→K with snow lines (viewer snow model in the real map, firmware closed loop, 27C stride 4)
| build | reached K | contact | ramp2 |
|---|---|---|---|
| no snow, same harness (`is_v28snow_nosnow.json`) | 15/18 | 2 | 0 |
| snow, shipped (Normal = Snow, snow switches off) | 12/18 | 2 | 0 |
| snow, SNOW_RAIL + KGATE on | 11/18 | 3 | 0 |

- The requirement "snow ≥ no-snow minus a small margin" is **not met** (−3 starts against the same harness without snow).
- The losses are pile contacts near the pole and gravel after detours. They are not snow lines being read as the wall, so the rail/K-gate logic does not help.

### Leg 4 (T3 → I ramp), firmware closed loop (`work/snow/l4_cl.py`)
- Snow: 22/24 reach the ramp entrance, with or without `V28_SNOW_L4`.
- No snow: 2/3 (1 mud), the same in both builds.

#### 5. Normal mode: identical
Replay diff (`diff_fw_all.py`, all logged runs, fuzz 3):
- v28 with the V28 I→K switches off vs 27E: **PASS, bit-identical** (552 runs, 41 logs, 10.8 M ticks; `work/diff_finoff.log`)
- v28 as shipped vs 27E: **PASS, bit-identical** (`work/diff_fin.log`; the logs never reach phase 32 with an object front-right < 0.8 m, so POLE_SIDE stays silent)

#### 6. Rules
- 0 opposite-sign wheel time in every closed-loop run. Minimum rest before reverse ≥ 0.69 s (`score28.py` min_rest on `f_28h.json`).
- K turns use 27A `_startTurn` (car-like arcs).
- K-face identification is unchanged from 27D: a LiDAR line along the K direction, which a pole or bin does not give.
- Parking untouched.

#### 7. Open
- Open Sea Snow: 90.0 % < 92.5 %.
- I→K in snow: −3 starts against no snow.
- K_CENTER needs parking-side work (out of scope).
- During one 4-start attribution check, about 8 sims ran at once for a few minutes.

### `firmware/versions/v28/STATUS.txt`


18:34 step0: killed stale ih28/simslot sims (8 workers > 6 rule); starting harness check 27Dfin vs 27Dref
18:52 step1: harness OK - 27D rebuilt in v28 harness = 16/18 (27C stride-4 subset), same as original 27Dfin; regression is in firmware; bisect running (27E, 28none, 28all, only_<fix>)
19:10 step2: bisect subset (27C/4, 18 starts): 27E=28none=16/18; current 28all=15/18 (loses Campus 20, any57 -> gravel). 24-37% came from libs built with V28_PANE23=1. singles running
19:34 step3: singles: RAIL_EXIT 14/18 (cause: fires right after pole before I wall fitted -> early K turn -> gravel; fixed: needs _dLast>0), PANE_GUARD 16, K_CENTER 17 (parking timeouts +), POLE_SIDE 16. Snow code added (V28_SNOW_RAIL/KGATE/L4, sboff setup value). running p23 + fixed build
19:50 step4: 24-37% root cause = old 28a/28b libs (no _poleBehind gate: front-US pane/rail guard fired at pole/bin -> early K turn -> gravel; re-run 28a subset 3/18). current src 15/18: RAIL_EXIT fires near pole after wrong 1.7-2.5 m wall fit -> fixed (rail 3.0-3.9 m + along); testing fx4
19:56 step5: fx4 subset 17/18 (27D 16/18, none lost). full runs started: fx4 all 176 + 27D HO 60
20:03 step5b: user rule - K_CENTER default 0 (subset parking 10->8). full runs: 28def(all 176) -> 27D HO -> fx4(K_CENTER on)
20:11 step6: Open Sea snow closed-loop harness built (work/snow/snow_cl.py). Found: V24_LM_CP=0 so 27E strict end check is inactive (end = odometry gate 0.85*leg2ExpM in both modes); sim world 30.5 m vs leg2ExpM 36 -> sim builds use leg2ExpM 29. running 28/27E snow+nosnow
20:24 step7: Open Sea firmware closed-loop (seeds 30000+, 120): v28 Snow mode snow 90.0% (108 ok, 0 hits, 6 timeouts near P4), no-snow 100%; 27E runs next; then leg4 + I->K snow sims queued
20:41 step7b: Open Sea closed loop: Snow v28=27E 90.0% snow / 100% no-snow; Normal in snow 73.3%. leg4+I->K snow sims running
21:10 step8: full I->K (K_CENTER 0): 27C 62/71 (27D 63), 46 36/45 (27D 37), HO 55/60; 5 starts lost/7 gained -> attributing per switch. I->K snow: SNOW_RAIL+KGATE 11/18 vs off 12/18 -> set 0
21:36 step9: keyed by (set,name) only 2 lost (27C any54 by RAIL_EXIT, 46 D3 by PANE_GUARD; both US K turns fired 4-6 m before K). fix: veto unless >=3.0 m past pole along rail (odometry). 4 lost starts now park. full 176 run of ih_28g started
21:43 step10: leg4 closed loop snow: fw 22/24 with or without SNOW_L4 (identical) -> SNOW_L4=0. no-snow 2/3 (1 mud, same both)
21:51 step11: supervisor: odometry 'past pole' veto = distance gate -> removed. RAIL_EXIT=0, PANE_GUARD=0 (each loses a 27D start without it). final = 27E + POLE_SIDE (+IMU guard). full 176 run ih_28h started
22:33 step12: FINAL full 176 (ih_28h = 27E + POLE_SIDE): 27C 63/71, 46 37/45, HO 55/60 = 27D on every start (0 lost). replay diffs + compile running
22:40 step13: replay diff v28 shipped vs 27E PASS bit-identical (552 runs); flash 96.07%; docs + 28_BOX.zip done; starting inspector
22:45 DONE: inspector no blockers; minor fixes applied (snow-loss -3, sboff rejects non-numbers); flash 1259244 B 96.07%; zip rebuilt

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v28/INSPECTOR.md`
- Other material in the delivery folder (local, not committed): `firmware/versions/v28/K_LIDAR_RESEARCH.md`
- Other material in the delivery folder (local, not committed): `firmware/versions/v28/PRAKASH_IMU.md`
- Other material in the delivery folder (local, not committed): `firmware/versions/v28/REGRESSION.md`
- Other material in the delivery folder (local, not committed): `firmware/versions/v28/viewer`
- Other material in the delivery folder (local, not committed): `firmware/versions/v28/work`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-15_v28_campus` | `mis_001 (23).bin` | 2026-12-15 | v28 | ? | Snow (per REPORT_31) | 2/46.3 | 472 s | pause_stop_button paused | - |

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
