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
python -m venv .venv
.venv/Scripts/python.exe -m pip install -r requirements-dev.txt
cp .env.example .env    # optional bench defaults for Wi-Fi/Telegram
```

The rules for contributors and coding agents are in [AGENTS.md](AGENTS.md).

Successor of [HermieTheTermi/cannabis-autopot](https://github.com/HermieTheTermi/cannabis-autopot),
which used a custom PCB and a battery.
