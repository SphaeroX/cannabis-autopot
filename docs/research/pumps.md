# Research: Water Pump and Air Pump

> When to read: before writing pump control code or sizing tubing, power supply or housing.

Status: legacy repo (2026-09-14/15), condensed 2026-11-07.

## Watering pump: peristaltic, 5 V

- **Selected:** CONQUERALL DC 5 V micro peristaltic pump, Amazon
  [B0DHVMZ27Y](https://www.amazon.de/dp/B0DHVMZ27Y) (11.99 EUR, 2-pack B0DJ78W43W).
  - Nominal 5 V, no-load 0.4 A, **inrush 3 A**.
  - Flow ≤ 150 ml/min, silicone tube 3 × 5 mm, height 42 mm.
  - Reversible by swapping polarity.
  - Measured (3D model `cad/reference/peristaltic_pump_body.step`, 2026-11-08): head
    Ø 42.4, motor Ø 32, height 43.5, two M3-size ears (Ø 3.1) 43.8 apart, hose outer
    Ø 4.5 in the model. Full table in [../hardware.md](../hardware.md#measured-part-dimensions).
- **Why peristaltic:**
  - The liquid stays inside the tube, so it never touches the mechanics.
  - Self-priming.
  - Doses precisely.
  - No siphoning when stopped, because the rollers seal the tube.
- **Lift/suction:** about 200 mm lift is ≈ 0.02 bar, far below typical pump pressure.
  Suction height is ~0.1 m against the specified 0.5 m. Self-priming is typical of the type
  but not guaranteed for this model, so test it.
- **Soft start:** ramp PWM over a few hundred ms to limit the 3 A inrush on the supply and
  on the motor driver.
- At ~100–150 ml/min a 150–300 ml watering portion takes 1–3 min.

## Air pump (tank aeration, board connector M1)

- **Selected (owner, 2026-11-08):** lenpestia 5 V USB mini aquarium air pump, black,
  Amazon [B093GPS7JF](https://www.amazon.de/dp/B093GPS7JF) (10.99 EUR). This is the pump
  that was 3D-scanned (silicone sleeve with a hanging eyelet).
  - Product page (checked 2026-11-08): 1 W, up to 210 l/h, USB cable 136 cm, 150 g,
    comes with an air stone and a silicone tube. No check valve included.
  - Earlier candidate: B0FXB5BMTT (with 1.15 m tubing and air stone).
  - Measured (3D model `cad/reference/air_pump_body.step`): cylinder Ø 30 × 65, air hose
    outer Ø 4.7 at the bottom, cable at the top.
  - Alternatives: B093GPMT1Z, B0B82JX6Z4.
- Cut off the USB plug and wire red/black to M1.
- **No check valve** (owner decision, 2026-11-08): the air pump hangs at z ≈ 227–292 mm,
  far above the max water level (z ≈ 85 mm), so water cannot run back into it.
- Pump leads are soldered straight to the board's M1/M2 outputs (no JST plugs).
- Mount the pump **outside** the closed housing, because a diaphragm pump needs fresh air.
  In V1 it hangs by its silicone eyelet in the open-bottom air pump bay next to the
  electronics housing (vibration decoupling, see `docs/hardware.md`).
- Time-controlled operation (duty cycle), not continuous. The PSU is not a limit here,
  but the time control keeps noise and wear low.

## Drive

- The ESP-DO board's H-bridge outputs M1/M2 replace the separate MOSFET + flyback diode
  of the legacy PCB. Driver is most likely an AT8833 (DRV8833 type, 1.5 A RMS / 2 A peak,
  overcurrent trip 2–3.3 A, VM from the 5 V jack input), see [esp-do-board.md](esp-do-board.md).
  The PWM soft start keeps the 3 A inrush below the trip level.

---
Maintenance: update with measured flow rate, inrush current and pump dimensions.
