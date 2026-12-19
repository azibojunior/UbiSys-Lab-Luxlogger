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

// --- Reading ---------------------------------------------------------------

#define LUXCSV_DATA_LENGTH      12      // "HH:MM,NNNNNN" without the line break
#define LUXCSV_FILE_PATTERN     "????????.CSV"  // for the file search, 8 characters + .CSV

// Turns a file name like "20261130.CSV" into its date. The extension may be
// upper or lower case. Returns false for every other name (e.g. "NOTES.CSV",
// "2026113.CSV") and for impossible dates (e.g. "20261340.CSV").
bool    LuxCsv_ParseFileName(const char *name, Date *d);

// Reads one data line WITHOUT its line break, e.g. "14:32,000523", given as
// pointer + length (no '\0' needed). Returns false for every line that is not
// exactly "HH:MM,NNNNNN" with a valid time: header lines, lines that were cut
// off, text from other programs. The strict fixed width is what makes a
// cut-off number recognisable ("14:32,0005" must not be read as 5).
// A value above LUX_MAX is returned as LUX_MAX.
bool    LuxCsv_ParseLine(const char *line, uint8_t length,
                         uint8_t *hour, uint8_t *minute, uint16_t *lux);

// Compares two dates: negative if a is before b, 0 if equal, positive if after.
int8_t  LuxCsv_CompareDates(const Date *a, const Date *b);

#endif // LUXCSV_H
