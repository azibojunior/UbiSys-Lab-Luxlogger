/* LuxFile.c - day files on a mounted FILEIO drive (part B), see LuxFile.h */
#include <stddef.h>
#include <string.h>
#include "LuxFile.h"
#include "LuxCsv.h"

#define READ_CHUNK_SIZE     64      // bytes fetched from FILEIO per call (on the stack)

// Attributes a day file may have. Directories, volume labels and the entries
// of long file names are not listed here and are therefore skipped.
#define DAY_FILE_ATTRIBUTES (FILEIO_ATTRIBUTE_READ_ONLY | FILEIO_ATTRIBUTE_HIDDEN | FILEIO_ATTRIBUTE_ARCHIVE)

static bool WriteAll(FILEIO_OBJECT *file, const char *data, size_t length)
{
    return FILEIO_Write(data, 1, length, file) == length;
}

// FILEIO does not set an error code for every failure (e.g. a short write),
// so fall back to a generic error instead of reporting "no error".
static FILEIO_ERROR_TYPE LastError(char driveId, FILEIO_ERROR_TYPE fallback)
{
    FILEIO_ERROR_TYPE error = FILEIO_ErrorGet(driveId);
    return (error != FILEIO_ERROR_NONE) ? error : fallback;
}

bool LuxFile_IsNotFound(FILEIO_ERROR_TYPE error)
{
    // FILEIO_Open() reports a missing file as FILEIO_ERROR_DONE ("no more
    // entries in the directory"), not as FILEIO_ERROR_FILE_NOT_FOUND.
    return error == FILEIO_ERROR_DONE || error == FILEIO_ERROR_FILE_NOT_FOUND;
}

// ---------------------------------------------------------------------------
// Writing
// ---------------------------------------------------------------------------
FILEIO_ERROR_TYPE LuxFile_Append(char driveId, const LuxSample *s)
{
    char name[LUXCSV_FILE_NAME_SIZE];
    char line[LUXCSV_LINE_LENGTH + 1];
    LuxCsv_FileName(&s->date, name);
    uint8_t lineLength = LuxCsv_FormatLine(s, line);

    // Read access too, so the last byte can be checked (see below).
    FILEIO_OBJECT file;
    if (FILEIO_Open(&file, name, FILEIO_OPEN_READ | FILEIO_OPEN_WRITE |
                                 FILEIO_OPEN_CREATE | FILEIO_OPEN_APPEND)
            != FILEIO_RESULT_SUCCESS) {
        return LastError(driveId, FILEIO_ERROR_WRITE);
    }

    bool ok;
    bool alreadyThere = false;
    long size = FILEIO_Tell(&file);
    if (size == 0) {
        // New (or empty) file: start with the header lines.
        ok = WriteAll(&file, LUXCSV_HEADER, sizeof(LUXCSV_HEADER) - 1);
    } else if (size >= (long)lineLength) {
        // Read the last line. FILEIO_SEEK_END subtracts the offset; reading
        // up to the end moves the position back to the end of the file.
        char last[LUXCSV_LINE_LENGTH];
        ok = (FILEIO_Seek(&file, lineLength, FILEIO_SEEK_END) == FILEIO_RESULT_SUCCESS)
             && (FILEIO_Read(last, 1, lineLength, &file) == lineLength);
        if (ok && memcmp(last, line, lineLength) == 0) {
            // Exactly this line is already the last one: an earlier attempt
            // reached the stick although it was reported as failed (e.g. the
            // stick was pulled out at the end of the write). Not again.
            alreadyThere = true;
        } else if (ok && last[lineLength - 1] != '\n') {
            ok = WriteAll(&file, "\r\n", 2);    // repair a cut-off last line
        }
    } else {
        // Shorter than one line: only the last byte matters.
        ok = (FILEIO_Seek(&file, 1, FILEIO_SEEK_END) == FILEIO_RESULT_SUCCESS);
        if (ok && FILEIO_GetChar(&file) != '\n') {
            ok = WriteAll(&file, "\r\n", 2);    // repair a cut-off last line
        }
    }
    if (ok && !alreadyThere) {
        ok = WriteAll(&file, line, lineLength);
    }

    FILEIO_ERROR_TYPE error = ok ? FILEIO_ERROR_NONE : LastError(driveId, FILEIO_ERROR_WRITE);
    // Always close: only a closed file has its new size in the directory.
    if (FILEIO_Close(&file) != FILEIO_RESULT_SUCCESS && error == FILEIO_ERROR_NONE) {
        error = LastError(driveId, FILEIO_ERROR_WRITE);
    }
    return error;
}

// ---------------------------------------------------------------------------
// Listing the days
// ---------------------------------------------------------------------------

// Inserts d into the ascending list days[0..*count-1]. A full list drops its
// oldest date to make room, or ignores d if d is older than everything in it.
static void InsertDay(Date *days, uint8_t max, uint8_t *count, const Date *d)
{
    uint8_t n = *count;
    if (max == 0) return;

    if (n == max) {
        if (LuxCsv_CompareDates(d, &days[0]) <= 0) return;
        for (uint8_t i = 1; i < n; i++) {
            days[i - 1] = days[i];
        }
        n--;
    }

    uint8_t position = n;
    while (position > 0 && LuxCsv_CompareDates(d, &days[position - 1]) < 0) {
        days[position] = days[position - 1];
        position--;
    }
    days[position] = *d;
    *count = n + 1;
}

