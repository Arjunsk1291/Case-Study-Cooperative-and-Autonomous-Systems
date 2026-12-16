# BOX firmware v28a

**Summary:** snow end-wall (V28A_SNOW_EW).  
**Base version:** v28.  
**Sketch folder (committed):** `firmware/versions/v28a/cas_box_mission_28a/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v28a | `firmware/versions/v28a` | v28 | `V28A_SNOW_EW` | sim | – | not flashed separately |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v28a/cas_box_mission_28a` then `tools/box.sh flash firmware/versions/v28a/cas_box_mission_28a` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v28a/cas_box_mission_28a/cas_box_mission_28a.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v28a/INSTRUCTIONS.md`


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

### `firmware/versions/v28a/REPORT_28a.md`


#### v28a – report (15 Dec 2026)

v28a = v28 plus one Snow-mode change, `V28A_SNOW_EW` = 1. Two I→K candidates were built and tested, and both ship 0.
Not flashed, not field-tested. **Flash:** 1 259 524 B = **96.09 %** (`work/compile_28a.log`).

#### 1. Shipped: `V28A_SNOW_EW` (Snow mode, Open Sea leg 2 only)
- **Cause of the P4 timeouts** (trace of seed 30297):
  - The rover holds the path well up to x ≈ 17 m.
  - After that, the store front is hidden behind the piles. Gyro bias turns the heading +12° left, and SnowKF has no heading reference there.
  - At x ≈ 26.5 m the rover ends in pile P4 and stays in HOLD/recover until the 400 s timeout.
- **Fix:** in Snow mode the end wall ahead pulls the path direction by 0.5° per scan. The end wall must be a perpendicular LiDAR line ≤ 12 m ahead, ≤ 15° off. It must also be **≥ 4 m long** (`rowFit`), because a snow-pile face is ≤ 3.5 m wide.
- This is a sensor event only. It does not change Normal mode.
- Without the length gate (v1): 95.0 %, but seed 30194 was lost. The rover fitted the face of pile P5 at x = 11 m before the bypass and ended 1.5 m off the path.
- Gate on `SnowKF::pastok` instead: 91.7 %. Rejected.

| Open Sea closed loop (`work/snow/snow_cl.py`, 120 runs each) | v28 | v28a |
|---|---|---|
| Snow, seeds 30000+ | 90.0 % (6 timeout, 3 off, 3 ramp) | **97.5 %** (3 timeout) |
| Snow, held-out seeds 40000+ | 92.5 % | **96.7 %** |
| No snow (Snow mode) | 100 % | 100 % |

- Per run, seeds 30000+: 9 improved and 0 ok runs lost. 30781 went from off to timeout, a failure in both builds.
- Per run, held-out: 8 improved and 0 got worse. The 1 hit is the same seed in both builds.
- No run had any opposite-sign wheel time.
- I→K and leg 4 are unaffected: the code runs only in the leg-2 Snow branch.

#### 2. Not shipped
- **`V28A_SNOW_EW` alternatives:** `V24_LM_CP` = 1 (the strict end-wall check) in Snow mode gave 89.2 % vs 90.0 %, so it stays 0.
- **`V28A_KEV`** = 0. RAIL_EXIT and PANE_GUARD may only fire after opaque K evidence: a K-direction LiDAR line ahead-right, ≤ 2.5 m ahead.
  - With both guards on, the full 176 starts were identical to v28 on every start: 63/71, 37/45, 55/60, the same parks, no start lost or gained.
  - No gain, so it stays OFF.
- **`V28A_KDRIFT`** = 0. This is the K_CENTER drift line-up alone. Subset: reached K 16/18, the same as v28, but parked 9 vs 10 and timeouts 4 → 6. Rejected.
- **I→K failure analysis:** 21 starts did not reach K (`work/f_ak.json`).
  - 14: gravel at x ≈ 1.5 m after a slow right drift during the K follow (heading −95 to −108°). This is the class that K_CENTER and KDRIFT target, and both cost parks.
  - 3: gravel at y ≈ −5.7 m after the rail was lost.
  - 2: contact with the hidden pane (46 DR20, DR25).
  - 1: ramp contact (27C any3).
  - 2: turn timeouts.
- **I→K in snow lines:** not changed in v28a (12/18 vs 15/18 without snow, as in v28). v28 showed the losses are pile contacts and gravel after detours, not snow lines being read as the K face.

#### 3. Checks
- **Normal-mode replay diff, v28 vs v28a:** PASS, bit-identical (552 runs, 41 logs, 10.8 M ticks; `work/diff_28a.log`).
- **I→K:** with the v28a defaults, all I→K code is as in v28.
- Parking untouched.
- Pages say "Mission v28a", including both gz pages.

#### 4. Update 15 Dec: box 8, automatic gyro calibration, auto-resume, stall guard (still labelled v28a)
- **Box 8 is now the default** (`RoverTrim.h` `BOX_NO 8`). This gives SSID `CAS-Box-08`, password `CASbox08`, IP 192.168.18.1, channel 11 and start trim -0.046.
  - No box-8 log or config exists, in our repo or in Prakash's. His boxes were 4 and 7.
  - So `PITCH_SIGN` = +1, the default for every box except 10. **This is unverified. Run the /setup nose-up test once.**
  - A box number stored in NVS still overrides the default.
  - The dashboard (both pages and the gz files) shows "Box number N" with a link to /setup.
- **`V28A_GYRO_CAL` = 1.** Prakash's code does no calibration routine of its own. The BNO055 in IMUPLUS mode calibrates the gyro by itself while still (status register 0x35), and his code only shows that status.
  - Start, the timer and tap start now wait automatically until gyro cal is 3/3 and the yaw rate has been below 1°/s for 1 s. Then the mission starts by itself.
  - The wait is at most 30 s. Level zero and /setup are unchanged.
- **`V28A_AUTO_RESUME` = 1.** Only STOP pressed on the page stays manual.
  - Every automatic pause rests ≥ 0.6 s with the wheels at 0, then resumes by itself when its condition clears:
    - US_BLIND: front ultrasonic > 30 cm and LiDAR front ≥ 0.45 m for 2 s. If it has not cleared after 10 s, the recovery ladder runs (`AR_PAUSE`: stand 1.5 s, gentle reverse arc -0.22/-0.10 with the rear checked, stand 1 s, resume). The ladder is bounded; when it runs out, the rover goes STUCK and continues once it is moved.
    - tilt: level, still and no vibration for 3 s.
    - LIFTED: the same, for 5 s.
    - IMU gone, and other safety stops: the IMU works again and the rover is level, for 2 s.
- **`V28A_STALL` = 1.** The existing LiDAR scan-to-scan motion guard now runs on the whole route; before, it ran only after the I pole.
  - If the rover is commanded straight but moves < 3 cm/s, the drive speed rises +0.03 per second, up to +0.15 (was 0.10). Both wheels get the same increase, through the gentle ramps.
  - Once the rover moves again, the extra speed decays. Battery is never used.
- **Gearbox check:**
  - No new wheel-command path was added. The ladder reuses the existing reverse arc: both wheels the same sign, inner wheel 0.10, ≥ 1.5 s standstill before reversing.
  - The stall boost is the same on both wheels and is slew-limited.
  - No pivot and no saw motion.
- **Checks:**
  - Compile: 1 260 928 B = **96.2 %**.
  - Inspector: no blockers. Two of its points were fixed: `_cgPass` is cleared on STOP, and the LIFTED message text is updated.
  - Replay diff: skipped on the user's instruction.
  - Sims: started (`work/ar_ik_*.json`, `work/snow/ar_*.json`) but not evaluated.
  - The backup is in `work/backup_pre_autoresume/`. Not flashed.
- **Open:** the stall boost before the I pole is new there, so A/B test it in the field. A rover held level and still in someone's hands resumes after 5 s.

### `firmware/versions/v28a/STATUS.txt`


02:57 step0: copied 28 -> 29 base
02:58 step1: renamed to 28a_BOX; V28A_KEV gate (K-direction line ahead-right <=2.5 m) added, OFF
03:07 step2: subset 27C/4: KEV(RAIL_EXIT+PANE_GUARD gated) 16/18 = v28 16/18, identical; full 176 started
03:47 step3: full 176 KEV-gated RAIL_EXIT+PANE_GUARD = v28 on every start (63/71,37/45,55/60; 0 lost, 0 gained) -> no gain; V28A_KEV stays 0. Snow targets not attempted. VERDICT: nothing beats v28; v28 stays shipped
03:48 step4: failure analysis: 21 not-reached; 14 = gravel at x~1.5 after drifting right during K follow (heading -95..-108), 3 gravel ~y-5.7 rail lost, 2 contact at hidden pane (46 DR20/25), 1 ramp contact, 2 turn timeouts. Trying V28A_KDRIFT (drift line-up only, band unchanged)
03:53 step5: V28A_KDRIFT subset: reach 16/18 = v28 but parked 9 vs 10, timeouts 4->6 -> REJECT (0). Snow: P4 trace seed 30297 = gyro drift left +12 deg after the store front is hidden by piles (x>17), ends HOLD in pile P4. Testing V24_LM_CP=1 in Snow (scratch build)
03:57 step6: V24_LM_CP=1 in Snow: 89.2% vs 90.0% -> stays 0. Testing V28A_SNOW_EW (end-wall heading ref in Snow only)
03:59 step7: V28A_SNOW_EW Open Sea snow 30000+: 95.0% (114/120) vs 90.0%; +7 (4 of 6 P4 timeouts fixed), -1 (30194 ok->off). Running no-snow + held-out 40000+
04:03 step8: EW v1 95.0% but loses 30194 (fit a pile face at x=11 before P5 bypass); pastok gate 91.7% (worse). Trying long-line gate (>=4 m)
04:06 step9: EW long-line gate (aew3) Open Sea snow 97.5% (117/120) vs 90.0%: +9, 0 ok-runs lost. v28 held-out 40000+: 92.5%, no-snow 100%. Running aew3 held-out + no-snow
04:09 step10: aew3 held-out 40000+: 96.7% vs 92.5% (+8 improved, 0 worse), no-snow 100% = v28 -> V28A_SNOW_EW=1. Next: compile, replay diff, labels
04:16 step11: V28A_SNOW_EW=1; replay diff v28 vs v28a PASS bit-identical (552 runs); flash 1259524 B 96.09%; labels v28a (pages + gz). Writing docs
04:16 step12: REPORT_28a.md + INSTRUCTIONS.md written; inspector next
04:17 DONE: inspector no blockers (ino comment fixed); 28a_BOX.zip (sketch + docs, no .bin). v28a = v28 + V28A_SNOW_EW
09:39 AR step0: backup to work/backup_pre_autoresume
09:41 AR step1: BOX_NO 8 (SSID CAS-Box-08/CASbox08/192.168.18.1/ch11, sign +1 default, no box-8 logs anywhere)
09:44 AR step2-4: gyro-cal start gate, auto-resume supervisor (AR_PAUSE ladder), stall guard whole route cap 0.15, dashboard box link; compiling
09:46 AR step5: compile 96.20% OK; replay diff + 4 sims (I->K 176 ref/new, snow 120 ref/new) + inspector running
09:51 AR DONE: replay skipped (user), compile 96.2%, inspector no blockers (2 minors fixed), docs + zip
11:49 L28 step0: backup to work/backup_pre_log28; log = v28 build (no ar_* events, manual resumes)

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v28a/INSPECTOR.md`
- Other material in the delivery folder (local, not committed): `firmware/versions/v28a/work`

## Field results (from `Log_run/LOGS.md`)

No field run recorded for this version (not flashed / not driven).

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
