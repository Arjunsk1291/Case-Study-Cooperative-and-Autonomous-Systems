# BOX firmware v17

**Summary:** T1/start fixes, Block I ramp line hold, I -> K -> H prompt (box 10).  
**Base version:** v16.1.  
**Sketch folder (committed):** `archive/deliverables/v17_BOX/cas_box_mission_v17/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v17/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v17_BOX/cas_box_mission_v17` then `tools/box.sh flash archive/deliverables/v17_BOX/cas_box_mission_v17` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v17_BOX/cas_box_mission_v17/cas_box_mission_v17.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v17_BOX/INSTRUCTIONS.md`


#### BOX v17 (box 10) - 28 Nov 2026

**Flash** the sketch folder `cas_box_mission_v17` (Arduino IDE: board "ESP32 Dev Module", Upload Speed 115200, Erase All Flash **Disabled**) or `tools/box.sh flash deliverables/v17_BOX/cas_box_mission_v17`. Wi-Fi CAS-Box-10 / CASbox10 -> http://192.168.20.1. The box number is `#define BOX_NO` in RoverTrim.h.

#### What is new vs the v16.1 test build
- T1 / start (tested 20x each): T1 70 -> 85 %, start at the B-gap edge 55 -> 90 % (B wall on the left and >= 0.6 m free in front: drives off; closer: backs away first). Gentler wheel ramp in turns (2.5/s).
- Block I ramp: holds its line on leg 4 (max 4 deg from the walkway direction), sees the I wall + railing end from further away, no opening before 24 m. Replays: campus 16/14/10.2 all find the ramp.
- If the ramp is not found by 34-42 m: pop-up "Block I ramp not found - drive forward and look for the I wall / doors / pole?" -> Yes drives on slowly with the I wall on the left.
- At the Block I pole: "Continue I -> K -> H" (after Block I) or "Start I -> K -> H here (I am at the Block I pole)".
- Turns: as in v16.1 (arc turns; on box 10 they still drift forward - fix pending).

#### Not done / not checked
- I -> K -> H is still the v16.1 route (landmark version + parking at H not built yet).
- Not checked on the rover. Legs 1-3 should be unchanged but the full comparison did not finish. Keep a hand on STOP; press Finish to save the log.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v17_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-28_v17_campus` | `cobble stone/mis_001 (11).bin` | 2026-11-28 | v17 | ? | ? | 4/41.3 | 992 s | lidar_ghost_ignored paused | - |
| `2026-11-28_v17_campus` | `runn till I/mis_002 (1) (1).bin` | 2026-11-28 | v17 | ? | ? | ? | 61 s |   | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-11-28_v17_campus/runn till I/run till I.mp4`
- `Log_run/2026-11-28_v17_campus/start issues/WhatsApp Video 2026-11-28 at 17.50.50.mp4`
- `Log_run/2026-11-28_v17_campus/start issues/WhatsApp Video 2026-11-28 at 17.50.52.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
