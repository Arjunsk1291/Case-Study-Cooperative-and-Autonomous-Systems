# BOX firmware v27b

**Summary:** 27B: 27A + Open Sea board lock.  
**Base version:** 27A.  
**Sketch folder (committed):** `firmware/versions/v27b/cas_box_mission_27B/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| 27B (v27b) | `firmware/versions/v27b` | 27A | `V27B_BOARD_LOCK` (Open Sea) | gates.json | `2026-12-07_v27b_campus` leg 4 / 55.4 m, 43.5 m | field-tested |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v27b/cas_box_mission_27B` then `tools/box.sh flash firmware/versions/v27b/cas_box_mission_27B` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v27b/cas_box_mission_27B/cas_box_mission_27B.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v27b/INSTRUCTIONS.md`


#### 27B BOX (07.12.)
**What it is:** the final 27A (v25 legs 1-3, `V27A_TILT_AUTO`, ramp hold, spin guard, trained I -> H) **plus the Open Sea board lock** from `27B_work`. The board lock is the only difference, and it only acts on leg 2 (Open Sea).

**Flash:** `tools/box.sh flash deliverables/27B_BOX/cas_box_mission_27B`, or use the Arduino IDE at 115200. Never use "Erase All Flash". Flash use is 95 % (1,247,524 of 1,310,720 bytes). RAM use is 23 %.

#### What differs from 27A (switches in RouteMission.h)

| Switch | 27B | What |
|---|---|---|
| `V27B_BOARD_LOCK` | **1** | Open Sea end board on any side (on the LEFT = the rover drifted right, on the RIGHT = it drifted left, AHEAD = it is on the board's line). After 3 matching sightings the rover locks on. It steers to pass the board on its LEFT at `blGapM` 1.0 m (14 °/m, the steering target moves at most 2 ° per scan). Once the board is passed, it holds the board-line heading until the end wall. T2 is then turned from the heading the rover had before the lock. Includes the red-team fixes B6 (after the lock only the same board line counts; target ramp) and B7 (T2 base). |
| `V27B_BL_RAMP` | 2.0 | Most the board-lock target may change per scan, in degrees. |
| `V27B_SEA_END_SENSOR` (B1), `V27B_T1_SENSOR` (B2), `V27B_L3_SENSOR` (B3), `V27B_NO_FRONT_CAP` (B5) | 0 | Off: they are not proven, so v25's behaviour stays. |
| 27B_work's `V27B_TILT_AUTO` (B4) | **not included** | 27A's `V27A_TILT_AUTO` already does this. |

Everything else is exactly as in 27A: `V27A_TILT_AUTO`, `V27A_RAMP_HOLD`, `V27A_SPIN_GUARD`, the CEM I -> H parameters, `V27B_NOMUD` / `V27B_KBRIDGE` / `V27B_NOESC`. Those three are 27A's own v27b leg-4 fixes, not part of this board lock. The dashboard title reads "Mission 27B".

**To get 27A behaviour back:** set `#define V27B_BOARD_LOCK 0`. The build then gives the same motor commands as 27A in every replay window (126 of 126).

#### Gates (`gates.json`)
- **Lock gate (fix 2):** the lock can only start in L2_GO on leg 2, before the v25 end board fires, and after the left row was seen in this leg (sensor only, no distance).
1. **Lock off is the same as 27A:** 126 replay windows across all logs and all legs give 0 different motor commands or states.
2. **Lock on, Open Sea open-loop replay of 35 logs:** after the lock-gate fix, only campus14 differs from 27A.
   - **campus14:** locks on the real board. Leg 3 starts at the same time and the T2 target is the same.
   - **Legs 1 and 3:** 0 differences when a replay starts in leg 1 or leg 3. Some differences show up in leg 3 later, but only after a leg-2 difference.
3. **Open Sea closed-loop sim (152 scenarios):** v25 passes 76, 27A 76, 27B 88. The one 27B miss that v25 passes is a 1 cm threshold miss (a 0.25 m gap against 0.26 m, with ghosts).
4. **Leg 4 (I -> H):** the 8 log replays and the 30 ramp-exit starts give results identical to 27A.
5. **Compile:** 95 % flash, which is under the 97 % limit.

#### Known limits
- **Locks after a desync in long replays.** In some replays that start at the mission start (Campus 20, campus24) or at the leg-2 start (campus_10.3), the replayed firmware was still in leg 2 while the logged rover was already on leg 4. The board lock then fired on leg-4 scenery (campus_10.3: "board LEFT"). In the field, this can only happen if leg 2 overruns into another area. It is open-loop only.
- These limits are carried over from 27B_work:
  - A still person or bin in the lane makes the rover hold.
  - The sim's board stretch overlaps the map's `OS_end_west` patch.

Scenario matrix (27A and 27B): `../27_report/scenario_matrix.json`.


#### 07.12. guard (same code as 27A)
`V27PB_GUARD`: the leg-4 bollard rule never faces the hard-coded guess. 27A leg-4 sim: 130/134 parked, 1 mud, 1 contact, replays 8/8. 27B with the lock off has the same traces as 27A on 6 starts, including both guess runs. Compile: 95 %.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v27b/gates.json`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-07_v27b_campus` | `mis_001 (21).bin` | 2026-12-07 | v27b | ? | ? | 4/55.4 | 641 s | lidar_ghost_ignored paused | - |
| `2026-12-07_v27b_campus` | `mis_001 (22).bin` | 2026-12-07 | v27b | ? | ? | 4/43.5 | 605 s | lidar_ghost_ignored paused | - |

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
