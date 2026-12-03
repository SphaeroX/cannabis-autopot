# Control Loop and Alarms (functional spec)

> When to read: before writing or changing watering, light-gate, empty-tank or alarm logic.

All thresholds and timings are **configurable** (stored in NVS, editable in the app).
The values here are defaults from the legacy research, not measurements.

## Watering cycle

1. Measure soil moisture: sensor powered on, 10–20 samples, median.
   The signal is inverted: **dry = high ADC/mV**.
   Implemented in `firmware/lib/moisture/` (`measure_moisture`):
   - Power on, wait 20 ms (`kSensorSettleMs`), read `moist_samples` values (clamped to
     1–31), power off again, also after a read error.
   - Median of the samples; an even count uses the mean of the middle pair.
   - Status: `kTooLow` below `sens_min_mv`, `kTooHigh` above `sens_max_mv` (limits
     themselves are OK), `kReadError` if a sample could not be read. Reacting to these
     (pump block, alarm) is Task 11.
   - Percent for display only: 0 % at `moist_dry_mv`, 100 % at `moist_wet_mv`, clamped and
     rounded. The control logic compares **mV** against `moist_thr_mv`.
   - Calibration is valid only if dry > wet by at least 300 mV (`kMinCalibrationSpanMv`,
     assumed). With an invalid calibration the reading keeps its mV value but has no percent.
2. **Light gate:** also read the light sensor.
   - "Dark" = below 30 % of the rolling 24 h maximum (`light_dark_fraction` = 0.30).
   - Absolute fallback limits apply as well.
   - Darkness must be confirmed by 2 consecutive readings (`light_confirm_samples`).
   Implemented in `firmware/lib/light_gate/` (`LightGate::update(mv, now_ms, minutes_of_day)`):
   - Light in mV, **brighter = higher**. The rolling 24 h maximum is kept in 24 hourly
     buckets (hourly resolution: a value drops out after 23–24 h).
   - A reading is a dark candidate if it is below `light_dark_mv` (absolute, always) or,
     once 24 h of history exist, below `light_dark_pct` % of the rolling maximum. Before
     24 h of history only the absolute limit applies.
   - `light_confirm` dark candidates in a row confirm dark; a single bright reading ends
     the dark phase immediately (the safe direction).
   - Fault `kNoDayNightChange`: no confirmed dark/bright change for 24 h (the first
     confirmed state after boot does not count as a change). `kSaturated`: the same while
     the reading is at/above `light_sat_mv`.
   - With a fault while not reading dark: state `kFailsafe`. `time_window` allows watering
     only inside `fs_win_start`…`fs_win_end` (local minutes after midnight, end exclusive,
     may wrap past midnight) and only with a valid clock; `block` never allows it.
   - With a fault while reading dark (stuck at 0 V / open circuit) watering stays allowed;
     the fault still raises the alarm (Task 11).
3. Too dry **and** dark → pump in portions with a PWM soft start.
   Too dry but bright → remember the demand (`pending_water_ml`) and water in the next dark phase.
4. Runoff drains through the substrate and the clay layer back into the tank.
5. Wait **10–20 min** for the wet front to reach the sensor, then re-measure.
   - Reading fell → OK → cooldown until the next cycle.
   - Reading did not fall → **TankEmpty** state (or pump blocked / sensor out of soil).
     Block the pump, blink the status LED (L13) in the alarm pattern, send a Telegram alarm, show it in the app.
6. Hysteresis ±100–150 counts against flapping.

### Watering state machine (implemented, `firmware/lib/watering/`)

`WateringController::tick(now_ms, {light_allows, pump_allowed})` runs periodically. Measure
and Evaluate happen inside one tick; the controller drives the `PumpDriver` itself and every
run goes through `PumpSafety` (hard cap `pump_max_run_s`, firmware ceiling 30 s).

