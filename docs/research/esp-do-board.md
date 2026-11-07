# Research: "ESP-DO" Controller Board

> When to read: before assigning pins, choosing power supplies or driving the motor outputs.

Status: 2026-11-07. Source: product photos in the eBay listing
[166726373546](https://www.ebay.de/itm/166726373546) (seller "Diy-Arduino", 15.33 EUR).
There is **no datasheet or schematic**. Everything below was read from the silkscreen in
the photos and must be **verified on the real board** (marked ⚠).

## What it is

- ESP32 robot/education board in **Arduino UNO form factor** (≈ 69 × 53 mm ⚠).
- MCU: **classic ESP32** (bare QFN chip with PCB antenna). Not an ESP32-C6.
  - Wi-Fi 2.4 GHz and Bluetooth Classic/BLE.
  - ADC2 is unusable while Wi-Fi is on, so analog inputs must use ADC1.
- USB-C for flashing (USB-UART bridge with RX/TX LEDs), reset button.
- **DC barrel jack labelled "DC 3–6 V"**. Two inductors next to it suggest an onboard
  converter for 5 V/3.3 V ⚠.
- **Two motor outputs M1/M2** (2-pin JST + 6-pin encoder connectors), driven by an
  onboard H-bridge IC ⚠ (type, current rating and supply rail unknown).
  - A 4-way DIP switch ("Motor conduction selector") connects the driver inputs to
    **GPIO 2, 4, 13, 27** ⚠ (which pin drives which channel is still to be confirmed).
- 3-pin headers (GND / 3V3 / signal) for most GPIOs, so sensors plug in directly.

## Pin map read from the silkscreen ⚠

| Header | Pins |
|---|---|
| Analog In (blue) | A0 = GPIO36, A3 = GPIO39, A4 = GPIO32, A5 = GPIO33, A6 = GPIO34, A7 = GPIO35 (all **ADC1**) |
| I²C | SDA = GPIO21, SCL = GPIO22 (plus OLED socket) |
| SPI | MOSI 23, MISO 19, SCK 18, CS 5 |
| Digital (yellow) | 27, 26, 25, 17, 16, 15(?), 14, 13, 12, 4, 0, 2, 3 (RX0), 1 (TX0) |
| Power header | IOREF, RESET, 3.3V, 5V, GND, Vin |

## Consequences for the design

- **Power: a 5 V supply rated ≥ 3 A on the barrel jack.** The board accepts 3–6 V. The
  peristaltic pump is a 5 V type with a 3 A inrush, so no step-up converter is needed.
  ⚠ Verify that the motor driver supply comes from the jack, not from the 3.3 V rail.
- **Pump on M1, air pump on M2.** The H-bridge gives PWM soft-start and switching without
  an extra MOSFET. ⚠ Measure whether the driver survives the 3 A pump inrush. If not, add a
  logic-level MOSFET module on a free GPIO.
- **Analog sensors on GPIO32–39 (ADC1).** GPIO34–39 are input-only, which is ideal for ADCs.
- **Strapping pins:** GPIO0, 2, 12, 15 (and 5) affect boot.
  - **GPIO12 high at boot selects 1.8 V flash and bricks the boot.** Never pull it high externally.
  - The motor selector uses GPIO2. Check that the pump does not twitch during boot.
- **Battery later:** there is no charger on the board. A future battery needs an external
  charger/power-path module feeding the 5 V input.

---
Maintenance: replace every ⚠ with a measured fact as soon as the board has been checked.
