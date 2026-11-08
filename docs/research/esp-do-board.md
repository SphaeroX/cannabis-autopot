# Research: "ESP-DO" Controller Board

> When to read: before assigning pins, choosing power supplies or driving the motor outputs.

Status: 2026-11-08 (Task 01). Sources:
- Product photos in the eBay listing [166726373546](https://www.ebay.de/itm/166726373546)
  (seller "Diy-Arduino", 15.33 EUR). No datasheet from the seller.
- **3D model of the real board**, reverse-engineered by the owner from a 3D scan:
  [`cad/reference/esp_do_board.step`](../../cad/reference/esp_do_board.step). All
  mechanical values below come from this model.
- **Schematic of a closely related board**, NULLLAB "ESP32-UNO"
  ([repo](https://github.com/nulllaborg/esp32-uno), `esp32-uno_sch.pdf`). It has the same
  motor GPIOs (2/4/13/27), the same 4-way selector, PH2.0 motor and GH1.25 encoder
  connectors. It is **not** the identical board: it is 68.6 × 53.4 mm and takes 6–16 V on
  the jack, ours is 83.5 × 53.2 mm and is labelled "DC 3–6 V". Electrical facts taken from
  it stay marked ⚠ until confirmed on our board.

Items still marked ⚠ are unverified. Build on them only with the assumption stated.

## What it is

- ESP32 robot/education board, Arduino-like layout but **longer than UNO** (see below).
- MCU: **classic ESP32** (bare QFN, ~6 × 6 mm in the model, ESP32-D0WD-V3 on the related
  board) with PCB antenna. Wi-Fi 2.4 GHz and Bluetooth Classic/BLE.
  ADC2 is unusable while Wi-Fi is on, so analog inputs must use ADC1.
- USB-C for flashing (CH340-type USB-UART on the related board), reset button (EN).
- **Confirmed on our board (Task 06, first flash 2026-11-08):** ESP32 chip revision v3.1,
  **8 MB Winbond flash** (DIO, 40 MHz), USB-UART **CH340** (USB VID:PID 1A86:7523, needs the
  WCH CH341SER driver on Windows; shows up as COM port "USB-SERIAL CH340"). Auto-reset into
  the bootloader via DTR/RTS works with `pio run -t upload`. A reset via EN (button or RTS)
  is reported as `ESP_RST_POWERON`, as usual on the classic ESP32.
- **DC barrel jack labelled "DC 3–6 V"**, 5.5 × 2.1 mm (standard size, matches the 8.8 mm
  barrel in the model and the related board).
- **Two motor outputs M1/M2** (2-pin + 6-pin encoder connectors) from one dual H-bridge.
- 4-way DIP switch ("Motor conduction selector") connects the driver inputs to
  **GPIO 2, 4, 13, 27**. Switch OFF frees the pins as normal GPIOs.
- 3-pin headers (GND / 3V3 / signal) for most GPIOs.

## Mechanics (measured in the 3D model)

Frame used here and in `docs/hardware.md`: board lying flat, components up, the edge with
DC jack and USB-C at the **back** (top in a plan view). Origin = front-left PCB corner,
x to the right, y towards the DC/USB edge, z up from the PCB top face.
(STEP file frame: x_doc = X + 26.6, y_doc = Z − 0.45, z_doc = 3.63 − Y.)

| Feature | Value |
|---|---|
| PCB outline | **53.2 × 83.45 mm**, 1.6 mm thick, corner radius 2 mm |
| Mounting holes | **4 × Ø 3.2 mm** (M3) at (7.5, 17.3), (35.5, 17.5), (2.2, 69.3), (50.4, 68.3) — not a symmetric pattern |
| Tallest part | DC jack, **10.7 mm** above the PCB |
| Male pin headers | pins end ≈ 8.2 mm above the PCB |
| Underside | flat in the model (solder joints not modelled, allow ≥ 2 mm standoff) |
| DC jack | back edge, centre x = 7.8, barrel Ø 8.8 at z = 6.1, front face 1.96 mm past the PCB edge, body 10.7 mm deep |
| USB-C | back edge, x = 34.7–43.8 (centre 39.3), flush with the PCB edge, z = 0–3.3 |
| PCB notch | back edge, x = 15.2–28.2, 1.9 mm deep |
| ESP32 chip | x = 21.5–27.4, y = 64.0–70.0 |
| Status LED L13 (GPIO13) | centre ≈ (33.9, 37.7), picked by the owner on a drawing (±1–2 mm); between the 3 × 4 header (right edge x ≈ 32.8, from y ≈ 42) and the long 3 × 12 header (from x ≈ 38.4); SMD parts are not in the 3D model |
| PCB antenna ⚠ | most likely between chip and notch (x ≈ 15–28, y ≈ 72–83.5); this area is empty in the model |
| Motor / encoder connectors | front edge: blocks at x = 1.8–16.0 and x = 37.4–51.4 (y = 7–12), smaller plugs at y ≈ 1–6 |

**Plugged cables:** a Dupont housing is ≈ 14 mm long and the wire needs a bend radius of
≈ 10 mm, so keep **≥ 30 mm free above the PCB** wherever cables are plugged into the
headers. JST plugs at the front edge need ≈ 15 mm in front of the board.

## Motor driver (from the related schematic ⚠)

- **IC: AT8833CR**, a DRV8833-compatible dual H-bridge.
  - VM 2.7–10.8 V, 1.5 A RMS / 2 A peak per bridge
    ([TI DRV8833 datasheet](https://www.ti.com/document-viewer/DRV8833/datasheet/detailed_description)).
  - Overcurrent protection trips at **2–3.3 A** (TI values), switches the bridge off and
    retries after ≈ 1.35 ms. Under-voltage lockout below 2.5 V.
  - The related board's documentation rates each channel at 1.2 A continuous.
- **Supply:** VM is fed from **VIN**, the barrel-jack input. With our 5 V supply on the jack
  the motors therefore see ≈ 5 V. Not from the 3.3 V rail. ⚠ Our board's input is labelled
  3–6 V (no 5 V LDO behind the jack), so the jack voltage most likely is the 5 V rail itself.
- **DIP / GPIO mapping, read from our board's silkscreen (owner, 2026-11-08):**

  | Board connector | DIP switch | GPIO | Driver input (from the related schematic ⚠) |
  |---|---|---|---|
  | **M2** | 1 | **GPIO27** | IN1 (+) |
  | **M2** | 2 | **GPIO13** | IN2 (−) |
  | **M1** | 3 | **GPIO4** | IN1 (+) |
  | **M1** | 4 | **GPIO2** | IN2 (−) |

  - The connector labels are the **reverse** of the earlier assumption (which took the
    related board's channel order): GPIO27/13 drive the connector labelled **M2**.
  - GPIO13 also drives the onboard blue LED, silkscreen **L13**, just above the red power
    LED. Confirmed 2026-11-08 with a blink test (GPIO13 blinked L13, GPIO2 did not).
    Observed in Task 06: the LED is off while the
    firmware runs and while reset is held, but **lights up briefly right after reset is
    released**, i.e. GPIO13 goes high during ROM/second-stage boot before `app_main` drives
    it LOW. With DIP 2 ON this reaches the driver's IN2. Resolution: DIP 2 and 4 OFF,
    forward-only drive via IN1 (see `docs/hardware.md`).
  - The encoder ports share these pins, so encoders cannot be used together with the motors.
- **Owner's decision (2026-11-08):** the board's driver is accepted for both pumps;
  no continuity measurement was done. Confirm the mapping during the first firmware run
  (Task 06) and the load behaviour in Task 24. Silkscreen mapping confirmed in Task 06.

## Pin map read from the silkscreen ⚠

| Header | Pins |
|---|---|
| Analog In (blue) | A0 = GPIO36, A3 = GPIO39, A4 = GPIO32, A5 = GPIO33, A6 = GPIO34, A7 = GPIO35 (all **ADC1**) |
| I²C | SDA = GPIO21, SCL = GPIO22 (plus OLED socket) |
| SPI | MOSI 23, MISO 19, SCK 18, CS 5 |
| Digital (yellow) | 27, 26, 25, 17, 16, 15(?), 14, 13, 12, 4, 0, 2, 3 (RX0), 1 (TX0) |
| Power header | IOREF, RESET, 3.3V, 5V, GND, Vin |

## Consequences for the design

- **Power: a 5 V supply rated ≥ 3 A with a 5.5 × 2.1 mm plug on the barrel jack.**
  Never feed more than 6 V (jack label).
- **Watering pump on GPIO27 (connector M2), air pump on GPIO4 (connector M1)**, forward only,
  DIP 1/3 ON and DIP 2/4 OFF. This keeps the boot-time pull-up on GPIO13 and the GPIO2
  strapping pin away from the driver.
- **Inrush:** the pump's 3 A stall/inrush current can reach the driver's overcurrent trip.
  Ramp the PWM over a few hundred ms (soft start); the driver protects itself and retries
  if it trips. Load test in Task 24.
- **Analog sensors on GPIO32–39 (ADC1).** GPIO34–39 are input-only, which is ideal for ADCs.
- **Strapping pins:** GPIO0, 2, 12, 15 (and 5) affect boot.
  - **GPIO12 high at boot selects 1.8 V flash and bricks the boot.** Never pull it high externally.
- **Battery later:** there is no charger on the board. A future battery needs an external
  charger/power-path module feeding the 5 V input.

---
Maintenance: replace every ⚠ with a measured fact as soon as the board has been checked.
