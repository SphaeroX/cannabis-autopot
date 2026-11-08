# Project Brief

> When to read: when goal, scope or non-goals are unclear. Hand-over for roadmap planning.

## Goal and audience

A fully 3D-printed, self-watering pot for **one small cannabis plant** (~3 L soil). It
waters itself from a tank below the pot, recirculates the runoff, detects an empty tank
and alerts the owner. It is a personal maker/hobby project by a single developer.
It restarts the legacy project [HermieTheTermi/cannabis-autopot](https://github.com/HermieTheTermi/cannabis-autopot)
with an off-the-shelf controller board instead of a custom PCB.

## Core functions (V1)

- **Water path (top-drip with return):** peristaltic pump → drip ring on the soil →
  substrate → clay-pebble drainage → filter grid → air gap → tank.
- **Moisture-controlled watering:** capacitive sensor, portioned dosing, hysteresis.
- **Empty-tank detection:** no moisture rise 10–20 min after pumping → pump blocked, alarm.
- **Light gate:** water only in the grow light's dark phase, with a fail-safe time window.
- **Refill button** plus the board's **onboard status LED** (L13, blink patterns per state).
- **Air pump** (tank aeration) on a duty cycle.
- **Telegram alarms** (tank empty, sensor faults).
- **Flutter app (Android + iOS):**
  - BLE setup of Wi-Fi and Telegram credentials, then local Wi-Fi operation (REST + mDNS)
  - Live status and history chart
  - Calibration (dry/wet) and thresholds/timings
  - Manual watering / pump test
  - Firmware update (OTA)
- **CAD:** all printed parts modelled in SolidCraft, sized for a Sovol SV08.
- **Research** kept in `docs/research/`.

Behaviour details: [control-loop.md](control-loop.md). Parts, pins, geometry:
[hardware.md](hardware.md).

## Non-goals

- No custom PCB. The "ESP-DO" ESP32 board is used as-is.
- No battery in V1. A later battery would go through an external charger module.
- No automatic fertiliser dosing and no fertiliser in the tank.
- No cloud backend, no Firebase or app push. Telegram covers remote alerts.
- No signed firmware images / Secure Boot and no update server in V1: OTA takes a local
  `firmware.bin` from the app (possible later option).
- No tank level sensor in V1.
- No multi-pot management.

## Constraints

- Mains powered via a 5 V ≥ 3 A supply. 2.4 GHz Wi-Fi only (classic ESP32).
- Everything printable on a Sovol SV08 (350 × 350 × 345 mm), split into parts that plug together.
- Hobby budget. Prefer parts that are available in Germany/EU.
- Repository, code and documentation are in **English**.
- Private GitHub repository (SphaeroX/cannabis-autopot).

## Open decisions

- **Board verification:** motor driver IC, current rating (3 A pump inrush), supply rail
  of M1/M2, exact M1/M2 GPIOs, board size. Measure on the real board.
- **Final pin map:** after the board check.
- ~~**Electronics housing**~~ — decided in Task 05: box hooked over the pot rim, see [hardware.md](hardware.md).
- ~~**Final CAD dimensions**~~ — modelled in Tasks 02–05 (`cad/autopot.sc`, table in [hardware.md](hardware.md)); confirmed by the combined print test at the end of Task 05.
- **Measurement history storage:** on the device (flash ring buffer), only in the app, or both.
- **App state management and packages:** BLE, mDNS, charts. Decided when the app is created.
- **Calibration values** and light thresholds: measured with the real substrate and grow light.

---
Maintenance: update when goals or scope change.
