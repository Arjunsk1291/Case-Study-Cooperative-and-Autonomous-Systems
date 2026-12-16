# BOX firmware v18

**Summary:** start after Finish, box 10 pitch sign, Block I pole found while driving.  
**Base version:** v17.  
**Sketch folder (committed):** `archive/deliverables/v18_BOX/cas_box_mission_v18/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v18/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v18_BOX/cas_box_mission_v18` then `tools/box.sh flash archive/deliverables/v18_BOX/cas_box_mission_v18` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v18_BOX/cas_box_mission_v18/cas_box_mission_v18.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v18_BOX/INSTRUCTIONS.md`


#### BOX v18 (box 10) - 29 Nov 2026

**Flash** the sketch folder `cas_box_mission_v18` (Arduino IDE: "ESP32 Dev Module", 115200, Erase All Flash **Disabled**) or `tools/box.sh flash deliverables/v18_BOX/cas_box_mission_v18`. Wi-Fi CAS-Box-10 / CASbox10 -> http://192.168.20.1. `BOX_NO` and `PITCH_SIGN` are in RoverTrim.h.

#### New in v18 (from campus 17)
- START works after Finish (any placement, also B wall on the RIGHT). Second START while orienting: "orient running... (STOP cancels)".
- Box 10 pitch sign fixed -> the Block I ramp is recognised (campus 17 replay: ramp at 38.6 m).
- Block I pole found WHILE DRIVING (narrow, isolated, still object at least 0.3 m right of the path, I wall on the left, after the ramp or at 32-40 m). It stops gently and asks: "Block I pole found - continue I -> K -> H?".
  - Pole straight ahead in the path is NOT auto-detected: use "Start I -> K -> H here (manual)".
- New route after the pole: arc sweep right around the pole -> ~45 deg right -> straight until the K wall is seen on the left (up to 7 m away; stairs ahead -> keeps right) -> follow K at 2-4 m -> at the face ahead turn right -> last stretch -> PARK with the rear to the H wall, ~1 m. Nothing found within 15 m -> it asks you.

#### Status
- Replays: campus 17 pole found at 35.9 m, no false pole at the rail post or the stairs; campus 16/14/10.2 no false poles.
- The new I -> K -> H route and parking are NOT verified yet (the test world does not match the real Block I area). First field try: hand on STOP, press Finish to save the log.
- Turns: unchanged from v17 (box-10 forward drift fix pending).

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v18_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-28_v18_campus` | `mis_001 (12).bin` | 2026-11-28 | v18 | ? | ? | 4/53.5 | 849 s | lidar_ghost_ignored paused | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-11-28_v18_campus/campus12travek.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
