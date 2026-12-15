# BOX firmware v27d

**Summary:** 27D: I pole -> K route + setup page (not flashed).  
**Base version:** 27A.  
**Sketch folder (committed):** `firmware/versions/v27d/cas_box_mission_27D/`  
Facts below are copied from the repo documents named in each section; where nothing is recorded the text says "not recorded".

## Where this version sits in the history (from `deliverables/HANDOVER/01_VERSION_HISTORY.md`)

| Version | Path | Base | What changed (defines) | Tests | Field result | Status |
|---|---|---|---|---|---|---|
| 27D (v27d) | `firmware/versions/v27d` | 27A | `V27D_I2K` I pole → K route, setup page | sim/host | – | not flashed |

## How to flash

- **Command line:** `tools/box.sh check firmware/versions/v27d/cas_box_mission_27D` then `tools/box.sh flash firmware/versions/v27d/cas_box_mission_27D` (arduino-cli, FQBN `esp32:esp32:esp32:UploadSpeed=115200,EraseFlash=none`; asks "yes" before flashing). Serial monitor: `tools/box.sh monitor` (115200).
- **Arduino IDE:** open `firmware/versions/v27d/cas_box_mission_27D/cas_box_mission_27D.ino` (the folder name must match the .ino name), board "ESP32 Dev Module", Upload Speed 115200, **Erase All Flash: Disabled**.
- **Never use "Erase All Flash"** (from 27E on, the Normal/Snow mode and box settings live in NVS and must survive a flash).
- No `.bin` files are committed (repo rule: sketch folders only).
- **Box number / Wi-Fi:** up to 27C the box number is `BOX_NO` in `RoverTrim.h`; from 27D on it is set on the `/setup` page (enter the number, save, restart). SSID `CAS-Box-NN`, password `CASboxNN`, IP `192.168.(10+NN).1` (box 8: `CAS-Box-08`, `192.168.18.1`).
- The rover's own firmware is never changed; the box only sends `T:1` wheel commands.

## Dashboard / web page

- Connect the phone to the box Wi-Fi and open the box IP in a browser. The page title shows the version ("Mission ...").
- Use Start / STOP / Resume / Finish as described in the version notes below; download the mission log (`mis_NNN.bin`) after the run and decode it with `cas_box_mission/tools/decode_mission_log.py`.

## Version notes (copied verbatim from the delivery folder)

### `firmware/versions/v27d/INSTRUCTIONS.md`


#### 27D – instructions

#### Flash
1. Open `cas_box_mission_27D/cas_box_mission_27D.ino` in the Arduino IDE (same board and settings as 27A), or use `tools/box.sh`.
2. Upload at **115200**. **Never use "Erase All Flash"**: it would delete the stored calibration and the box setup.
3. On boot the serial line shows `[boot] box NN (NVS|RoverTrim.h), pitch sign ±1, level offsets p .. r ..`.

#### Build switches
- `RouteMission.h`, `#define V27D_I2K 1`: the new I pole → K route. Set it to 0 to get exactly 27A navigation.
- `BuildConfig.h`, `#define V27D_SETUP 1`: the new-rover setup page. Set it to 0 to get exactly the 27A box number, pitch sign and IMU handling.

#### Mission
The mission is used as in 27A. Nothing changes up to the I pole, and the K→H parking is untouched.

After the pole manoeuvre, the page shows:
- "27D: pole passed – I-wall rail": the rover keeps 3.3–3.6 m from the I building.
- "RAMP GUARD": it turns right, away from ramp 2.
- "K face ahead – turning onto K": a car-like turn onto K.
- "along the K glass": it follows K at 0.8–1.6 m.
- "MUD VETO": the left side is open, so it arcs back toward K.

#### New rover: setup steps
Do this once per new box or rover, with no mission running. The setup page refuses changes while a mission runs or the wheels move.

1. Flash 27D. The box starts as `BOX_NO` from `RoverTrim.h` (fallback).
2. Connect the phone to that Wi-Fi (`CAS-Box-NN`, password `CASboxNN`) and open `http://192.168.(10+NN).1/setup`.
3. **Box number:** type 1–99, press *save*, then **restart the box** (power off/on).
   - The network becomes `CAS-Box-NN` at IP 192.168.(10+NN).1.
   - The channel, start trim and default pitch sign also follow the box number.
   - Reconnect the phone to the new network.