| State | Leaves when | To | Event |
|---|---|---|---|
| Idle / Cooldown | `cycle_s` elapsed (first tick measures at once), or pending water and dark | Measure | – |
| Measure | sensor fault | Idle | `kSensorFault` |
| Measure | not dry (demand off) | Idle, pending cleared | `kMeasured` |
| Measure | dry, pump blocked (TankEmpty/fault) | Idle | `kBlocked` |
| Measure | dry, not dark | Idle, `pending_water_ml = portion_ml` | `kDeferred` |
| Measure | dry and dark | Pumping | `kPumpStarted` |
| Pumping | granted runtime over, or pump blocked | Waiting (`settle_s`) | `kPumpStopped` |
| Waiting | settle time over | Evaluate | – |
| Evaluate | reading fell by ≥ `rise_min_mv` | Cooldown | `kMoistureRose` |
| Evaluate | no clear fall | Cooldown | `kNoRise` (Task 11: TankEmpty) |
| Evaluate | sensor fault | Cooldown | `kSensorFault` |

- **Dry (demand):** on when the median is above `moist_thr_mv + moist_hyst_mv`, off below
  `moist_thr_mv − moist_hyst_mv`, unchanged inside the band.
- **One portion per cycle** (assumed). Runtime = `portion_ml` / `pump_flow_mlmin`, capped at
  `pump_max_run_s` (a larger portion is cut, not split; assumed, default 50 ml ≈ 25 s).
- **Soft start:** power rises linearly from 0 to 100 % over `pump_ramp_ms`.

## Leaving TankEmpty

- Pressing the refill button acknowledges the alarm and resumes watering.
- Or: a clear rise in moisture in a later cycle counts as refilled even without the button.

Implemented in `firmware/lib/safety/` (`SafetySupervisor`):

- `kNoRise` from the watering controller → TankEmpty, pump blocked (`pump_allowed()` false),
  the reading at that moment is the reference.
- Leaving: button press (debounced 50 ms, `ButtonDebouncer`) or a later reading at least
  `refill_drop_mv` (default 240 mV = 2 × hysteresis, assumed) below the reference.
- Moisture sensor fault (any reading with status ≠ OK) → pump blocked and alarm; the next
  valid reading resolves it. Light sensor fault (from the light gate) → alarm only; the
  gate handles the failsafe itself.
- Every alarm (`kTankEmpty`, `kMoistureSensor`, `kLightSensor`) is sent to the `Notifier`
  once when it becomes active and once when it is resolved, never per measurement.

