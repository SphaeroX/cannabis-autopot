# Research: Capacitive Soil Moisture Sensor

> When to read: before writing sensor, calibration or empty-tank detection logic.

Status: 2026-09-10 (legacy repo), translated and condensed 2026-11-07.

## Choice

**Capacitive Soil Moisture Sensor v1.2 with LDO, analog output, powered from 3.3 V.**

**Selected (owner, 2026-11-08):** Aideepen capacitive soil moisture sensor V1.2, 6-pack,
Amazon [B08GCRZVSR](https://www.amazon.de/dp/B08GCRZVSR) (8.99 EUR). Product page: built-in
voltage regulator, 3.3–5.5 V supply, output 0–3.0 V, 3-pin 2.54 mm ("PH2.54-3P") plug.
⚠ The IC fitting (TLC555 vs NE555) is not stated; check every sensor on arrival as
described below.

- Capacitive sensing means no bare metal in the soil, so no corrosion. A resistive fork
  corrodes within weeks in fertilised soil.
- "v2.0" boards are not an upgrade. Higher oscillator frequency with an unchanged low-pass
  filter makes them noisy and quick to saturate ([miltschek.de][miltschek], [mikrocontroller.net][mcnet]).
- **Clone lottery.** Some boards have an NE555 that needs ≥ 4.5 V, some lack the LDO, and
  some output > 3.3 V when fed 5 V. Test every sensor on arrival: in air the ADC should
  read ≈ 2100–2600, in water ≈ 1000–1500. Buy a multi-pack.
- Reference part with a datasheet: DFRobot SEN0193 ([wiki][dfrobot]).

## Signal behaviour (drives the control logic)

- **Inverted:** dry = high voltage/ADC, wet = low. Raw values are ≈ 2.9 V dry and ≈ 1.0 V
  in water.
  - Water when ADC > threshold.
  - "Water arrived" means the ADC fell.
- Use calibrated millivolts (ESP-IDF `adc_cali_*`) rather than raw counts. Use ADC1 only
  and 12 dB attenuation.
- Power the sensor from a GPIO only while measuring. Allow 10–20 ms to settle, then take
  10–20 samples, use the median and optionally a moving average.
- **Plausibility:** a value stuck below ~100 mV or above ~2900 mV means the sensor is
  unplugged or broken. That is its own fault state and blocks the pump.

## Calibration

1. Dry point: sensor in air, average of 20 samples.
2. Wet point: in the **real substrate**, fully watered and drained for 30 min. A water glass
   alone gives a value that is too wet.
3. Threshold ≈ midpoint, hysteresis ±100–150 counts.
4. Recalibrate after repotting and after a few weeks. Absolute values differ per sensor,
   board and substrate, so never copy them from tutorials.

## Limits in soil

- **Salts read as "wet".** Rising salt makes the sensor report more moisture than there is
  ([MDPI Sensors 2024][mdpi24]). With runoff returning to the tank, salts accumulate.
  Change the tank water every ~2 weeks and never put liquid fertiliser in the tank.
- Readings depend on the substrate and on how the sensor was inserted. An air gap reads
  as "dry" ([MDPI Sensors 2025, TU Wien][mdpi25]).
- No temperature compensation. Expect a few percent of drift between day and night.
- **Spot measurement.** With top-drip the top layer dries first, so placing the sensor too
  shallow causes permanent pumping. Put the electrode centre at about half the soil depth,
  near the wall and outside the drip ring.
- The wet front needs **10–20 min** to reach the sensor after top-drip. Evaluate the
  empty-tank check only after that delay.

## Sources

[miltschek]: https://miltschek.de/article_2022-06-26_Soil+Moisture+Sensors.html
[mcnet]: https://www.mikrocontroller.net/topic/554842
[dfrobot]: https://wiki.dfrobot.com/sen0193/
[mdpi24]: https://www.mdpi.com/1424-8220/24/19/6323
[mdpi25]: https://www.mdpi.com/1424-8220/25/5/1461

---
Maintenance: add measured calibration values and sensor batch observations here.
