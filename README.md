# UbiSys-Lab-Luxlogger

Group project for the UbiSys Lab: a lux logger on the PIC24F Starter Kit 1.

The logger measures the light once per minute, saves the values on a USB stick and shows the data of a selected day on the OLED display of the board.

## Team and responsibilities

| Part | Task | Responsible | Branch |
|---|---|---|---|
| A | Logging of the light sensor | Mehmet | `logging_light_sensor` |
| B | Saving to the USB stick | Lopez | `saving_to_USB` |
| C | Displaying data by selecting days | Azibo | `display_data_by_day` |

## Hardware

- **Board:** Microchip PIC24F Starter Kit 1 (DM240011)
- **Microcontroller:** PIC24FJ256GB106 (16 bit, 256 KB flash, 16 KB RAM, USB on-the-go)
- **On the board:**
  - 128x64 OLED display (SH1101A)
  - 5 capacitive touch pads (up, down, left, right, center)
  - potentiometer and RGB LED
  - USB-A socket for the USB stick (the board works as USB host)
  - on-board debugger (mini-USB, debugger side)
- **Light sensor:** not on the board, connected externally (part A)

## How the parts work together

```
Light sensor -> Sensor --+
                         +-> main loop, once per minute -> Storage -> USB stick
Clock -------------------+                                  |
                                                            | list of days, values of one day
Touch pads -> UI <------------------------------------------+
               |
               v
         OLED display, RGB LED
```

- **Part A** reads the light sensor, keeps the date and time, and runs the main loop that creates one measurement per minute.
- **Part B** writes the measurements to the USB stick and reads them back by day.
- **Part C** lets the user choose a day with the touch pads and draws the values of that day on the display.

The parts talk to each other only through small interfaces (header files). The shared data types (`Date`, `DateTime`, `LuxSample`) are in `LuxLogger.h`. Change these interfaces only after all three have agreed.

### Data on the USB stick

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

## Getting started

1. Install the [MPLAB X IDE](https://www.microchip.com/en-us/tools-resources/develop/mplab-x-ide) and a compiler for the PIC24 (XC16 or XC-DSC, see "Open team decisions").
2. Clone this repository and switch to your branch.
3. In MPLAB X: File > Open Project and select the project folder.
4. Connect the board with the mini-USB port on the debugger side. In the project properties select the hardware tool "SKDE PIC24F 1".
5. Build the project and program the board ("Make and Program Device").

Notes:

- MPLAB X once reported "Programming completed" although the old program was still on the chip. If the board does not show your changes, unplug it once. If that does not help, use `tools/flash.ps1` (branch `saving_to_USB`), which reads the chip back after programming and compares it with the hex file.
- The starter kit offers no usable breakpoints. Use text on the OLED and the RGB LED for debugging.

## How we work

- Every part is developed on its own branch.
- Commit small steps with a short message that says what changed.
- A part is merged into `main` with a pull request after it has been tested on the board. `main` should always build.
- Build output (`build/`, `dist/`) and the computer-specific MPLAB X files (`nbproject/private/`) are not committed.

## Status (30 November 2026)

| Part | State |
|---|---|
| A: Logging | Logger module that stores the measurements in RAM, tested with a simulated clock. |
| B: USB stick | Implementation finished on branch `saving_to_USB` (14 December), not merged yet: one CSV file per day, reading the days back for the display, measurements wait in RAM while no stick is plugged in, error handling (full stick, unusable stick, stick pulled out while writing). Writing and reading tested on the board; all cases also with 327 automatic checks in the MPLAB simulator. Details: [docs/storage.md](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/saving_to_USB/docs/storage.md) |
| C: Display | Own MPLAB project for the display part. Converting the 1440 minute values of a day into 24 hourly bars is done; the screens are in progress. |

Each part describes its details in its own branch. Please update your row when your part changes.

## Open team decisions

- **Compiler:** XC16 v2.10 (used by the base project) or XC-DSC v3.31. Everybody should use the same one, otherwise MPLAB X rewrites the project file on every switch.
- **Project structure:** currently every branch has its own copy of the base project. For the final version all parts have to live in one MPLAB X project.
- **Data type of a measurement:** the logger (part A) uses its own `LogEntry`, parts B and C use `LuxSample` from `LuxLogger.h`. We need one common type.
- **Light sensor:** which sensor, and how it is connected to the board.

## Base project and licences

- The project is based on [pic24fStarter](https://github.com/kristofvl/pic24fStarter) by Kristof Van Laerhoven, which provides the drivers for the OLED, the touch pads and the RGB LED. pic24fStarter is licensed under GPL-3.0, and this project keeps that licence.
- The USB part uses the Microchip libraries [mla_usb](https://github.com/MicrochipTech/mla_usb) and [mla_fileio](https://github.com/MicrochipTech/mla_fileio) (Apache 2.0).
- The 5x7 pixel font comes from [pic24-secret-key](https://github.com/mkdmc/pic24-secret-key) (GPL-3.0).
