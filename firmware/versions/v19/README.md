# BOX firmware v19

**Summary:** waits at Block I and asks to continue I -> K -> H; arc turns on the extension.  
**Base version:** v18.  
**Sketch folder (committed):** `archive/deliverables/v19_BOX/cas_box_mission_v19/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v19/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v19_BOX/cas_box_mission_v19` then `tools/box.sh flash archive/deliverables/v19_BOX/cas_box_mission_v19` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v19_BOX/cas_box_mission_v19/cas_box_mission_v19.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v19_BOX/INSTRUCTIONS.md`


#### BOX v19 (box 10) - 29 Nov 2026

**Flash** the sketch folder `cas_box_mission_v19` (Arduino IDE: "ESP32 Dev Module", 115200, Erase All Flash **Disabled**) or `tools/box.sh flash deliverables/v19_BOX/cas_box_mission_v19`. Wi-Fi CAS-Box-10 / CASbox10 -> http://192.168.20.1. Flash use 99 %.

#### Start
- Phone START, or **3 knocks on the box lid** while standing still (>= 0.15 s apart, within 2 s): phone shows "taps n/3", then "starting in 3 s" + Cancel. STOP / Cancel / a 4th knock cancels. Sensitivity: `/mis/set?tapg=6` (lower = more sensitive) - not yet tuned on the real lid.
- START works after Finish and with the B wall on either side.

#### Block I -> K -> H
- Pole found while driving -> no question; phone: "Block I pole found - going to K".
- Pole manoeuvre: picks the free side, keeps >= 0.35 m from pole and bin, backs up smartly if too close (0.6 s standstill first), people/other objects still stop it. Test bench: 0 contacts in 100 runs.
- 45 deg right -> drives toward the K glass -> detects the glass (LiDAR line, or the black frame posts) -> turns to put the glass on the left -> follows it -> K end -> last stretch -> PARKS with the rear to H (~1 m).
- If the glass is not found within 15 m it asks you.

#### Not yet field-tested. Known open points
- Parking: on the test bench 12-16 of 20 full runs; misses at H (bin/door recess taken for the wall, post not seen).
- In car-like/park turns one wheel can sit near 0 for long stretches (old turn code) - being checked.
- Keep a hand on STOP; press Finish to save the log and send it.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v19_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-28_v19_campus` | `log2/mis_001 (10).bin` | 2026-11-28 | v19 | ? | ? | 4/60.1 | 874 s | pause_tilt paused | - |
| `2026-11-28_v19_campus` | `mis_001 (13).bin` | 2026-11-28 | v19 | ? | ? | 4/39.1 | 1087 s | wall_end end_ask | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-11-28_v19_campus/WhatsApp Video 2026-11-28 at 20.34.36.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
