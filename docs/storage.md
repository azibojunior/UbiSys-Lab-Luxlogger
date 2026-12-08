# Part B: Saving to the USB stick

Technical documentation of the USB part (branch `saving_to_USB`). The general project description is in the [README](../README.md).

## What works

- The board works as USB host: it detects a USB stick and mounts its FAT file system (tested on the board with a 115 GB SanDisk stick, FAT32).
- `Storage_Append()` writes one sample per call into the file of its day. A new day automatically gets a new file.
- A line that was cut off (stick pulled out while writing) is closed with a line break before the next sample, so only that one line is lost.
- A full stick is detected and reported. Its days can still be read.
- `Storage_ListDays()` finds the days that have a file on the stick.
- `Storage_ReadDay()` reads one day sample by sample, `Storage_LoadDay()` reads it into an array.

Listing and reading the days were tested on the board with the test files of `tools/make_test_files.py`, in addition to the unit tests in the simulator.

Not yet implemented: keeping samples in RAM while no stick is attached. Until then a sample without a usable stick is lost and counted as "missed".

## Interface for the other parts (`Storage.h`)

```c
void         Storage_Init(void);                    // once, after INIT_CLOCK()
void         Storage_Tasks(void);                   // in EVERY pass of the main loop
StorageState Storage_GetState(void);                // NO_STICK, READY, ERROR
void         Storage_GetInfo(StorageInfo *info);    // details for a status display

bool    Storage_Append(const LuxSample *s);         // save one sample
uint8_t Storage_ListDays(Date *days, uint8_t max);  // days on the stick, oldest first
bool    Storage_ReadDay(Date d, StorageSampleHandler handler, void *context, uint16_t *samples);
bool    Storage_LoadDay(Date d, uint16_t lux[MINUTES_PER_DAY]);
```

Reading a day without a buffer for 1440 values: `Storage_ReadDay()` calls a function of the caller for every sample. Example that builds 24 hourly sums:

```c
typedef struct { uint32_t sum[24]; uint8_t count[24]; } HourSums;

static void AddSample(uint8_t hour, uint8_t minute, uint16_t lux, void *context)
{
    HourSums *sums = (HourSums *)context;
    (void)minute;
    sums->sum[hour] += lux;
    sums->count[hour]++;
}

HourSums sums = { { 0 }, { 0 } };
uint16_t samples;
if (Storage_ReadDay(day, AddSample, &sums, &samples)) {
    // sums.sum[h] / sums.count[h] is the average of hour h
}
```

Details that matter for the caller:

- `Storage_ListDays()` returns the dates sorted ascending. If the stick has more days than `max`, the newest `max` days are returned.
- The samples of a day arrive in the order of the file, normally ascending time. A minute can be reported twice (after a reset in that minute). `Storage_LoadDay()` keeps the later value.
- Minutes without a sample: not reported by `Storage_ReadDay()`, `LUX_NONE` in the array of `Storage_LoadDay()`.
- A day without a file is not an error of the stick: the functions return `false` and the state stays as it is.
- Reading works whenever a stick is mounted, also in the state `ERROR` after a failed write (e.g. stick full).
- All file functions block until they are done. Appending takes milliseconds; for reading a full day see "Speed".

## Modules

| File | Content |
|---|---|
| `Storage.c/h` | Stick handling: USB events, mounting, states, error counting. The interface for the other parts. |
| `LuxFile.c/h` | Writing and reading the day files on any mounted FILEIO drive (independent of USB, so it can be tested with a RAM disk). |
| `LuxCsv.c/h` | The file format: file names, line format, validity checks, parsing. Pure functions without hardware access. |
| `config/` | Configuration of the Microchip USB host and file system libraries. |
| `lib/` | Microchip libraries, unchanged (see "Third-party code"). |

States of `Storage.c`:

```
NO_STICK --stick detected--> mount --ok--> READY
                                   \--fail--> ERROR
READY --stick full, or 3 failed file operations in a row--> ERROR
READY / ERROR --stick removed--> NO_STICK
```

A failed mount is not retried while the same stick stays plugged in; remove the stick to try again.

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
- Programs that read the files must skip every line that is not exactly `HH:MM,NNNNNN` with a valid time. The fixed width is what makes a cut-off number recognisable: `14:32,0005` is not read as 5.
- A value above 65534 is read as 65534. A line ending with LF only and a last line without line break are accepted.
- Files that are empty, not named `YYYYMMDD.CSV` or named after an impossible date (`20261340.CSV`) are not listed as days.
- The stick must be formatted as FAT32 or FAT16 (not exFAT) with an MBR partition table.
- A file saved again by Excel no longer has this format (Excel changes separators and numbers) and is not readable for the board. Copy the file before editing it.

## Speed

Measured in the MPLAB simulator for a complete day (1440 lines, 20177 bytes), at 16 million instructions per second:

- about 0.14 s of computing time for the file system and the parsing, for `Storage_ReadDay()` and `Storage_LoadDay()` alike,
- 41 sector reads from the drive (one per 512 bytes of the file, plus the directory).

The time of the USB transfers comes on top and can only be measured on the board: the days screen of the UI stub shows the total load time in milliseconds.

## Building and flashing (Windows)

- MPLAB X v6.35, compiler XC-DSC v3.31.01, device pack PIC24F-GA-GB_DFP 1.11.479.
- Linker heap 2048 bytes (the USB host stack uses `malloc()`), include directories `config`, `lib/mla_usb/inc`, `lib/mla_fileio/inc`.

