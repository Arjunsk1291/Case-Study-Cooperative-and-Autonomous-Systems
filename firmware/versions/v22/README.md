# BOX firmware v22

**Summary:** experimental candidate (I-ramp recovery; not flash-ready per its note).  
**Base version:** v21.  
**Sketch folder (committed):** `archive/deliverables/v22_EXPERIMENTAL/cas_box_mission_v22/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v22/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v22_EXPERIMENTAL/cas_box_mission_v22` then `tools/box.sh flash archive/deliverables/v22_EXPERIMENTAL/cas_box_mission_v22` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v22_EXPERIMENTAL/cas_box_mission_v22/cas_box_mission_v22.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v22_EXPERIMENTAL/INSTRUCTIONS.md`


#### v22 experimental source

This is the source-only experimental v22 candidate. It is not approved for field use or flashing: the synchronized Campus21 replay enters recovery and ends STUCK, without proving the pole-to-K route.

- Sketch: `cas_box_mission_v22/`
- Compile-size check: `tools/box.sh check firmware/candidates/v22_POLE/cas_box_mission_v22`
- Main switches and defaults are documented in `RouteMission.h`: `V22_RAMP_KEEP_OUT=1`, `V22_POLE_SEARCH_LIMIT=1` (6.0 m after pole pass), `V22_REJECT_UNCONFIRMED_K_FACE=1`, `V22_POLE_CLEARANCE_M=0.50`, and `V22_POLE_ARC_DIVISIONS=4`.
- Three-tap start remains enabled: 3 taps in 1.5 seconds, followed by a 3-second countdown.
- No `.bin` is included. Do not flash this experimental package.

See `deliverables/HANDOVER/v22_tests/CODEX_RESULT.md` for evidence and open validation work.

### `archive/deliverables/v22_EXPERIMENTAL/NOT_FLASH_READY.md`


#### v22 experimental — not flash-ready

The synchronized Campus21 open-loop replay enters recovery at 601.57 s and ends `ar_stuck` at 659.03 s. It does not prove pole pass, K-glass acquisition, H parking, or a physical return from the I-building ramp area. The inherited v21 regression suite has not been run on this candidate. Tilt stops remain stops; automatic retreat to the pole after a tilt is not implemented or validated.

Compile size: 1,226,920 B (about 93% of 1,310,720 B), below the 95% cap. Source-only; no `.bin`.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v22_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-30_v22_campus` | `mis_002 (2).bin` | 2026-11-30 | v22 | ? | ? | 4/33.1 | 512 s | i_pole l4_follow | - |

Field videos: not recorded.

Note: the log folder is labelled v22 by its old folder name only; which exact v22 build was flashed is not recorded. `archive/deliverables/v22_BOX/cas_box_mission_v22/` is empty, so the committed sketch is the v22_EXPERIMENTAL snapshot. The later v22.1 experimental snapshot (`archive/deliverables/v22_1_EXPERIMENTAL`) is not committed.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
