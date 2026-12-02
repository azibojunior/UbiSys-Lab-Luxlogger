/* LuxFile.h - day files on a mounted FILEIO drive (part B)
 *
 * Works on any drive mounted with FILEIO_DriveMount(), not only on the USB
 * stick. That is what makes it testable in the MPLAB simulator with a small
 * RAM disk (see tests/test_luxfile.c). Storage.c uses it for the USB stick
 * and adds the stick handling (states, error counting) on top.
 *
 * File format: see LuxCsv.h.
 */
#ifndef LUXFILE_H
#define LUXFILE_H

#include "LuxLogger.h"
#include "fileio.h"

// Appends sample s to the file of its day (YYYYMMDD.CSV in the root
// directory of the current drive). A new file starts with the header lines.
// If the file ends in the middle of a line (stick pulled out while writing),
// a line break is added first, so only that one broken line is lost.
// s must be valid (see LuxCsv_IsValidSample()). driveId is the drive letter
// used for FILEIO_DriveMount(); it is needed to read the error code.
// Returns FILEIO_ERROR_NONE on success, otherwise the error of the failed step.
FILEIO_ERROR_TYPE LuxFile_Append(char driveId, const LuxSample *s);

#endif // LUXFILE_H
