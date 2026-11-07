# Research: Water Pump and Air Pump

> When to read: before writing pump control code or sizing tubing, power supply or housing.

Status: legacy repo (2026-09-14/15), condensed 2026-11-07.

## Watering pump: peristaltic, 5 V

- **Selected:** CONQUERALL DC 5 V micro peristaltic pump, Amazon
  [B0DHVMZ27Y](https://www.amazon.de/dp/B0DHVMZ27Y) (11.99 EUR, 2-pack B0DJ78W43W).
  - Nominal 5 V, no-load 0.4 A, **inrush 3 A**.
  - Flow ≤ 150 ml/min, silicone tube 3 × 5 mm, height 42 mm.
  - Reversible by swapping polarity.
  - ⚠ Diameter not documented. Measure before designing the housing.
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

## Air pump (tank aeration, motor output M2)

- **Selected:** mini USB aquarium air pump with air stone, Amazon
  [B0FXB5BMTT](https://www.amazon.de/dp/B0FXB5BMTT) (8.48 EUR).
  - 5 V, ~1 W (0.2 A), < 35 dB.
  - Comes with 1.15 m tubing and an air stone.
  - Alternatives: B093GPMT1Z, B0B82JX6Z4.
- Cut off the USB plug and wire red/black to M2.
- Fit a **check valve** in the air line.
- Mount the pump **outside** the closed housing, because a diaphragm pump needs fresh air.
- Time-controlled operation (duty cycle), not continuous. The PSU is not a limit here,
  but the time control keeps noise and wear low.

## Drive

- The ESP-DO board's H-bridge outputs M1/M2 replace the separate MOSFET + flyback diode
  of the legacy PCB. See [esp-do-board.md](esp-do-board.md) for the open verification
  points (driver current, supply rail).

---
Maintenance: update with measured flow rate, inrush current and pump dimensions.
