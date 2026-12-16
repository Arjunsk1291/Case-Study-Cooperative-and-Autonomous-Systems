# BOX firmware v14

**Summary:** car-like arc turns (TK_CURVE) and corner guard behind page switches (v14.3).  
**Base version:** v13.  
**Sketch folder (committed):** `archive/deliverables/v14_BOX/cas_box_mission_v14/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v14/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Where | What changed | Status |
|---|---|---|---|
| v14.1-v14.3 | `firmware/archive/cas_box_mission_v14`, `deliverables/v14_BOX` | Car-like turn TK_CURVE (forward arc, reverse arc for a 3-point turn, swept-path check `_arcFree`), ultrasound in the arc check, corner guard, gearbox rules. T1 by distance after the B/C gap. All of these were switches on the page. | campus14: the switches were left off, so the old spin turns ran and it stopped at the start glass |

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v14_BOX/cas_box_mission_v14` then `tools/box.sh flash archive/deliverables/v14_BOX/cas_box_mission_v14` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v14_BOX/cas_box_mission_v14/cas_box_mission_v14.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v14_BOX/INSTRUCTIONS.md`


#### BOX v14.3 - flash instructions

#### Option A: Arduino IDE
1. Open `cas_box_mission_v14/cas_box_mission_v14.ino` (the folder name must stay `cas_box_mission_v14`).
2. Board: ESP32 Dev Module (same as v12/v13). Upload speed **115200**.
3. Upload. Do **not** use "Erase All Flash".

#### Option B: ready binary
`BOX_v14_3_cas_box_mission_0x0.bin` at address **0x0**, 115200 baud. Never "Erase All Flash".

#### After flashing
- All switches off = behaves exactly like v13.
- Phone page, section "v14: car-like turns, after Block I": "Recommended (v14.2)" or "Gentle (test)" buttons, or set each switch. Settings are not kept after a restart.
- Test order: switches off -> wheels lifted with "Gentle (test)" -> T2 on the ground, ~5 turns each preset, download the log after each set. Hand on STOP.
- Details: `cas_box_mission_v14/README.md`.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `archive/deliverables/v14_BOX/BOX_v14_3_cas_box_mission_0x0.bin`
- Other material in the delivery folder (local, not committed): `archive/deliverables/v14_BOX/ui_guide`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-19_v14_campus` | `first/mis_001 (7).bin` | 2026-11-19 | v14 | ? | ? | 4/41.6 | 839 s | lidar_ghost_ignored manual | - |
| `2026-11-19_v14_campus` | `second/mis_003.bin` | 2026-11-19 | v14 | ? | ? | 1/3.5 | 148 s | hold hold | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-11-19_v14_campus/first/WhatsApp Video 2026-11-19 at 15.00.49.mp4`
- `Log_run/2026-11-19_v14_campus/first/WhatsApp Video 2026-11-19 at 15.00.50.mp4`
- `Log_run/2026-11-19_v14_campus/first/WhatsApp Video 2026-11-19 at 15.02.29.mp4`
- `Log_run/2026-11-19_v14_campus/first/WhatsApp Video 2026-11-19 at 15.02.55.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
