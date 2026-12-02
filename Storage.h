/* Storage.h - saving lux data to a USB stick (part B)
 *
 * Status:
 *  - USB host + FAT file system: the stick is detected and mounted
 *    (verified on the board).
 *  - Storage_Append(): writes one sample per call into the file of its day
 *    (format: see LuxCsv.h).
 *  - Storage_ListDays() and Storage_LoadDay() are declared so the display
 *    part can already program against them, but are not implemented yet.
 *    Until then they report "nothing found".
 *
 * Rules for the caller (main loop, part A):
 *  - Call Storage_Init() once after the clock is running (INIT_CLOCK()).
 *  - Call Storage_Tasks() in EVERY pass of the main loop. The USB host stack
 *    only makes progress inside this call. Long blocking delays between two
 *    calls slow down detecting and mounting the stick.
 *  - File operations (mount, append, load) block until the USB transfer is
 *    done (typically milliseconds; to be measured on the board).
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

// --- Planned API, not implemented yet ------------------------------------
// Fill days[] with the dates that have a file on the stick, sorted
// ascending. Returns the number of dates written (0..max).
uint8_t      Storage_ListDays(Date *days, uint8_t max);

// Read the file of day d into lux[0..MINUTES_PER_DAY-1], index =
// hour * 60 + minute. Minutes without a value are set to LUX_NONE.
// Returns false if the day could not be read.
bool         Storage_LoadDay(Date d, uint16_t lux[MINUTES_PER_DAY]);

#endif // STORAGE_H
