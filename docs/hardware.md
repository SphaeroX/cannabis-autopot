# Hardware, Wiring and Geometry

> When to read: before assigning pins, touching power/pump drive code, or changing CAD dimensions.

## Bill of materials (V1)

| Part | Choice | Details |
|---|---|---|
| Controller | "ESP-DO" ESP32 UNO-format board | [research/esp-do-board.md](research/esp-do-board.md) |
| Power | 5 V DC power supply, **≥ 3 A**, plug **5.5 × 2.1 mm** (centre positive) on the barrel jack | No battery in V1, never > 6 V |
| Watering pump | CONQUERALL 5 V peristaltic ([B0DHVMZ27Y](https://www.amazon.de/dp/B0DHVMZ27Y)), on board connector **M2** (GPIO27) | [research/pumps.md](research/pumps.md) |
| Air pump | 5 V USB mini aquarium pump ([B093GPS7JF](https://www.amazon.de/dp/B093GPS7JF)) + air stone (no check valve), on board connector **M1** (GPIO4) | hangs from the removable `air_pump_cap` in the air pump bay next to the housing |
| Soil moisture | Capacitive v1.2 with LDO, 3.3 V, analog: Aideepen ([B08GCRZVSR](https://www.amazon.de/dp/B08GCRZVSR)) | [research/soil-moisture-sensor.md](research/soil-moisture-sensor.md) |
| Light sensor | Analog phototransistor breakout ALS-PT19 (Adafruit 2748 type) on a 3-wire cable | placed where the grow light hits; not bought yet |
| Refill button | Momentary push button, 12 mm panel mount (assumed standard part) | acknowledges "tank refilled"; the board's reset button cannot do this |
| Status LED | the board's own blue LED **L13** (GPIO13), seen through a window in the housing lid | no extra part; one LED, the state is shown by blink patterns (decided 2026-11-08) |

The full shopping list with quantities is in the [README](../README.md#shopping-list-v1).

No step-up converter is needed. The board takes 3–6 V and both pumps are 5 V types.
A battery is out of scope for V1. If added later, use an external charger/power-path
module that feeds the 5 V input.

## Pin assignment

Provisional mapping (Task 06). The firmware header is `firmware/src/board_pins.h`.
⚠ = from the related board's schematic, not yet confirmed on our board.

| Function | GPIO | Notes |
|---|---|---|
| Watering pump, connector M2, IN1 (forward) | 27 | DIP 1 **ON** |
| (M2 IN2, reverse) | 13 | DIP 2 **OFF**: not connected to the driver; GPIO13 is the blue onboard LED **L13** (blink test 2026-11-08), driven LOW |
| Air pump, connector M1, IN1 (forward) | 4 | DIP 3 **ON** |
| (M1 IN2, reverse) | 2 | DIP 4 **OFF**: not connected; GPIO2 (strapping pin) stays unused |
| Status LED (onboard L13) | 13 | the same GPIO13 as above; free for the LED because DIP 2 is OFF |
| Refill button | 16 | provisional (Task 11): to GND, internal pull-up; part not bought yet |
| Moisture sensor AOUT | 32 | provisional (header A4, ADC1); final in Task 23 |
| Moisture sensor supply | 26 | provisional: switched sensor VCC, on only while measuring; final in Task 23 |
| Light sensor OUT | 33 | provisional (header A5, ADC1); final in Task 23 |
| Light sensor supply | 25 | provisional: switched sensor VIN, on only while measuring; final in Task 23 |

The step-by-step cable guide (which wire goes where) is [wiring.md](wiring.md).
The sensor pins are not in `board_pins.h` yet; Task 23 adds them there.

**DIP switch setting (required): 1 and 3 ON, 2 and 4 OFF.** Both pumps only run forward,
so each uses only its IN1 input. Why (Task 06): GPIO13 has a pull-up after reset and goes
high during boot (the blue LED flashes) before the firmware runs; with DIP 2 ON this would
drive M2 backwards for a fraction of a second. With DIP 2/4 OFF the open IN2 inputs are
held LOW by the driver's internal 150 kΩ pull-downs (DRV8833 datasheet; assumed for the
AT8833). A short forward twitch via IN1 at boot is accepted by the owner and checked with
the real pump in Task 24.

At boot `app_main` first drives GPIO27, GPIO4 and GPIO13 LOW (pumps off, LED off). Measured
in Task 06 (USB power only): 0 V on the motor outputs while running.

The rules that apply to every assignment:

- Analog inputs (moisture, light) only on **ADC1: GPIO32–39**.
- Sensors are powered from a GPIO only during the measurement.
- Pumps use the driver pins selected by the DIP switches (silkscreen, confirmed in Task 06):
  **connector M2 = GPIO27 (DIP 1, watering pump), connector M1 = GPIO4 (DIP 3, air pump)**,
  forward only. DIP 2 (GPIO13) and DIP 4 (GPIO2) stay OFF.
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
| Moisture sensor (capacitive v1.2) | ≈ 98 × 23 × 1.6 (goes into the soil, only its cable matters for CAD) | 3 wires (VCC, GND, AOUT), 3-pin 2.54 mm plug (Aideepen product page) | Assumed |
| Light sensor (ALS-PT19 breakout) | 7.8 × 10.6, PCB 1.6–3.2 thick | 3 pins (VIN, GND, OUT), 2.5–5.5 V; clip pocket ≈ 12 × 14 × 6 | Assumed ([Adafruit 2748](https://www.adafruit.com/product/2748)) |
| Refill button | 12 mm panel-mount momentary: bore Ø 12.2, wall ≤ 6, ≈ 20 deep behind the wall | 2 wires to a GPIO with pull-up | Assumed |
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
| `tank_shell` | Ø 163 × 104.2, wall 2.0, floor 1.8; grid ledge 3 × 2 at z = 94.8–96.8 with a 2.8 mm 45° chamfer below (no flat overhang); 45° fill spout Ø 24 inner / 1.3 wall, axis at z ≈ 74 on the wall, opening rim lowest point ≈ 96 mm (above max water) | floor on the bed |
| `fill_cap` | push-on cap, bore = spout + 0.2 mm radial, wall 1.3, top 1.2, **vent hole Ø 2.5** | top on the bed |
| `air_gap_ring` | Ø 163 × 38 above the tank rim, wall 1.3 (5 mm thicker base), lip Ø 158.4 × 4.5 into the tank (0.3 mm radial play); inner ledge at z = 132.2–134.2 with 1.5 mm chamfer carries the pot (pot nests 8 mm); hose notch Ø 12 open to the top at 112.9° (z 112–142) | upside down (top face on the bed) |
| `filter_grid` | disc Ø 158.6 × 2.4, 37 holes Ø 6 (centre + 6/12/18 on circles r ≈ 25/45/65), edge notch Ø 14 at 112.9° for the hoses | flat |
| `soil_pot` | Ø 159.8 × 181.8, wall 1.3, floor 1.8 with 78 drain holes Ø 3 (8/16/24/30 on circles r ≈ 20/38/56/72); 45° foot bevel 1.5 (`PotFootBevel`, matches the ring ledge); collar 12 mm × 2.6 wall with 8 × Ø 4 LST holes, 45° bevel 1.3 under the collar step (`CollarStepBevel`). Both bevels are revolve features since 2026-11-11: the old chamfers had lost their edges, so the pot sat 1.2 mm proud on the ring ledge | floor on the bed |
| `drip_ring` | hollow ring Ø 108 / 92 × 8, walls 1.3 / 1.2, 10 × Ø 1.5 drip holes down, barb Ø 3.6 / 2.0 × 10 up at 115° for the 3 × 5 tube | flat, barb up |
| `rim_band_main`, `rim_band_short` | **rim band** (the common design element): U-profile around the pot rim, top at z = 324.8. Outer wall r 80.2–81.5 and inner wall r 72.7–74.0 (both down to z 310), floor on the rim, hook leg r 75.7–77.0 inside the collar, **cable channel r 74–80.2 × 6 mm** above the rim. Each segment is one solid piece and is lowered onto the rim from above. Main segment runs from the pump pod over 0° and 270° to the housing and carries the **air pump bay** (see below), the **moisture-sensor sleeve** (225°, r 64, pocket 6 × 24 × 35 open at the bottom, sensor top stops at z = 271 → electrode centre 88 mm below the soil surface, assumes a 98 mm sensor ⚠) and the **light-sensor well** (270°, 8.1 × 11.2 × 7.3 deep for the ALS-PT19 breakout); short segment between pump pod and housing | upside down (top on the bed) |
| `electronics_housing` | 62 wide, depth to r 118.1, z 213.3–324.8, **concave back r 80.2 hugging the pot**, rim-band piece on top with cable gate from the channel; board standing with **DC/USB edge down**: DC opening Ø 12 and USB-C 14 × 8 in the bottom wall, plugs reach 21 mm up to the jacks (cables leave hidden at the bottom); 4 standoffs Ø 6 with Ø 2.5 holes on the measured hole pattern; two vent slots in the bottom; rounded bottom edges R 4 | upside down (top on the bed) |
| `housing_lid` | plate 62 × 111.5 × 1.6, rounded bottom corners R 4, 0.8 mm front chamfer, 4 mm push-in lip (0.2 mm play); button Ø 12.2 at y −3, 11 mm above the inner floor, in the plug zone below the board; **L13 light tube**: Ø 6.6 / 4.0 bore, from the lid inner face to 2 mm before the PCB (28 mm long), axis on L13 (y = +7.3, z = 282.3); open, or with a 3 mm clear acrylic rod as a light pipe; also shields the red power LED next to L13 | plate on the bed (tube up) |
| `pump_pod` | 70.6 wide, depth to y 120.5 (`pc_split`), z 245–324.8, **open front and open bottom**, **concave back**, rim-band piece on top. Peristaltic pump turned 90°: motor through a bulkhead (teardrop hole Ø 34, 2 × Ø 2.5 screw holes 43.8 apart) toward the pot, hose block sideways (−X) so one hose leaves up (through the band to the drip ring) and one down. Closed **hose duct** 7 × 13 from the pod bottom down to z 112, side exit toward the ring notch | upside down (top on the bed) |
| `pump_cover` | front 8 mm of the pod (y 120.5–128.5), split off so the pump can go in from the front: front wall with teardrop window Ø 28 for the pump's front cap, rounded front edges R 6, **push-in lips 4 mm deep** (0.2 mm play) on top, on the +X side and a short one (z 281–299) on the −X side, which stays clear of the hoses | front face on the bed |
| `air_pump_cap` | plug-in lid for the open top of the air pump bay: plate Ø 38.6 × 1.2 on the bay rim (1.2 mm above the band top), plug ring Ø 35.6 × 5 deep (0.2 mm play), **hanger post Ø 5** 14.3 mm off the bay axis on the pot side, **pin Ø 3.5** at z 300 pointing away from the pot, Ø 6 knob at its end | plate on the bed (post up; the short horizontal pin prints without supports) |

**Air pump bay** (part of `rim_band_main`, at 210.5° right next to the electronics housing,
0.3 mm gap): vertical tube Ø 36 inner, z 215–324.8, **open at the top** for mounting and open
at the bottom for intake air. The pump (in its silicone sleeve) hangs by the sleeve's eyelet
on the pin of the removable `air_pump_cap` (eyelet hole Ø 5 on the Ø 3.5 pin, loose fit =
vibration decoupling); the elastic eyelet is pushed over the Ø 6 knob outside the bay and
cannot slip off. The pump is then lowered into the bay with the cap. 3 mm free all round the
pump body, no wall contact. The pump cable goes through aligned Ø 6 holes straight into the housing. A round
air-hose tube Ø 10 / 7.4 runs from the bay bottom down to the ring notch at 210.5°.

**Assembly (checked 2026-11-11, every part can be fitted by hand):**

1. Tank, fill cap, filter grid, air gap ring: stacked from above.
2. Soil pot into the ring (the 45° foot bevel seats on the ring ledge).
3. Rim band segments, electronics housing and pump pod: each lowered onto the pot rim from
   above (hook leg inside the collar). The ducts slide down into the ring/grid notches.
4. Peristaltic pump: solder the motor wires first. With `pump_cover` off, thread the suction
   hose down the hose duct, push the pump in from the front (motor through the bulkhead hole)
   and screw both ears to the bulkhead with 2 × M3 × 8 self-tapping screws, screwdriver from
   the front. Route the upper hose to the band gate, then push `pump_cover` on.
5. Air pump: with `air_pump_cap` off, push the cable through the Ø 6 holes into the housing
   and the air hose down the air duct, hang the eyelet on the cap pin, lower the pump into the
   bay and press the cap in.
6. Board on its standoffs from the open housing front, plugs from below, then `housing_lid`.

**Layout around the pot:** fill spout +X, pump pod +Y (hose duct at 112.9°), electronics
housing −X, air pump bay 210.5° (air hose duct, ring + grid notch), moisture sensor 225°,
light sensor 270°. All cables (pump, air pump, light and
moisture sensor) run hidden in the rim band channel into the housing.
Water path: tank → suction hose up through the grid notch and the ring notch → hose duct →
pump → up through the band → drip-ring barb (115°). The air hose runs from the air pump bay through its own tube and the ring/grid notch at
210.5° to the air stone. Reference bodies `ref_peristaltic_pump`, `ref_air_pump` and `ref_board` sit in
the design at their mounted positions (do not export them). The pump model shows its two
hoses as straight 42 mm stubs; they cross the pod side wall in the model only, the real
silicone hoses bend up and down inside the pod.

**Print rules (0.6 mm nozzle, ≈ 0.65 mm line width, 0.3 mm layers):** keep walls at
multiples of the line width and as thin as the job allows. Watertight walls 3 lines
(2.0 mm), everything else 2 lines (1.3 mm). Floors and caps 4–6 layers (1.2–1.8 mm).
**No supports:** flat overhangs are 45° chamfers, horizontal holes larger than ~10 mm are
teardrops (tip upward in print orientation), small horizontal holes (≤ 6 mm) stay round.
Remaining bridges: housing bottom wall (36 mm), rim band floor (6.2 mm). The STL files
are already in print orientation. Material: PETG, black.

Features carried over from the legacy design, each needing a redesign check in CAD:
- 45° fill spout with a vented cap (the vent is mandatory, otherwise the pump fights a vacuum)
- LST anchor holes in the collar
- Cable and hose channels with drip loops
- Light-sensor clip at the rim
- Housing hole for the button and a window for the onboard status LED L13

**Electronics housing (decided in Task 05, reworked 2026-11-08):** a box hooked over the pot
rim at −X with a concave back that follows the pot, joined to the rim band. The board
stands with the DC/USB edge down, so both plugs go in from below and disappear in the
housing. ⚠ The PCB antenna is now at the bottom edge (z ≈ 235–247), about 10 mm from the
wet substrate behind the pot wall; check Wi-Fi reception in Task 14/25 and move the board
up or add a spacer if it is weak. The refill button sits in the lid below the board, and
the lid has a window in front of the onboard status LED L13.

---
Maintenance: update immediately when pins, parts or CAD dimensions change.
