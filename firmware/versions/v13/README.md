# BOX firmware v13

**Summary:** plaza fix, safer bypass, learned blend turn (compiled, never flashed).  
**Base version:** v12.3.  
**Sketch folder (committed):** `firmware/archive/cas_box_mission_v13/`  
The sketch is committed at its existing repo path above (moved there by the 2026-12-15 clean-up, see `deliverables/HANDOVER/MOVES.md`) rather than duplicated into `firmware/versions/v13/`.  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

### v13 (plaza fix, safer bypass, learned blend turn)

- **Date:** 16 Nov 2026. Based on v12.3. Source `cas_box_mission_v13/`. Page title "Mission v13". **Compiles. Not flashed and not tested on the rover.** Program size 1,278,012 bytes, 97 %, 32,708 bytes free. No `.bin` included.
- **Evidence:** `Log_run/Campus12/mis_001 (1) (1).bin` and `run_12.mp4`: v12.3 driven through legs 1 to 4. Simulations: `report/V13_AVOID_SIM.md` (14 Nov, 10-agent study, code in `tools/v13sim/`), `report/V13_AVOID_TURN_STUDY.md` (14 Nov), `report/V12_VS_PRAKASH_V3.md` (section 9 is the v13 proposal), `report/V13_WK47/PRIORITY_SNOW_PEOPLE.md` (16 Nov, snow and people, simulation only).
- **What Campus12 showed:**
  1. The plaza surged: on the sloped second open area the edge assist pushed 7 times and backed up once between 469 and 536 s. Each push stopped hard and restarted, and the inner wheel briefly ran backwards.
  2. A bypass pivot drove 2.4 m forward. The pivot stalled, the cycle moved on to SWING, the obstacle was already outside the plus or minus 16 degree front cone. Those 2.4 m were also added to the Open Sea distance.
  3. In the sim, a bypass starting near T1 ends on the setts next to the 1.5 m light band.
  4. The turns from standstill are still the weakest part (study 3 sim: T2 59 %, I 45 %).
- **What v13 changed** (copied from its README):

| # | Change | Effect |
|---|---|---|
| 1 | Edge assist rewritten (D5). "Stuck" needs all of these for 3 s: driving, LiDAR motion under 0.06 m/s, nose up at least 3 degrees absolute (median of 5), steady. Push with no stop first. At most one push per 10 s. After 3 pushes the rover stands 30 s. Never backs up. | Replay: Campus12 6 pushes to 0. The 3 real stalls (log8, campus_9, campus_10.3) still get a push. |
| 2 | No wheel reverses when both targets are forward (GentleDrive). | Replay: 15 wheel reversals in Campus12 to 0. |
| 3 | A bypass pivot never swings, arcs or rolls forward. Its shift goes backwards only. HOLD clears only at max(1.0, seahold + 0.3) m. | No more 2.4 m forward arc. No stop-go loop when seahold above 1.0. |
| 4 | Bypass pivots skip the T1_SETTLE retry. | One fewer full-power pivot. |
| 5 | The diagonal must reach at least max(25 degrees, planned minus 15 degrees), else pivot once more. | At least about 0.3 m clearance at the obstacle. |
| 6 | Travel during a bypass pivot is not leg distance. | End-zone gates no longer pushed 2 m early. |
| 7 | Bypass keep-out on the Open Sea: may start only between 11 and 26 m of open-sea distance (was 0 to 30.6 m). | Sim `opensea_box`, 6 seeds: v12.3 3 cobble entries, v13 0. v13 stops and waits instead. |
| 8 | Learned blend turn for T1, T2, T3: swing (outer 0.5, inner 0) for 2.6 s, then rolling pivot (inner -0.5), no rest. Stall = under 2 degrees in 0.75 s. On a stall: roll 0.11 m (backwards if front under 0.85 m), retry with inner wheel -0.22, ARC every 4th retry. After 8 stalls falls back to the v12 cycle. Settle 0.3 s instead of 1 s. | Study 3 sim: T2 59 % to 96 to 100 %. |
| 9 | RANSAC band grows with range (tol times 0.6 to 1.4, equal to tol at 5 m). Idea from Prakash, code is ours. | Far trees and glass frames kept, near clutter cut tighter. |
| 10 | Heading anchor: gyro drift measured on the leg-1 wall (DriftEst) fed into the Open Sea path direction. | Removes 3 to 6 deg/min drift between references. |
| 11 | Autonomous I to H (D7), opt-in with `ih=1`: new state `IH` (17), each segment ends on a LiDAR landmark plus an odometry window, stops and asks for manual driving if exceeded, 2nd ramp pitch stop (`ihpitch` 2.5 degrees). Events 73 and 74. | Off by default. Simulated by D7 only. |

  Not done: start alignment by scan match (needs a reference scan of the B facade that does not exist yet).
