# Hardware, Wiring and Geometry

> When to read: before assigning pins, touching power/pump drive code, or changing CAD dimensions.

## Bill of materials (V1)

| Part | Choice | Details |
|---|---|---|
| Controller | "ESP-DO" ESP32 UNO-format board | [research/esp-do-board.md](research/esp-do-board.md) |
| Power | 5 V DC power supply, **≥ 3 A**, plug **5.5 × 2.1 mm** (centre positive) on the barrel jack | No battery in V1, never > 6 V |
| Watering pump | CONQUERALL 5 V peristaltic, on **M1** | [research/pumps.md](research/pumps.md) |
| Air pump | 5 V USB aquarium pump + air stone + check valve, on **M2** | outside the housing |
| Soil moisture | Capacitive v1.2 with LDO, 3.3 V, analog | [research/soil-moisture-sensor.md](research/soil-moisture-sensor.md) |
| Light sensor | Analog phototransistor breakout ALS-PT19 (Adafruit 2748 type) on a 3-wire cable | placed where the grow light hits; not bought yet |
| Refill button | Momentary push button, 12 mm panel mount (assumed standard part) | acknowledges "tank refilled"; the board's reset button cannot do this |
| LEDs | 5 mm LEDs, red = tank empty (blinking), green = status | visible from outside; not bought yet |

No step-up converter is needed. The board takes 3–6 V and both pumps are 5 V types.
A battery is out of scope for V1. If added later, use an external charger/power-path
module that feeds the 5 V input.

## Pin assignment

**Open decision.** It is fixed once the board has been checked (⚠ items in
[research/esp-do-board.md](research/esp-do-board.md)). The rules that already apply:

- Analog inputs (moisture, light) only on **ADC1: GPIO32–39**.
- Sensors are powered from a GPIO only during the measurement.
- Pumps use the M1/M2 driver pins selected by the DIP switch: **M1 = GPIO27/13 (watering
  pump), M2 = GPIO4/2 (air pump)** ⚠ taken from the related board's schematic, confirm in
  Task 06.
- **Never pull GPIO12 high at boot** (it sets the flash voltage). Avoid other strapping
  pins (0, 2, 5, 15) for inputs that may be driven at reset.
- Record the final mapping in this file **and** in one firmware header. The header is the
  single place in code.

## Measured part dimensions

Source "Model" = reverse-engineered STEP from the owner's 3D scan in `cad/reference/`
(use these files as clearance bodies in CAD). "Assumed" = typical standard part, not
bought yet: verify when it arrives and update this table. All values in mm.

