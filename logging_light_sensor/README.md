# Part A: Light Sensor Logging

Part of the UbiSys Lab group project **Luxlogger** on the PIC24F Starter Kit 1.

**Responsible:** Mehmet Sezgin

**Branch:** `logging_light_sensor`

## What it does
- Reads the TSL250R light sensor on the board (average of 8 ADC samples)
- Converts the ADC value to approximate lux
- Shows the value and a saturation indicator on the OLED display
- Stores up to 200 entries in RAM (oldest entry is dropped first)
- Currently adds one log entry every 100 main loop cycles with a simulated timestamp (not yet real time)

## Files
| File | Content |
|---|---|
| `main.c` | Main loop, shows the approximate lux value on the OLED, logs every 100 loop cycles |
| `lux.h`, `lux.c` | ADC to lux conversion |
| `logger.h`, `logger.c` | RAM log, interface for parts B and C |

## Lux conversion
1. Voltage (mV) = ADC × 3300 / 1023
2. Irradiance (µW/cm²) = voltage / 137
3. Lux ≈ irradiance × 20.2

The factor 20.2 was chosen by comparison with a phone lux meter app. The upper limit is about 330 lux (sensor saturation). Values are approximate: in tests the difference to the phone reached about 56 %.

## Calibration: where the factor 20.2 comes from
For each measurement: factor = phone lux / irradiance, with irradiance = ADC × 3300 / 1023 / 137.

Example: ADC 316, phone 147 lux: irradiance = 7.44 µW/cm², factor = 147 / 7.44 = 19.8

| Kit (ADC) | Phone (lux) | Factor | Kit lux with 20.2 |
|---|---|---|---|
| 243 | 126 | 22.0 | 116 |
| 75 | 28 | 15.9 | 36 |
| 316 | 147 | 19.8 | 150 |
| 54 | 20 | 15.7 | 26 |
| 141 | 55 | 16.6 | 67 |
| 300 | 124 | 17.6 | 143 |
| 104 | 32 | 13.1 | 49 |
| 304 | 143 | 20.0 | 145 |
| 479 | 146 | 12.9 | 228 |
| 489 | 154 | 13.4 | 233 |

The ADC values in the last five rows were not read directly. They were calculated
back from the lux values that the display showed with factor 20.4.

The factors in the table are between about 13 and 22. All ten points together
would give about 16. The code uses 20.2, because it matches the phone best at
about 120 to 150 lux, which is normal room light. At other light levels or with
other light sources, the difference can be large.

## To-Do
- [x] Read the light sensor
- [x] Convert to lux and show it on the OLED
- [x] RAM log with timestamp (simulated time)
- [ ] Real date and time (RTCC): set it on the board and log exactly once per minute instead of every 100 cycles
- [ ] Integrate with USB storage (part B) and day selection (part C)
- [ ] Check the calibration again