4. **Nose-up test** (sets the pitch sign):
   - Rover on flat ground: press **1**.
   - Lift the FRONT about 10 cm and hold it: press **2**.
   - The page shows "pitch sign ±1 saved". This also clears the level offsets.
   - "changed only x deg" means lift more and repeat.
5. **Level zero:** put the rover on FLAT, level ground, don't touch it, and press *Level zero*.
   - It averages for about 2 s and stores the pitch/roll offsets.
   - Offsets larger than 5° are refused ("not flat?"). Find flatter ground.
   - This removes the −3…−6° roll rest offset seen on box 10.
6. **IMU calibration status:** `cal:[sys,gyro,accel,mag]`, each 0–3. Before a run, wait until gyro = 3. To raise accel, slowly tilt the rover onto a few sides. Mag is not used.
7. *clear level offsets* resets the offsets to 0, which is the 27A behaviour.
8. Then run leg 1 as usual: wheel trim and crab are self-calibrated as in v25 (`/cal`).

All values are kept in flash (NVS namespace `boxsetup`) across reflashes, unless the flash is erased.

#### Known limits
See REPORT_27D.md. 27D is sim-tested only; it has not been tested in the field yet.

### `firmware/versions/v27d/REPORT_27D.md`


#### 27D – report (13 Dec 2026)

27D is 27A unchanged up to the I-pole detection, plus a new route from the I pole to K, plus a new-rover setup page.

**Status: sim and host checked only. Not run in the field, not flashed.**

#### What changed (all behind switches)
**`V27D_I2K=1`: from the I pole to K.** Up to and including the pole manoeuvre, 27A's bollard rule runs unchanged. After it:
- **Phase 32, I-wall rail.**
  - Keeps the I building wall on the left at 3.3–3.6 m (LiDAR row fit).
  - The **ramp guard** arcs right if the wall is closer than 2.8 m or the nose rises (pitch more than 4° for 4 scans).
- **K gate.** Fires on a LiDAR line of at least 1.2 m ahead, running along the K direction, seen in 2 of the last 3 scans. Alternatively, a front-ultrasound echo of 1.5 m or less plus 1 such scan.
  - In v3 the old gate (sector fit or ultrasound alone) fired on the pole and bin, about 4.5 m too early. That was the main gravel cause.
- **Turn onto K.** Uses 27A's car-like turn (`_startTurn`).
- **Phase 23, follow K.** Uses a 0.8–1.6 m band. The **mud veto** applies when there is no glass fit and the left side is open: it aims 20° left, back toward K.
- **Untouched:** K→H and the parking are as in 27A.
- **No new triggers based on distance or time.** There are no direct wheel commands, so the gearbox rules hold through the existing turn and drive code.

**`V27D_SETUP=1`: new-rover setup.** See `BoxSetup.h`, the `/setup` page and INSTRUCTIONS.md.
- **Box number:** stored in flash (NVS) and read at boot before Wi-Fi.
  - The network name, password, IP, channel, start trim and default pitch sign follow from it.
  - `BOX_NO` is only the fallback.
  - Values 1–99 are accepted; a change needs a restart.
- **Nose-up test:** sets the pitch sign.
- **Level zero:** the pitch/roll offset (at most ±5°) is subtracted in the sensor code.
- **BNO055 calibration status:** shown on the page.
- **Not done:** BNO055 offset save/restore (optional in the request).
- **Pitch/roll use in legs 1–3:** pitch is mostly used relative to the start pitch (`_pitch0`), so the offset cancels out. Roll is used as an absolute value in the 15° tilt stop and the 4–8° "level" checks. The offset moves those readings toward true level; the 5° cap keeps the tilt stop meaningful.

#### Checks
| Check | Result |
|---|---|
| Compile, exact folder | 1,251,352 B = **95 %** flash, RAM 23 % |
| Replay, both switches 0, vs 27A (41 logs, 138 runs) | **bit-identical** |
| Replay, switches on | 26 runs differ, **all after EV_I_POLE** (0 before) |
| Host test of the setup logic (NVS mock) | 11/11 PASS |

