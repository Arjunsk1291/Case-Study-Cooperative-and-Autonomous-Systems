# BOX firmware v27a

**Summary:** 27A: ramp entrance fix, spin guard, tilt auto-resume.  
**Base version:** v25 + v27 I->H.  
**Sketch folder (committed):** `firmware/versions/v27a/cas_box_mission_27A/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| 27A (v27a) | `firmware/versions/v27a` | v25 + v27 I→H | ramp entrance fix, spin guard, `V27A_TILT_AUTO` | 10 log replays | `2026-12-07_v27a_campus` leg 4 / 68.1 m | field-tested |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v27a/cas_box_mission_27A` then `tools/box.sh flash firmware/versions/v27a/cas_box_mission_27A` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v27a/cas_box_mission_27A/cas_box_mission_27A.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v27a/INSTRUCTIONS.md`


#### 27A BOX (07.12.)
**What it is:** the proven v25 for start → I ramp (Open Sea untouched), plus a fix for the I-ramp entrance, plus v27's I pole → K → H code, plus a wheel-spin guard, plus tilt auto-resume.

**Flash:** `tools/box.sh flash deliverables/27A_BOX/cas_box_mission_27A`, or use the Arduino IDE at 115200. Never use "Erase All Flash". Flash use is 94 %.

#### What changed against v25 (switches in RouteMission.h)

**Legs 1-3 and Open Sea are v25.**
- The v26/v27 changes are off: `V26_SEA_LEFT_CAP`, sea learning, `V26_LM_AWARE`, `V27_START_WALL`, `V26_NUDGE`, `V26_BYP`.
- The 3 m board read and v25's RoverCal.h / .ino are back.
- Log replay of 10 logs: 0 differences in legs 1-3 against v25.

**`V27A_TILT_AUTO` (the only leg 1-3 change).** After a driving tilt stop, the rover resumes by itself, but only when:
- it is level (roll < 5°, pitch within 5° of the start pitch) for 8 LiDAR scans, and
- there is no vibration peak > 1.8 m/s², and
- the LiDAR scene is still (not carried).

LIFTED still needs Resume. At most 4 auto-resumes per leg. Replay: the only differences from v25 come after tilt pauses that it resumed from. In today's lift at 330 s, it resumed 2 s after being put down; the operator pressed Resume at 348 s.

**`V27A_RAMP_HOLD`: the I-ramp entrance.** Today's v25 run swung 16° right onto the ramp. From the railing to the pole:
- the heading stays within ±6° of the walkway heading measured before the railing;
- railing lines more than 6° off are ignored;
- the measured railing distance is kept (up to 1.4 m);
- on the ramp it holds the heading and does not steer by the side walls.

Open-loop check on 10 logs: v25 went −10.7..+12°, 27A goes −5.7..+6°, and pole detection is unchanged in all 10.

**I pole → K → H:** the v27 bollard rule plus its fixes (`FIX1-7`, `V27B_NOMUD`, `V27B_KBRIDGE`, `V27B_NOESC`).

**New parameters, trained by CEM** (reinforcement learning, 5 generations × 8 candidates × 20 ramp-exit starts):
- faceDistM 1.49, faceTolDeg 4.17, backM 0.29, turnDeg 55, goM 0.66, lineGain 0.0112, lookM 0.98;
- K band 1.39-2.27 m, turnAt 2.57 m.
- Holdout of 40 fresh starts: 38/40 parked, 0 mud, 0 contacts. The old v27 values got 34/40 with 2 contacts.

**`V27A_SPIN_GUARD`.** Leg 4 after the pole: wheel odometry is not counted while the wheels are commanded but the LiDAR scene and yaw stand still (lifted or spinning). In today's v25 log it cut the false travel from 3.4 m to 2.3 m.

#### Simulation (real LiDAR map, starts at the true ramp exit, mud = no-go)

| Test | Result |
|---|---|
| 8 field-log replays (Campus 20/21/22/24/25/26/26.2, v23.5) | 8/8 parked, 0 mud, 0 contacts, bin ≥ 0.633 m, column ≥ 2.387 m (with the guard) |
| Video starts (left / middle / right / today's 10° swing) | 4/4 parked (`sim_videos/`) |
| **Total, 134 starts, with the guard (07.12.)** | **130/134 parked**, 1 mud (rx10), 1 contact (s101_24), 1 timeout (s303_38), 1 parked but not ok (s303_12, 1.81 m) |
| Before the guard | 128/134 parked, 2 mud, 1 contact |

**Guard `V27PB_GUARD` (07.12.).** If the bollard rule starts on the hard-coded 0.9/0.7 m guess (no pole seen) and has no LiDAR fit after 20 FACE scans, the rover does not face the guess. It rests, reverses straight (at most twice) and re-acquires the pole with the existing pole detectors. This happened in 2 of the 134 starts: s101_52 (mud before, now parked) and s101_49 (parked before and after). Every other start has the same trace as without the guard (code check plus 12 sim spot checks).

**Known weakness: 1 mud run (rx10, far left).** The A1 detector takes the bin for the pole (4.5° apart from there). A pole + bin pair fit was tried and dropped. See `27_report/polebin_try.md`.

#### Ramp exit (sensor signature, no distance)
- **Campus 25:** railing at 492 s, railing ends at ~500 s, pole at 520 s.
- **Today:** a band of close returns on the right (< 1.6 m) from 508 to 532 s, gone at 533 s while the I wall is still on the left; pole at 543 s.
- Pitch differs per box (sign and offset), so it is not used.

Files: `legs123_gate_vs_v25.json`, `ramp_heading_gate.json`, `rl_cem/`, `sim_videos/`, `../27_report/data_27A.json`.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v27a/legs123_gate_vs_v25.json`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27a/ramp_heading_gate.json`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27a/rl_cem`
- Other material in the delivery folder (local, not committed): `firmware/versions/v27a/sim_videos`

Simulation videos (local files, not uploaded):
- `firmware/versions/v27a/sim_videos/1_left_near_I_wall.json`
- `firmware/versions/v27a/sim_videos/1_left_near_I_wall.mp4`
- `firmware/versions/v27a/sim_videos/2_middle.json`
- `firmware/versions/v27a/sim_videos/2_middle.mp4`
- `firmware/versions/v27a/sim_videos/3_right.json`
- `firmware/versions/v27a/sim_videos/3_right.mp4`
- `firmware/versions/v27a/sim_videos/4_today_swing_10deg_right.json`
- `firmware/versions/v27a/sim_videos/4_today_swing_10deg_right.mp4`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-07_v27a_campus` | `mis_001 (20) (1).bin` | 2026-12-07 | v27a | ? | ? | 4/68.1 | 690 s | pause_stop_button paused | - |

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