| Script | Purpose |
|---|---|
| `tools/build.ps1` | Clean build from the command line. `-FastClock` builds the fast test variant. |
| `tools/flash.ps1` | Programs the board and reads the chip back to verify every byte (MPLAB X once reported success without programming). |
| `tools/run_tests.ps1` | Builds the unit tests in `tests/` and runs them in the MPLAB simulator. No board needed. `-Only test_luxfile` runs a single test. |
| `tools/check_csv.py` | Checks the day files written by the logger: `python tools/check_csv.py D:\` |
| `tools/make_test_files.py` | Writes day files with known content for testing the reading and prints what the board must show: `python tools/make_test_files.py D:\` |

Run the PowerShell scripts with `powershell -ExecutionPolicy Bypass -File tools\<script>.ps1`.

## Testing

### Unit tests (simulator)

`tools/run_tests.ps1` runs (about 3 minutes):

- `tests/test_luxcsv.c` (75 checks): file names, line format, date and value checks, parsing of lines and file names including everything that must be rejected.
- `tests/test_luxfile.c` (83 checks): writing and reading with the real FILEIO library on an 11 KB FAT12 RAM disk. Writing: new file with header, appending, repair of a cut-off line, day change, empty existing file, data still there after remounting, full drive. Reading: list of days (sorting, files that are not day files, more days than room), a file with every kind of broken line, a file over several clusters, a file that ends exactly at a sector boundary, a day without a file.
- `tests/test_luxday.c` (15 checks): a complete day of 1440 lines from a generated read-only drive, every value compared, with the computing time.

Each test is also run once with a deliberately failing check, to make sure the runner really detects failures.

### On the board

Writing:

1. Build and flash: `tools\build.ps1`, then `tools\flash.ps1`.
2. Plug in a FAT32 stick. The display shows `USB: READY FAT32`, the LED turns green, and `Saved` counts up once per minute.
3. Remove the stick, wait two minutes, plug it in again: `Miss` shows the minutes without stick.
4. Check the files on a PC: `python tools/check_csv.py D:\` and open a file in Excel.

Fast test of a whole day: build with `tools\build.ps1 -FastClock`. The clock stub then runs 60 times faster (one minute per second), so a day takes 24 minutes and the next day starts a new file. The title row of the display shows `LUX LOGGER FAST CLOCK`. Build without `-FastClock` afterwards.

Reading:

1. On the PC: `python tools/make_test_files.py D:\` writes test days of January 2025 to the stick and prints what the board must show for each.
2. Plug the stick into the board and touch the CENTER pad: the days screen shows the newest day.
3. LEFT and RIGHT go through the days. Compare samples, minimum, maximum and average with the printed list, and note the load time of the complete day (2025-01-01).

### Screens of the UI stub

Status screen:

| Row | Content |
|---|---|
| 2 | `USB: NO STICK`, `USB: READY FAT32` or `USB: ERROR` |
| 3 | Last error, e.g. `ERR STICK FULL 23`. The number is a `FILEIO_ERROR_TYPE` value from `lib/mla_fileio/inc/fileio.h` (e.g. 5 = unsupported file system, 23 = drive full). |
| 4 | `Saved` = samples written, `Miss` = samples not written |
| 5 | File of the last written sample |
| 6, 7 | Current lux value (potentiometer) and time of the clock stub |

Days screen (CENTER pad): the newest 16 days of the stick, one at a time, with number of samples, minimum, maximum, average and the load time. The two bottom rows name the pads: LEFT/RIGHT: other day, UP: read the list again, CENTER: back.

## Hardware resources

| Resource | Used by |
|---|---|
| USB module, USB interrupt (priority 6) | `Storage.c` / `lib/mla_usb` |
| Heap (2048 bytes) | USB host stack |
| Timer4 + Timer5 | clock stub (`Clock.c`), free again once part A replaces it |
| Timer3 | UI stub (`UI.c`): stopwatch for the load time on the days screen |

## Third-party code

| Folder | Source | Licence |
|---|---|---|
| `lib/mla_usb` | [MicrochipTech/mla_usb](https://github.com/MicrochipTech/mla_usb), commit `d28cc13` (MLA v2018_11_26), only the host and mass storage files | Apache 2.0 |
| `lib/mla_fileio` | [MicrochipTech/mla_fileio](https://github.com/MicrochipTech/mla_fileio), commit `6c88d3e`, 8.3 file names only | Apache 2.0 |
| `Font5x7.c/h` | [mkdmc/pic24-secret-key](https://github.com/mkdmc/pic24-secret-key), commit `4c1e3df` | GPL-3.0 |

## Known limitations of the libraries

Found while writing and testing; the code works around all of them.

- `USBHostMSDSCSIWriteProtectState()` always reports "not protected". A write-protected stick therefore shows up as a failed write (`ERR FILE FILEIO`), not as a separate error.
- `FILEIO_Initialize()` returns `true` (1), although its header comment says `FILEIO_RESULT_SUCCESS` (0).
- `FILEIO_Open()` reports a missing file as `FILEIO_ERROR_DONE` (15), not as `FILEIO_ERROR_FILE_NOT_FOUND`.
- `FILEIO_Read()` behind the end of a file returns 0 bytes, but sets the error code `FILEIO_ERROR_EOF` (38) only if the file ends exactly at a sector boundary. `LuxFile_ReadDay()` therefore never reads behind the end.
- In one failure case `FILEIO_Read()` returns an error code as if it were a byte count, so the error code is checked after every read as well.
- Compiler warning in `usb_host.c` (`_USB_FindNextToken`): the check for a suspended bus can never be true. This does not affect the logger, because it never suspends the bus.
