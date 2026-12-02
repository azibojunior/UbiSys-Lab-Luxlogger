/* LuxCsv.h - file format of the lux data on the USB stick (part B)
 *
 * Pure functions without any hardware access, so they can be tested in the
 * MPLAB simulator without a board (see tests/test_luxcsv.c).
 *
 * One file per day in the root directory, 8.3 name "YYYYMMDD.CSV",
 * e.g. 20261130.CSV for 30 November 2026. Content:
 *
 *   sep=,              tells Excel (also with German settings) that ','
 *                      separates the columns
 *   time,lux           column names
 *   00:00,000312       one line per minute: time, comma, lux value with
 *   00:01,000315       exactly 6 digits; every line is 14 bytes incl. CR LF
 *
 * Readers must skip every line that does not match "HH:MM,NNNNNN". That
 * covers the two header lines and a line that was cut off when the stick
 * was pulled out during writing.
 */
#ifndef LUXCSV_H
#define LUXCSV_H

#include <stdint.h>
#include <stdbool.h>
#include "LuxLogger.h"

#define LUXCSV_FILE_NAME_SIZE   13      // "YYYYMMDD.CSV" + '\0'
#define LUXCSV_LINE_LENGTH      14      // "HH:MM,NNNNNN\r\n"
#define LUXCSV_LUX_DIGITS       6       // enough for any sensor (max 999999 lux)
#define LUXCSV_HEADER           "sep=,\r\ntime,lux\r\n"

#define LUXCSV_YEAR_MIN         2000u   // dates outside this range are rejected,
#define LUXCSV_YEAR_MAX         2099u   // they come from an unset or broken clock

// True if d is a real calendar date (leap years included) within
// LUXCSV_YEAR_MIN..LUXCSV_YEAR_MAX.
bool    LuxCsv_IsValidDate(const Date *d);

// True if s has a valid date, a valid time and lux <= LUX_MAX.
bool    LuxCsv_IsValidSample(const LuxSample *s);

// Writes the file name of day d, e.g. "20261130.CSV", including '\0'.
// d must be valid (see LuxCsv_IsValidDate).
void    LuxCsv_FileName(const Date *d, char name[LUXCSV_FILE_NAME_SIZE]);

// Writes the line of sample s, e.g. "14:32,000523\r\n", plus a '\0'.
// s must be valid (see LuxCsv_IsValidSample). Returns the line length
// without '\0' (always LUXCSV_LINE_LENGTH).
uint8_t LuxCsv_FormatLine(const LuxSample *s, char line[LUXCSV_LINE_LENGTH + 1]);

#endif // LUXCSV_H
