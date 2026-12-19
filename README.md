# UbiSys-Lab-Luxlogger: saving to the USB stick (part B)

This branch contains part B of the UbiSys Lab lux logger on the PIC24F Starter Kit 1. The board works as a USB host, saves one light value per minute on a USB stick and reads the saved days back for the display.

| | |
|---|---|
| Responsible | Lopez |
| Branch | `saving_to_USB` |
| State | Implementation finished (14 December 2026), not merged yet |
| Tests | 327 automatic checks in the MPLAB simulator; writing and reading tested on the board |
| Whole project and team | [README on main](https://github.com/azibojunior/UbiSys-Lab-Luxlogger/blob/main/README.md) |
| Technical reference | [docs/storage.md](docs/storage.md): interface details, file format rules, speed, RAM, board test plan |

> **Note for merging:** this README describes only this branch. When the branch is merged into `main` or into the integration branch, keep the README of `main`.

## Contents

1. [What part B does](#what-part-b-does)
2. [How it works](#how-it-works)
3. [Files](#files)
4. [Interface for the other parts](#interface-for-the-other-parts)
5. [Data on the stick](#data-on-the-stick)
6. [Design decisions](#design-decisions)
7. [Problems on the way and how they were solved](#problems-on-the-way-and-how-they-were-solved)
8. [Testing](#testing)
9. [Speed and memory](#speed-and-memory)
10. [Building, flashing and running the tests](#building-flashing-and-running-the-tests)
11. [Timeline](#timeline)
12. [Hand-over to the integration](#hand-over-to-the-integration)
13. [Known limitations](#known-limitations)
14. [Next steps](#next-steps)
15. [Third-party code and licences](#third-party-code-and-licences)

## What part B does

- **USB host:** the board detects a USB stick in its USB-A socket and mounts its FAT file system (FAT32 or FAT16).
- **One CSV file per day:** every minute one line with time and lux value is appended to the file of that day, e.g. `20261130.CSV`. A new day automatically gets a new file. The files open directly in Excel.
- **No stick, no problem:** while no stick is plugged in, the values wait in RAM for up to 4 hours and are written in the right order as soon as a stick is back (it may be a different stick).
- **Safe against pulling the stick out:** the file is closed after every line. If the stick is pulled out while writing, at most that one line is cut off; it is repaired before the next line, and the value is written again.
- **Error handling:** a full stick, a stick that cannot be used and failing writes are detected and reported to the display. A short USB problem does not stop the logging.
- **Reading back:** the display gets the list of saved days and the values of one day, one value at a time, so it does not need a buffer for 1440 values.

## How it works

### The way of one measurement

| Step | Where | What happens |
|---|---|---|
| 1. Measure | `main.c`: `LogSampleEveryMinute()` | When a new minute has started, one sample with date, time and lux value is built. |
| 2. Queue | `Storage.c`: `Storage_Append()` | The sample is checked and put into the queue in RAM. The function returns at once and never waits for the stick. |
| 3. Check | `Storage.c`: `Storage_Tasks()` | Runs in every pass of the main loop. Lets the USB stack work, then: a new stick is mounted; with a ready stick, one sample is written. |
| 4. Take | `Storage.c`: `WriteOldestSample()` | The oldest waiting sample is written. It leaves the queue only after the write succeeded; after a failure it stays in front. |
| 5. Write | `LuxFile.c`: `LuxFile_Append()` | Open the day file (create it with header lines if it is new), check the last line, append the new line, close the file. |

Everything else follows from these five steps: without a stick the samples stay in step 2, after a failed write the sample stays in step 4, and the file name in step 5 comes from the date of the sample, so a value from before midnight always ends up in the file of its own day, even if it is written later.

### Without a stick: the RAM buffer

Every sample goes through the queue (`LuxQueue.c`), also when a stick is plugged in. So there is only one path for all cases:

| Situation | What happens |
|---|---|
| No stick | Samples wait in RAM. |
| Stick plugged in | Mount, then one waiting sample per pass of the main loop, oldest first, each into the file of its own day. |
| Stick pulled out while catching up | The samples not yet written keep waiting for the next stick. |
| More than 240 samples waiting (4 hours) | The oldest waiting sample is dropped for every new one and counted as missed. The newest 4 hours are kept. |
| A write fails | The sample stays in the queue; the next attempt is made when the next sample arrives (normally one minute later). |
| 3 failed writes in a row | State `ERROR`. Samples keep waiting; pulling the stick out and in again starts a new attempt. |
| Stick full | State `ERROR` at once (`ERR STICK FULL`). The saved days can still be read. |
| Reset or power-off | Samples still in RAM are lost; everything on the stick is safe. |

### Reading the days back

`Storage_ListDays()` returns the dates that have a file on the stick, sorted. `Storage_ReadDay()` reads one day file in pieces of 64 bytes and calls a function of the caller for every valid line, with hour, minute and lux value. The display adds each value to the sum of its hour, so 24 sums are enough to draw the day. For callers that want all values at once, `Storage_LoadDay()` fills an array of 1440 values.

### States

```
NO_STICK --stick detected--> mount --ok--> READY
                                   \--fail--> ERROR
READY --stick full, or 3 failed writes in a row--> ERROR
READY / ERROR --stick removed--> NO_STICK
```

A failed mount is not repeated while the same stick stays plugged in, so a broken stick cannot cause endless mount attempts. Failed reads never change the state.

### Layers

```
main.c          one sample per minute: Storage_Append()
Storage.c       queue (LuxQueue.c), states, error handling
LuxFile.c       append a line, list the days, read a day   (format: LuxCsv.c)
lib/mla_fileio  FAT file system      (Microchip)
lib/mla_usb     USB host, stick      (Microchip)
```

## Files

| File | Content |
|---|---|
| [`Storage.c`](Storage.c) / [`Storage.h`](Storage.h) | The interface for the other parts and the "control centre": USB events, mounting, states, error handling, writing the waiting samples, reading days. |
| [`LuxQueue.c`](LuxQueue.c) / [`.h`](LuxQueue.h) | The queue of waiting samples (ring buffer, 240 samples). Pure data structure, no hardware. |
| [`LuxFile.c`](LuxFile.c) / [`.h`](LuxFile.h) | Writing and reading the day files on any mounted drive. Independent of USB, so it can be tested on a RAM disk. |
| [`LuxCsv.c`](LuxCsv.c) / [`.h`](LuxCsv.h) | The file format: file names, line format, validity checks, parsing. Pure functions, no hardware. |
| [`LuxLogger.h`](LuxLogger.h) | Data types shared by all parts: `Date`, `DateTime`, `LuxSample`. |
| [`main.c`](main.c) | Main loop. `LogSampleEveryMinute()` is a placeholder until the logger of part A is integrated. |
| `Clock.c`, `Sensor.c`, `UI.c` | Stubs with the final interfaces, used for testing until parts A and C replace them: a clock that starts at 1 January 2026, the potentiometer as light value, a status screen and a days screen. |
| [`config/`](config) | Configuration of the Microchip libraries: USB host only, mass storage only, FAT with 8.3 file names. |
| [`lib/`](lib) | Microchip libraries `mla_usb` and `mla_fileio`, unchanged. |
| [`tests/`](tests) | Unit tests for the MPLAB simulator (see [Testing](#testing)). |
| [`tools/`](tools) | Scripts: build, flash and verify, run the tests, check the CSV files, write test files. |
| [`docs/storage.md`](docs/storage.md) | Technical reference of this part. |

## Interface for the other parts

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

The most important rules:

- `Storage_Append()` never blocks. It returns `false` only for an invalid sample (impossible date, time or value).
- `Storage_Tasks()` does at most one mount or one write per call, so one call never takes long.
- `StorageInfo` has the counters for a status display: `samplesSaved` (on the stick), `samplesWaiting` (in RAM), `samplesMissed` (lost).
- Reading works whenever a stick is mounted, also in state `ERROR` (e.g. stick full). Samples still waiting in RAM are not included.
- No Storage function may be called from an interrupt.

All details, with an example that builds 24 hourly sums: [docs/storage.md](docs/storage.md#interface-for-the-other-parts-storageh).

## Data on the stick

One file per day in the root directory, named `YYYYMMDD.CSV`:

```
sep=,
time,lux
00:00,000312
00:01,000315
```

- `sep=,` tells Excel, also with German settings, that the comma separates the columns.
- One line per minute, the lux value always with 6 digits. Every line is 14 bytes long, a full day 1440 lines or about 20 KB.
- The stick must be formatted as FAT32 or FAT16 (not exFAT).
- A file saved again by Excel is changed by Excel and can no longer be read by the board. Copy a file before editing it.

The complete rules: [docs/storage.md](docs/storage.md#file-format).

## Design decisions

| Decision | Why | Not chosen |
|---|---|---|
| USB stick as storage | The task asks for it. A stick holds years of data and can be read on any PC. | Internal flash of the PIC24: it wears out with every erase and can only be erased in whole pages. |
| Official Microchip libraries from GitHub (`mla_usb`, `mla_fileio`), unchanged | Apache 2.0 licence, no installer needed, the chip is supported. Keeping them unchanged makes updates and reviews easy. | The old "Microchip Libraries for Applications" installer; writing an own USB driver. |
| CSV text files | Anyone can open and check them in Excel or any other program. Size is no problem on a stick. | A binary format: smaller, but nobody can read it without a tool. |
| One file per day | The display shows one day at a time: the board opens the file by its name instead of searching one big file. A damaged file only affects one day. | One file for everything; one file per month. |
| Fixed width (`HH:MM,NNNNNN`) | A cut-off line is recognisable: `14:32,0005` is skipped and not read as 5 lux. Six digits are enough for any sensor. | Variable width: shorter, but a cut-off number looks like a valid one. |
| Open, append and close for every line | Only a closed file has its correct size in the directory. If the stick is pulled out or the power fails, at most the last line is lost. | Keeping the file open: faster, but the whole day could be lost. |
| Queue in RAM for every sample | One path for all cases: with a stick, without a stick, after errors. The caller never waits for the stick. | Writing directly and buffering only without a stick: two paths, more places for mistakes. |
| Queue in RAM, not in flash | Flash wears out and would keep the samples across a reset only together with a clock that survives the reset, which the board does not have. | Buffer in the internal flash. |
| 240 samples (4 hours, 1920 bytes) | The PIC24 has 16 KB of RAM, shared with the other parts. The size is one define (`STORAGE_BUFFER_SAMPLES`). | A bigger buffer. |
| Reading with a callback | A day has 1440 values; an array of them needs 2880 bytes of RAM. With a callback the display needs only 24 hourly sums. | Only an array function (still available as `Storage_LoadDay()`). |
| No `printf`/`sscanf` | The C libraries of the two possible compilers (XC16 and XC-DSC) behave differently; six digits by hand behave the same everywhere. | `sprintf()` for the line format. |

## Problems on the way and how they were solved

### Setting up the project

**1. The team repository and the base project had no common history**
- *Problem:* the team repository was created separately from the professor's base project [pic24fStarter](https://github.com/kristofvl/pic24fStarter). Branches without a common history cannot be compared on GitHub, so no pull requests would have been possible.
- *Solution:* the base project was merged into this branch with its full history (`git merge --allow-unrelated-histories`). Its history is kept, and the branch can be compared with `main`.

**2. Working before the other parts existed**
- *Problem:* all three parts were developed at the same time. There was no light sensor code, no real clock and no display code to test with.
- *Solution:* small stubs with the final interfaces: `Sensor.c` uses the potentiometer as light value, `Clock.c` is a clock that starts at 1 January 2026, and `UI.c` shows a status screen and a days screen. A fast test clock (60 times faster) lets a whole day pass in 24 minutes, so day changes can be tested on the board.

**3. Which compiler**
- *Problem:* the base project was made with XC16 v2.10; this part was developed with XC-DSC v3.31, which also supports the PIC24F. The C libraries of the two compilers are not identical.
- *Solution:* the code avoids library functions that differ between them, such as `printf`. The final choice of the compiler is still a team decision.

**4. "Programming completed", but the old program was still running**
- *Problem:* once, MPLAB X reported a successful programming while the chip still had the old program. A change then seems to have no effect, which makes every test unreliable.
- *Solution:* [`tools/flash.ps1`](tools/flash.ps1) programs the board with the MPLAB command-line debugger, reads the whole chip back and compares every byte with the hex file. It reports success only if all bytes match.

**5. No breakpoints on the board**
- *Problem:* the debugger of the starter kit offers no usable hardware breakpoints, so the code cannot be stepped through on the board.
- *Solution:* everything that does not need hardware is in separate modules (`LuxCsv.c`, `LuxFile.c`, `LuxQueue.c`) and is tested in the MPLAB simulator. On the board, the UI stub shows the state, the counters and the last error as text on the OLED, and the RGB LED shows the state (green = ready, red = error).

**6. The fast test clock and incremental builds**
- *Problem:* the fast test clock is switched on with a compiler option (`-DCLOCK_STUB_SPEEDUP=60`). `make` does not notice a changed compiler option, so after switching, an old object file with the wrong clock speed could stay in the build.
- *Solution:* [`tools/build.ps1`](tools/build.ps1) always makes a clean build and checks that the option really reached `Clock.c`. The display shows `FAST x60` in the fast variant, so the running variant is always visible.

**7. The USB library needs a heap**
- *Problem:* the Microchip USB host stack allocates memory with `malloc()`. The base project had no heap.
- *Solution:* a heap of 2048 bytes in the linker settings. This is part of the hand-over notes, because the integrated project needs the same setting.

### Surprises in the file system library

These were found while writing the unit tests, which run the real library on a disk in RAM. All of them are worked around in the code and documented in [docs/storage.md](docs/storage.md#known-limitations-of-the-libraries).

**8. Failed transfers are hidden behind misleading error codes (the biggest problem)**
- *Problem:* when a sector cannot be read from or written to the stick, the library often does not report "read failed" or "write failed". A failed read while it searches the directory becomes "file not found" or "directory full", and a failed read of the FAT becomes "drive full". As a result, one short USB problem looked like a full stick and stopped the logging at once, and a day that could not be read looked like a day without data.
- *Found by:* a new test with a fake stick whose sector writes fail. The test expected "write failed", but `Storage.c` reported "stick full".
- *Solution:* the library reads and writes sectors through a table of functions. `Storage.c` puts two small functions of its own (`SectorRead()`, `SectorWrite()`) into that table, which pass every call on and note every failed transfer. After each file operation, `Storage.c` first looks at these notes and reports what really happened (8 = a sector could not be read, 9 = a sector could not be written). Only a really full stick stops the writing at once; transfer failures are counted (3 in a row = `ERROR`).

**9. A missing file is reported as "done"**
- *Problem:* opening a file that does not exist returns `FILEIO_ERROR_DONE` (15), not `FILEIO_ERROR_FILE_NOT_FOUND`.
- *Solution:* `LuxFile_IsNotFound()` accepts both codes, so a day without a file is a normal answer and not an error.

**10. Reading behind the end of a file**
- *Problem:* reading behind the end of a file returns 0 bytes, but sets the error code "end of file" only if the file ends exactly at a sector boundary (found with a probe in `tests/test_luxfile.c`).
- *Solution:* `LuxFile_ReadDay()` counts the remaining bytes and never reads behind the end. So every error code it sees is a real error.

**11. An error code returned as a byte count**
- *Problem:* in one failure case, `FILEIO_Read()` returns an error code as if it were the number of bytes read.
- *Solution:* after every read, both the byte count and the error code are checked.

### Error handling

**12. Retrying at once would lock out the stick**
- *Problem:* if a failed write is repeated at once, the three allowed attempts are used up within a few milliseconds. A single short USB problem would put a working stick into `ERROR`.
- *Solution:* after a failed write the sample stays in the queue, and the next attempt waits for the next sample, normally one minute later.

**13. A damaged old day file could stop the logging**
- *Problem:* in the first version of reading (8 December), failed reads were counted like failed writes. Three failed reads, for example of one damaged old day file, put the stick into `ERROR` and stopped the logging, although writing still worked.
- *Found by:* a review of the error handling while building the RAM buffer.
- *Solution:* failed reads are reported to the display but never change the state. A stick that is really broken fails its writes as well.

### Working with the other parts

**14. A day does not fit comfortably into RAM**
- *Problem:* the first plan was to load a whole day into an array: 1440 values, 2880 bytes of the 16 KB RAM, only to draw 24 bars.
- *Found by:* reading the display code of part C, which builds 24 hourly sums.
- *Solution:* the main read function `Storage_ReadDay()` now hands over one value at a time to a function of the caller (callback). The display needs only its 24 sums. The array function stays available for other uses.

**15. Two data types for one measurement**
- *Problem:* the logger of part A was developed with its own type `LogEntry` (without the year), while parts B and C use `LuxSample` from `LuxLogger.h`.
- *Solution:* in the integration branch, `main.c` builds one `LuxSample` per minute. Its values go to the RAM log of part A (`Logger_AddEntry()`), and the sample itself to `Storage_Append()`.

### Found in the tests on the board

**16. One-letter pad names on the days screen**
- *Problem:* the first days screen showed the hint `L/R day U new C back`. On the board, "U" and "C" were read as pads that do not exist; the pads are called UP and CENTER.
- *Solution:* the hint now uses the full names on two rows: `LEFT/RIGHT:other day` and `UP:reload CENTER:back`. Lesson: no one-letter abbreviations on the display.

**17. One minute was saved twice**
- *Problem:* the first board run with the RAM buffer (fast clock, 151 minutes) had no missing minute, but the minute 01:20 was in the file twice, with the same value.
- *Cause:* a write reached the stick but was reported as failed. The sample stayed in the queue, as intended, and was written again.
- *Solution:* before appending, `LuxFile_Append()` reads the last line of the file. If it is exactly the new line, it is not written again. The fake stick of the tests can now store a write and still report a failure, which reproduces the case from the board. The fix is tested in the simulator; the next board run will confirm it.

### Testing

**18. How to know whether a test in the simulator passed**
- *Problem:* the tests should run automatically from the command line, without the IDE, and the script must know reliably whether a test passed.
- *Solution:* [`tools/run_tests.ps1`](tools/run_tests.ps1) runs every test in the simulator of the command-line debugger until a breakpoint on `TestsFinished()`, then reads the result variables (`testDone`, `testsFailed`, `firstFailedLine`). As a self check, every test is also built once with a deliberately failing check, and that run must be reported as failed.

**19. Do the tests find real mistakes?**
- *Problem:* tests that always pass prove nothing.
- *Solution:* typical mistakes were built into `Storage.c` and `LuxQueue.c` on purpose, one at a time: retrying at once, removing a sample before it is written, trusting the misleading error codes of the library, dropping the newest instead of the oldest sample, and more. The tests detected every one of them.

**20. Testing `Storage.c` without a stick**
- *Problem:* the interesting cases (stick pulled out while writing, full stick, failing transfers) are hard to produce on the board, and impossible to repeat exactly.
- *Solution:* `tests/test_storage.c` replaces the USB functions with a fake stick: a small FAT disk in RAM ([`tests/RamDisk.c`](tests/RamDisk.c)) that the test can plug in, pull out, fill up or make fail at an exact sector. `Storage.c` itself is not changed for the test. The buffer is set to 16 samples in this test, so "buffer full" is reached quickly.

## Testing

### Unit tests in the simulator

`tools/run_tests.ps1` runs 327 checks in about 7 minutes, no board needed:

| Test | Checks | What it tests |
|---|---|---|
| `tests/test_luxcsv.c` | 75 | File names, line format, date and value checks, parsing, everything that must be rejected |
| `tests/test_luxfile.c` | 100 | Writing and reading with the real file system library on a FAT12 RAM disk: new file, appending, repair of a cut-off line, the same line not written twice, day change, full drive, list of days, broken lines, files over several clusters |
| `tests/test_luxday.c` | 15 | A complete day of 1440 lines, every value compared, with the computing time |
| `tests/test_luxqueue.c` | 41 | The RAM buffer against a simple model, wrap-arounds, overflow |
| `tests/test_storage.c` | 96 | `Storage.c` with the fake stick: samples without a stick, catching up in order, stick pulled out while catching up, buffer full, failing writes and reads, the case from the board (problem 17), full stick, unformatted stick; also measures write time and stack |

### On the board

Tested with a 115 GB SanDisk stick (FAT32):

| Date | Test | Result |
|---|---|---|
| 30 Nov | Stick detected, mounted, test file written | OK |
| 8 Dec | Day file written by the logger found on the stick (`20260101.CSV`) | OK |
| 8 Dec | Days read back: the days screen showed the same days as the list of `tools/make_test_files.py` | OK |
| 14 Dec | First run with the RAM buffer, fast clock, 151 minutes | No minute missing; one minute twice, fixed (problem 17) |

Still to do on the board (plan in [docs/storage.md](docs/storage.md#on-the-board)): stick out and in during logging, buffer full (stick out for more than 4 hours of simulated time), 7-day long test with the fast clock, and a new run to confirm the fix of problem 17.

## Speed and memory

| | Value |
|---|---|
| Write one sample (open, append, close) | about 4.6 ms computing time, plus the USB transfers |
| Read a complete day (1440 lines) | about 0.14 s computing time and 41 sector reads, plus the USB transfers |
| RAM of this branch | 5562 of 16384 bytes (34 %), of which 1920 bytes RAM buffer and 2048 bytes heap for the USB stack |
| RAM of the integration branch with these changes (test build) | 6848 bytes (41 %) |
| Stack needed by the storage functions | about 600 bytes |

Computing times were measured in the simulator at 16 million instructions per second. The USB transfer times can only be measured on the board: the status screen of the UI stub shows the longest write (`Write`), the days screen the load time of a day (`Load`).

## Building, flashing and running the tests

Requirements: MPLAB X v6.35, compiler XC-DSC v3.31.01, device pack PIC24F-GA-GB_DFP 1.11.479, Windows for the scripts.

```
powershell -ExecutionPolicy Bypass -File tools\build.ps1              # clean build
powershell -ExecutionPolicy Bypass -File tools\build.ps1 -FastClock   # clock 60 times faster
powershell -ExecutionPolicy Bypass -File tools\flash.ps1              # program and verify
powershell -ExecutionPolicy Bypass -File tools\run_tests.ps1          # all unit tests
python tools\check_csv.py D:\                                         # check the day files on the stick
python tools\make_test_files.py D:\                                   # write test days for reading
```

The project can also be opened and built in MPLAB X as usual. Project settings that matter: heap 2048 bytes, include directories `config`, `lib/mla_usb/inc`, `lib/mla_fileio/inc`.

On the board: plug in a FAT32 stick. The display shows `USB: READY FAT32`, the LED turns green, and `Saved` counts up once per minute. The CENTER pad opens the days screen. Before a new test, delete the old `2026*.CSV` files from the stick: the clock stub starts at 1 January 2026 after every power-up.

## Timeline

| Date | Commit | Step |
|---|---|---|
| 24 Nov 2026 | `27ed551` | Base project of the professor merged with its history |
| 24 Nov 2026 | `1f0dc1e` | USB host and FAT file system, stubs for the other parts, flash script |
| 30 Nov 2026 | | First board test: the stick is detected and a test file is written |
| 2 Dec 2026 | `038fa84` | One CSV file per day, repair of cut-off lines, error states, first unit tests |
| 8 Dec 2026 | `14fa864` | Reading the days back, days screen, test files; tested on the board |
| 14 Dec 2026 | `6c27979` | RAM buffer, watching the sector transfers, protection against repeated lines, 327 checks |

## Hand-over to the integration

Writing and reading (up to `14fa864`) are already in the integration branch `intergration_test`. Still to bring in: the RAM buffer (`6c27979`). What the integrated program needs:

1. The files `Storage.c/h`, `LuxQueue.c/h` (new), `LuxFile.c/h`, `LuxCsv.c/h`, `config/`, `lib/` and `LuxLogger.h`, all `.c` files in the MPLAB X project.
2. Heap 2048 bytes and the three include directories (see above).
3. In `main()`: `Storage_Init()` after `INIT_CLOCK()` and `Clock_Init()`, `Storage_Tasks()` in every pass of the main loop, `Storage_Append()` once per minute.
4. Expected merge conflicts: `UI.c` (keep the real UI of part C), the generated project files in `nbproject/` (keep both file lists), and this `README.md` (keep the README of `main`).

Details: [docs/storage.md](docs/storage.md#handing-over-to-the-integration).

## Known limitations

- Samples waiting in RAM are lost at a reset or power-off.
- The clock stub starts at 1 January 2026 after every power-up; the real date and time must come from part A.
- A write-protected stick is not recognised as such (the library always reports "not protected"); it shows up as failed writes.
- exFAT sticks are not supported by the library; the stick must be FAT32 or FAT16.
- A file saved again by Excel can no longer be read by the board.

## Next steps

1. Board tests: stick out and in, buffer full, 7-day long test, and the fix of problem 17.
2. Bring the RAM buffer into the integration branch.
3. Merge into `main` after the board tests, as agreed in the team.

## Third-party code and licences

| Folder | Source | Licence |
|---|---|---|
| `lib/mla_usb` | [MicrochipTech/mla_usb](https://github.com/MicrochipTech/mla_usb), commit `d28cc13`, only the host and mass storage files | Apache 2.0 |
| `lib/mla_fileio` | [MicrochipTech/mla_fileio](https://github.com/MicrochipTech/mla_fileio), commit `6c88d3e` | Apache 2.0 |
| `Font5x7.c/h` | [mkdmc/pic24-secret-key](https://github.com/mkdmc/pic24-secret-key), commit `4c1e3df` | GPL-3.0 |
| everything else | based on [pic24fStarter](https://github.com/kristofvl/pic24fStarter) by Kristof Van Laerhoven | GPL-3.0 |
