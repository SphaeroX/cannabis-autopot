# Control Loop and Alarms (functional spec)

> When to read: before writing or changing watering, light-gate, empty-tank or alarm logic.

All thresholds and timings are **configurable** (stored in NVS, editable in the app).
The values here are defaults from the legacy research, not measurements.

## Watering cycle

1. Measure soil moisture: sensor powered on, 10–20 samples, median.
   The signal is inverted: **dry = high ADC/mV**.
2. **Light gate:** also read the light sensor.
   - "Dark" = below 30 % of the rolling 24 h maximum (`light_dark_fraction` = 0.30).
   - Absolute fallback limits apply as well.
   - Darkness must be confirmed by 2 consecutive readings (`light_confirm_samples`).
3. Too dry **and** dark → pump in portions with a PWM soft start.
   Too dry but bright → remember the demand (`pending_water_ml`) and water in the next dark phase.
4. Runoff drains through the substrate and the clay layer back into the tank.
5. Wait **10–20 min** for the wet front to reach the sensor, then re-measure.
   - Reading fell → OK → cooldown until the next cycle.
   - Reading did not fall → **TankEmpty** state (or pump blocked / sensor out of soil).
     Block the pump, blink the red LED, send a Telegram alarm, show it in the app.
6. Hysteresis ±100–150 counts against flapping.

## Leaving TankEmpty

- Pressing the refill button acknowledges the alarm and resumes watering.
- Or: a clear rise in moisture in a later cycle counts as refilled even without the button.

## Faults

| Fault | Detection | Reaction |
|---|---|---|
| Moisture sensor unplugged/broken | value stuck < ~100 mV or > ~2900 mV | block pump, alarm |
| Light sensor implausible | no day/night change in 24 h, or saturated | alarm. Default fallback (`light_gate_failsafe = time_window`): water in a configured dark window. Alternative: `block` |
| Light sensor open circuit | reads 0 V = "dark" | watering stays allowed (fail-safe for the plant) |

## Air pump

- Runs on a configurable duty cycle (on/off minutes). It never runs continuously by default.

## Alerts and app

- **Telegram** is the only push channel when away from home.
- The app shows the same alarms when it reaches the pot on the local network.
- Manual watering / pump test from the app must respect the TankEmpty and sensor-fault
  states. The user may override them explicitly.

## Operating rules (for the user guide)

- Only water in the tank. **No liquid fertiliser in the tank** (it concentrates through
  recirculation). Fertilise in the substrate only.
- Change the tank water every ~2 weeks and discard the runoff.

---
Maintenance: update immediately when behaviour, defaults or alarm rules change.
