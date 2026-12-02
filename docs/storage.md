# Part B: Saving to the USB stick

Technical documentation of the USB part (branch `saving_to_USB`). The general project description is in the [README](../README.md).

## What works

- The board works as USB host: it detects a USB stick and mounts its FAT file system (tested on the board with a 115 GB SanDisk stick, FAT32).
- `Storage_Append()` writes one sample per call into the file of its day. A new day automatically gets a new file.
- A line that was cut off (stick pulled out while writing) is closed with a line break before the next sample, so only that one line is lost.
- A full stick is detected and reported.

Not yet implemented: `Storage_ListDays()` and `Storage_LoadDay()` (reading the days back), and keeping samples in RAM while no stick is attached. Until then a sample without a usable stick is lost and counted as "missed".

## Modules

| File | Content |
|---|---|
| `Storage.c/h` | Stick handling: USB events, mounting, states, error counting. The interface for the other parts. |
| `LuxFile.c/h` | Writing the day files on any mounted FILEIO drive (independent of USB, so it can be tested with a RAM disk). |
| `LuxCsv.c/h` | The file format: file names, line format, validity checks. Pure functions without hardware access. |
| `config/` | Configuration of the Microchip USB host and file system libraries. |
| `lib/` | Microchip libraries, unchanged (see "Third-party code"). |

States of `Storage.c`:

```
NO_STICK --stick detected--> mount --ok--> READY
                                   \--fail--> ERROR
READY --stick full, or 3 failed writes in a row--> ERROR
READY / ERROR --stick removed--> NO_STICK
```

A failed mount is not retried while the same stick stays plugged in; remove the stick to try again.

Rules for the main loop: call `Storage_Init()` once after `INIT_CLOCK()`, and `Storage_Tasks()` in every pass of the main loop. File operations block until the USB transfer is done.

## File format

One file per day in the root directory of the stick, named `YYYYMMDD.CSV` (e.g. `20261130.CSV`):

```
sep=,
time,lux
00:00,000312
00:01,000315
```

- `sep=,` tells Excel (also with German settings) that the comma separates the columns.
- One line per minute, lux value with exactly 6 digits. Every data line is 14 bytes long including CR LF.
- Programs that read the files must skip every line that does not match `HH:MM,NNNNNN`.
- The stick must be formatted as FAT32 or FAT16 (not exFAT) with an MBR partition table.

## Building and flashing (Windows)

- MPLAB X v6.35, compiler XC-DSC v3.31.01, device pack PIC24F-GA-GB_DFP 1.11.479.
- Linker heap 2048 bytes (the USB host stack uses `malloc()`), include directories `config`, `lib/mla_usb/inc`, `lib/mla_fileio/inc`.

| Script | Purpose |
|---|---|
| `tools/build.ps1` | Clean build from the command line. `-FastClock` builds the fast test variant. |
| `tools/flash.ps1` | Programs the board and reads the chip back to verify every byte (MPLAB X once reported success without programming). |
| `tools/run_tests.ps1` | Builds the unit tests in `tests/` and runs them in the MPLAB simulator. No board needed. |
| `tools/check_csv.py` | Checks the day files on a stick: `python tools/check_csv.py D:\` |

Run the scripts with `powershell -ExecutionPolicy Bypass -File tools\<script>.ps1`.

## Testing

### Unit tests (simulator)

`tools/run_tests.ps1` runs:

- `tests/test_luxcsv.c`: file names, line format, date and value checks (28 checks).
- `tests/test_luxfile.c`: the complete write path with the real FILEIO library on an 11 KB FAT12 RAM disk. Covers new file with header, appending, repair of a cut-off line, day change, empty existing file, data still there after remounting, and a full drive (33 checks).

Each test is also run once with a deliberately failing check, to make sure the runner really detects failures.

### On the board

1. Build and flash: `tools\build.ps1`, then `tools\flash.ps1`.
2. Plug in a FAT32 stick. The display shows `USB: READY FAT32`, the LED turns green, and `Saved` counts up once per minute.
3. Remove the stick, wait two minutes, plug it in again: `Miss` shows the minutes without stick.
4. Check the files on a PC: `python tools/check_csv.py D:\` and open a file in Excel.

Fast test of a whole day: build with `tools\build.ps1 -FastClock`. The clock stub then runs 60 times faster (one minute per second), so a day takes 24 minutes and the next day starts a new file. The title row of the display shows `LUX LOGGER FAST CLOCK`. Build without `-FastClock` afterwards.

### Status screen (UI stub)

| Row | Content |
|---|---|
| 2 | `USB: NO STICK`, `USB: READY FAT32` or `USB: ERROR` |
| 3 | Last error, e.g. `ERR STICK FULL 23`. The number is a `FILEIO_ERROR_TYPE` value from `lib/mla_fileio/inc/fileio.h` (e.g. 5 = unsupported file system, 23 = drive full). |
| 4 | `Saved` = samples written, `Miss` = samples not written |
| 5 | File of the last written sample |
| 6, 7 | Current lux value (potentiometer) and time of the clock stub |

## Hardware resources

| Resource | Used by |
|---|---|
| USB module, USB interrupt (priority 6) | `Storage.c` / `lib/mla_usb` |
| Heap (2048 bytes) | USB host stack |
| Timer4 + Timer5 | clock stub (`Clock.c`), free again once part A replaces it |

## Third-party code

| Folder | Source | Licence |
|---|---|---|
| `lib/mla_usb` | [MicrochipTech/mla_usb](https://github.com/MicrochipTech/mla_usb), commit `d28cc13` (MLA v2018_11_26), only the host and mass storage files | Apache 2.0 |
| `lib/mla_fileio` | [MicrochipTech/mla_fileio](https://github.com/MicrochipTech/mla_fileio), commit `6c88d3e`, 8.3 file names only | Apache 2.0 |
| `Font5x7.c/h` | [mkdmc/pic24-secret-key](https://github.com/mkdmc/pic24-secret-key), commit `4c1e3df` | GPL-3.0 |

## Known limitations of the libraries

- `USBHostMSDSCSIWriteProtectState()` always reports "not protected". A write-protected stick therefore shows up as a failed write (`ERR FILE FILEIO`), not as a separate error.
- `FILEIO_Initialize()` returns `true` (1), although its header comment says `FILEIO_RESULT_SUCCESS` (0).
- Compiler warning in `usb_host.c` (`_USB_FindNextToken`): the check for a suspended bus can never be true. This does not affect the logger, because it never suspends the bus.
