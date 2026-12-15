# BOX firmware v23

**Summary:** pole-to-K handoff candidate (DO NOT FLASH: boot loop).  
**Base version:** v22.  
**Sketch folder (committed):** `archive/deliverables/v23_BOX/cas_box_mission_v23/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v23/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v23_BOX/cas_box_mission_v23` then `tools/box.sh flash archive/deliverables/v23_BOX/cas_box_mission_v23` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v23_BOX/cas_box_mission_v23/cas_box_mission_v23.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v23_BOX/DO_NOT_FLASH.md`


#### DO NOT FLASH v23_BOX

This build boot-loops (field, 01.12.2026): CAS_FULL_DASH is 0 in GentleDrive.h but 1 in RouteMission.h,
so RouteMission has two memory layouts -> heap assert ~250 ms after boot -> restart loop, display dark.
Fixed from v23.1 on (BuildConfig.h included first everywhere). Use 27A_BOX or 27B_BOX instead.

### `archive/deliverables/v23_BOX/INSTRUCTIONS.md`


#### v23 source review — pole-to-K handoff

This folder contains the integrated v23 candidate sketch in `cas_box_mission_v23/`, this guide, and `TEST_REPORT.md`. **It is not ready for an autonomous campus mission or field deployment.** The focused pole-exit simulation passed, but the available full-route map run did not reach PARKED and the field logs do not show autonomous K-wall acquisition. No firmware image is included.

#### Candidate and build check

Packaged sketch: `deliverables/v23_BOX/cas_box_mission_v23/`

Repository candidate: `firmware/candidates/v23_POLE/cas_box_mission_v23/`

From the repository root:

```sh
tools/box.sh check firmware/candidates/v23_POLE/cas_box_mission_v23
```

This compiles the source and reports flash/RAM use. It does not flash the rover.

#### Requested pole maneuver

The candidate retains the v22.1 scene-gated A1 LiDAR pole detector. After confirmation it aligns to the measured pole bearing and approaches to about 1.2 m from the pole surface. It then plans a clearance-checked right-side pass, turns to 45° right of the measured corridor heading, and holds that IMU heading while looking for a persistent K wall line on the left. The existing people and obstacle guards still stop the rover when something blocks the path.

#### Validation status

- 20/20 aligned A1 handoff simulations exited around the pole on its right, with zero contacts and minimum modeled body clearance of 0.714 m.
- At transition to straight search, heading error was at most 7.4° from the 45° target.
- Wider pole poses: 16/20 exits; four bounded planner stalls.
- Legacy full I→H map simulation: 0/8 PARKED. This old map was built from an earlier manually driven route and is not labeled evidence of the rover's actual route to K.
- Campus21 and Campus22 logs confirm pole detection but do not record autonomous K acquisition.
- Current compile: 1,235,680 B (94%) flash, 74,368 B (22%) RAM.

The focused test starts from a confirmed, aligned pole pose. It does not validate field detector acquisition, the physical rover's clearance, or actual K wall reacquisition. See `deliverables/HANDOVER/v23_tests/CODEX_RESULT.md` for details and result files.

### `archive/deliverables/v23_BOX/TEST_REPORT.md`


#### v23 pole → K handoff result

#### Status

The v23 source candidate is at `firmware/candidates/v23_POLE/cas_box_mission_v23/`. It implements the requested confirmed-pole → right-side pass → 45° right heading → straight K-wall search. The pole handoff passed a targeted 20-seed simulation. The full legacy I→H map simulation did not complete successfully, so this is a source review candidate, **not an autonomous-mission-ready or flash-ready package**. No rover firmware was changed; no flash, `.bin`, commit, or push was made.

#### Implemented

- Kept the v22.1 A1 detector: scene-gated, narrow LiDAR pole track confirmed over repeated scans/positions; A1 aligns to the measured pole bearing and approaches to a 1.2 m front-surface target (`RouteMission.cpp`, `_a1Perceive` and `_a1Approach`, around lines 4000–4165).
- The pole maneuver's goal remains the measured corridor direction minus 45° (`RouteMission.cpp:1576`). Completion now requires the pole to be behind and on the rover's left, so the rover has passed on the pole's right, as well as meeting the clearance and heading checks (`RouteMission.cpp:3780–3783`).
- When the right-side pass is complete, phase 22 holds the 45° IMU heading and searches for a persistent left-side K wall fit; the old face-steering and lateral steering that could alter this course are disabled under `V23_STRAIGHT_TO_K_WALL` (`RouteMission.cpp:1683–1750, 1783–1790`). Real LiDAR obstacle/person guards remain active.
- The approximate pole-relative ramp-sector heuristic no longer rejects or redirects this explicit v23 course. The v22 guard stays available when `V23_STRAIGHT_TO_K_WALL=0` (`RouteMission.cpp:1684, 3690`).
- Fixed a simulator memory overwrite: `ih_v19p.py` allocated 8 floats while its host API writes 17. Corrected allocation to 17 (`cas_box_mission/tools/v14sim/ih_v19p.py`). Results from the corrupted run were discarded.

#### Results

| Check | Result | Interpretation |
|---|---:|---|
| A1 handoff geometry; 1.2 m pole surface range, ±0.20 m lateral offset, ±4° heading; 20 seeds | 20/20 right-side exits; 0 contacts | Pole maneuver only; this injects a confirmed pole and does not test detector acquisition or K recognition |
| Handoff body clearance | min 0.714 m; median 0.828 m | In the simulator plant, no contact in these 20 aligned handoff poses |
| Exit heading | all within 7.4° of 45° right | Heading at transition into straight K search |
| Wheel monitor | 0 opposite-wheel time; min standstill before direction change 1.33 s; no simulator violations | Does not establish gearbox performance on hardware |
| Wider pole-only pose sweep | 16/20 exits; 0 contacts; min clearance 0.747 m | Four off-nominal offsets stalled in the bounded planner |
| Legacy full I→H map, pole start, 8 seeds | 0/8 PARKED; 5 keepout outcomes; 2 off-map | This map was built from an earlier manually driven route and is not labeled evidence of the rover's actual K approach. It remains a failed regression, not evidence that the physical K route is impossible. |
| Campus21/Campus22 field logs | Pole detection present; no recorded autonomous K acquisition | Open-loop logged scans cannot establish closed-loop pole clearance or route-to-K success. |
| ESP32 sketch compile | 1,235,680 B (94%); RAM 74,368 B (22%) | 9,504 B below the 95% flash cap |

The 20/20 result is the focused evidence for the requested maneuver from the detector's aligned stop pose. It is not a field guarantee: the real rover has not yet supplied a hands-off log showing K-wall acquisition after this turn.

#### Remaining before calling v23 ready for autonomous use

1. Run a supervised field trial with a stop-ready observer: confirm A1 pole detection and approach, verify the right-side 45° exit, then check whether the actual K wall is acquired on the straight IMU-held leg.
2. Record LiDAR, IMU, wheel commands, and event log through K acquisition. Use that result to tune only the pole-to-K transition if required.
3. Rerun a route simulation with a corrected, labeled I-to-K layout when the actual K wall relation is known; then check the existing K follow and H park.

#### Artifacts

- Candidate source: `firmware/candidates/v23_POLE/cas_box_mission_v23/`
- Focused handoff results: `deliverables/HANDOVER/v23_tests/a1_pole_v23_handoff.json`
- Wider pose diagnostic: `deliverables/HANDOVER/v23_tests/a1_pole_v23_sweep.json`
- Legacy full-map diagnostic: `deliverables/HANDOVER/v23_tests/a1_fullroute_v23.json`
- Corrected test harness allocation: `cas_box_mission/tools/v14sim/ih_v19p.py`
- Source review package: `deliverables/v23_BOX/`

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v23_tests/`
- Test folder (local, not committed): `deliverables/HANDOVER/v23_6_tests/`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-05_v23_5_campus` | `mis_001 (15).bin` | 2026-12-05 | v23_5 | ? | ? | 4/49.4 | 664 s | pause_stop_button paused | - |

Field videos: not recorded.

Note: this field run was **v23.5**; the v23.5 source folder is not in the repo (not recorded). The committed sketch is the v23_BOX candidate, which must not be flashed (boot loop, see DO_NOT_FLASH above).

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
