# cannabis-autopot

A fully 3D-printed, self-watering pot for one small cannabis plant (~3 L soil).

- A peristaltic pump lifts water from the tank below to a drip ring on the soil.
- Runoff drains back into the tank.
- A capacitive sensor decides when to water.
- If the soil does not get wetter after pumping, the tank is empty. The pot then stops
  and sends a Telegram alarm.

![Concept image (AI-generated, legacy V1, not to scale)](docs/img/konzeptbild-v1-ki.jpg)

![Water path (AI-generated, legacy V1, not to scale)](docs/img/funktionsbild-v1-ki.jpg)

*Both images come from the legacy project and are AI-generated, not to scale. They still
show the old side bulge and battery. The authoritative dimensions are in
[docs/hardware.md](docs/hardware.md).*

## Parts of the project

| Part | Tech |
|---|---|
| Controller | "ESP-DO" ESP32 board (UNO format), 5 V power supply, no battery |
| Firmware | ESP-IDF via PlatformIO, C++17 (`firmware/`) |
| App | Flutter for Android + iOS: BLE setup, then local Wi-Fi (`app/`) |
| Housing | SolidCraft CAD, printed on a Sovol SV08 (`cad/`) |
| Docs | `docs/` – start with [project-brief.md](docs/project-brief.md) |

## Shopping list (V1)

Everything you need to build one pot. Links are the parts used in this project; equivalent
parts work if the dimensions in [docs/hardware.md](docs/hardware.md#measured-part-dimensions)
match. ⚠ = not bought or not verified yet.

**Electronics**

| Qty | Part | What to buy | Notes |
|---|---|---|---|
| 1 | Controller | "ESP-DO" ESP32 board, UNO-style with 2 motor outputs ([eBay 166726373546](https://www.ebay.de/itm/166726373546)) | CH340 USB, DC jack 3–6 V |
| 1 | Power supply | 5 V DC, **at least 3 A**, barrel plug **5.5 × 2.1 mm**, centre positive | never more than 6 V |
| 1 | Watering pump | CONQUERALL 5 V peristaltic pump ([amazon.de B0DHVMZ27Y](https://www.amazon.de/dp/B0DHVMZ27Y)) | a 2-pack gives you a spare |
| 1 | Air pump | 5 V USB mini aquarium air pump with silicone sleeve ([amazon.de B093GPS7JF](https://www.amazon.de/dp/B093GPS7JF)) | USB plug is cut off; hangs by its eyelet |
| 1 | Soil moisture sensor | Aideepen capacitive soil moisture sensor v1.2 ([amazon.de B08GCRZVSR](https://www.amazon.de/dp/B08GCRZVSR)) | test every sensor on arrival ([why](docs/research/soil-moisture-sensor.md)) |
| 1 | Light sensor ⚠ | Analog ambient light breakout with **ALS-PT19** (e.g. Adafruit 2748), 2.5–5.5 V, max 7.8 × 10.6 mm | fits the 8.1 × 11.2 mm well in the rim band |
| 1 | Refill button ⚠ | Momentary push button, normally open, **12 mm panel mount** | lid is 1.6 mm thick |
| 1 + 1 | LEDs ⚠ | 5 mm LED **red** and 5 mm LED **green** | press-fit in Ø 5.1 holes |
| 2 | LED resistors ⚠ | 220 Ω, 1/4 W | ~5 mA at 3.3 V; final values in Task 11 |
| 2 | Motor plugs ⚠ | JST PH 2.0, 2-pin, with leads | for the board's M1/M2 connectors |
| 1 set | Jumper wires | Dupont jumper wires (female–female, female–male) + about 1 m of thin 3-core cable | sensors, button, LEDs |

**Water and air**

| Qty | Part | What to buy | Notes |
|---|---|---|---|
| ~0.8 m | Pump tubing ⚠ | Silicone tube **3 mm inner / 5 mm outer** | suction line and line to the drip ring; check what comes with the pump |
| ~0.8 m | Air tubing ⚠ | Standard aquarium air tube, 4 mm inner | often included with the air pump |
| 1 | Check valve ⚠ | Aquarium check valve for 4 mm air tube | stops water from running back into the air pump |
| 1 | Air stone ⚠ | Small aquarium air stone | often included with the air pump |

**Mechanics and growing**

| Qty | Part | What to buy | Notes |
|---|---|---|---|
| 6 | Screws | M3 × 8, self-tapping for plastic | 4 × board, 2 × peristaltic pump |
| ~0.8 kg | Filament | PETG, black (all parts ≈ 0.7 kg) | 0.6 mm nozzle, no supports; see [print rules](docs/hardware.md#modelled-parts-tasks-0205) |
| ~0.5 L | Clay pebbles | Expanded clay, grain **4–8 mm** | drainage layer; drain holes are Ø 3 mm |
| ~2.5 L | Substrate | Light potting soil for cannabis | no liquid fertiliser in the tank |

The printed parts are in [`cad/export/`](cad/export) (STL already in print orientation).

## Getting started (development)

```bash
python -m venv .venv    # Python 3.11–3.14; ESP-IDF 6.1 does not build with 3.15 yet
.venv/Scripts/python.exe -m pip install -r requirements-dev.txt
cp .env.example .env    # optional bench defaults for Wi-Fi/Telegram
cd firmware && ../.venv/Scripts/pio.exe run -e esp32dev -t upload -t monitor
```

## Board setup (ESP-DO)

- **USB driver:** the board uses a CH340 USB-serial chip. On Windows install WCH's
  CH341SER driver; the board then shows up as a COM port ("USB-SERIAL CH340").
- **DIP switches ("Motor conduction selector"): 1 and 3 ON, 2 and 4 OFF.** The pumps only
  run forward; this keeps the boot-time pull-up on GPIO13 away from the motor driver.
- **Connectors:** watering pump on **M2**, air pump on **M1** (as printed on the board).
- Details: [docs/hardware.md](docs/hardware.md#pin-assignment).

The rules for contributors and coding agents are in [AGENTS.md](AGENTS.md).

Successor of [HermieTheTermi/cannabis-autopot](https://github.com/HermieTheTermi/cannabis-autopot),
which used a custom PCB and a battery.
