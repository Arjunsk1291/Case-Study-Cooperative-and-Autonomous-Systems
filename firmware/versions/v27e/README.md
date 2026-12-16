# BOX firmware v27e

**Summary:** 27E: SnowKF snow mode, Normal/Snow switch in NVS (not flashed).  
**Base version:** 27D.  
**Sketch folder (committed):** `firmware/versions/v27e/cas_box_mission_27E/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| 27E (v27e) | `firmware/versions/v27e` | 27D | `V27E_SNOW` SnowKF, Normal/Snow switch in NVS | sim | – | not flashed |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v27e/cas_box_mission_27E` then `tools/box.sh flash firmware/versions/v27e/cas_box_mission_27E` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v27e/cas_box_mission_27E/cas_box_mission_27E.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v27e/INSTRUCTIONS.md`


#### 27E – instructions

#### Flash
Open `cas_box_mission_27E/cas_box_mission_27E.ino` in the Arduino IDE (ESP32 Dev Module, Default partition), or run `tools/box.sh flash deliverables/27E_BOX/cas_box_mission_27E`. There are no .bin files.

#### Driving mode: Normal / Snow
- On the phone page (`/`), the card **Driving mode** has two buttons, **Normal** and **Snow**. The setting is stored in the box flash (NVS `boxsetup/snow`) and stays after a restart. The default is Normal.
- The box refuses a change while a mission runs or the wheels move ("refused: ..."). Stop or finish first.
- The mode is read once at each Open Sea (leg 2) start, so a change takes effect on the next run.
- **Normal** behaves exactly like 27D (bit-identical in the host replay).
- **Snow** affects only the Open Sea. A small Kalman filter (lateral offset + gyro bias) uses the start/end boards, the store front (6.0–9.5 m, also through gaps in the piles), the snow-pile edges left and right, and the rear and end walls. The heading target becomes `base − bias − 10·e` (max ±8°). The end stop is triggered by a strict end-wall check and happens 3.0 m before the wall. The 27D row, start-shift and end-board steering are off. HOLD, corner, ultrasonic and avoidance work as before. The page shows `snow e … m, sigma …`.
- Field order: (1) parked or no-snow run in Snow mode: e must stay within 0.3 m of the store-front row; (2) snow run. The start-board offset of 1.85 m is not calibrated yet, so check it on the first run.

#### New rover setup (from 27D, unchanged)
Open `http://192.168.(10+NN).1/setup`:
1. Enter the box number, save, then restart the box (this sets the SSID `CAS-Box-NN` and the password `CASboxNN`).
2. Nose-up test: press 1 with the rover flat, lift the front about 10 cm, then press 2.
3. Level zero: rover still on flat ground, about 2 s.
4. Check the BNO055 calibration values. "clear" resets the level offsets.
All of these are refused while a mission runs.

### `firmware/versions/v27e/REPORT_27E.md`


#### 27E – report (13 Dec 2026)

27E is 27D plus the frozen snow localization from DESIGN_27E.md §11. It sits behind `#define V27E_SNOW 1` and the web switch **Driving mode: Normal / Snow** (stored in NVS, refused while a mission runs). Not flashed.

#### What changed
- `SnowKF.h` (new): a line-for-line port of `sim/sim_snow_sea.py` C27E.
  - 2-state KF (lateral e, gyro bias D) with Joseph-form updates and a 2.5σ gate.
  - Store front at 6.0–9.5 m (R 0.20), plus a gap read (R 0.25).
  - Start and end boards (`_boardAny` mirror, at most 12 updates each, start board only while the rear wall is ≤ 8 m away).
  - Snow lines left and right with capture gates (n ≥ 2, σ ≤ 0.35, ≤ 4 scans after an absolute fix, 2 rejections drop the line).
  - Rear and end-wall heading anchors.
  - Strict end-wall check (2 of 3 scans).
  - kp 10, steering correction capped at ±8°.
