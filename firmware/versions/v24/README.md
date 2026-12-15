# BOX firmware v24

**Summary:** K glass any angle, no ratio cap, shaper, Open Sea landmark checkpoints.  
**Base version:** v23.5.  
**Sketch folder (committed):** `archive/deliverables/v24_BOX/cas_box_mission_v24/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v24/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v24 | `archive/deliverables/v24_BOX` | v23.5 | K glass any angle (`V236_K_ANY_ANGLE`), no ratio cap (`V236_NO_RATIO_CAP`), Prakash shaper (`V236_SHAPER`), Open Sea landmark checkpoints (`V24_LM_CP`), board-side fix (`V24_SEA_BOARD_SIDE`) | sim | `2026-12-05_v24_campus` leg 4 / 63.2 m; false run leg 2 / 11.1 m | field-tested |

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v24_BOX/cas_box_mission_v24` then `tools/box.sh flash archive/deliverables/v24_BOX/cas_box_mission_v24` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v24_BOX/cas_box_mission_v24/cas_box_mission_v24.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v24_BOX/INSTRUCTIONS.md`


#### v24 box firmware (2026-12-05)

**Flash** (Arduino IDE or `tools/box.sh flash deliverables/v24_BOX/cas_box_mission_v24`):
- 115200 baud
- Erase All Flash: OFF

The web page title shows "Mission v24".

#### Changes since v23.5 (each behind a switch in RouteMission.h / GentleDrive.h)
- K glass accepted at any angle after the pole; car-like right arc onto it, then follow K and park at H (`V236_K_ANY_ANGLE`).
- The I wall is no longer taken as K (wall along the I corridor ±20° rejected).
- Turns:
  - no 0.8 wheel-split cap, but the inner wheel stays ≥ 0.05 with the same sign (`V236_NO_RATIO_CAP`);
  - Prakash's turn ramp (`V236_SHAPER`).
- Open Sea:
  - **Checkpoints:** moves by landmark checkpoints (sign board / wall behind → store front → past it → building / end wall). No distance windows and no 50 m end (`V24_LM_CP`).
  - **Distance count:** signed travel along the path, so turn-back pieces no longer inflate it (`V24_SIGNED_ODO`).
  - **Board close on the right:** at the start of Open Sea (false run 05.12.), the board is treated as a landmark, not an obstacle, while the rover's own lane is free. The rover eases left (`V24_SEA_BOARD_SIDE`).
- Ultrasonics:
  - a front ultrasonic seeing a low object (3 readings < 45 cm that agree) counts as an obstacle (`V24_US_LOW_OBST`);
  - an ultrasonic stuck at 3–12 cm while the LiDAR sees a clear path is switched off (`V24_US_SELFCHECK`).
- Web page: shows the Open Sea checkpoint and "board close right, easing left" in the message line.

#### What to check on the run
1. In Open Sea, the message line should show "Open Sea checkpoint: store front on the left", then "past the store front".
2. After the I pole: the message "K face ahead … arc right" should appear, then the rover should follow K and park at H.
3. Send the log and video.

Full test notes: `deliverables/HANDOVER/v24_v25_tests/REPORT.md`.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v24_v25_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-05_v24_campus_false_run` | `mis_001 (16).bin` | 2026-12-05 | v24 | ? | ? | 2/11.1 | 356 s | lidar_ghost_ignored paused | - |
| `2026-12-05_v24_campus` | `mis_002 (3).bin` | 2026-12-05 | v24 | ? | ? | 4/63.2 | 726 s | x_post l4_follow | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-12-05_v24_campus/WhatsApp Video 2026-12-05 at 13.48.34.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
