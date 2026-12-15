# BOX firmware v13 (plaza fix, safer bypass, learned blend turn)

| | |
|---|---|
| **Version** | v13 |
| **Date** | 16 Nov 2026 |
| **Based on** | v12.3 (`../Log_run/Campus12/v12.3_bypass-fixes/cas_box_mission/`) |
| **Status** | Compiles. **Not flashed and not tested on the rover.** |
| **Page title on the phone** | "Mission v13" |
| **Target** | BOX ESP32 ("ESP32 Dev Module", default partition scheme). The rover's own firmware is not part of this and is never changed. |

## Why this version exists

Campus12 (`../Log_run/Campus12/mis_001 (1) (1).bin`, run_12.mp4) ran v12.3 through legs 1 to 4. The log showed:

1. **The plaza surged.** On the sloped second open area the edge assist pushed 7 times and backed up once between 469 and 536 s. The rover was rolling all the time. Each push stopped hard and restarted, and the inner wheel briefly ran backwards.
2. **A bypass pivot drove 2.4 m forward.** The pivot stalled, and the turn cycle moved on to SWING. The obstacle was 0.74 m ahead but already outside the ±16° front cone. Those 2.4 m were also added to the open-sea distance.
3. **In the sim, a bypass starting near T1 ends on the setts beside the 1.5 m light band.**
4. **The turns from standstill are still the weakest part** (study 3: T2 59 %, I 45 % in the sim).

## What changed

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

## Settings (new in v13)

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

## Build

- `arduino-cli`, core `esp32:esp32` 3.3.12, `PartitionScheme=default,FlashFreq=40,FlashMode=dio`.
- Program size is 1,278,012 bytes, 97 %. That leaves 32,708 bytes free, 5,512 bytes more used than a local build of v12.3 (1,272,500). The I → H leg accounts for 4,392 of those bytes.
- No `.bin` is included. Nothing has been flashed.

## Known issues and limits

- **Not field-tested.** The blend turn has been tested only in the study-3 sim. Before using it on the route, do the T2 field test: 20 blend turns against 20 pivots. `blend=0` brings back v12.
- **The keep-out window uses odometry.** Open-sea odometry over-counts (real end walls were at 37.8 to 49 m against 36 m expected), so 11 m is conservative. Tape-measure where the setts end before narrowing it.
- **Snow:** in the sim the bypass never starts in snow, because flakes break the stillness test. The rover then stops and waits, which is safe.
- **People:** the real rover still stops and waits for them.
- **The heading anchor depends on the leg-1 wall measuring the drift** (at least 15 s of straight wall). Without that measurement it does nothing.
- `BOX_ID` is 7 and the trim is "kit 04", as in v12.3. Confirm both before flashing.

- **I → H is untested on the rover.** Its landmarks come from one manual drive (Campus12 612 to 1059 s). Test it with a hand on STOP.
- The log decoder (`../cas_box_mission/tools/decode_mission_log.py`) knows state 17 `ih` and events 73 and 74.

## Flashing

Not yet. When the user approves: build the `.bin` and flash it as in the v12.3 README, at 0x0, never with "Erase All Flash".
