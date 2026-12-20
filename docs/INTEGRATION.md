# Integration branch

All three parts of the lux logger in one program on our board: Mehmet's logging
of the light sensor, Lopez's saving to the USB stick and my display of the data
by selecting days.

## Status

| | |
|---|---|
| **Started by** | Azibo Junior Balgah, from Lopez's project on `saving_to_USB` |
| **Done** | One program with all three parts: the light is logged once a minute, saved on the USB stick and shown on four screens, including the days read back from the stick. |
| **Left** | Board tests, Lopez's RAM queue, a real clock, and more: see [the list below](#what-is-done-and-what-is-left). |
| **More** | [Team README on `main`](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/main/README.md) (the whole project), [README of my part](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/display_data_by_day/display_data_by_day/README.md) (the screens, with pictures) |

## What is done and what is left

**Done**

- [x] Lopez's project as the base: USB host, one CSV file per day on the stick
- [x] Mehmet's log in RAM (the last 200 values) and his calibrated lux formula
- [x] My four screens: LIVE, GRAPH (today), DAYS on the stick and DAY
- [x] Once a minute, one value goes into Mehmet's log and onto the stick (`main.c`)
- [x] Lopez's reading code merged: DAYS lists the days on the stick, DAY shows one of them
- [x] All three parts fit in the RAM: about 30 % of the 16 KB (Data Used after Clean and Build)

**Left to do**

- [ ] Test on the board: the live screen, today's graph and the days on the stick (with Lopez's test files)
- [ ] Bring in Lopez's RAM queue: values wait in RAM while no stick is attached
- [ ] A real clock instead of Lopez's stand-in, which starts at 1 January 2026 after every power-up
- [ ] Team decisions: one compiler for everyone, and 200 or 1440 entries in Mehmet's log
- [ ] Pull request into `main` after the board tests, together with the team

## How it works

- **Main loop** (`main.c`): every pass reads the touch pads and the ADC, lets the USB stack work and updates the screen. When a new minute starts, the light value goes into Mehmet's log (`Logger_AddEntry()`) and to Lopez's `Storage_Append()`, which writes it into the file of the day on the stick (`YYYYMMDD.CSV`).
- **Screens** (`UI.c`): LIVE and GRAPH read Mehmet's log. DAYS asks Lopez's `Storage_ListDays()` which days have a file, and DAY reads one of them with `Storage_ReadDay()`, one value at a time, into 24 hourly sums.
- **Light value** (`Sensor.c`): Mehmet's formula, rounded to whole lux, from 0 to 330 (above that the sensor is saturated).

## Who wrote what

| Part | Files | From |
|---|---|---|
| Logging of the light sensor (Mehmet) | `lux.c/h`, `logger.c/h` | branch `logging_light_sensor`, unchanged |
| Saving to the USB stick (Lopez) | `Storage.c/h`, `LuxFile.c/h`, `LuxCsv.c/h`, `Clock.c/h`, `lib/`, `config/` | branch `saving_to_USB` (without the RAM queue yet), unchanged |
| Display data by selecting days (me) | `UI.c/h`, `DayData.c/h`, `UIDraw.c/h`, `StackCheck.c/h`, `Sensor.c/h` | the same files as on `display_data_by_day` |
| Connection of the parts | `main.c` | Lopez's main loop with my three additions |
