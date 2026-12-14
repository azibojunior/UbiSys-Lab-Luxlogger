# Part B: Saving to the USB stick

Technical documentation of the USB part (branch `saving_to_USB`). The general project description is in the [README](../README.md).

## What works

- The board works as USB host: it detects a USB stick and mounts its FAT file system.
- `Storage_Append()` takes one sample per minute. It is written into the file of its day; a new day automatically gets a new file.
- Samples taken while no stick is attached wait in RAM (up to 4 hours) and are written, oldest first, as soon as a stick is back. Only when the stick stays away longer is the oldest sample dropped for every new one.
- A line that was cut off (stick pulled out while writing) is closed with a line break before the next sample, so only that one line is lost. The sample itself is written again.
- A write that reached the stick but was reported as failed (stick pulled out at the end of the write) is not written a second time: before appending, the board checks whether the file already ends with exactly this line.
- A full stick is detected and reported. Its days can still be read.
- `Storage_ListDays()` finds the days that have a file on the stick.
- `Storage_ReadDay()` reads one day sample by sample, `Storage_LoadDay()` reads it into an array.

Tested on the board (115 GB SanDisk stick, FAT32): mounting, writing the day files, listing and reading the days, and a first run with the RAM buffer (fast clock, 151 minutes, none missing). That run had one minute twice in the file, written twice after a write that was reported as failed; the check described above was added because of it. Tested in the simulator only so far: buffer full, failing writes and reads, a full stick. See "Testing" for the board tests.

## Interface for the other parts (`Storage.h`)

```c
void         Storage_Init(void);                    // once, after INIT_CLOCK() and Clock_Init()
void         Storage_Tasks(void);                   // in EVERY pass of the main loop
StorageState Storage_GetState(void);                // NO_STICK, READY, ERROR
void         Storage_GetInfo(StorageInfo *info);    // details for a status display

bool    Storage_Append(const LuxSample *s);         // take one sample for the stick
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

- `Storage_Append()` returns at once; it never waits for the stick. It returns `true` if the sample was taken (with or without a stick) and `false` only for an invalid sample (impossible date, time or value).
- `Storage_Tasks()` does the writing: at most one mount or one sample per call, so a single call never blocks for long. After a time without a stick the waiting samples follow one per pass of the main loop.
- `StorageInfo` for a status display: `samplesSaved` = written to the stick, `samplesWaiting` = in RAM, not yet on the stick, `samplesMissed` = lost (invalid, or dropped because the RAM buffer was full). The counters start at 0 at power-up and count modulo 65536.
- `Storage_ListDays()` returns the dates sorted ascending. If the stick has more days than `max`, the newest `max` days are returned.
- The samples of a day arrive in the order of the file, normally ascending time. A minute can be reported twice (after a reset in that minute, with another value). `Storage_LoadDay()` keeps the later value.
- Minutes without a sample: not reported by `Storage_ReadDay()`, `LUX_NONE` in the array of `Storage_LoadDay()`.
- Only what is on the stick is read: samples still waiting in RAM are not included.
- A day without a file is not an error of the stick: the functions return `false` and the state stays as it is. A day that cannot be read (bad sector) also returns `false`; `lastError` then says `STORAGE_ERR_FILE`.
- Reading works whenever a stick is mounted, also in the state `ERROR` after a failed write (e.g. stick full). Reading blocks until it is done (see "Speed").
- Samples in RAM are lost at a reset or power-off.
- No Storage function may be called from an interrupt.

## Samples without a stick (RAM buffer)

Every sample first goes into a queue in RAM (`LuxQueue.c`) and leaves it only when it is in the file on the stick. This one path covers the normal case (the sample is written in the next pass of the main loop) and every time without a usable stick.

| Situation | What happens |
|---|---|
| No stick | Samples wait. `Wait` on the status screen counts up. |
| Stick plugged in | Mount, then one waiting sample per pass of the main loop, oldest first, each into the file of its own day. |
| Stick pulled out while catching up | The samples not yet written keep waiting for the next stick (also a different one). |
| More than 240 samples waiting (4 hours) | The oldest waiting sample is dropped for every new one and counted in `samplesMissed`. The newest 4 hours are kept. |
| A write fails | The sample stays in front of the queue. The next attempt is made when the next sample arrives (normally one minute later). Retrying at once would use up all attempts within milliseconds for a single short USB problem. |
| 3 failed writes in a row | State `ERROR`, the LED turns red. Samples keep waiting; remove the stick to try again (or plug in another one). |
| Stick full | State `ERROR` at once, message `ERR STICK FULL`. Its days can still be read. |
| Reset or power-off | The waiting samples are lost (they are only in RAM). |

The size is `STORAGE_BUFFER_SAMPLES` in `Storage.h`: 240 samples of 8 bytes = 1920 bytes of RAM. It can be changed if the integrated program needs the RAM for something else.

Why the queue is in RAM and not in the internal flash memory of the PIC24: flash wears out with every erase, needs erasing in whole pages, and would keep the samples across a reset only together with a clock that also survives the reset, which the board does not have.

## Modules

| File | Content |
|---|---|
| `Storage.c/h` | Stick handling: USB events, mounting, states, error handling, writing the waiting samples. The interface for the other parts. |
| `LuxQueue.c/h` | The samples waiting in RAM, oldest first (ring buffer). Pure data structure without hardware access. |
| `LuxFile.c/h` | Writing and reading the day files on any mounted FILEIO drive (independent of USB, so it can be tested with a RAM disk). |
| `LuxCsv.c/h` | The file format: file names, line format, validity checks, parsing. Pure functions without hardware access. |
| `config/` | Configuration of the Microchip USB host and file system libraries. |
| `lib/` | Microchip libraries, unchanged (see "Third-party code"). |

States of `Storage.c`:

```
NO_STICK --stick detected--> mount --ok--> READY
                                   \--fail--> ERROR
