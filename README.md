# UbiSys-Lab-Luxlogger

Group project for the UbiSys Lab: a lux logger on the PIC24F Starter Kit 1.

The logger measures the light once per minute and saves the values on a USB stick, one file per day. With the touch pads you choose a day, and the OLED display of the board shows the light of that day as a bar graph.

This README describes the whole project. Each part describes its details in its own branch (see [Team and responsibilities](#team-and-responsibilities)).

## Contents

- [Team and responsibilities](#team-and-responsibilities)
- [Branches](#branches)
- [Hardware](#hardware)
- [How the parts work together](#how-the-parts-work-together)
- [The light value](#the-light-value)
- [Data on the USB stick](#data-on-the-usb-stick)
- [Getting started](#getting-started)
- [How we work](#how-we-work)
- [Status](#status-20-december-2026)
- [Still to do for the final version](#still-to-do-for-the-final-version)
- [Open team decisions](#open-team-decisions)
- [Base project and licences](#base-project-and-licences)

## Team and responsibilities

| Part | Task | Responsible | Branch | Details |
|---|---|---|---|---|
| A | Logging of the light sensor | Mehmet | `logging_light_sensor` | [README of part A](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/logging_light_sensor/logging_light_sensor/README.md) |
| B | Saving to the USB stick | Lopez | `saving_to_USB` | [README of part B](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/saving_to_USB/README.md), [docs/storage.md](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/saving_to_USB/docs/storage.md) |
| C | Displaying data by selecting days | Azibo | `display_data_by_day` | [README of part C](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/display_data_by_day/display_data_by_day/README.md) |

## Branches

`main` contains only this README so far. The code is on the branches:

| Branch | What is in it | MPLAB X project folder | Compiler |
|---|---|---|---|
| `logging_light_sensor` | Part A on its own: light sensor, lux conversion, RAM log | `logging_light_sensor/` | XC16 v2.10 |
| `saving_to_USB` | Part B on its own: USB host, files on the stick, reading back, simulator tests. Uses simple stand-ins for the sensor, the clock and the screens | root of the repository | XC-DSC v3.31.01 |
| `display_data_by_day` | Part C on its own: the four screens, with six test days instead of the USB stick | `display_data_by_day/` | XC-DSC v3.31.01 |
| `intergration_test` | All three parts in one program, started by Azibo. Notes: [docs/INTEGRATION.md](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/intergration_test/docs/INTEGRATION.md) | root of the repository | XC-DSC v3.31.01 |

## Hardware

- **Board:** Microchip PIC24F Starter Kit 1 (DM240011)
- **Microcontroller:** PIC24FJ256GB106 (16 bit, 256 KB flash, 16 KB RAM, USB on-the-go)
- **On the board:**
  - 128x64 OLED display (SH1101A)
  - 5 capacitive touch pads (up, down, left, right, center)
  - potentiometer and RGB LED
  - USB-A socket for the USB stick (the board works as USB host)
  - on-board debugger (mini-USB, debugger side)
  - TSL250R light sensor, read on the analog input AN0. The potentiometer is on the same input, so turning the knob also changes the value.

## How the parts work together

This is how the program works when all three parts are together (branch `intergration_test`). The RAM queue of part B is not in that branch yet, see [Still to do](#still-to-do-for-the-final-version).

```
TSL250R (AN0) -> Sensor_ReadLux() --+
                                    +-> main loop: once per minute -> LogSampleEveryMinute()
Clock_Now() ------------------------+                                   |
                                                    +-------------------+-------------------+
                                                    v                                       v
                                       Logger_AddEntry() (part A)              Storage_Append() (part B)
                                       RAM log, last 200 values                RAM queue -> USB stick
                                                    |                                       |
                                                    | today                                 | other days:
                                                    v                                       | Storage_ListDays(),
Touch pads ----------------------------------> UI_Update() (part C) <-----------------------+ Storage_ReadDay()
                                                    |
                                                    v
                                             OLED display, RGB LED
```

| Part | Files | What they do |
|---|---|---|
| A: Logging | `lux.c/h`, `logger.c/h`, `Sensor.c/h` | Turn the ADC value of the sensor into lux. Keep the last 200 values in RAM for the graph of today. |
| B: USB stick | `Storage.c/h`, `LuxQueue.c/h` (not yet in `intergration_test`), `LuxFile.c/h`, `LuxCsv.c/h`, `Clock.c/h`, `lib/`, `config/` | Write one line per minute into the file of the day on the stick. Read the list of days and the values of one day back. Keep the values in RAM while no stick is plugged in. `Clock.c` is a simple stand-in clock until the real clock is done. |
| C: Display | `UI.c/h`, `DayData.c/h`, `UIDraw.c/h`, `StackCheck.c/h` | Four screens: live value, graph of today, list of the days on the stick, graph of one day. Turn the 1440 values of a day into 24 bars, one per hour. |
| Connection | `main.c` | Starts all parts and runs the main loop. |

The parts talk to each other only through small interfaces (header files). The shared data types (`Date`, `DateTime`, `LuxSample`) are in `LuxLogger.h`. Change these interfaces only after all three have agreed.

### The screens

| Screen | What it shows | Touch pads |
|---|---|---|
| Live | Date and time, light now, entries in the log, the state of the USB stick | RIGHT: graph of today |
| Graph of today | 24 bars, one per hour, from the log in RAM | LEFT: live, RIGHT: list of days |
| List of days | The days that have a file on the stick. The newest day is chosen first | UP/DOWN: choose a day, RIGHT or CENTER: open it, LEFT: back |
| Graph of one day | 24 bars, one per hour, read from the file on the stick | LEFT: back to the list |

Each bar is the average of the values of that hour. A small dot means that the hour has no values. The RGB LED shows the state of the stick: green = ready, red = error, off = no stick.

## The light value

- The TSL250R gives a voltage that grows with the light. The ADC turns it into a number from 0 to 1023.
- Part A turns this number into lux: voltage = ADC x 3300 / 1023 mV, irradiance = voltage / 137 (responsivity of the sensor from the datasheet), lux = irradiance x 20.2.
- The factor 20.2 was found by comparing the board with a lux meter app on a phone. The values are approximate: in the tests the difference to the phone reached about 56 %. Above about 330 lux the sensor is saturated.
- Once per minute one value is saved: the reading at the start of the new minute. It is not an average over the minute.

Details and the calibration table are in the [README of part A](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/logging_light_sensor/logging_light_sensor/README.md).

## Data on the USB stick

- **Stick format:** FAT32 (FAT16 also works, exFAT does not).
- **One file per day** in the root directory, named after the date: `YYYYMMDD.CSV`, e.g. `20261130.CSV`.
- **One line per minute,** time and lux value with fixed width. The files open directly in Excel:

```
sep=,
time,lux
14:32,000523
14:33,000530
```

- **Without a stick** the measurements wait in RAM for up to 4 hours and are written to the stick in the right order as soon as one is plugged in again (it may be a different stick). So the stick can be pulled out while the logger runs, e.g. to look at the data on a PC. Measurements still waiting in RAM are lost if the board is switched off.
- **The file is opened, written and closed again for every line.** If the power goes off while a line is written, only that line can be cut off, and the logger repairs it the next time it writes to that file.

## Getting started

1. Install the [MPLAB X IDE](https://www.microchip.com/en-us/tools-resources/develop/mplab-x-ide) (we use v6.35) and the compiler of the branch (see [Branches](#branches)): XC-DSC v3.31.01 for `intergration_test`, `saving_to_USB` and `display_data_by_day`, XC16 v2.10 for `logging_light_sensor`.
2. Clone this repository and switch to a branch. For the whole program take `intergration_test`.
3. In MPLAB X: File > Open Project and select the project folder of the branch (see [Branches](#branches)).
4. Connect the board with the mini-USB port on the debugger side. In the project properties select the hardware tool "SKDE PIC24F 1".
5. Build the project and program the board ("Make and Program Device").
6. Plug a FAT32 USB stick into the USB-A socket of the board.

Notes:

- MPLAB X once reported "Programming completed" although the old program was still on the chip. If the board does not show your changes, unplug it once. If that does not help, use `tools/flash.ps1` (on `saving_to_USB` and `intergration_test`), which reads the chip back after programming and compares it with the hex file.
- The starter kit offers no usable breakpoints. Use text on the OLED and the RGB LED for debugging.
- On `saving_to_USB`, `tools/run_tests.ps1` runs the automatic tests of part B in the MPLAB simulator, without a board.
- After power-up the stand-in clock starts at 1 January 2026, 00:00. Delete old files from the stick before a long test, otherwise new values are added to the files of earlier tests.

## How we work

- Every part is developed on its own branch. All parts come together on `intergration_test`.
- Commit small steps with a short message that says what changed.
- A part is merged into `main` with a pull request after it has been tested on the board. `main` should always build.
- Build output (`build/`, `dist/`) and the computer-specific MPLAB X files (`nbproject/private/`) are not committed.
- This README on `main` describes the whole project. The README of a part branch may describe only that part. When a branch is merged into `main`, keep the README of `main`.

## Status (20 December 2026)

| Part | State |
|---|---|
| A: Logging | The TSL250R is read and converted to approximate lux (factor 20.2, calibrated on 17 December). The value is shown on the OLED. The log keeps the last 200 entries in RAM. On its own branch an entry is still added every 100 passes of the main loop with a simulated time. Still to do: real date and time, checking the calibration again. |
| B: USB stick | Finished on branch `saving_to_USB` (14 December), not merged yet: one CSV file per day, reading the days back for the display, measurements wait in RAM while no stick is plugged in, error handling (full stick, unusable stick, stick pulled out while writing). Writing and reading tested on the board; all cases also with 327 automatic checks in the MPLAB simulator. Not yet tested on the board: pulling the stick out while the logger runs, a full RAM buffer, a long test over several days. |
| C: Display | Four screens on its own branch, with six test days instead of the USB stick (19 December): live value, graph of today, list of days, graph of one day. |
| All together | `intergration_test` puts all three parts into one program: the live screen and the graph of today (3 December). Choosing a day from the stick and seeing its graph is written (14 December) but not yet tested on the board. |

Please update your row when your part changes.

## Still to do for the final version

1. **Bring the newest versions into `intergration_test`.** It still has the state of part B from 8 December (without the RAM buffer of 14 December) and the lux conversion of part A from 5 December (before the calibration, so the values there are not lux yet).
2. **Real date and time** instead of the stand-in clock, which starts at 1 January 2026 after every power-up.
3. **Test the whole program on the board,** including choosing a day from the stick, pulling the stick out while the logger runs and a long test over several days.
4. **Merge into `main`** with a pull request.

## Open team decisions

- **Compiler:** `intergration_test`, part B and part C use XC-DSC v3.31.01, the own project of part A (`logging_light_sensor/`) uses XC16 v2.10. The final project needs one compiler, otherwise MPLAB X rewrites the project file on every switch.
- **Data type of a measurement:** the log of part A uses its own `LogEntry`, parts B and C use `LuxSample` from `LuxLogger.h`. In `intergration_test`, `main.c` fills both from the same value. Keep both or use one type.
- **Setting the date and time:** part A plans the real clock (RTCC of the microcontroller), part C plans a screen to set the date and time with the touch pads. Who writes the clock module, and what happens after a power loss?

## Base project and licences

- The project is based on [pic24fStarter](https://github.com/kristofvl/pic24fStarter) by Kristof Van Laerhoven, which provides the drivers for the OLED, the touch pads and the RGB LED. pic24fStarter is licensed under GPL-3.0, and this project keeps that licence.
- The USB part uses the Microchip libraries [mla_usb](https://github.com/MicrochipTech/mla_usb) and [mla_fileio](https://github.com/MicrochipTech/mla_fileio) (Apache 2.0), unchanged in `lib/`.
- The 5x7 pixel font comes from [pic24-secret-key](https://github.com/mkdmc/pic24-secret-key) (GPL-3.0).