FILEIO_ERROR_TYPE LuxFile_ListDays(char driveId, Date *days, uint8_t max,
                                   uint8_t *count, uint16_t *found)
{
    FILEIO_SEARCH_RECORD record;
    bool newSearch = true;
    uint16_t total = 0;

    *count = 0;
    // The directory order is the order of creation, which is not always the
    // order of the dates (e.g. files copied from a PC), so the list is sorted
    // while it is built.
    while (FILEIO_Find(LUXCSV_FILE_PATTERN, DAY_FILE_ATTRIBUTES, &record, newSearch)
            == FILEIO_RESULT_SUCCESS) {
        newSearch = false;
        Date d;
        if (record.fileSize > 0 && LuxCsv_ParseFileName((const char *)record.shortFileName, &d)) {
            total++;
            InsertDay(days, max, count, &d);
        }
    }
    if (found != NULL) *found = total;

    // The search ends with FILEIO_ERROR_DONE when the directory is finished;
    // every other code is a real error.
    FILEIO_ERROR_TYPE error = FILEIO_ErrorGet(driveId);
    return (error == FILEIO_ERROR_DONE) ? FILEIO_ERROR_NONE
                                        : LastError(driveId, FILEIO_ERROR_BAD_SECTOR_READ);
}

// ---------------------------------------------------------------------------
// Reading a day
// ---------------------------------------------------------------------------
FILEIO_ERROR_TYPE LuxFile_ReadDay(char driveId, const Date *d,
                                  LuxFileSampleHandler handler, void *context,
                                  uint16_t *samples)
{
    char name[LUXCSV_FILE_NAME_SIZE];
    LuxCsv_FileName(d, name);
    if (samples != NULL) *samples = 0;

    FILEIO_OBJECT file;
    if (FILEIO_Open(&file, name, FILEIO_OPEN_READ) != FILEIO_RESULT_SUCCESS) {
        return LastError(driveId, FILEIO_ERROR_FILE_NOT_FOUND);
    }

    char chunk[READ_CHUNK_SIZE];
    char line[LUXCSV_DATA_LENGTH + 1];  // one extra byte for a '\r' before '\n'
    uint8_t lineLength = 0;
    bool tooLong = false;               // the current line cannot be a sample
    uint16_t count = 0;
    FILEIO_ERROR_TYPE error = FILEIO_ERROR_NONE;

    // Never ask for bytes behind the end of the file. FILEIO_Read() then
    // returns 0 bytes, but sets the error code FILEIO_ERROR_EOF only if the
    // file ends exactly at a sector boundary and no error otherwise (see the
    // probe in tests/test_luxfile.c). Counting the remaining bytes avoids
    // that special case, so every error code seen below is a real error.
    // A leftover error code (e.g. FILEIO_ERROR_DONE from a file search) must
    // not look like a read error, so it is cleared first.
    FILEIO_ErrorClear(driveId);
    uint32_t remaining = file.size;

    while (remaining > 0) {
        size_t want = (remaining < sizeof(chunk)) ? (size_t)remaining : sizeof(chunk);
        size_t got = FILEIO_Read(chunk, 1, want, &file);
        // Both checks are needed: in one failure case FILEIO_Read() returns
        // an error code as if it were a byte count.
        if (got != want || FILEIO_ErrorGet(driveId) != FILEIO_ERROR_NONE) {
            error = LastError(driveId, FILEIO_ERROR_BAD_SECTOR_READ);
            break;
        }
        remaining -= got;

        // The last line may have no line break (the write was cut off right
        // after the 12 characters): after the last chunk, act as if one more
        // '\n' followed. A file that ends with a line break then just sees an
        // empty line, which is skipped.
        size_t steps = (remaining == 0) ? got + 1 : got;
        for (size_t i = 0; i < steps; i++) {
            char c = (i < got) ? chunk[i] : '\n';
            if (c != '\n') {
                if (lineLength < sizeof(line)) {
                    line[lineLength++] = c;
                } else {
                    tooLong = true;
                }
                continue;
            }
            if (!tooLong) {
                if (lineLength > 0 && line[lineLength - 1] == '\r') lineLength--;
                uint8_t hour, minute;
                uint16_t lux;
                if (LuxCsv_ParseLine(line, lineLength, &hour, &minute, &lux)) {
                    if (handler != NULL) handler(hour, minute, lux, context);
                    count++;
                }
            }
            lineLength = 0;
            tooLong = false;
        }
    }

    FILEIO_Close(&file);
    if (samples != NULL) *samples = count;
    return error;
}

static void StoreInArray(uint8_t hour, uint8_t minute, uint16_t lux, void *context)
{
    uint16_t *array = (uint16_t *)context;
    array[(uint16_t)hour * 60u + minute] = lux;     // a later line overwrites an earlier one
}

FILEIO_ERROR_TYPE LuxFile_LoadDay(char driveId, const Date *d,
                                  uint16_t lux[MINUTES_PER_DAY], uint16_t *samples)
{
    for (uint16_t i = 0; i < MINUTES_PER_DAY; i++) {
        lux[i] = LUX_NONE;
    }
    return LuxFile_ReadDay(driveId, d, StoreInArray, lux, samples);
}