| Part | Dimensions | Mounting / connections | Source |
|---|---|---|---|
| ESP-DO board | PCB 53.2 × 83.45 × 1.6, parts up to 10.7 above the PCB, DC jack sticks out 1.96 past the back edge | 4 × Ø 3.2 holes (M3), positions and connector layout in [research/esp-do-board.md](research/esp-do-board.md#mechanics-measured-in-the-3d-model); keep ≥ 30 above the PCB for plugged Dupont cables | Model `esp_do_board.step` |
| Peristaltic pump | Pump head Ø 42.4 × 15.3, motor Ø 32 × 17.4 (collar Ø 33.6 × 3.2), rear boss Ø 7.1 × 3; total height 43.5 incl. front cap Ø 26.5; footprint 43.9 (incl. hose block) × 51 (incl. ears) | 2 mounting ears, **Ø 3.1 holes, 43.8 apart**, on the head/motor joint (2.9 thick); two hoses leave the hose block sideways, outer Ø 4.5, 33.6 apart; 2 solder tabs at the motor rear | Model `peristaltic_pump_body.step` |
| Air pump | Cylinder **Ø 30 × 65**, total 120 incl. hanging eyelet (Ø 9.4) | Air hose from the bottom, outer Ø 4.7; cable Ø 3 leaves at the top; mount outside the closed housing | Model `air_pump_body.step` |
| Moisture sensor (capacitive v1.2) | ≈ 98 × 23 × 1.6 (goes into the soil, only its cable matters for CAD) | 3 wires (VCC, GND, AOUT), JST PH 3-pin | Assumed |
| Light sensor (ALS-PT19 breakout) | 7.8 × 10.6, PCB 1.6–3.2 thick | 3 pins (VIN, GND, OUT), 2.5–5.5 V; clip pocket ≈ 12 × 14 × 6 | Assumed ([Adafruit 2748](https://www.adafruit.com/product/2748)) |
| Refill button | 12 mm panel-mount momentary: bore Ø 12.2, wall ≤ 6, ≈ 20 deep behind the wall | 2 wires to a GPIO with pull-up | Assumed |
| LEDs | 5 mm LED; bore Ø 5.1 for a press fit, or Ø 6.5 with a plastic LED holder | 2 wires each, series resistor | Assumed |
| Power plug | Barrel plug 5.5 / 2.1, plug body ≈ Ø 10 × 30 incl. strain relief | Opening in the housing ≥ Ø 12 in front of the board's jack | Assumed (standard plug) |

The board's own button is EN/reset and cannot be read as an input, so the refill button is
a separate 12 mm panel-mount part.

## Geometry baseline (CAD in SolidCraft, printed on a Sovol SV08, 350 × 350 × 345 mm)

The legacy proportions are scaled by **k ≈ 1.164** to reach ~3 L soil. Wall thicknesses,
grid and collar do not scale. These are **start values**. The SolidCraft design is
authoritative once it exists; update this table when it changes.

| Element | Legacy | New start value |
|---|---|---|
| Outer shell Ø / wall | 140 / 3 mm | **163 / 2 mm** tank, 1.3 mm other walls (print rules below) |
| Water tank (bottom) | Ø 134 inner, chamber 82 mm, max water 71 mm = 1.0 L | **Modelled:** Ø 159 inner, floor 1.8 mm, chamber 95 mm, max water 83 mm ≈ **1.65 L**, tank height 104.2 mm |
| Filter grid / tank lid | 4 mm | **2.4 mm** (light/debris lid, carries no load), rests on a 3 mm wide ledge at z = 96.8, clamped by the ring lip |
| Air gap (pot feet) | 30 mm | **35 mm** grid top → pot bottom, made by the separate `air_gap_ring` on the tank rim; pot floor at z = 134.2 |
| Soil container | Ø 127 inner × 150 mm = 1.9 L | **Modelled:** single-wall pot Ø 159.8 outer / 157.2 inner, 180 mm inside → substrate 130 mm ≈ **2.52 L** |
| Clay-pebble drainage | 25 mm | **25 mm ≈ 0.49 L** (total with substrate ≈ 3.0 L), 25 mm free rim on top |
| Collar / ring rest | 12 mm | 12 mm band at the pot rim, wall 2.6, 8 × Ø 4 LST holes; pot nests 8 mm deep in the ring top |
| Total height | 278 mm | **316 mm** (modelled stack) |
| Drip ring | Ø ≤ 105 mm, 8–12 holes pointing down/inward | **Modelled:** hollow ring Ø 108 outer / 92 inner × 8, 10 holes Ø 1.5 straight down on r = 50, barb up at +Y; lies on the soil (z = 291) |
| Sensor | electrode centre 75 mm deep, r ≈ 55 mm | ≈ 88 mm deep, r ≈ 64 mm, outside the ring |

### Modelled parts (Tasks 02–05)

Design file: `cad/autopot.sc` (SolidCraft, all sizes are named parameters). Exports in
`cad/export/`: STEP in assembly position, STL already turned into print orientation.

| Part | Key dimensions | Print orientation |
|---|---|---|
| `tank_shell` | Ø 163 × 104.2, wall 2.0, floor 1.8; grid ledge 3 × 2 at z = 94.8–96.8; 45° fill spout Ø 24 inner / 1.3 wall, axis at z ≈ 74 on the wall, opening rim lowest point ≈ 96 mm (above max water) | floor on the bed |
| `fill_cap` | push-on cap, bore = spout + 0.2 mm radial, wall 1.3, top 1.2, **vent hole Ø 2.5** | top on the bed |
| `air_gap_ring` | Ø 163 × 38 above the tank rim, wall 1.3 (5 mm thicker base), lip Ø 158.4 × 4.5 into the tank (0.3 mm radial play); inner ledge 2 mm at z = 132.2–134.2 carries the pot, pot nests 8 mm; hose hole Ø 11 at +Y (z ≈ 119) for suction + air hose | upside down (top face on the bed) |
| `filter_grid` | disc Ø 158.6 × 2.4, 37 holes Ø 6 (centre + 6/12/18 on circles r ≈ 25/45/65), edge notch Ø 14 at +Y for the hoses | flat |
| `soil_pot` | Ø 159.8 × 181.8, wall 1.3, floor 1.8 with 78 drain holes Ø 3 (8/16/24/30 on circles r ≈ 20/38/56/72); collar 12 mm × 2.6 wall with 8 × Ø 4 LST holes; sensor cable notch 6 × 8 at the rim (−X side) | floor on the bed |
| `drip_ring` | hollow ring Ø 108 / 92 × 8, walls 1.3 / 1.2, 10 × Ø 1.5 drip holes down, barb Ø 3.6 / 2.0 × 10 up for the 3 × 5 tube | flat, barb up |
| `pump_holder` | hooks over the pot rim at +Y (arc leg r 75–77 inside the collar, 0.3 mm play); plate 54 × 60 × 3 at 23 mm from the pot wall with motor hole Ø 34 and 2 × Ø 2.5 holes (M3 self-tapping) 43.8 apart; strut to the pot wall below. Pump: motor through the plate toward the pot, head outside, hose block up | on its side (54 mm tall) |
| `electronics_housing` | box 37.9 × 60 × 109.3 at −X, hooks over the rim (top wall 2.0 = hook arm, arc leg r 75–77), top flush with the rim; board standing, components outward, DC/USB edge up; 4 standoffs Ø 6 × 5 with Ø 2.5 holes on the measured hole pattern; DC opening Ø 12 and USB-C opening 14 × 8 in the top wall; Ø 8 × 7 cable hole in the back wall behind the pot's sensor notch; bottom slot 30 × 10 (cables + vent); peg Ø 4 on the −Y side for the air pump eyelet | upside down (top wall on the bed) |
| `housing_lid` | plate 60 × 109.3 × 1.3 with 4 mm push-in lip (0.2 mm play); button hole Ø 12.2 and two LED holes Ø 5.1 (red −Y, green +Y) in a row 11 mm above the inner floor, below the board | plate on the bed |
| `sensor_holder` | sleeve 8.6 × 26.6 at r = 64, angle 215°, hooks over the rim; pocket 6 × 24 × 35 for the sensor electronics, open at the bottom, sensor top stops at z = 271; cable channel 5 × 10 up through the arm. Electrode centre 88 mm below the soil surface (assumes 98 mm sensor, electrode centre 30 mm above the tip ⚠) | upside down (arm on the bed) |
| `light_sensor_clip` | hooks over the rim at −Y (270°); pocket 11.2 × 8.4 × 3 facing up for the ALS-PT19 breakout, cable slot outward | on its side (16 mm tall) |

**Layout around the pot:** fill spout +X, pump holder and hose path +Y, electronics housing and sensor cable notch −X, moisture sensor 215°, light sensor clip −Y.
Water path: tank → suction hose down through the grid notch → up through the ring hole →
outside the pot to the pump → over the rim to the drip-ring barb. The air hose takes the
same ring hole and grid notch to the air stone. The pump reference body
`ref_peristaltic_pump` sits in the design at its mounted position.

**Print rules (0.6 mm nozzle, ≈ 0.65 mm line width, 0.3 mm layers):** keep walls at
multiples of the line width and as thin as the job allows. Watertight walls 3 lines
(2.0 mm), everything else 2 lines (1.3 mm). Floors and caps 4–6 layers (1.2–1.8 mm).
Material: PETG.

Features carried over from the legacy design, each needing a redesign check in CAD:
- 45° fill spout with a vented cap (the vent is mandatory, otherwise the pump fights a vacuum)
- LST anchor holes in the collar
- Cable and hose channels with drip loops
- Light-sensor clip at the rim
- Housing hole for the button and a window for the LEDs

**Electronics housing (decided in Task 05):** a separate box hooked over the pot rim at −X
(`electronics_housing` + `housing_lid`, see the table above). It sits far above the water
level (bottom at z ≈ 209, max water at z ≈ 85). The board stands with the DC/USB edge up, so
the PCB antenna is the highest part (z ≈ 302–314, above the soil surface at z = 291) and the
plugs enter from the top. The refill button and both LEDs sit in the lid below the board.
The moisture-sensor cable runs through the pot's rim notch straight into the back wall.

---
Maintenance: update immediately when pins, parts or CAD dimensions change.
