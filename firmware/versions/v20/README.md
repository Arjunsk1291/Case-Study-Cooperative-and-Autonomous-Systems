# BOX firmware v20

**Summary:** minimal phone page, knock start, pole bypass, H wall parking, tip guards.  
**Base version:** v19.  
**Sketch folder (committed):** `archive/deliverables/v20_BOX/cas_box_mission_v20/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v20/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v20_BOX/cas_box_mission_v20` then `tools/box.sh flash archive/deliverables/v20_BOX/cas_box_mission_v20` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v20_BOX/cas_box_mission_v20/cas_box_mission_v20.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v20_BOX/INSTRUCTIONS.md`


#### BOX v20 (box 10) - 29 Nov 2026 - inspector PASS (test bench + log replays), not yet field-tested

**Flash** the sketch folder `cas_box_mission_v20` (Arduino IDE: "ESP32 Dev Module", 115200, Erase All Flash **Disabled**) or `tools/box.sh flash deliverables/v20_BOX/cas_box_mission_v20`. Wi-Fi CAS-Box-10 / CASbox10 -> http://192.168.20.1. Flash 93.4 %. BOX_NO / PITCH_SIGN in RoverTrim.h.

#### New in v20
- **Phone page**: minimal (Start, STOP, Finish, Resume, take over, manual pad, tap status + Cancel, logs, status). Old full page: compile with `#define CAS_FULL_DASH 1`.
- **Start**: 3 knocks on the lid within 1.5 s (standing still) -> 3 s countdown (Cancel/STOP). The chip shows the strength of each knock - tap ~20 times with the log on so the threshold can be tuned. START works after Finish; wall search up to 6 m.
- **Block I pole**: no distance windows. Found left/right/ahead once at the I ramp/railing; drives to 1.2 m in front, stops 1 s, goes around it (>= 0.7 m clearance, side away from the bin), 45 deg right, K glass, follows K. Never asks.
- **H**: parks against the H WALL (long line ahead, square to K), reverse in, rear to H, 1.0 m; stops only when LiDAR line AND rear ultrasonic agree. No H pole.
- **Safety**: tip/drop guards in every state (fast nose-down/roll -> stop; >12 deg slow, >18 deg stop); 45 deg ultrasonic NOT used (unreliable HC-SR04; see v20_tests/A10).
- **Turns**: T3 starts when the wall ends, longer pieces (about half the back-and-forth); T1 85 % on the bench; faster ramp only inside turns.
- **Obstacles**: unchanged (stop and wait). The new bypass was not good enough yet (v20_tests/A5, A13).

#### Before / during the field test
- Bench: box connected to the rover, check the rover link (new HTTP client) and the loop time near Block I.
- Hand on STOP. Press Finish after each run and send the log.
- Known: K->H can come close to the 60 m leg limit after many corrections; a 0.06 s rest can occur when T1 hands over after a reverse (old v19 behaviour).

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v20_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-30_v20_campus` | `mis_001 2.bin` | 2026-11-30 | v20 | ? | ? | 4/60.1 | 673 s | pause_stop_button paused | - |

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