- `RouteMission`: in L2_GO, when Snow mode is latched (`_snowRun`), the KF target replaces the 27D reference block. `pastStore` becomes the strict check, and the end distance ew is 3.0 m. The heading anchor and the end-board steering are off. HOLD, corner, ultrasonic and avoidance are unchanged. Every new branch is gated by `_snowRun`.
- `.ino`: `/mode?snow=0|1` (refused while busy), NVS load at boot (default Normal), title 27E. The pages say 27E and have a Driving-mode card. Both gzip files were regenerated and checked by decompressing them; they are identical to their sources.

#### Verification
| check | result |
|---|---|
| (a) `tools/box.sh check` | **1 258 156 B = 95.99 %** (27D 1 251 352 B = 95.47 %, so +6.8 kB); RAM 75 616 B |
| (b) Normal mode vs 27D, `diff_fw_all.py` (552 runs, 41 logs, 10.8 M ticks, fuzz 3) | **PASS, bit-identical** (before and after the inspector fixes) |
| (c) port check, sim (seeds 30000+, bias 1.5°/min, slip 6 %, 60 snow + 60 no-snow runs, 60 043 scans) | max \|Δtarget\| 6.5e-5°, max \|Δe\| 5.6e-6 m, same number of accepted updates in every run |
| (c) port check, real Log_run replays | 38 logs, 24 319 scans: max |Δtarget| 5.4e-5°, max |Δe| 3.3e-6 m, update counts equal in all 38 |
| host smoke, full firmware with Snow forced on, 38 logged leg-2 starts | 0 opposite-sign wheel ticks |

#### Inspector (one independent agent): no blockers
**Fixed:**
- After a bypass or hold (odometry jump > 0.3 m), σe is widened to 0.5 m.
- The 27D end-board block is skipped in Snow.

**Open:**
- The page checkpoint stays at "start" in Snow.
- Check the stack high-water mark on the bench (about 2.9 kB used).
- The scan counters (rear wall lost after 8 misses, capture age 4) count scans, not time.

#### Open risk: Snow mode is not proven to finish leg 2 (read before the field test)
**Replay result.** In the host replay of the full firmware with Snow forced on (`work/snow_smoke_final.log`), the rebuilt firmware reached leg 3 in **1/38** runs. Normal reached it in 10/38. There were 0 opposite-sign wheel ticks.

**Cause.**
- The replay is open loop. `vfw` feeds the *logged* yaw (`v_live_yaw`), and that yaw follows 27D's own target.
- In Snow, the target differs from that heading: KF ±8°, the bias term, and rear-wall base steps of 0.5° per scan.
- Example, Campus19: the target moves from −82.7° to −77° within 2 m. The heading error then stays above the limit, so the DriveStraight failsafe ("heading off" / "correction saturated") latches and the rover realigns.
- Most Snow runs end in t1_turn (24) or recover (9) inside leg 2.
- The strict end-wall check itself does fire on real scans (`work/past_diag.py`).

**What this means.**
- Log replay cannot judge a different steering law.
- The only closed-loop evidence is the Python sim. The port matches it to 1e-4°, and the sim gives 92.5 % snow reach (fresh seeds).
- I could not fix this without a closed-loop firmware sim, which I did not build.
- One real point to check: the uncalibrated start-board offset (1.85 m) can produce an early correction of about 5°.
- **Do the no-snow run in Snow mode first** and watch for "heading failsafe" realigns.

#### Files
- `cas_box_mission_27E/`
- `work/`: `port_check.py`, `snowkf_host.cpp`, `snow_smoke.py`, and the logs and JSON results.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v27e/DESIGN_27E.md`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27e/SNOW_FINDINGS.md`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27e/sim`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27e/snow_tools`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27e/work`

## Field results (from `Log_run/LOGS.md`)

No field run recorded for this version (not flashed / not driven).

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
