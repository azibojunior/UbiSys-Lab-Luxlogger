/* LuxFile.h - day files on a mounted FILEIO drive (part B)
 *
 * Works on any drive mounted with FILEIO_DriveMount(), not only on the USB
 * stick. That is what makes it testable in the MPLAB simulator with a small
 * RAM disk (see tests/test_luxfile.c). Storage.c uses it for the USB stick
 * and adds the stick handling (states, error counting) on top.
 *
 * File format: see LuxCsv.h. driveId is always the drive letter used for
 * FILEIO_DriveMount(); it is needed to read the error code.
 */
#ifndef LUXFILE_H
#define LUXFILE_H

#include "LuxLogger.h"
#include "fileio.h"

// Called once for every sample read from a day file.
typedef void (*LuxFileSampleHandler)(uint8_t hour, uint8_t minute, uint16_t lux, void *context);

// Appends sample s to the file of its day (YYYYMMDD.CSV in the root
// directory of the current drive). A new file starts with the header lines.
// If the file ends in the middle of a line (stick pulled out while writing),
// a line break is added first, so only that one broken line is lost.
// If the file already ends with exactly the line of s, nothing is written:
// repeating an attempt that was reported as failed although it reached the
// stick does not put the same line into the file twice.
// s must be valid (see LuxCsv_IsValidSample()).
// Returns FILEIO_ERROR_NONE on success, otherwise the error of the failed step.
FILEIO_ERROR_TYPE LuxFile_Append(char driveId, const LuxSample *s);

// Finds the day files in the root directory. days[] receives the dates in
// ascending order. If there are more than max days, the NEWEST max days are
// kept (the most recent data is the most interesting). Files that are empty,
// not named YYYYMMDD.CSV or named after an impossible date are ignored.
// *count = number of dates written to days[] (0..max).
// *found (may be NULL) = number of day files on the drive, can exceed max.
// Returns FILEIO_ERROR_NONE if the whole directory was searched.
FILEIO_ERROR_TYPE LuxFile_ListDays(char driveId, Date *days, uint8_t max,
                                   uint8_t *count, uint16_t *found);

// Reads the file of day d and calls handler(hour, minute, lux, context) for
// every valid data line, in the order of the file. No buffer for the whole
// day is needed. Lines that are not valid samples are skipped. A minute can
// be reported twice (e.g. after a reset in that minute).
// *samples (may be NULL) = number of handler calls.
// Returns FILEIO_ERROR_NONE if the file was read to its end, the error of
// FILEIO_Open() if the day has no file (see LuxFile_IsNotFound()), otherwise
// the error of the failed step (samples reported so far stay valid).
FILEIO_ERROR_TYPE LuxFile_ReadDay(char driveId, const Date *d,
                                  LuxFileSampleHandler handler, void *context,
                                  uint16_t *samples);

// Like LuxFile_ReadDay(), but fills lux[0..MINUTES_PER_DAY-1], index =
// hour * 60 + minute. Minutes without a sample are LUX_NONE; if a minute
// appears twice, the later value wins. Needs 2880 bytes for lux[].
FILEIO_ERROR_TYPE LuxFile_LoadDay(char driveId, const Date *d,
                                  uint16_t lux[MINUTES_PER_DAY], uint16_t *samples);

// True if error means "there is no such file" (and not a broken drive).
bool LuxFile_IsNotFound(FILEIO_ERROR_TYPE error);

#endif // LUXFILE_H
