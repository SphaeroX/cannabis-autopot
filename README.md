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

Everything you need to build one pot. The links are the parts chosen for this project
(checked on amazon.de on 2026-11-08; prices change). Equivalent parts work if they match the
dimensions in [docs/hardware.md](docs/hardware.md#measured-part-dimensions).
⚠ = not tested in the pot yet.

**Electronics**

| Qty | Part | What to buy | Notes |
|---|---|---|---|
| 1 | Controller | "ESP-DO" ESP32 board, UNO-style with 2 motor outputs ([eBay 166726373546](https://www.ebay.de/itm/166726373546)) | CH340 USB, DC jack 3–6 V |
| 1 | Power supply | Waveshare 5 V / 4 A, DC jack 5.5 × 2.1 mm ([amazon.de B0B81YPZ8K](https://www.amazon.de/dp/B0B81YPZ8K)), ~16 € | short-circuit/over-current protection; any 5 V supply with ≥ 3 A and a 5.5 × 2.1 mm centre-positive plug works (e.g. Mean Well 5 V 4 A at BerryBase); never more than 6 V; check for an EU plug |
| 1 | Watering pump | CONQUERALL 5 V peristaltic pump ([amazon.de B0DHVMZ27Y](https://www.amazon.de/dp/B0DHVMZ27Y)), ~11 € | 0.4 A running, 3 A inrush, ≤ 150 ml/min, tube 3 × 5 mm |
| 1 | Air pump | lenpestia 5 V USB mini aquarium air pump, 1 W, black ([amazon.de B093GPS7JF](https://www.amazon.de/dp/B093GPS7JF)), ~11 € | comes with an air stone and silicone tube; USB plug is cut off; hangs by its silicone eyelet |
| 1 pack | Soil moisture sensor | Aideepen capacitive soil moisture sensor V1.2, 6-pack ([amazon.de B08GCRZVSR](https://www.amazon.de/dp/B08GCRZVSR)), ~9 € | 3.3–5.5 V, output 0–3.0 V, 3-pin 2.54 mm plug; test every sensor on arrival ([why](docs/research/soil-moisture-sensor.md)) |
| 1 | Light sensor | Adafruit ALS-PT19 analog light sensor breakout, ADA2748 ([amazon.de B01GQFV4WK](https://www.amazon.de/dp/B01GQFV4WK)), ~9 € | 2.5–5.5 V, 7.8 × 10.6 mm, fits the 8.1 × 11.2 mm well in the rim band; cheaper clones may have other board sizes |
| 1 pack | Refill button | Gebildet 12 mm stainless momentary push button, pre-wired, 5-pack ([amazon.de B08L49F7DV](https://www.amazon.de/dp/B08L49F7DV)), ~7 € | 12 mm hole, M12 thread, on while pressed; lid hole is Ø 12.2 |
| 1 kit | LEDs + resistors | 5 mm LED and resistor kit, 200 LEDs + 600 resistors 10 Ω–1 MΩ ([amazon.de B07YWX42RJ](https://www.amazon.de/dp/B07YWX42RJ)), ~13 € | use one red and one green 5 mm LED (press-fit in Ø 5.1); about 220 Ω each at 3.3 V, final values in Task 11 |
| 1 pack | Motor plugs ⚠ | JST PH 2.0 2-pin plug + socket with 150 mm 22 AWG leads, 50 sets ([amazon.de B0CBX13ZS2](https://www.amazon.de/dp/B0CBX13ZS2)), ~8 € | for the board's M1/M2 connectors; check the connector pitch on your board first |
| 1 set | Jumper wires | ELEGOO jumper wires 3 × 40 × 20 cm, M-M/F-M/F-F ([amazon.de B01EV70C78](https://www.amazon.de/dp/B01EV70C78)), ~7 € | sensors, button, LEDs; the light sensor needs about 30 cm, so join two |

**Water and air**

| Qty | Part | What to buy | Notes |
|---|---|---|---|
| 1 | Pump tubing | Black silicone tube 3 mm ID × 5 mm OD, 3 m ([amazon.de B0GWM4K6XP](https://www.amazon.de/dp/B0GWM4K6XP)), ~9 € | black keeps light out (less algae in the line); about 0.8 m needed |
| 1 | Check valve | Pawfly aquarium check valve, black, for 4/6 mm air tube ([amazon.de B0CKXKP9W3](https://www.amazon.de/dp/B0CKXKP9W3)), ~4.50 € | stops water from running back into the air pump; fit it close to the tank |
| – | Air tube and air stone | come with the air pump | the air duct takes tubes up to Ø 7 mm |

**Mechanics and growing**

| Qty | Part | What to buy | Notes |
|---|---|---|---|
| 1 pack | Screws | M3 × 8 mm black Torx pan-head self-tapping screws, 20 pieces ([amazon.de B0G69HXVZF](https://www.amazon.de/dp/B0G69HXVZF)), ~5 € | 6 needed: 4 × board, 2 × peristaltic pump; the printed pilot holes are Ø 2.5 mm |
| ~0.8 kg | Filament | PETG, black (all parts ≈ 0.7 kg) | 0.6 mm nozzle, no supports; see [print rules](docs/hardware.md#modelled-parts-tasks-0205) |
| ~0.5 L | Clay pebbles | Expanded clay, grain **4–8 mm** | drainage layer; drain holes are Ø 3 mm |
| ~2.5 L | Substrate | Light potting soil for cannabis | no liquid fertiliser in the tank |

Parts total (without board, filament and soil): about 110 €, most of it for multi-packs
that leave spares. The printed parts are in [`cad/export/`](cad/export) (STL already in
print orientation).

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
