# BOX firmware v27c

**Summary:** 27C: 27A + no tilt stop + stuck kick (not flashed).  
**Base version:** 27A.  
**Sketch folder (committed):** `firmware/versions/v27c/cas_box_mission_27C/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| 27C (v27c) | `firmware/versions/v27c` | 27A | `V27C_NO_TILT`, `V27C_KICK` | 41-log replay | – | not flashed |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v27c/cas_box_mission_27C` then `tools/box.sh flash firmware/versions/v27c/cas_box_mission_27C` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v27c/cas_box_mission_27C/cas_box_mission_27C.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v27c/INSTRUCTIONS.md`


#### 27C BOX: 27A plus "no tilt stop" plus "stuck kick"

Sketch folder: `cas_box_mission_27C`. Flash it with the Arduino IDE (ESP32 Dev Module, partition Default, 115200) or `tools/box.sh flash deliverables/27C_BOX/cas_box_mission_27C`. Never use "Erase All Flash". There is no .bin file.

The web page and the box title say **27C**.

#### What is the same as 27A
Everything else is byte-identical to `27A_BOX/cas_box_mission_27A`: legs 1-3, Open Sea (v25 logic), the ramp hold, and I→H (bollard rule, guard, K glass, H park). There is no 27B board lock and no I→H change.

#### Change 1: no tilt stop (`V27C_NO_TILT 1`, RouteMission.h)
The rover never pauses for tilt and never waits for Resume. Only the STOP button pauses it. Three pause paths are switched off:
- The 15° roll / 18° pitch rule (`RouteMission.cpp`, "safety in every moving state").
- `_safety()`: the fast pitch/roll guard, the "deg off level" guard and the LiDAR tipping cue. The tilt slow-down (`_sfSlow`) is kept; it only lowers speed.
- The v25 lift lock ("tilt: LIFTED").

Why: in 27A (Campus 27A) the 261 s stop came from roll drifting while driving (−15° driving, −6° parked). Both 27B tilt stops were a kerb bump at 6.3 m into Open Sea. All of them waited for the operator.

Risk you accept: if the rover is really tipping, or is lifted while the wheels are commanded, it does not stop by itself. Use STOP.

#### Change 2: stuck kick (`V27C_KICK 1`, `RouteMission::stuckKick`, called in the .ino between `mission.update()` and `gentle.apply()`)
- **Detection** (sensor based, not distance or time triggers): every 0.5 s it checks four things.
  - Both wheels are commanded with the same sign (|v| > 0.1).
  - Yaw changed < 0.5°.
  - The nearest LiDAR range straight ahead (±8°, ≤ 5 m, must exist) changed < 3 cm over 1.5 s.
  - The range straight behind changed < 3 cm too, if it sees something.
  - Three such checks in a row means "held in place" (≥ 2.5 s).
- **Action:** both wheels get extra power in the same direction. The boost rises 0.10/s up to +0.25 and is then ramped by GentleDrive.
  - As soon as the front range moves, it eases back down at 0.20/s.
  - It never stops, reverses or splits the wheels, and works forward and in reverse.
  - It is not active in HOLD, PAUSED, MANUAL, IDLE or DONE, or with the phone drive pad.
  - **Never against an obstacle:** no boost while the cone in the drive direction is < 0.35 m, or that direction's ultrasonic (front forward, rear reverse) is < 25 cm. Then the boost drops at 1.0/s.
  - **Known limit:** with nothing within 5 m straight ahead (open area) it cannot decide, so it never fires.
  - **Known limit:** if the rover never frees, the boost stays at +0.25 until STOP or until the route logic changes the command.
- **Logged** as event `speed_override`; the message reads "held in place: gentle power boost +x.xx".
- **Why only the cones straight ahead and behind:** a side wall gives the same range while you drive along it. Ranges beyond 5 m repeat fixed values in the logs. The rear cone alone is not trusted, because the operator walks behind the rover.

#### Evidence
See `REPORT_27C.md`.

### `firmware/versions/v27c/REPORT_27C.md`


#### 27C report (07.12.)

**Base:** `27A_BOX/cas_box_mission_27A`. Only three things changed: no tilt pause (`V27C_NO_TILT`), the stuck kick (`V27C_KICK`), and the 27C titles. I→H is unchanged.

#### 1. Log replays (all 41 decodable logs in Log_run incl. V27 A, v 27 B r21/r22, campus 27, v25 test run; 138 windows: mission start + leg 2/3/4 starts; 2.71 M control ticks; open loop, same as diff_fw.py)
| Candidate vs 27A | Bit-identical | Differ | Where the first difference is |
|---|---|---|---|
| 27C with both switches 0 | 138 | 0 | PASS: the code is 27A when the switches are off |
| 27C, tilt change only | 89 | 49 | All 49: 27A was in a tilt PAUSE at that tick and 27C drives on |
| 27C, kick only | 70 | 68 | 25: the logged rover was held (front range frozen ±10 cm). 43: the logged rover stood still (hold 16, paused 16, manual 9, t1_ask 2), but the open-loop replay still commanded driving, so the kick is answering a scene that did not move. 0 elsewhere |
| 27C (both) | 44 | 94 | Tilt pause 36, held 19, logged standing 39. **0 unexplained** |

A difference never starts at a place where the logged rover was moving.

#### 2. Stuck-kick unit cases (host build of the real code, scripted rover, `kicktest_results.txt`)
| Case | Peak boost | Result |
|---|---|---|
| Kerb, forward (frees at +0.10) | 0.150 | first boost at 2.5 s, moved at 3.5 s, boost back to 0 within 2 s |
| Kerb, reverse | 0.150 | same |
| Held, never frees | 0.250 | capped at +0.25 |
| Wall 0.30 m ahead (forward) | 0 | no boost |
| Front ultrasonic 20 cm (forward) | 0 | no boost |
| Wall 0.30 m behind (reverse) | 0 | no boost |
| Rear ultrasonic 20 cm (reverse) | 0 | no boost |
| Open area, nothing ≤ 5 m ahead | 0 | no boost (known limit) |
| Yaw moving (turning arc) | 0 | no boost |

#### 3. I→H closed-loop sim (realmap, real logged i_pole starts + 4 edge starts + 60 random starts, 75 total)
- **27A:** 56 parked, 17 timeout, 2 STUCK.
- **27C:** 56 parked, 17 timeout, 2 STUCK.
- **Identical outcome on every start.**
- The mud polygon from the earlier 27A gate was lost, and the guessed one was wrong, so this run has no mud check. That is why the absolute numbers are not comparable to 27A's 130/134; the 27A-vs-27C comparison is valid.

#### 4. Build
- `tools/box.sh check` on a fresh copy of the final folder (ESP32 Dev Module, default partition): 1,246,212 B = **95 % flash**, RAM 75,432 B = 23 %, no errors.
- Flash ≤ 97 %.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v27c/kicktest_results.txt`

## Field results (from `Log_run/LOGS.md`)

No field run recorded for this version (not flashed / not driven).

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