**Status LED** (onboard L13 on GPIO13, the only LED; `led_on`): TankEmpty = 1 Hz blinking
(500/500 ms); sensor fault = double flash every 2 s; pumping = 4 Hz; normal = 100 ms
heartbeat every 5 s (mostly dark during the plant's dark phase). TankEmpty has priority
over a fault, a fault over pumping.

## Faults

| Fault | Detection | Reaction |
|---|---|---|
| Moisture sensor unplugged/broken | value stuck < ~100 mV or > ~2900 mV | block pump, alarm |
| Light sensor implausible | no day/night change in 24 h, or saturated | alarm. Default fallback (`light_gate_failsafe = time_window`): water in a configured dark window. Alternative: `block` |
| Light sensor open circuit | reads 0 V = "dark" | watering stays allowed (fail-safe for the plant) |

## Configuration keys (NVS)

Defined once in `firmware/lib/config/config.cpp` (`config_fields()`), stored as `i32` in
the NVS namespace `autopot`. A key that is not stored uses its default. An out-of-range
stored value falls back to the default, is logged at boot and erased from NVS. "Assumed"
values are estimates until the real sensors and pumps are measured (Tasks 23/24).

| Key | Default | Range | Unit | Meaning |
|---|---|---|---|---|
| `op_mode` | 0 (`sim`) | 0–1 | enum | 0 = simulation, 1 = real hardware |
| `moist_dry_mv` | 2600 | 500–3300 | mV | calibration dry point (sensor in air), assumed |
| `moist_wet_mv` | 1200 | 300–3000 | mV | calibration wet point (watered substrate), assumed |
| `moist_thr_mv` | 1900 | 300–3300 | mV | water when the median is above this (dry = high mV), assumed |
| `moist_hyst_mv` | 120 | 20–500 | mV | hysteresis against flapping |
| `moist_samples` | 15 | 5–31 | count | samples per measurement (median) |
| `rise_min_mv` | 50 | 10–1000 | mV | minimum fall after watering that counts as "moisture rose", assumed |
| `refill_drop_mv` | 240 | 20–2000 | mV | in TankEmpty: a fall this large counts as refilled, assumed |
| `sens_min_mv` | 100 | 0–1000 | mV | below: moisture sensor fault |
| `sens_max_mv` | 2900 | 2000–3300 | mV | above: moisture sensor fault |
| `settle_s` | 900 | 60–3600 | s | wait for the wet front before re-measuring |
| `cycle_s` | 1800 | 300–86400 | s | interval between regular measurements, assumed |
| `light_dark_pct` | 30 | 5–90 | % | "dark" = below this share of the rolling 24 h maximum |
| `light_confirm` | 2 | 1–10 | count | consecutive dark readings needed |
| `light_failsafe` | 0 (`time_window`) | 0–1 | enum | 0 = water in a configured window, 1 = block |
| `light_dark_mv` | 300 | 0–3300 | mV | absolute dark limit (always dark below), assumed, calibrate in Task 23 |
| `light_sat_mv` | 3000 | 1000–3300 | mV | at/above: light sensor saturated, assumed |
| `fs_win_start` | 60 (01:00) | 0–1439 | min | failsafe watering window start, local time |
| `fs_win_end` | 300 (05:00) | 0–1439 | min | failsafe window end (exclusive); start > end wraps past midnight |
| `pump_max_run_s` | 30 | 1–30 | s | hard cap per pump run; **30 s is a firmware ceiling** (owner, Task 07), the config can only lower it |
| `pump_flow_mlmin` | 120 | 10–500 | ml/min | pump delivery rate, from [research/pumps.md](research/pumps.md), measured in Task 24 |
| `portion_ml` | 50 | 5–500 | ml | water per portion (50 ml ≈ 25 s at 120 ml/min, below the 30 s cap) |
| `pump_ramp_ms` | 500 | 0–5000 | ms | soft start ramp 0 → 100 % power, tuned in Task 24 |
| `air_on_min` | 15 | 0–120 | min | air pump on time per period, assumed |
| `air_off_min` | 45 | 1–1440 | min | air pump off time; ≥ 1 so it never runs continuously |

Fields for later tasks are added to the same table (`kFields` and `kConfigFieldCount`).

## Air pump

- Runs on a configurable duty cycle (on/off minutes). It never runs continuously by default.
- Implemented in `firmware/lib/air_pump/` (`AirPumpSchedule`): on for `air_on_min`, off for
  `air_off_min`, repeating from time 0. `air_on_min = 0` or `air_off_min = 0` means off.

## Alerts and app

- **Telegram** is the only push channel when away from home. Push rules (debounce 30 s,
  max 6 per hour, reminder every 12 h, all-clear) are in `docs/architecture.md`,
  "Alarms and Telegram"; the values are confirmed by the owner (2026-11-08).
- The app shows the same alarms when it reaches the pot on the local network.
- Manual watering / pump test from the app must respect the TankEmpty and sensor-fault
  states. The user may override them explicitly. Implemented in Task 21
  (`Runtime::request_manual`, `POST /api/v1/pump-test`): too long requests are capped at the
  hard maximum, not refused; a manual run is never evaluated (no TankEmpty from it) and is
  refused with `busy` while the pump runs or a run waits for its evaluation.

## Operating rules (for the user guide)

- Only water in the tank. **No liquid fertiliser in the tank** (it concentrates through
  recirculation). Fertilise in the substrate only.
- Change the tank water every ~2 weeks and discard the runoff.

---
Maintenance: update immediately when behaviour, defaults or alarm rules change.
