# BOX firmware v16.1

**Summary:** test build for the whole route to the H post.  
**Base version:** v16.  
**Sketch folder (committed):** `archive/deliverables/v16_1_TEST_BOX/cas_box_mission_v16/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v16.1/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

Not recorded in 01_VERSION_HISTORY.md (the v17-v23 rows are missing there); see the version notes below.

## How to flash

- **Command line:** `tools/box.sh check archive/deliverables/v16_1_TEST_BOX/cas_box_mission_v16` then `tools/box.sh flash archive/deliverables/v16_1_TEST_BOX/cas_box_mission_v16` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `archive/deliverables/v16_1_TEST_BOX/cas_box_mission_v16/cas_box_mission_v16.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `archive/deliverables/v16_1_TEST_BOX/INSTRUCTIONS.md`


#### BOX v16.1 TEST: whole route to the H post (test build, 28 Nov)

**Flash** the sketch folder `cas_box_mission_v16` (Arduino IDE: open the .ino, board "ESP32 Dev Module", Upload Speed 115200, Erase All Flash **Disabled**), or from the CLI: `tools/box.sh flash deliverables/v16_1_TEST_BOX/cas_box_mission_v16`.

B building to Block I: same as v16.

At Block I:
- The rover stops in front of the pole and waits.
- After 6 s (pole seen) or 8 s (anything else in front) a pop-up asks: **"At Block I and waiting. Continue the I -> K -> H route?"** Press **Continue I -> K -> H**.
- If it never asks (pole not recognised): press Manual/STOP, then **Continue I -> K -> H from here**.
- It then turns right along the face ahead, drives on until the left opens, turns left, follows the I wall past the second ramp (it does not enter it), turns right before the K steps, follows K at >= 2 m, turns right at K's end, and stops 1.3 m before the H post (or after 10 m).
- All turns are arc turns (may back up; 0.6 s standstill before reversing).

People: still stop and wait, but a person standing perfectly still at the pole may look like the pole - you decide with the pop-up.

Status: test build. I->H tested only on the test bench (19/20 reached the post) and on the Campus12 log replay. Never driven. Keep a hand on STOP and **save the log** (Finish) after the run.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Test folder (local, not committed): `deliverables/HANDOVER/v16_1_tests/`

## Field results (from `Log_run/LOGS.md`)

No field run recorded for this version (not flashed / not driven).

Field videos: not recorded.

Note: no log folder is labelled v16.1 in LOGS.md; the 2026-11-28 runs are labelled v16 to v19 by folder name.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