- **New settings (URL, not stored):** `blend=0`, `avlo=11&avhi=26`, `anchor=0`, `rtol=0`, `ih=1`, `ihpitch=2.5`. All v12.3 settings unchanged.
- **Wrong or unsolved:** see the next section.

---


### What is still wrong in v13 (copied from `cas_box_mission_v13/README.md`, "Known issues and limits")

- **Not field-tested.** The blend turn has been tested only in the study-3 sim. Before using it on the route, do the T2 field test: 20 blend turns against 20 pivots. `blend=0` brings back v12.
- **The keep-out window uses odometry.** Open-sea odometry over-counts (real end walls were at 37.8 to 49 m against 36 m expected), so 11 m is conservative. Tape-measure where the setts end before narrowing it.
- **Snow:** in the sim the bypass never starts in snow, because flakes break the stillness test. The rover then stops and waits, which is safe.
- **People:** the real rover still stops and waits for them.
- **The heading anchor depends on the leg-1 wall measuring the drift** (at least 15 s of straight wall). Without that measurement it does nothing.
- `BOX_ID` is 7 and the trim is "kit 04", as in v12.3. Confirm both before flashing.
- **I to H is untested on the rover.** Its landmarks come from one manual drive (Campus12 612 to 1059 s). Test it with a hand on STOP.
- The log decoder (`../cas_box_mission/tools/decode_mission_log.py`) knows state 17 `ih` and events 73 and 74.

Flashing: "Not yet. When the user approves: build the `.bin` and flash it as in the v12.3 README, at 0x0, never with 'Erase All Flash'."

Other open items that the v13 README states in its "Why this version exists" and "Not done" sections: turns from standstill are the weakest part (T2 59 %, I 45 % in the sim before the blend turn), and the start alignment by scan match is not built. From `report/V12_VS_PRAKASH_V3.md`: the start alignment of Prakash's code was judged better than ours (his scan match 90 of 90 headings, ours needs the rover placed by hand). From `report/V13_WK47/PRIORITY_SNOW_PEOPLE.md` (simulation only): plaza with snow piles and people is the hard case, v13 has 2 collisions in the plaza "all mixed" case, "not acceptable for the field", and there is no real snow log. From `report/OBSTACLE_STOP_NOTE.md` (research only, nothing implemented): the rover stops about 0.35 m from an obstacle (worst clean case 0.21 m), the LiDAR is blind under 0.35 m, and a 2D LiDAR does not see low things such as the campus_9 bollard or the stairs.

---


## How to flash

