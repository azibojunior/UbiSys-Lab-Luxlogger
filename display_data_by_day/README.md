# Display data by selecting days

The logger measures the light once a minute and saves the values on a USB stick.
**My part shows these values on the OLED display of the board:** you choose a
day with the touch pads, and the board draws that day as 24 bars, one bar for
every hour.

## Status

| | |
|---|---|
| **Responsible** | Azibo Junior Balgah |
| **Done** | Four screens: LIVE, GRAPH (today), DAYS (the days on the stick) and DAY (the graph of a chosen day), with the touch pads, the LED and a free-stack meter. |
| **Where it runs** | On this branch on its own, with six test days instead of the USB stick. In [`intergration_test`](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/tree/intergration_test) together with Mehmet's logging and Lopez's USB stick ([integration notes](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/intergration_test/docs/INTEGRATION.md)). |
| **Left** | Board tests, setting the date and time with the touch pads, and more: see [the list below](#what-is-done-and-what-is-left). |

## The screens

RIGHT goes one screen further, LEFT goes back:

**LIVE  ⇄  GRAPH (today)  ⇄  DAYS on the stick  ⇄  DAY (one graph)**

| LIVE (start screen) | GRAPH: today |
|---|---|
| ![LIVE screen](docs/live.png) | ![GRAPH screen](docs/graph.png) |
| **DAYS: the days on the stick** | **DAY: the chosen day** |
| ![DAYS screen](docs/days.png) | ![DAY screen](docs/day.png) |

| Screen | What it shows | Touch pads |
|---|---|---|
| LIVE | date and time, the light now (number and bar), Mehmet's log, the USB stick, the free stack | RIGHT: GRAPH |
| GRAPH | today's light per hour, from Mehmet's log in RAM | LEFT: LIVE, RIGHT: DAYS |
| DAYS | the days that have a file on the stick; the newest is chosen first | UP/DOWN: choose, RIGHT or CENTER: open, LEFT: GRAPH |
| DAY | the chosen day per hour, read from its file on the stick | LEFT: DAYS |

Every bar is the average light of one hour, and the brightest hour gets the
full height. A dot means the hour has no values. The LED shows the USB stick:
green = ready, red = error, off = no stick.

## What is done and what is left

**Done**

- [x] Four screens: LIVE, GRAPH (today), DAYS and DAY
- [x] Touch pads: one touch is one step, RIGHT goes further, LEFT goes back
- [x] A day as 24 hourly averages, added up value by value while the day is read (144 bytes of RAM instead of 2880)
- [x] The light value with Mehmet's calibrated formula; the bar is full at the ceiling of the sensor (330 lux)
- [x] Free-stack meter on LIVE
- [x] My part on its own on this branch, with six test days instead of the USB stick (`StorageStub.c`)
- [x] My part together with Mehmet's and Lopez's parts in `intergration_test`

**Left to do**

- [ ] Test on the board (this branch and `intergration_test`) and put photos of the screens here
- [ ] Set the date and the time with the touch pads (until then the clock starts at 1 January 2026 after every power-up)
- [ ] GRAPH: read today from the stick as well (Mehmet's log keeps only the last 200 minutes)
- [ ] LIVE: show how many values wait in RAM, once Lopez's RAM queue is in `intergration_test`
- [ ] Screen off after 30 seconds without a touch
- [ ] Pull request into `main` after the board tests, together with the team

## How it works

- **Main loop:** `main.c` calls `UI_Update()` in every pass. It reads the touch pads, sets the LED and updates the screen.
- **One touch, one step:** a pad counts as pressed after 3 passes in a row, and only again after 3 passes free (`Pressed()` in `UI.c`).
- **24 bars from 1440 values** (`DayData.c`): for every hour I keep only the sum of its values and how many there are. Lopez's `Storage_ReadDay()` calls my `AddValue()` for every value of the day, so the whole day is never in RAM.
- **Free stack** (`StackCheck.c`): at start-up the unused stack is filled with a pattern; the words that still hold it were never used.

## Files

All in `display_data_by_day/` (my own MPLAB X project).

| My files | What they do |
|---|---|
| `UI.c/h` | the four screens, touch pads, LED (the interface in `UI.h` was agreed in the team) |
| `DayData.c/h` | the 24 hourly averages of a day |
| `UIDraw.c/h` | draws a bar and a dot |
| `StackCheck.c/h` | the free-stack meter |
| `Sensor.c/h` | the light value: Mehmet's formula, rounded to whole lux |
| `StorageStub.c` | six test days instead of the USB stick (only on this branch) |
| `main.c` | Lopez's main loop with my three additions |

The other files are unchanged: Mehmet's `lux` and `logger`, Lopez's `Clock`,
`Storage.h`, `LuxCsv.h` and `LuxLogger.h`, `TextDisplay` and `Font5x7` from our
team project, and the drivers from the professor's
[pic24fStarter](https://github.com/kristofvl/pic24fStarter).
