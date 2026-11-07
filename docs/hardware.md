# Hardware, Wiring and Geometry

> When to read: before assigning pins, touching power/pump drive code, or changing CAD dimensions.

## Bill of materials (V1)

| Part | Choice | Details |
|---|---|---|
| Controller | "ESP-DO" ESP32 UNO-format board | [research/esp-do-board.md](research/esp-do-board.md) |
| Power | 5 V DC power supply, **≥ 3 A**, on the barrel jack ⚠ check plug size | No battery in V1 |
| Watering pump | CONQUERALL 5 V peristaltic, on **M1** | [research/pumps.md](research/pumps.md) |
| Air pump | 5 V USB aquarium pump + air stone + check valve, on **M2** | outside the housing |
| Soil moisture | Capacitive v1.2 with LDO, 3.3 V, analog | [research/soil-moisture-sensor.md](research/soil-moisture-sensor.md) |
| Light sensor | Analog phototransistor module (e.g. ALS-PT19) on a cable | placed where the grow light hits |
| Refill button | Momentary push button in the housing wall | acknowledges "tank refilled" |
| LEDs | Red = tank empty (blinking), green = status | visible from outside |

No step-up converter is needed. The board takes 3–6 V and both pumps are 5 V types.
A battery is out of scope for V1. If added later, use an external charger/power-path
module that feeds the 5 V input.

## Pin assignment

**Open decision.** It is fixed once the board has been checked (⚠ items in
[research/esp-do-board.md](research/esp-do-board.md)). The rules that already apply:

- Analog inputs (moisture, light) only on **ADC1: GPIO32–39**.
- Sensors are powered from a GPIO only during the measurement.
- Pumps use the M1/M2 driver pins selected by the DIP switch (GPIO 2/4/13/27).
- **Never pull GPIO12 high at boot** (it sets the flash voltage). Avoid other strapping
  pins (0, 2, 5, 15) for inputs that may be driven at reset.
- Record the final mapping in this file **and** in one firmware header. The header is the
  single place in code.

## Geometry baseline (CAD in SolidCraft, printed on a Sovol SV08, 350 × 350 × 345 mm)

The legacy proportions are scaled by **k ≈ 1.164** to reach ~3 L soil. Wall thicknesses,
grid and collar do not scale. These are **start values**. The SolidCraft design is
authoritative once it exists; update this table when it changes.

| Element | Legacy | New start value |
|---|---|---|
| Outer shell Ø / wall | 140 / 3 mm | **163 / 3 mm** |
| Water tank (bottom) | Ø 134 inner, chamber 82 mm, max water 71 mm = 1.0 L | Ø 157 inner, chamber 95 mm, max water 83 mm ≈ **1.6 L** |
| Filter grid / tank lid | 4 mm | 4 mm |
| Air gap (pot feet) | 30 mm | 35 mm (mandatory: pot never stands in water) |
| Soil container | Ø 127 inner × 150 mm = 1.9 L | Ø 149 inner × 175 mm ≈ **3.05 L** |
| Clay-pebble drainage | 25 mm | 29 mm (≈ 0.5 L), substrate ≈ 2.5 L |
| Collar / ring rest | 12 mm | 12 mm |
| Total height | 278 mm | **≈ 321 mm** |
| Drip ring | Ø ≤ 105 mm, 8–12 holes pointing down/inward | Ø ≤ 122 mm, holes never toward the wall |
| Sensor | electrode centre 75 mm deep, r ≈ 55 mm | ≈ 88 mm deep, r ≈ 64 mm, outside the ring |

Features carried over from the legacy design, each needing a redesign check in CAD:
- 45° fill spout with a vented cap (the vent is mandatory, otherwise the pump fights a vacuum)
- LST anchor holes in the collar
- Cable and hose channels with drip loops
- Light-sensor clip at the rim
- Housing hole for the button and a window for the LEDs

**Electronics housing:** the legacy side bulge (60 × 40 mm) was sized for a custom PCB and
**cannot hold the ESP-DO board** (≈ 69 × 53 mm plus plugged jumper wires). The housing for
the board is an open CAD decision. It must sit fully above the water level, keep the PCB
antenna clear of the wet substrate, and provide USB-C/DC-jack access.

---
Maintenance: update immediately when pins, parts or CAD dimensions change.