- **Command line:** `tools/box.sh check firmware/archive/cas_box_mission_v13` then `tools/box.sh flash firmware/archive/cas_box_mission_v13` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/archive/cas_box_mission_v13/cas_box_mission_v13.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/archive/cas_box_mission_v13/README.md`


#### BOX firmware v13 (plaza fix, safer bypass, learned blend turn)

| | |
|---|---|
| **Version** | v13 |
| **Date** | 16 Nov 2026 |
| **Based on** | v12.3 (`../Log_run/Campus12/v12.3_bypass-fixes/cas_box_mission/`) |
| **Status** | Compiles. **Not flashed and not tested on the rover.** |
| **Page title on the phone** | "Mission v13" |
| **Target** | BOX ESP32 ("ESP32 Dev Module", default partition scheme). The rover's own firmware is not part of this and is never changed. |

#### Why this version exists

Campus12 (`../Log_run/Campus12/mis_001 (1) (1).bin`, run_12.mp4) ran v12.3 through legs 1 to 4. The log showed:

1. **The plaza surged.** On the sloped second open area the edge assist pushed 7 times and backed up once between 469 and 536 s. The rover was rolling all the time. Each push stopped hard and restarted, and the inner wheel briefly ran backwards.
2. **A bypass pivot drove 2.4 m forward.** The pivot stalled, and the turn cycle moved on to SWING. The obstacle was 0.74 m ahead but already outside the ±16° front cone. Those 2.4 m were also added to the open-sea distance.
3. **In the sim, a bypass starting near T1 ends on the setts beside the 1.5 m light band.**
4. **The turns from standstill are still the weakest part** (study 3: T2 59 %, I 45 % in the sim).

#### What changed

| # | Change | Effect |
|---|---|---|
| 1 | **Edge assist rewritten (D5).** "Stuck" now needs all of these for 3 s: driving, LiDAR motion < 0.06 m/s, nose up ≥ 3° absolute (median of 5), and steady. The push comes with no stop first. At most one push per 10 s. After 3 pushes the rover stands for 30 s. It never backs up. | Replay: Campus12 goes from 6 pushes to 0. The 3 real stalls (log8, campus_9, campus_10.3) still get a push. |
| 2 | **No wheel reverses when both targets are forward** (GentleDrive, D5). | Replay: 15 wheel reversals in Campus12 drop to 0. |
| 3 | **A bypass pivot never swings, arcs or rolls forward.** Its shift goes backwards only. HOLD clears only at max(1.0, seahold + 0.3) m. | No more 2.4 m forward arc next to the obstacle. No stop-go loop when seahold > 1.0. |
| 4 | **Bypass pivots skip the T1_SETTLE retry.** The bypass judges the angle actually reached. | One fewer full-power pivot (Campus12 212.8 s). |
| 5 | **The diagonal must reach at least max(25°, planned − 15°)**, otherwise the rover pivots once more. | At least about 0.3 m clearance at the obstacle. |
| 6 | **Travel during a bypass pivot is not leg distance.** | The open-sea end-zone gates are no longer pushed 2 m early. |
| 7 | **Bypass keep-out on the open sea:** a bypass may start only between 11 and 26 m of open-sea distance (it was 0 to 30.6 m). | Keeps clear of the T1 setts (up to 8.5 m) and the end funnel (from about 26.5 m). Sim `opensea_box`, 6 seeds: v12.3 had 3 cobble entries, v13 has 0. v13 stops and waits there instead. |
| 8 | **Learned blend turn for T1, T2 and T3.** A swing (outer wheel 0.5, inner 0) for 2.6 s, then a rolling pivot (inner −0.5), with no rest in between. A stall is less than 2° in 0.75 s. On a stall the rover rolls 0.11 m (backwards if the front is closer than 0.85 m), then retries with the inner wheel at −0.22, using an ARC on every 4th retry. After 8 stalls it falls back to the v12 cycle. The settle time is 0.3 s instead of 1 s. | Study 3 sim: T2 59 % → 96–100 %. All four wheels drive, at full power. |
| 9 | **RANSAC band grows with range** (row fit: tol × 0.6…1.4, equal to tol at 5 m). The idea is from Prakash; the code is ours. | Far trees and glass frames are kept as inliers, and near clutter is cut tighter. |
| 10 | **Heading anchor.** The gyro drift measured on the leg-1 wall (DriftEst, which v12 only logged) is fed into the open-sea path direction while driving. The rear-wall and end-wall references still correct it. | Removes the 3 to 6°/min drift between references. |
| 11 | **Autonomous I → H (D7), opt-in.** With `ih=1`, at the Block-I stop the new state `IH` (17) drives to the H bin. Each segment ends on a LiDAR landmark plus an odometry window; if the window is exceeded, the rover stops gently and asks for manual driving. After H, a pitch change of more than `ihpitch` (2.5°) for 1 s, which means the 2nd ramp, stops it (event 74). Phase changes are logged as event 73. | Off by default, so the v12 behaviour (stop at I, drive by hand) stays. Simulated by D7 only. |

Not done: the start alignment by scan match. It needs a reference scan of the B facade, which we do not have yet, so it is left for later. Flash was not the reason.

### Files

| File | Change |
|---|---|
| `cas_box_mission_v13.ino` | Renamed. Version in the header, title "mission v13". |
| `GentleDrive.h` | Change 2 |
| `LineRef.h` | Change 9 |
| `RouteMission.h` / `.cpp` | Changes 1, 3 to 8, 10 and 11, plus new settings |
| `MissionLog.h` | Events 73 / 74 (I → H) |
| `MissionPage.h` | Title v13 |

The step-by-step diffs are kept outside the repo, in the D6 scratch folder (`step1.diff` to `step6.diff`).

#### Settings (new in v13)

These are set by URL and are not stored.

| Setting | URL | Default |
|---|---|---|
| Blend turn on or off (off = the v12 PIVOT-first cycle) | `/mis/set?blend=0` | on |
| Bypass window on the open sea | `/mis/set?avlo=11&avhi=26` | 11 to 26 m |
| Heading anchor | `/mis/set?anchor=0` | on |
| Range-dependent RANSAC band | `/mis/set?rtol=0` | on |
| I → H leg | `/mis/set?ih=1` | off |
| I → H 2nd-ramp pitch stop | `/mis/set?ihpitch=2.5` | 2.5° (1 to 6) |

All v12.3 settings are unchanged.

#### Build

- `arduino-cli`, core `esp32:esp32` 3.3.12, `PartitionScheme=default,FlashFreq=40,FlashMode=dio`.
- Program size is 1,278,012 bytes, 97 %. That leaves 32,708 bytes free, 5,512 bytes more used than a local build of v12.3 (1,272,500). The I → H leg accounts for 4,392 of those bytes.
- No `.bin` is included. Nothing has been flashed.

#### Known issues and limits

- **Not field-tested.** The blend turn has been tested only in the study-3 sim. Before using it on the route, do the T2 field test: 20 blend turns against 20 pivots. `blend=0` brings back v12.
- **The keep-out window uses odometry.** Open-sea odometry over-counts (real end walls were at 37.8 to 49 m against 36 m expected), so 11 m is conservative. Tape-measure where the setts end before narrowing it.
- **Snow:** in the sim the bypass never starts in snow, because flakes break the stillness test. The rover then stops and waits, which is safe.
- **People:** the real rover still stops and waits for them.
- **The heading anchor depends on the leg-1 wall measuring the drift** (at least 15 s of straight wall). Without that measurement it does nothing.
- `BOX_ID` is 7 and the trim is "kit 04", as in v12.3. Confirm both before flashing.

- **I → H is untested on the rover.** Its landmarks come from one manual drive (Campus12 612 to 1059 s). Test it with a hand on STOP.
- The log decoder (`../cas_box_mission/tools/decode_mission_log.py`) knows state 17 `ih` and events 73 and 74.

#### Flashing

Not yet. When the user approves: build the `.bin` and flash it as in the v12.3 README, at 0x0, never with "Erase All Flash".

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.

Simulation videos (local files, not uploaded):
- `deliverables/report/V13_WK47/videos/PRIO_opensea_snow_people_v12.3.mp4`
- `deliverables/report/V13_WK47/videos/PRIO_opensea_snow_people_v13.mp4`
- `deliverables/report/V13_WK47/videos/PRIO_plaza_snow_people_v12.3.mp4`
- `deliverables/report/V13_WK47/videos/PRIO_plaza_snow_people_v13.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ3_closeup_person_blocking.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ3_opensea_snow_crowd_v10_vs_v11.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ3_opensea_snow_crowd_v12.3_vs_v13.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ3_plaza_snow_crowd_edge_assist.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ4_closeup_person_in_path.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ4_opensea.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ4_opensea_v10_vs_v11.mp4`
- `deliverables/report/V13_WK47/videos/RVIZ4_plaza.mp4`
- `deliverables/report/V13_WK47/videos/final_1080p`
- `deliverables/report/V13_WK47/videos/final_720p_embedded`
- `deliverables/report/V13_WK47/videos/ih_autonomous.mp4`
- `deliverables/report/V13_WK47/videos/opensea_crowd_clear.mp4`
- `deliverables/report/V13_WK47/videos/opensea_snowpile.mp4`
- `deliverables/report/V13_WK47/videos/plaza_snow_crowd.mp4`
- `deliverables/report/V13_WK47/videos/random_seed_montage_ih.mp4`
- `deliverables/report/V13_WK47/videos/turns_blend.mp4`
- `PPT/sim_videos/wk47_ih_autonomous_replay.mp4`
- `PPT/sim_videos/wk47_opensea_snowpile.mp4`
- `PPT/sim_videos/wk47_plaza_snow_people.mp4`

## Field results (from `Log_run/LOGS.md`)

No field run recorded for this version (not flashed / not driven).

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
