# Integration branch

All three parts in one program on our board. Started by Azibo in December 2026
from Lopez's team project (branch saving_to_USB, commit of 2 December: one CSV
file per day). The code of Mehmet and Lopez is taken from GitHub, as it is on
the branches today.

## What is in it

| Part | Files | Where it comes from |
|---|---|---|
| Logging of the light sensor (Mehmet) | `logger.c/h`, `Sensor.c` | `logger.c/h`: branch logging_light_sensor (29 Nov), unchanged, 200 entries. `Sensor.c` returns the raw ADC value 0..1023, the value Mehmet's logger test on GitHub logs |
| Saving to the USB stick (Lopez) | `Storage.c/h`, `LuxCsv.c/h`, `LuxFile.c/h`, `Clock.c/h`, `lib/`, `config/` | branch saving_to_USB (2 Dec), unchanged. `Clock.c` is still Lopez's stub clock: after power-up it starts at 1 January 2026, 00:00 |
| Display data by selecting days (Azibo) | `UI.c`, `DayData.c/h`, `UIDraw.c/h`, `StackCheck.c/h`; from commit 2 also `UIScreens.h`, `Screen*.c`, `DaySource.c/h` | the screens |
| Connection of the parts | `main.c` | Lopez's `main.c` with three additions: `Stack_Paint()`, `Logger_Init()` and `Logger_AddEntry()` |

How the data flows: the light sensor is read in every pass of the main loop.
Whenever a new minute starts, Lopez's `LogSampleEveryMinute()` in `main.c`
takes one value, puts it into Mehmet's log (`Logger_AddEntry()`) and passes it
to `Storage_Append()`, which writes one line into the file of the day on the
stick (`YYYYMMDD.CSV`). The screens read the log (days, hours) and the state
of the stick.

## RAM after each commit

From the memory report of Clean and Build. The PIC24FJ256GB106 has 16,384
bytes of RAM for global variables, heap and stack.

| Commit | Data memory used | Heap | Stack (max) | Stack free on the board | Notes |
|---|---:|---:|---:|---:|---|
| Lopez's project alone (start) | 3,536 | 2048 | 12,848 | - | 22 % used, 3 Dec |
| 1 all three parts: live screen and today's graph |  | 2048 |  |  |  |
| 2 menu, day list, hour cursor |  | 2048 |  |  |  |
| 3 set date and time, system info, screen saver |  | 2048 |  |  |  |

Data memory used is "Data Used" on the MPLAB X Dashboard after Clean and Build.
It already includes the 2048-byte heap of the USB code. Stack (max) is "Free":
the linker gives the stack all the RAM that is left.