The replay identity holds with offsets = 0.

#### Closed-loop sim, I→H
The sim runs on the real map. Ramp 2, mud, gravel and the K steps are no-go zones; the K pane is invisible to the LiDAR.

**REACHED K** means: south of the hidden pane, 0.3–1.6 m west of the K glass, heading within 30° of the K direction, held for at least 3 s, before any failure.

| Start set | 27A reached K | **27D reached K** | 27D strict (0.3–1.2 m) |
|---|---|---|---|
| 27C (71 starts) | 19.7 % | **88.7 %** | 85.9 % |
| 46 (45 starts) | 11.1 % | **82.2 %** | 82.2 % |

**Ramp 2 is 0 in all runs.**

**Failures before reaching K:**
- 27D:
  - 27C set: gravel 6, contact 1 (next to the pole), timeout 1.
  - 46 set: gravel 5, contact 2 (hidden K pane at about (4.5, −4.4)), timeout 1 (start very close to the wall).
- 27A for comparison: gravel 54/30, mud 3/8.

**End results** (PARKED / timeout / gravel / contact):

| Start set | 27D | 27A |
|---|---|---|
| 27C | 42 / 18 / 10 / 1 | 7 PARKED, 56 gravel |
| 46 | 29 / 8 / 6 / 2 | 2 PARKED |

**Timeouts, by cause:**
- **Mostly in the H park area:** the "extra arc pair" park loop near (1–4, −23…−25). The parking logic works in the field, so this is treated as a **sim artefact and left unchanged**.
- **Before K:**
  - 27D, 2 runs: a car-like turn that never finishes next to the wall at the start (D4), and one near the pane.
  - 27A: the same D4 start.

#### Iterations
| Version | Change | Result |
|---|---|---|
| v1 | Own forward arc round the pole | Arc too wide in the sim: 25 ramp2, 18 contacts → dropped |
| v3 | 27A bollard rule + rail + old gate | Reached K 41 % / 69 % (gate fired at the pole) |
| **v4 = final** | Line gate along the K direction | 88.7 % / 82.2 % |
| v5–v8 | Extra trigger for the hidden pane (ultrasound when the I wall is lost) | Fired on pole/bin echoes and sim ground echoes; at best 67.6 % / 60.0 % → **reverted** |

#### Inspector (one independent agent): no blockers
**Fixed:**
- `_dVeto` is now reset at run start.
- Level offsets are capped at 5° (keeps the absolute roll tilt stop).
- The setup message uses a fixed buffer (no String race between the web task and the loop).
- Default pitch sign = `PITCH_SIGN` for the compiled box.
- The nose-up test clears the level offsets.

**Tried and reverted:** keeping the pole-zone escape out of phase 32. It dropped reached-K on the 46 set from 82 % to 73 %, because the escape helps next to the rail.

**Open:**
- Phase 32 has no exit if the K face is never seen. In the sim that is 0 runs: the rover always found the face or ended earlier.
- The hidden K pane can still be hit (2/116 runs).
- 11 gravel runs start in phase 23 after the glass is lost mid-K (y −14…−18). The K follow there is 27A code.

#### Files
- `cas_box_mission_27D/`: the sketch.
- `work/`: sim runner (`ih27d.py`), the reached-K metric (`reachk.py`), and results `r_27A.json` and `r_27D_final.json`.

The sketch's own `README.md` (committed with the sketch) has the developer notes and known limits.

## Simulation / tests

Method: `deliverables/HANDOVER/02_SIMULATION_METHOD.md` (host build of the real firmware, log replays, turn/start studies). Numbers are those quoted in the notes above.
- Other material in the delivery folder (local, not committed): `firmware/versions/v27d/work`

## Field results (from `Log_run/LOGS.md`)

No field run recorded for this version (not flashed / not driven).

Field videos: not recorded.

## Known issues and next steps

See the "not done", "known issues", "field checks" and status parts of the notes above, `deliverables/HANDOVER/03_ISSUES_LOG.md`, and the next version's notes. Anything not stated there is not recorded.
