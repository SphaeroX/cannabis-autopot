# Wiring Guide (ESP-DO board)

> When to read: when you plug or solder cables to the board. The pin rules and the reasons
> behind them are in [hardware.md](hardware.md#pin-assignment); the code mirror is
> `firmware/src/board_pins.h`.

![Wiring overview](img/wiring.svg)

The drawing is logical, not to scale. Find the connectors on the board by their
**silkscreen labels** (M1, M2, A4, 16, …), not by their position in the drawing.

## Status of each connection

| Mark | Meaning |
|---|---|
| ✅ | final, the firmware uses it today |
| 🟡 | provisional: the firmware does not read it yet; it gets fixed in Task 23 (sensors). If Task 23 picks other pins, this file changes with it |

## Before you start

1. **Unplug everything** (USB and the power supply) before plugging or soldering anything.
2. **Set the DIP switch ("Motor conduction selector"): 1 ON, 2 OFF, 3 ON, 4 OFF.** ✅
   With 2 or 4 ON a pump can run backwards for a moment at boot.
3. The 3-pin headers are labelled per pin, usually **G** (GND), **V** (3.3 V) and **S**
   (signal = the GPIO). ⚠ The pin map was read from the silkscreen and is not checked against
   a schematic for this board; if a header differs, go by the label printed next to it.

## Connection table

| # | Part | Part wire | Goes to on the board | GPIO | Status |
|---|---|---|---|---|---|
| 1 | Power supply 5 V / ≥ 3 A | barrel plug 5.5 × 2.1, centre + | **DC jack** | – | ✅ |
| 2 | Watering pump (peristaltic) | red / + | **M2**, first pin (see polarity below) | 27 | ✅ |
| 3 | | black / − | **M2**, second pin | | ✅ |
| 4 | Air pump (USB plug cut off) | red | **M1**, first pin | 4 | ✅ |
| 5 | | black | **M1**, second pin | | ✅ |
| 6 | Refill button | either wire | header **16**, pin **S** | 16 | 🟡 pin used by the firmware, button not bought yet |
| 7 | | other wire | header **16**, pin **G** | | 🟡 |
| 8 | Moisture sensor (3-pin plug) | **AOUT** | header **A4**, pin **S** | 32 (ADC1) | 🟡 |
| 9 | | **VCC** | header **26**, pin **S** (switched supply) | 26 | 🟡 |
| 10 | | **GND** | header **26** or **A4**, pin **G** | | 🟡 |
| 11 | Light sensor ALS-PT19 | **OUT** | header **A5**, pin **S** | 33 (ADC1) | 🟡 |
| 12 | | **VIN** | header **25**, pin **S** (switched supply) | 25 | 🟡 |
| 13 | | **GND** | header **25** or **A5**, pin **G** | | 🟡 |
| – | Status LED | – | onboard LED **L13**, nothing to wire | 13 | ✅ |

### Notes per part

- **Power:** the pumps take their power from the DC jack. USB-C alone runs the ESP32 but
  the motor outputs stay at 0 V (measured in Task 06). Never use a supply above **6 V**.
- **Pumps (M1, M2):** the leads are soldered straight to the connector (or into a PH2.0
  plug); no jumper wires, they cannot carry the 3 A inrush reliably.
  - **Polarity:** which M pin is "+" during forward drive is not confirmed yet ⚠. Wire red to
    the first pin, then check the direction in Task 24 (manual pump test in the app): if the
    peristaltic pump pushes water **towards the tank** instead of to the drip ring, swap its
    two wires. Check that the air pump blows air out of the air stone; swap its wires if it
    does not run.
- **Sensors:** use the female–female jumper wires (moisture sensor plug and ALS-PT19 pins
  are 2.54 mm). The light sensor sits at the rim, about 30 cm from the board: join two
  20 cm jumpers.
  - The sensors are **not** on the 3.3 V pin. Their supply comes from a GPIO (26 / 25) that
    the firmware switches on only while it measures (less corrosion, less power). Both
    sensors draw only a few mA, which a GPIO can supply.
  - Analog outputs **only on ADC1 (GPIO32–39)**: ADC2 does not work while Wi-Fi is on.
- **Refill button:** a plain switch to GND, no polarity. The firmware enables the internal
  pull-up, so no resistor is needed.

## Pins you must not use

| GPIO | Why |
|---|---|
| 12 | Flash-voltage strap: high at boot bricks the boot. Never connect anything that can pull it high |
| 0, 2, 5, 15 | Strapping pins, change the boot mode |
| 13 | Onboard LED L13 (and M2 reverse input, kept off with DIP 2 OFF) |
| 1, 3 | USB serial (flashing and log output) |
| 34–39 | Input only: fine for sensors, cannot switch a sensor supply |

## Check after wiring

1. DIP switch still 1 ON, 2 OFF, 3 ON, 4 OFF.
2. Power on with the DC supply. The blue LED L13 flashes briefly, then follows the firmware's
   blink pattern; the pumps must **not** run.
3. In the app, the dashboard shows moisture and light values once Task 23 is done
   (until then the firmware simulates them).

---
Maintenance: change this file together with `firmware/src/board_pins.h` and the pin table in
[hardware.md](hardware.md#pin-assignment). Replace 🟡 with ✅ when Task 23 fixes the sensor pins.
