/* LuxFile.c - day files on a mounted FILEIO drive (part B), see LuxFile.h */
#include <stddef.h>
#include "LuxFile.h"
#include "LuxCsv.h"

static bool WriteAll(FILEIO_OBJECT *file, const char *data, size_t length)
{
    return FILEIO_Write(data, 1, length, file) == length;
}

// FILEIO does not set an error code for every failure (e.g. a short write),
// so fall back to a generic write error instead of reporting "no error".
static FILEIO_ERROR_TYPE LastError(char driveId)
{
    FILEIO_ERROR_TYPE error = FILEIO_ErrorGet(driveId);
    return (error != FILEIO_ERROR_NONE) ? error : FILEIO_ERROR_WRITE;
}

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
        return LastError(driveId);
    }

    bool ok;
    if (FILEIO_Tell(&file) == 0) {
        // New (or empty) file: start with the header lines.
        ok = WriteAll(&file, LUXCSV_HEADER, sizeof(LUXCSV_HEADER) - 1);
    } else {
        // FILEIO_SEEK_END subtracts the offset: 1 = last byte. Reading that
        // byte moves the position back to the end of the file.
        ok = (FILEIO_Seek(&file, 1, FILEIO_SEEK_END) == FILEIO_RESULT_SUCCESS);
        if (ok && FILEIO_GetChar(&file) != '\n') {
            ok = WriteAll(&file, "\r\n", 2);    // repair a cut-off last line
        }
    }
    if (ok) {
        ok = WriteAll(&file, line, lineLength);
    }

    FILEIO_ERROR_TYPE error = ok ? FILEIO_ERROR_NONE : LastError(driveId);
    // Always close: only a closed file has its new size in the directory.
    if (FILEIO_Close(&file) != FILEIO_RESULT_SUCCESS && error == FILEIO_ERROR_NONE) {
        error = LastError(driveId);
    }
    return error;
}