READY --stick full, or 3 failed writes in a row--> ERROR
READY / ERROR --stick removed--> NO_STICK
```

A failed mount is not retried while the same stick stays plugged in; remove the stick to try again. Failed reads never change the state: a bad sector in an old day file must not stop the logging, and a stick that is really broken fails its writes as well.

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

Measured in the MPLAB simulator at 16 million instructions per second, without the time of the USB transfers:

| Operation | Computing time | Sector transfers |
|---|---|---|
| Write one sample (open the day file, append one line, close it) | about 4.6 ms | a few reads and writes |
| Read a complete day (1440 lines, 20177 bytes) with `Storage_ReadDay()` or `Storage_LoadDay()` | about 0.14 s | 41 reads (one per 512 bytes, plus the directory) |

The USB transfers come on top and can only be measured on the board: the status screen of the UI stub shows the longest write on the current stick (`Write`), the days screen the load time of a day (`Load`).

Catching up after a time without a stick: one sample per pass of the main loop, i.e. about 10 ms of loop delay plus one write per sample.

## RAM and stack

| | Bytes |
|---|---|
| Data memory of this branch (MPLAB "data memory used", includes the heap) | 5562 of 16384 (34 %) |
| of which the RAM buffer (`STORAGE_BUFFER_SAMPLES` = 240) | 1920 |
| of which the heap for the USB stack | 2048 |
| Integration branch (all three parts) before / with these changes, test build | 4912 / 6848 (41 %) |
| Stack needed by the storage functions (simulator, including FILEIO) | about 600 |

The rest of the RAM is stack (the linker option "use largest stack" gives it everything that is left).

## Building and flashing (Windows)

- MPLAB X v6.35, compiler XC-DSC v3.31.01, device pack PIC24F-GA-GB_DFP 1.11.479.
- Linker heap 2048 bytes (the USB host stack uses `malloc()`), include directories `config`, `lib/mla_usb/inc`, `lib/mla_fileio/inc`.

| Script | Purpose |
|---|---|
| `tools/build.ps1` | Clean build from the command line. `-FastClock` builds the fast test variant. |
| `tools/flash.ps1` | Programs the board and reads the chip back to verify every byte (MPLAB X once reported success without programming). |
| `tools/run_tests.ps1` | Builds the unit tests in `tests/` and runs them in the MPLAB simulator. No board needed. `-Only test_storage` runs a single test. |
| `tools/check_csv.py` | Checks the day files written by the logger: `python tools/check_csv.py D:\` |
| `tools/make_test_files.py` | Writes day files with known content for testing the reading and prints what the board must show: `python tools/make_test_files.py D:\` |

Run the PowerShell scripts with `powershell -ExecutionPolicy Bypass -File tools\<script>.ps1`.

## Testing

### Unit tests (simulator)

`tools/run_tests.ps1` runs 327 checks in about 7 minutes:

- `tests/test_luxcsv.c` (75 checks): file names, line format, date and value checks, parsing of lines and file names including everything that must be rejected.
- `tests/test_luxfile.c` (100 checks): writing and reading with the real FILEIO library on an 11 KB FAT12 RAM disk (`tests/RamDisk.c`). Writing: new file with header, appending, repair of a cut-off line, the same line not written twice, day change, empty existing file, data still there after remounting, full drive. Reading: list of days (sorting, files that are not day files, more days than room), a file with every kind of broken line, a file over several clusters, a file that ends exactly at a sector boundary, a day without a file.
- `tests/test_luxday.c` (15 checks): a complete day of 1440 lines from a generated read-only drive, every value compared, with the computing time.
- `tests/test_luxqueue.c` (41 checks): the RAM buffer against a simple model, with many wrap-arounds, overflow and the capacity used on the board.
- `tests/test_storage.c` (96 checks): `Storage.c` unchanged, with the USB host stack replaced by a fake stick on the RAM disk that the test plugs in and pulls out. Samples without a stick, catching up in order, stick pulled out while catching up, buffer full, day change, failing writes (retry, `ERROR` after 3), a write that reached the stick but was reported as failed (the case found on the board), full stick, failing reads (state stays `READY`, error reported), unformatted stick (no endless mount attempts). Also measures the write time and the stack.

Each test is also run once with a deliberately failing check, to make sure the runner really detects failures. In addition, typical mistakes were built into `Storage.c` and `LuxQueue.c` on purpose (retry at once, removing a sample before it is written, trusting the misleading FILEIO error codes, dropping the newest instead of the oldest sample, ...): the tests detected every one of them.

### On the board

Before a test, delete the old day files of the logger (`2026*.CSV`) from the stick: the clock stub starts at 1 January 2026 after every power-up, so a new run would append to the files of the last run. The test files of January 2025 can stay.

Writing:

1. Build and flash: `tools\build.ps1`, then `tools\flash.ps1`.
2. Plug in a FAT32 stick. The display shows `USB: READY FAT32`, the LED turns green, and `Saved` counts up once per minute.
3. Check the files on a PC: `python tools/check_csv.py D:\` and open a file in Excel.

Fast test: build with `tools\build.ps1 -FastClock`. The clock stub then runs 60 times faster (one minute per second), so a day takes 24 minutes and the next day starts a new file. The title row of the display shows `FAST x60`. Build without `-FastClock` afterwards.

Stick out and in again (fast test):

1. With the stick plugged in, note `Saved`. Pull the stick out for about 30 seconds: `USB: NO STICK`, `Wait` counts up once per second, `Miss` stays 0.
2. Plug it in again: within a few seconds `Wait` goes back to 0 and `Saved` has caught up. Note `Write` (the longest write on this stick in ms).
3. Repeat a few times, also with a second stick if there is one.
4. Check the stick on the PC: `check_csv.py` must report `missing in between: 0` for every day (with two sticks: the minutes are split between them).

Buffer full (fast test): pull the stick out for more than 4 minutes (240 simulated minutes). `Wait` stops at 240 and `Miss` counts up. After plugging in again, the file has a gap of exactly `Miss` minutes before the last 240.

Long test (fast test): leave the board running with the stick for 2 hours 48 minutes (7 simulated days). `check_csv.py` must report 7 complete days `20260101.CSV` to `20260107.CSV` with 1440 samples each and `missing in between: 0`.

Reading:

1. On the PC: `python tools/make_test_files.py D:\` writes test days of January 2025 to the stick and prints what the board must show for each.
2. Plug the stick into the board and touch the CENTER pad: the days screen shows the newest day.
3. LEFT and RIGHT go through the days. Compare samples, minimum, maximum and average with the printed list, and note the load time of the complete day (2025-01-01).

### Screens of the UI stub

Status screen:

| Row | Content |
|---|---|
| 0 | `UI STUB   CENTER:days` (fast test: `FAST x60 CENTER:days`). The CENTER pad opens the days screen. |
| 1 | `Wait` = samples waiting in RAM, `Write` = longest write on the current stick in ms (`-` = none yet, `>1s` = more than one second) |
| 2 | `USB: NO STICK`, `USB: READY FAT32` or `USB: ERROR` |
| 3 | Last error, e.g. `ERR STICK FULL 23`. The number is a `FILEIO_ERROR_TYPE` value from `lib/mla_fileio/inc/fileio.h` (e.g. 5 = unsupported file system, 8 = a sector could not be read, 9 = a sector could not be written, 23 = drive full). |
| 4 | `Saved` = samples written, `Miss` = samples lost (invalid, or buffer full) |
| 5 | File of the last written sample |
| 6, 7 | Current lux value (potentiometer) and time of the clock stub |

`Write` is measured from outside `Storage.c`: the stub times every pass of the main loop outside its own drawing, and subtracts the shortest pass without a write from the longest pass with a write. It is reset when a stick is mounted.

Days screen (CENTER pad): the newest 16 days of the stick, one at a time, with number of samples, minimum, maximum, average and the load time. The two bottom rows name the pads: LEFT/RIGHT: other day, UP: read the list again, CENTER: back.

## Hardware resources

| Resource | Used by |
|---|---|
| USB module, USB interrupt (priority 6) | `Storage.c` / `lib/mla_usb` |
| Heap (2048 bytes) | USB host stack |
| RAM buffer (1920 bytes) | `Storage.c` (waiting samples) |
| Timer1 | `delay()` in `main.c` (base project) |
| Timer2 | RGB LED (base project) |
| Timer3 | UI stub (`UI.c`): stopwatch for the load time and the write time |
| Timer4 + Timer5 | clock stub (`Clock.c`), free again once part A replaces it |

`Storage.c` itself uses no timer.

## Handing over to the integration

What the integrated program needs from this part:

1. The files `Storage.c/h`, `LuxQueue.c/h`, `LuxFile.c/h`, `LuxCsv.c/h`, `config/`, `lib/` and `LuxLogger.h`. All `.c` files must be in the MPLAB X project (`LuxQueue.c/h` are new).
2. Project settings: heap 2048 bytes, include directories `config`, `lib/mla_usb/inc`, `lib/mla_fileio/inc`.
3. In `main()`: `Storage_Init()` after `INIT_CLOCK()` and `Clock_Init()`; `Storage_Tasks()` in every pass of the main loop; `Storage_Append()` once per minute with a valid `LuxSample`. The return value of `Storage_Append()` may be ignored.
4. The stubs written for testing are replaced by the other parts: `Clock.c` (part A), `Sensor.c` (part A), `UI.c` (part C). Their interfaces stay.
5. A display of the stick state should use `StorageInfo`: `state`, `lastError`, and if wanted `samplesWaiting` (new), `samplesSaved`, `samplesMissed`.

Expected merge conflicts with the integration branch: `UI.c` (keep the real UI of part C), and the generated project files `nbproject/configurations.xml` and `nbproject/Makefile-default.mk` (keep both file lists, i.e. add `LuxQueue.c` and `LuxQueue.h` to the integration version; MPLAB X regenerates the makefile).

## Third-party code

| Folder | Source | Licence |
|---|---|---|
| `lib/mla_usb` | [MicrochipTech/mla_usb](https://github.com/MicrochipTech/mla_usb), commit `d28cc13` (MLA v2018_11_26), only the host and mass storage files | Apache 2.0 |
| `lib/mla_fileio` | [MicrochipTech/mla_fileio](https://github.com/MicrochipTech/mla_fileio), commit `6c88d3e`, 8.3 file names only | Apache 2.0 |
| `Font5x7.c/h` | [mkdmc/pic24-secret-key](https://github.com/mkdmc/pic24-secret-key), commit `4c1e3df` | GPL-3.0 |

## Known limitations of the libraries

Found while writing and testing; the code works around all of them.

- `USBHostMSDSCSIWriteProtectState()` always reports "not protected". A write-protected stick therefore shows up as a failed write (`ERR FILE FILEIO 9`), not as a separate error.
- `FILEIO_Initialize()` returns `true` (1), although its header comment says `FILEIO_RESULT_SUCCESS` (0).
- `FILEIO_Open()` reports a missing file as `FILEIO_ERROR_DONE` (15), not as `FILEIO_ERROR_FILE_NOT_FOUND`.
- FILEIO hides failed sector transfers behind misleading error codes: a failed read while it searches the directory becomes "file not found" (15), "end of directory" or "directory full" (22), a failed read of the FAT becomes "drive full" (23). Without a workaround, a short USB problem would look like a full stick (and stop the logging at once), and a day that cannot be read would look like a day without data. `Storage.c` therefore watches every sector transfer itself and reports what really happened (8 = read failed, 9 = write failed).
- `FILEIO_Read()` behind the end of a file returns 0 bytes, but sets the error code `FILEIO_ERROR_EOF` (38) only if the file ends exactly at a sector boundary. `LuxFile_ReadDay()` therefore never reads behind the end.
- In one failure case `FILEIO_Read()` returns an error code as if it were a byte count, so the error code is checked after every read as well.
- Compiler warning in `usb_host.c` (`_USB_FindNextToken`): the check for a suspended bus can never be true. This does not affect the logger, because it never suspends the bus.
