/* Storage.h - saving lux data to a USB stick (part B)
 *
 * Status:
 *  - USB host + FAT file system: the stick is detected and mounted
 *    (verified on the board).
 *  - Storage_Append(): writes one sample per call into the file of its day
 *    (format: see LuxCsv.h).
 *  - Storage_ListDays(): the days that have a file on the stick.
 *  - Storage_ReadDay(): reads one day and hands over every sample to a
 *    function of the caller; no buffer for the whole day is needed.
 *    Storage_LoadDay(): the same into an array of 1440 values.
 *
 * Rules for the caller (main loop, part A):
 *  - Call Storage_Init() once after the clock is running (INIT_CLOCK()).
 *  - Call Storage_Tasks() in EVERY pass of the main loop. The USB host stack
 *    only makes progress inside this call. Long blocking delays between two
 *    calls slow down detecting and mounting the stick.
 *  - File operations (mount, append, list, read) block until the USB
 *    transfers are done. Appending takes milliseconds. Reading a full day
 *    needs about 0.15 s of computing time plus about 40 sector reads from
 *    the stick (to be measured on the board).
 *  - A sample that could not be written is NOT kept anywhere yet (no stick,
 *    or error). Storage_Append() then returns false and samplesMissed counts it.
 *
 * Hardware resources used: USB module and its interrupt (priority 6),
 * heap memory for the USB stack (linker heap size must be > 0).
 */
#ifndef STORAGE_H
#define STORAGE_H

#include <stdint.h>
#include <stdbool.h>
#include "LuxLogger.h"
#include "LuxCsv.h"

// Failed writes in a row before the stick is treated as broken (STORAGE_ERROR).
// One failure alone does not lock the logger out, e.g. a single USB hiccup.
#define STORAGE_MAX_FILE_ERRORS     3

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
    uint16_t     samplesMissed; // samples NOT written (no stick, error, invalid)
    char         lastFile[LUXCSV_FILE_NAME_SIZE]; // file of the last saved sample, "" = none
} StorageInfo;

void         Storage_Init(void);
void         Storage_Tasks(void);
StorageState Storage_GetState(void);
void         Storage_GetInfo(StorageInfo *info);

// Appends sample s to the file of its day (created with header lines if it
// does not exist yet). Returns true if the sample is on the stick.
// Returns false if there is no usable stick, if writing failed or if s is
// invalid. After STORAGE_MAX_FILE_ERRORS failed writes in a row, or when the
// stick is full, the state changes to STORAGE_ERROR until the stick is removed.
bool         Storage_Append(const LuxSample *s);

// --- Reading the saved days ---------------------------------------------------
// Reading works whenever a stick is mounted, also in STORAGE_ERROR after a
// failed write: a full stick can still be read.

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
