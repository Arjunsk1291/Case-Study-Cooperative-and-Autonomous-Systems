# BOX firmware v15

**Summary:** one version without switches, car-like turns everywhere, self-adjusting turn power.  
**Base version:** v14.3.  
**Sketch folder (committed):** `archive/deliverables/v15_BOX/cas_box_mission_v15/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v15/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Where | What changed | Status |
|---|---|---|---|
| v15 | `firmware/current/cas_box_mission_v15`, `deliverables/v15_BOX` | One version, no switches. Car-like turns everywhere. Turn power adjusts itself, 0.20 → 0.30 (`_kVadd`). Start escape (EV_START_ESCAPE). Stop 1 m before the Block I pole. Auto I → K → H (`extOn`). Gzip web page; 2.7 % flash free. | campus15: T1 one smooth arc. T2/T3 gave up (0.7 m forward cap, a reverse with one wheel at 0 did not move the rover). Corner start took a side line as the B wall |

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v15_BOX/cas_box_mission_v15` then `tools/box.sh flash archive/deliverables/v15_BOX/cas_box_mission_v15` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v15_BOX/cas_box_mission_v15/cas_box_mission_v15.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v15_BOX/INSTRUCTIONS.md`


#### BOX v15: one version, car-like turns only

**Flash** `BOX_v15_cas_box_mission_0x0.bin` at **0x0**, 115200 baud. **Never use "Erase All Flash".**
To use the Arduino IDE instead, open `cas_box_mission_v15/cas_box_mission_v15.ino` and choose the board "ESP32 Dev Module".

**Status:** compiles and has been run in the simulator. It has not been flashed or driven yet.

#### What is different from v14.3
- **No switches or presets.** The page title is "Mission v15". Just press Start.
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

#### The log
New events are `turn_speed_up` (84) and `start_escape` (85). Decode the log with `cas_box_mission/tools/decode_mission_log.py`.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `archive/deliverables/v15_BOX/BOX_v15_cas_box_mission_0x0.bin`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-11-19_v15_campus` | `log1.bin` | 2026-11-19 | v15 | ? | ? | 1/1.5 | 31 s | pause_stop_button paused | - |
| `2026-11-19_v15_campus` | `log2.bin` | 2026-11-19 | v15 | ? | ? | 4/9.3 | 536 s | pause_stop_button paused | - |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-11-19_v15_campus/vdo/run1.mp4`
- `Log_run/2026-11-19_v15_campus/vdo/run2.mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
