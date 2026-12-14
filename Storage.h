/* Storage.h - saving lux data to a USB stick (part B)
 *
 * What it does:
 *  - USB host + FAT file system: detects and mounts the stick.
 *  - Storage_Append(): takes one sample. It waits in RAM until it is written
 *    into the file of its day (format: see LuxCsv.h). Samples taken while no
 *    stick is attached are written when a stick comes back, oldest first.
 *  - Storage_ListDays(): the days that have a file on the stick.
 *  - Storage_ReadDay(): reads one day and hands over every sample to a
 *    function of the caller; no buffer for the whole day is needed.
 *    Storage_LoadDay(): the same into an array of 1440 values.
 *
 * Rules for the caller (main loop, part A):
 *  - Call Storage_Init() once, after INIT_CLOCK() (the USB module needs the
 *    96 MHz PLL) and after Clock_Init() (files get time stamps).
 *  - Call Storage_Tasks() in EVERY pass of the main loop. The USB host stack
 *    only makes progress inside this call, and the waiting samples are
 *    written there: at most ONE mount or ONE sample per call, so a single
 *    call never blocks for long.
 *  - Do not call any Storage function from an interrupt.
 *  - Reading (list, read a day) blocks until the USB transfers are done:
 *    a full day needs about 0.15 s of computing time plus about 40 sector
 *    reads from the stick.
 *  - Samples in RAM are lost at a reset or power-off.
 *
 * Hardware resources used: USB module and its interrupt (priority 6), heap
 * memory for the USB stack (linker heap size must be > 0), and
 * STORAGE_BUFFER_SAMPLES * 8 bytes of RAM for the waiting samples.
 */
#ifndef STORAGE_H
#define STORAGE_H

#include <stdint.h>
#include <stdbool.h>
#include "LuxLogger.h"
#include "LuxCsv.h"

// Failed writes in a row before the stick is treated as broken (STORAGE_ERROR).
// One failure alone does not lock the logger out, e.g. a single USB hiccup.
// After a failed write the next attempt is made when the next sample arrives
// (normally one minute later), so 3 failures span about 3 minutes.
#define STORAGE_MAX_FILE_ERRORS     3

// Samples that can wait in RAM for the stick: 240 = 4 hours at one sample per
// minute, 8 bytes each (1920 bytes). When it is full, the oldest waiting
// sample is dropped for every new one and counted in samplesMissed.
#ifndef STORAGE_BUFFER_SAMPLES
#define STORAGE_BUFFER_SAMPLES      240
#endif

typedef enum {
    STORAGE_NO_STICK = 0,   // no stick attached (or not yet enumerated)
    STORAGE_READY,          // stick mounted, files can be read and written
    STORAGE_ERROR           // stick attached but unusable; remove it to retry
} StorageState;

typedef enum {
    STORAGE_ERR_NONE = 0,
    STORAGE_ERR_UNSUPPORTED_DEVICE, // not a mass storage device (e.g. keyboard)
    STORAGE_ERR_CANNOT_ENUMERATE,   // device does not respond correctly
    STORAGE_ERR_HUB,                // USB hubs are not supported
    STORAGE_ERR_CLIENT_INIT,        // mass storage driver could not start
    STORAGE_ERR_OUT_OF_MEMORY,      // heap too small for the USB stack
    STORAGE_ERR_USB_OTHER,          // other error reported by the USB stack
    STORAGE_ERR_MOUNT,              // file system could not be mounted (see fileioError)
    STORAGE_ERR_FILE,               // a file operation failed (see fileioError)
    STORAGE_ERR_STICK_FULL,         // no free space or no free directory entry left
    STORAGE_ERR_INVALID_SAMPLE      // Storage_Append() got an impossible date/time/value
} StorageError;

// Diagnostic information, mainly for the status screen while debugging
// (the starter kit offers no usable breakpoints).
typedef struct {
    StorageState state;
    StorageError lastError;
    uint8_t      fileioError;   // FILEIO_ERROR_TYPE of the last failed file call, 0 = none
    uint8_t      fatType;       // 12, 16 or 32 when mounted, 0 = unknown
    uint16_t     mountCount;    // successful mounts since power-up
    uint16_t     samplesSaved;  // samples written to the stick since power-up
    uint16_t     samplesMissed; // samples that will never be written: invalid, or dropped
                                // because the RAM buffer was full
    uint16_t     samplesWaiting;// samples in RAM, not yet on the stick
    char         lastFile[LUXCSV_FILE_NAME_SIZE]; // file of the last saved sample, "" = none
} StorageInfo;

void         Storage_Init(void);
void         Storage_Tasks(void);
StorageState Storage_GetState(void);
void         Storage_GetInfo(StorageInfo *info);

// Takes sample s for the stick and returns at once (no USB transfer here).
// The sample waits in RAM; Storage_Tasks() appends it to the file of its day
// (created with header lines if it does not exist yet) as soon as a stick is
// READY. Returns true if s was accepted, false if s is invalid (impossible
// date, time or value; counted in samplesMissed).
// A sample that fails to be written stays in RAM and is tried again. After
// STORAGE_MAX_FILE_ERRORS failed writes in a row, or when the stick is full,
// the state changes to STORAGE_ERROR until the stick is removed; the samples
// keep waiting for the next stick.
bool         Storage_Append(const LuxSample *s);

// --- Reading the saved days ---------------------------------------------------
// Reading works whenever a stick is mounted, also in STORAGE_ERROR after a
// failed write: a full stick can still be read. Only what is on the stick is
// read: samples still waiting in RAM are not included.
// A failed read is reported (lastError, fileioError) but never changes the
// state: only failed writes make a stick unusable.

// Called once for every sample of a day, see Storage_ReadDay(). context is
// the pointer that was passed to Storage_ReadDay(), for the caller's own data.
typedef void (*StorageSampleHandler)(uint8_t hour, uint8_t minute, uint16_t lux, void *context);

// Fills days[] with the dates that have a file on the stick, sorted
// ascending (oldest first). If the stick has more than max days, the NEWEST
// max days are returned. Returns the number of dates written (0..max);
// 0 also if no stick is mounted.
uint8_t      Storage_ListDays(Date *days, uint8_t max);

// Reads the file of day d and calls handler(hour, minute, lux, context) for
// every sample, in the order of the file (normally ascending time). This
// needs no buffer for the day: e.g. 24 hourly sums can be built directly.
// A minute can be reported twice (after a reset in that minute); lines that
// are not valid samples are skipped. *samples (may be NULL) receives the
// number of handler calls. handler may be NULL to only count.
// Returns true if the file was read to its end. Returns false if no stick is
// mounted, if the day has no file (then *samples is 0) or if reading
// failed (samples reported so far are valid, but the day is incomplete).
bool         Storage_ReadDay(Date d, StorageSampleHandler handler, void *context,
                             uint16_t *samples);

// Like Storage_ReadDay(), but fills lux[0..MINUTES_PER_DAY-1], index =
// hour * 60 + minute. Minutes without a value are LUX_NONE; if a minute
// appears twice, the later value wins. The caller provides the 2880 bytes.
bool         Storage_LoadDay(Date d, uint16_t lux[MINUTES_PER_DAY]);

#endif // STORAGE_H
