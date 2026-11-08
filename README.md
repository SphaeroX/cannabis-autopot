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
