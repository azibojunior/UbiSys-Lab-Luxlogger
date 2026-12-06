# Integration branch

All three parts in one program on our board. Started by Azibo in December 2026
from Lopez's team project (branch saving_to_USB, commit of 2 December: one CSV
file per day). The code of Mehmet and Lopez is taken from GitHub, as it is on
their branches.

## What is in it

| Part | Files | Where it comes from |
|---|---|---|
| Logging of the light sensor (Mehmet) | `logger.c/h`, `lux.c/h`, `Sensor.c` | branch logging_light_sensor, unchanged: `logger.c/h` (29 Nov, 200 entries) and `lux.c/h` (5 Dec). `Sensor.c` converts the ADC value with his `AdcToLux()` |
| Saving to the USB stick (Lopez) | `Storage.c/h`, `LuxCsv.c/h`, `LuxFile.c/h`, `Clock.c/h`, `lib/`, `config/` | branch saving_to_USB (2 Dec), unchanged. `Clock.c` is still Lopez's stub clock: after power-up it starts at 1 January 2026, 00:00 |
| Display data by selecting days (Azibo) | `UI.c`, `DayData.c/h`, `UIDraw.c/h`, `StackCheck.c/h` | the screens: live values and today's graph |
| Connection of the parts | `main.c` | Lopez's `main.c` with three additions: `Stack_Paint()`, `Logger_Init()` and `Logger_AddEntry()` |

How the data flows: the light sensor is read in every pass of the main loop.
`Sensor_ReadLux()` turns the ADC value into lux with Mehmet's `AdcToLux()`.
Whenever a new minute starts, Lopez's `LogSampleEveryMinute()` in `main.c`
takes one value, puts it into Mehmet's log (`Logger_AddEntry()`) and passes it
to `Storage_Append()`, which writes one line into the file of the day on the
stick (`YYYYMMDD.CSV`). The screens read the log and the state of the stick.

## The light value

Mehmet's `lux.c`: `lux = (ADC - ADC_DARK) * LUX_MUL / LUX_DIV`. `ADC_DARK` = 3
is the reading of the sensor (TSL250R) in the dark; at `ADC_SAT` = 690 and
above the sensor is at its ceiling, so the real light can be brighter than
shown. `LUX_MUL` and `LUX_DIV` are still 1 and 1 until his calibration against
a lux meter: for now the values are the ADC value minus 3, not real lux yet.

## Commits

| Commit | What | Date |
|---|---|---|
| 1 | all three parts in one program: live screen and today's graph | 3 Dec |
| 2 | Mehmet's lux conversion in `Sensor.c`; these notes completed | 6 Dec |

## RAM after each commit

From the memory report of Clean and Build. The PIC24FJ256GB106 has 16,384
bytes of RAM for global variables, heap and stack.

| Commit | Data memory used | Heap | Stack (max) | Stack free on the board | Notes |
|---|---:|---:|---:|---:|---|
| Lopez's project alone (start) | 3,536 | 2048 | 12,848 | - | 22 % used, 3 Dec |
| 1 all three parts: live screen and today's graph |  | 2048 |  |  |  |
| 2 Mehmet's lux conversion |  | 2048 |  |  |  |

Data memory used is "Data Used" on the MPLAB X Dashboard after Clean and Build.
It already includes the 2048-byte heap of the USB code. Stack (max) is "Free":
the linker gives the stack all the RAM that is left.

For comparison: a first test build on 3 Dec with the 1440-entry log from


