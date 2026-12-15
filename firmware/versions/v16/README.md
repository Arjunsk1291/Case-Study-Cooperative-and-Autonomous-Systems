# BOX firmware v16

**Summary:** arc turns only, both wheels always drive, start orient away from the wall.  
**Base version:** v15.  
**Sketch folder (committed):** `archive/deliverables/v16_BOX/cas_box_mission_v16/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v16/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Where | What changed | Status |
|---|---|---|---|
| v16 draft (19-21 Nov, superseded by v16 final below) | `firmware/current/cas_box_mission_v16` | Both wheels always drive (`curveInMin` 0.05, a same-direction clamp in GentleDrive). Forward piece 1.0 m. A reverse that doesn't move flips instead of counting a stall. Start uses the longest wall, and orients if the front is closer than 1 m. Escape turns the full angle. | Early 12-run numbers (draft only): opposite-wheel time 7-8 s → 0. T1 55 % → 15-30 %, T3 95 % → 70-75 % (keep-out). Fixed in v16 final. `curveRestMs` 600 (user's choice) hurts in the sim |
| v16 final (22 Nov) | same folder; bin `deliverables/v16_BOX` | On top of the above: curveFwdM 0.70, curveBackM 0.80; start orient turns away from the wall (>135 deg), start pieces 0.7 fwd / 1.0 back, `_soPass` (wall confirmed on the left -> no restart); GentleDrive: a target just below 0 counts as 0; sign aligner ignores signs < 0.6 m, no blind late turn, may use reverse arc pieces. | 20 runs per site: T1 55 -> 70 %, T2 90 -> 95 %, T3 95 -> 95 %, ORIENT 100 %, opposite wheels ~0 s, one wheel at 0 about 3x less. Clean start better in all 5 placements. Slower turns. Compiled 97 % flash. Not flashed |

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v16_BOX/cas_box_mission_v16` then `tools/box.sh flash archive/deliverables/v16_BOX/cas_box_mission_v16` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v16_BOX/cas_box_mission_v16/cas_box_mission_v16.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v16_BOX/INSTRUCTIONS.md`


#### BOX v16: one version, arc turns only

**Flash** `BOX_v16_cas_box_mission_0x0.bin` at **0x0**, 115200 baud. **Never use "Erase All Flash".**
To use the Arduino IDE instead, open `cas_box_mission_v16/cas_box_mission_v16.ino` and choose the board "ESP32 Dev Module".

**Status:** compiles (97 % of flash, 21 % RAM). Tested 20 times per turn and per start placement on the test bench with the real firmware: better than v15 everywhere (T1 70 vs 55 %, T2 95 vs 90 %, T3 95 %, start orient 100 %). Not flashed or driven yet.

#### What is different from v14.3
- **No switches or presets.** The page title is "Mission v16". Just press Start.
- **Every turn is car-like.** The inner wheel never goes backwards. When there's no room ahead, it reverses on an arc, then goes forward again. It never spins on the spot.
- **Turn speed adjusts itself.** It starts slow (0.20). If the wheels don't move, it adds a little power (+0.03 each time, up to 0.30) and keeps that power for the next turns.
- **If a turn is still stuck,** it stops and asks you to turn it by hand, then press Resume. It never spins. A small line-up turn at the Open-Sea start that gets stuck just counts as done.
- **Start area:** if something still (the glass or wall) is ahead in the first 1.5 m for 3 s, it backs away with a car-like turn and lines up. It tries this at most 3 times. A person who moves away is still waited for.
- **Block I:** on leg 4 it stops 1 m before anything ahead, including the pole.
- **After Block I it goes on by itself** to K and then H, using Ghanshyam's v12.7 route with car-like turns:
  1. along the I wall at 2.3 m, past the second ramp;
  2. right turn before the steps;
  3. along K, at least 2 m from the wall;
  4. right turn at the end of K;
  5. along the wall to the H post.

#### What is different from v15 (22 Nov)
- Both wheels always drive in a turn; the inner wheel never goes below 0.05 or backwards (a tiny negative command now counts as 0).
- Arc pieces: 0.70 m forward, 0.80 m back, 0.6 s standstill before every change of direction.
- Start: the longest wall line is the B wall; the start turn turns away from the wall when more than 135 deg is needed; start pieces 0.7 m forward / 1.0 m back; once the wall is confirmed on the left, a near front reading does not restart the start turn.
- Sign aligner: a "sign" closer than 0.6 m is ignored, no blind late turn when no sign is seen, and its turn back may use reverse arc pieces.

#### The log
New events are `turn_speed_up` (84) and `start_escape` (85). Decode the log with `cas_box_mission/tools/decode_mission_log.py`.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `archive/deliverables/v16_BOX/BOX_v16_cas_box_mission_0x0.bin`

Simulation videos (local files, not uploaded):
- `PPT/nov 22/Arjun_slides/v16_week/slide1_start_in_any_pose.mp4`
- `PPT/nov 22/Arjun_slides/v16_week/slide3_car_like_turns.mp4`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-28_v16_campus` | `mis_001 (9).bin` | 2026-11-28 | v16 | ? | ? | 4/44.2 | 1069 s | pause_stop_button paused | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-11-28_v16_campus/run_video/video1.mp4`
- `Log_run/2026-11-28_v16_campus/run_video/video3.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
