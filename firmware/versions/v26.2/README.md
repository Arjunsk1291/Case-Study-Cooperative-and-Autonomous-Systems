# BOX firmware v26.2

**Summary:** Block I pole pose fix (Campus 26).  
**Base version:** v26.  
**Sketch folder (committed):** `archive/deliverables/v26.2_BOX/cas_box_mission_v26_2/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v26.2/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v26 / v26.1 / v26.2 | `archive/deliverables/v26_BOX`, `v26.1_BOX`, `v26.2_BOX` | v25 | Leg 1 obstacle bypass (`V26_NUDGE`, `V26_BYP`), `V26_LM_AWARE`; v26.1 Open Sea avoid (`V261_SEA`); v26.2 I pole pose fix | sim | v26 leg 4 / 47.9 m; v26.2 leg 4 / 48.9 m | field-tested |

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v26.2_BOX/cas_box_mission_v26_2` then `tools/box.sh flash archive/deliverables/v26.2_BOX/cas_box_mission_v26_2` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v26.2_BOX/cas_box_mission_v26_2/cas_box_mission_v26_2.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v26.2_BOX/INSTRUCTIONS.md`


#### v26.2 BOX = v26 + Block I pole pose fix (Campus 26)
Flash: Arduino IDE or `tools/box.sh flash deliverables/v26.2_BOX/cas_box_mission_v26_2`, 115200 baud, never "Erase All Flash". 95 % flash (1,249,476 B). Page title "Mission v26.2".

#### New
- Leg 1 obstacle (V26_NUDGE, V26_BYP): something still in or near the lane for 3 s (a person standing still too) -> rest, straight back-off, rest, car-like arc around it (>= 0.6 m) and back to the wall line. Slightly off-centre -> gentle sideways arc while rolling. Moving -> waits. NOT simulated in this form.
- Open Sea: people -> stop and wait (no bypass). Single ghost LiDAR points 0.35-1.2 m are no longer obstacles (V26_LM_AWARE): removes the Campus 24/25 corner stops at 154/197/204 s in replay.
- Open Sea drift (V26_SEA_LEFT_CAP): target may not creep more than 1.5 deg left of the Open Sea start heading. End board seen from up to 5 m -> align with the board line and close in to 0.9 m, no stop.
- Run-to-run learning: at the end board the side error is measured; half of it is stored as Open Sea heading trim for the next run (max +-4 deg). See /cal ; /cal?reset clears it.
- Cobble bumps (V26_TILT_AUTO): a tilt stop while driving resumes alone after 2 s still (max 6 per leg). LIFTED still needs Resume.
- Timer: big "START IN mm:ss" bar, shows if the box got the request; timer works even if the rest of the page errors.
- Calibration stored under the box's factory ID.

#### Watch in the field
- Leg 1 go-around of a standing person (first real test). Gearbox: more small steering changes.
- Open Sea: final distance to the end board; /cal "sea" value after each run.

#### v26.2: Block I pole -> gate (V262_POLE_POSE)
- Campus 26: the rover met the pole 2.8 m right of the good line (pole on its LEFT at 1.8 m) and each extra turn piece added more right turn (ended 135 deg instead of ~150) -> into a pole.
- Now: once the pole is known, the rover first drives to the SAME pose as the good runs: pole 1.0 m on its right, 4.5 m past the pole, on the corridor heading (H0 = heading when the pole was found). Then it turns to the fixed heading H0 - 40 deg (right) and goes on. Escape pieces in this zone aim at that same fixed heading, they never add extra turn.
- Messages: "I pole: moving to the pole position", "I pole: at the pole position - turning 40 deg right".
- Not simulated (user: fast). Watch: the path after the pole should look like Campus 25.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-05_v26_2_campus` | `mis_001 (19).bin` | 2026-12-05 | v26_2 | ? | ? | 4/48.9 | 709 s | pause_stop_button paused | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-12-05_v26_2_campus/WhatsApp Video 2026-12-05 at 17.02.47 (1).mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
