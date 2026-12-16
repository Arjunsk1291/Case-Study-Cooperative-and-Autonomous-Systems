# BOX firmware v31

**Summary:** Normal-first Open Sea, snow + v30 checks only as fallback, Snow Auto/Off in NVS.  
**Base version:** v30.  
**Sketch folder (committed):** `firmware/versions/v31/cas_box_mission_31/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| v31 | `firmware/versions/v31` | v30 | Normal-first Open Sea; snow + v30 checks only as fallback; Snow Auto/Off in NVS | log30/log29 replays, compile 96.57 % | `2026-12-15_v31_campus` good run leg 4 / 83.6 m; bad run held at leg 2 start | **on rover** (box 8, 2026-12-15) |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v31/cas_box_mission_31` then `tools/box.sh flash firmware/versions/v31/cas_box_mission_31` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v31/cas_box_mission_31/cas_box_mission_31.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v31/INSTRUCTIONS.md`


#### v31: flash folder cas_box_mission_31 (Arduino IDE or `tools/box.sh flash deliverables/31_BOX/cas_box_mission_31`). The page and tab say **Mission v31**. No .bin files. See REPORT_31.md.

#### Before the field run
1. After flashing, check that the page says **Mission v31**.
2. The driving mode card now has **Snow: Auto** (default) and **Snow: Off**. Any old "Snow" or "Normal" setting is read as Auto.
   - Auto = the proven Normal Open Sea. The snow filter steers only after T1, after the start phase, and only while no Normal landmark is seen for about 2.5 s. An orange **SNOW FALLBACK ACTIVE** banner shows when it steers.
   - Off = Normal only, never the snow filter. Use it if you want exactly the v28 Normal behaviour on a dry day.
3. Speed dials at the top: left wheel, right wheel, overall. Reverse = red needle.

#### v31 field checks
1. Dry run: the banner should not appear at the start, at the start board or along the store front. Note in the log/video when it appears.
2. Open Sea end: "end board ... correcting" near the end wall, not earlier.
3. A message "SNOW FALLBACK: ..." and "Normal landmark back - Normal steering" in the message line mark each takeover.

The v30 / v29 / v28a instructions still apply.

### `firmware/versions/v31/REPORT_31.md`


#### REPORT v31 — Normal-first Open Sea; snow and v30 checks only as fallbacks (log30 fix)

Base: v30 (`cas_box_mission_30`) copied to `cas_box_mission_31`. All pages and the tab say **Mission v31**. Not flashed.

#### Why log30 failed (short)
The box ran in the saved **Snow** mode on dry tiles. The snow filter replaced the whole Normal Open Sea logic from T1 on. After the B wall behind was lost, the filter took the kiosk front for the rear wall again and moved the heading +0.5 deg per scan (29.6 -> 37.2 deg). The LiDAR 8/12 m change, the T1 speed, the box-8 trim and the v30 board/end-wall switches were ruled out (replays).

#### What changed
1. **Normal is always the base.** The Normal reference block (rows, building, rear wall, end wall, start board) runs in every mode. It is textually identical to v28a; the only addition inside it is the gated v30 end-wall block (item 4).
2. **Snow = fallback only** (`RouteMission.cpp`, end of the leg-2 reference block). The SnowKF is updated every scan in the background. It steers only when all of these hold:
   - Open Sea after T1 (`L2_GO`), and the start phase is over: checkpoint `_cp >= 1` (store front or end wall seen) or the B wall behind is lost (sensor events);
   - no Normal landmark (types 1-5, or an end board seen within 1 s) for `V31_SN_MISS` = 10 scans in a row.
   Any Normal landmark seen again -> Normal steers at once. While it steers: max 0.5 deg/scan, max `V31_SN_AUTH` = 5 deg from the heading Normal holds, plus the v26 left cap (+1.5 deg). It never writes Normal's `_base`, so the 5 deg limit cannot add up. The end-wall stop distance and its arming stay Normal in every case. The strict end-wall check `past()` runs only while it steers. The Normal end board now runs in every mode.
3. **SnowKF bug fix:** once the rear wall is lost it stays lost (`rearLost`, one-way). The kiosk can no longer be taken for the B wall.
4. **V30_END_WALL** corrects the heading only when `_cp >= 1` (not in the first stretch) and when no end board is accepted, or the board disagrees with the wall by more than 5 deg. The v30 line "drop the start board when it disagrees with the wall" was removed (back to v28 Normal).
5. **V30_EB_ANY:** the strict board check before "past store" also needs the long end wall (<= 8 m, line >= 4 m) in 3 scans in a row (`_ewN >= 3`).
6. **Mode switch is Auto / Off:** new NVS key `snowa`, default Auto. The old `snow` key is ignored, so an old "Snow" setting is read as Auto. I->K snow helpers run only if the snow fallback really steered in this mission's Open Sea, otherwise Normal I->K.
7. **Dashboard (both pages):** three SVG dials (left wheel, right wheel, overall) with arc scale -0.2..0.5 m/s, ticks, a moving needle and the number in the centre. Reverse shows as a red needle and a red number on the red side of the scale. They update every 250 ms. They replace the old text wheel line (the command values and gyro cal stay as a small text line). Also an orange "SNOW FALLBACK ACTIVE" banner (status field `sna`) and a "Snow: Auto/Off" chip. The v30 speedometer, RAMP, curved manual turns, IMU button and start hint are kept.

Unchanged: speeds, turns, the LiDAR navigation cap 8 m, parking, I->K logic, gearbox rules, V30_CORNER_CLR / SEA_HOLD / US_ART_GO / EB_FAST / SO_HINT.

#### Verification
| # | Check | Result |
|---|---|---|
| 1 | Compile (`tools/box.sh check`) | 1,265,696 B = **96.57 %** flash (limit 97 %), 23 % RAM |
| 2 | Normal unchanged vs v28a | The Normal reference block diff v28a -> v31 = only the gated end-wall block. The Normal end-board / pastStore logic equals v28a whenever the fallback is not steering. log28 and log29 ran in Snow mode (ref type 6 only), so they hold no Normal reference trace; a host replay of the Normal C++ block was not possible. Instead, the logged Normal reference types of 7 dry Normal runs (Campus12/20/21/22, campus_6, campus14, campus 27) give how often the fallback **would** steer: 4-32 % of the Open Sea scans (2-10 gaps per run, first at 10.6-25 m), always limited to 5 deg from the Normal heading. |
| 3 | log30 replay (C++ host build of SnowKF.h, filter steering as soon as allowed = worst case) | v30: target 31.3 -> 46.3 deg, rear wall re-taken 3 times, `past()` fired at 6.3 m. **v31: target 32.3-33.3 deg (start 31.8), 0 rear-wall re-takes, `past()` never fired** (log ends 20 m in). Without the left cap the v31 filter alone would have reached 42.8 deg (lateral term from the start-board reading); the cap and the 5 deg limit stop that. |
| 4 | Snow signature (left 220-320 deg returns 1.5-5.5 m, median of 8 scans) | Snow log_101-108: share of scans over the threshold 0.43-0.78 (at >= 6). Dry logs: log28 0.49, log29 0.43, log30 0.61, older dry runs 0.15-0.33. **Not separable** (log30 dry scores higher than 3 snow runs). Not used: only the "landmark missing" trigger is active. |
| 5 | Dials | Screenshots `dials_MissionPage_fwd.png`, `dials_MissionPage_rev.png`, `dials_MissionPageMin_fwd.png`, `dials_MissionPageMin_rev.png`, `dials_MissionPageMin_served_fwd.png` (the gzip-served version). Forward 0.28/0.32/0.30, reverse -0.16/-0.12/-0.14 with red needles. |
| 6 | log29 `mis_002 (4)` end-board fallback | v31 strict board fallback first true at 35.7 m Open Sea distance, front 4.09 m to the end wall; with 3 scans it arms at 35.9 m, 3.84 m. No earlier hit: the end wall was seen alone at 6 m (1 scan), 29-33 m, and with no board. |
| 7 | Code review + independent inspector | See below. |

#### Inspector
An independent read-only inspector reviewed the diff. All of its findings are fixed or documented:
- HIGH: the 5 deg limit could add up because the fallback wrote `_base`. **Fixed**: the fallback no longer writes `_base`.
- HIGH: Normal is v28a-like, not v30. The v30 "drop the start board when it disagrees with the wall" line was removed, and the end-wall pull is gated. This is **intended** (plan item 3) and documented above.
- MEDIUM: the end-wall stop distance `ew` (3.0 m) and its arming changed with the fallback. **Fixed**: they are always Normal.
- MEDIUM: `_snowSeen` was stale for a mission started at leg 4. **Fixed**: it is cleared there too.
- LOW: `_ewN` was not reset on resume. It recovers in 1 scan, so it was left as is.
- OK: no shadowing, `type` is in scope, Normal `_base`/`_tgt` are untouched while the fallback is inactive, and there is no pivot, saw motion, or new distance/time trigger. No JS errors on either page.

#### Risks / open points
- In dry runs the fallback will steer in landmark gaps (item 2 numbers above). Its effect is limited to 5 deg and 0.5 deg/scan. Set `V31_SN_MISS` higher, or pick **Snow: Off** on the page, for pure Normal.
- The snow signature from the logs is not usable; snow is detected only by "Normal landmark missing".

### `firmware/versions/v31/STATUS.txt`


13:31 step0 copied v30->v31
13:34 step1 SnowKF one-way rearLost done
13:35 step2 RouteMission fallback logic + Auto/Off NVS done
13:37 step3 replays: log30 filter tgt 32.3-33.3 (start 31.8), 0 rear resurrections (v30: 3, walk to 46.3), past() never (v30 at 6.3 m); log29 EB fallback arms d35.9 front 3.84 m
13:40 step4 dials on both pages, gz regenerated, compile 1265732 B = 96.57%
13:40 step5 diff review done, inspector agent launched
13:41 step6 REPORT_31.md + INSTRUCTIONS.md written; waiting for inspector
13:41 step7 inspector fixes applied (base not written, ew Normal, _snowSeen leg4), compile 96.57%, zip done. NOT flashed.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v31/dials_MissionPageMin_fwd.png`
- Other material in the delivery folder (local, not committed): `firmware/versions/v31/dials_MissionPageMin_rev.png`
- Other material in the delivery folder (local, not committed): `firmware/versions/v31/dials_MissionPageMin_served_fwd.png`
- Other material in the delivery folder (local, not committed): `firmware/versions/v31/dials_MissionPage_fwd.png`
- Other material in the delivery folder (local, not committed): `firmware/versions/v31/dials_MissionPage_rev.png`
- Other material in the delivery folder (local, not committed): `firmware/versions/v31/field_15dec`

## Field results (from `Log_run/LOGS.md`)

| folder | file | date | version | box | mode | max leg / dist (m) | duration | last event (outcome) | analysis |
|---|---|---|---|---|---|---|---|---|---|
| `2026-12-15_v31_campus` | `bad run/mis_002 (5).bin` | 2026-12-15 | v31 | 8 | Normal (Snow Auto) | 2/0.0 | 132 s | hold hold | analysis/2026-12-15_v30/field_15dec |
| `2026-12-15_v31_campus` | `good run/mis_001 (26) (1).bin` | 2026-12-15 | v31 | 8 | Normal (Snow Auto) | 4/83.6 | 720 s | pause_stop_button paused | analysis/2026-12-15_v30/field_15dec |
| `2026-12-15_v31_campus` | `good run/mis_003 (1) (2).bin` | 2026-12-15 | v31 | 8 | Normal (Snow Auto) | 4/37.9 | 440 s | rest_before_reverse t1_turn | analysis/2026-12-15_v30/field_15dec |

Videos of the field runs (local files in the log folders, not uploaded):
- `Log_run/2026-12-15_v31_campus/good run/mis_003 (1)(2).mp4`

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
