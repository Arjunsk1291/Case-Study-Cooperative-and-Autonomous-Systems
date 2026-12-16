# BOX firmware v21

**Summary:** experimental integrated candidate snapshot (not certified flash-ready).  
**Base version:** v20.  
**Sketch folder (committed):** `archive/deliverables/v21_EXPERIMENTAL/cas_box_mission_v21/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v21/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v21_EXPERIMENTAL/cas_box_mission_v21` then `tools/box.sh flash archive/deliverables/v21_EXPERIMENTAL/cas_box_mission_v21` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v21_EXPERIMENTAL/cas_box_mission_v21/cas_box_mission_v21.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v21_EXPERIMENTAL/NOT_FLASH_READY.md`


#### Experimental v21 candidate snapshot — not a release package

This folder mirrors the latest integrated candidate for review. It is **not certified flash-ready** and is not `deliverables/v21_BOX`.

Latest firmware compile: 1,225,780 B (93%; below the 1,245,184 B cap).

Blocking evidence: a targeted host replay on the latest post-ramp clamp build still detected final outputs L=0.00695, R=0.05000 (ratio 0.861 > 0.80) at base T1 seed 9. The source clamp appears in preprocessing but the integrated host tick still reports the violation; resolving this mismatch is next. The strict chain and Campus20 breakaway checks have not been rerun on this latest snapshot; earlier r4 results were 49/56 chain and 3/8 PARKED.

No `.bin` is included and no flash was performed. See `../HANDOVER/v21_tests/CODEX_RESULT.md` and `../HANDOVER/v21_tests/codex/r3/STATUS.md` for full status and remaining work.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v21_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-30_v21_campus` | `mis_001 (14).bin` | 2026-11-30 | v21 | ? | ? | 4/79.2 | 781 s | x_post l4_follow | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-11-30_v21_campus/AFTER FORBIDDEN RAMP I PICKED AN DPLACE IN FRONT OF k STEP RUN.mp4`
- `Log_run/2026-11-30_v21_campus/WRONG RAMP VIDEO.mp4`

Note: the log folder is labelled v21 by its old folder name only; which exact v21 build was flashed is not recorded. The committed sketch is the v21_EXPERIMENTAL snapshot (the only v21 source in the repo).

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
