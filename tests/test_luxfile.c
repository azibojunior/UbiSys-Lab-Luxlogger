/* test_luxfile.c - tests for LuxFile.c with the real FILEIO library on a RAM disk
 *
 * TEST-SOURCES: LuxFile.c LuxCsv.c lib/mla_fileio/src/fileio.c
 * TEST-INCLUDES: config lib/mla_fileio/inc
 * TEST-PRINT: diskFullError missingFileError boundaryReadCount boundaryReadError midReadCount midReadError
 *
 * Not part of the MPLAB X project. Build and run with tools/run_tests.ps1.
 * A tiny FAT12 drive (22 sectors of 512 bytes = 11 KB) lives in RAM, so the
 * whole write path (open, header, repair of a cut-off line, day change, full
 * drive) and the read path (list the days, read a day line by line) run
 * through the same FILEIO code as on the USB stick.
 */
#include <xc.h>
#include <string.h>
#include "../LuxFile.h"
#include "../LuxCsv.h"
#include "fileio.h"

volatile uint16_t testsRun = 0;
volatile uint16_t testsFailed = 0;
volatile uint16_t firstFailedLine = 0;
volatile uint16_t testDone = 0;
volatile uint16_t diskFullError = 0;     // what FILEIO reports when the drive is full
volatile uint16_t missingFileError = 0;  // what FILEIO reports for a day without a file
// What FILEIO_Read() does when asked for one byte behind the end of a file:
volatile uint16_t boundaryReadCount = 99, boundaryReadError = 99;   // end at a sector boundary
volatile uint16_t midReadCount = 99, midReadError = 99;             // end inside a sector

#define CHECK(condition) Check((condition), __LINE__)

static void Check(bool ok, uint16_t line)
{
    testsRun++;
    if (!ok) {
        if (testsFailed == 0) firstFailedLine = line;
        testsFailed++;
    }
}

// --- RAM disk ----------------------------------------------------------------
#define SECTOR_SIZE     512
#define DISK_SECTORS    22      // 1 boot + 2 FAT + 1 root directory + 18 data
static uint8_t disk[DISK_SECTORS][SECTOR_SIZE];
static FILEIO_MEDIA_INFORMATION mediaInfo;

static bool RamDetect(void *p) { (void)p; return true; }
static bool RamDeinit(void *p) { (void)p; return true; }
static bool RamWriteProtect(void *p) { (void)p; return false; }

static FILEIO_MEDIA_INFORMATION *RamInit(void *p)
{
    (void)p;
    mediaInfo.errorCode = MEDIA_NO_ERROR;
    mediaInfo.validityFlags.value = 0;
    mediaInfo.validityFlags.bits.sectorSize = 1;
    mediaInfo.sectorSize = SECTOR_SIZE;
    mediaInfo.maxLUN = 0;
    return &mediaInfo;
}

static bool RamRead(void *p, uint32_t sector, uint8_t *buffer)
{
    (void)p;
    if (sector >= DISK_SECTORS) return false;
    memcpy(buffer, disk[sector], SECTOR_SIZE);
    return true;
}

static uint8_t RamWrite(void *p, uint32_t sector, uint8_t *buffer, bool allowWriteToZero)
{
    (void)p;
    if (sector >= DISK_SECTORS || (sector == 0 && !allowWriteToZero)) return false;
    memcpy(disk[sector], buffer, SECTOR_SIZE);
    return true;
}

static const FILEIO_DRIVE_CONFIG ramDrive =
{
    NULL, RamDetect, RamInit, RamDeinit, RamRead, RamWrite, RamWriteProtect
};

// Writes an empty FAT12 file system without partition table ("superfloppy").
static void FormatRamDisk(void)
{
    memset(disk, 0, sizeof(disk));
    uint8_t *b = disk[0];
    b[0] = 0xEB; b[1] = 0x3C; b[2] = 0x90;      // jump instruction
    memcpy(&b[3], "MSDOS5.0", 8);
    b[11] = 0x00; b[12] = 0x02;                 // 512 bytes per sector
    b[13] = 1;                                  // 1 sector per cluster
    b[14] = 1;                                  // 1 reserved sector (this one)
    b[16] = 2;                                  // 2 FAT copies
    b[17] = 16;                                 // 16 root entries = 1 sector
    b[19] = DISK_SECTORS;                       // total sectors (16 bit)
    b[21] = 0xF8;                               // media type
    b[22] = 1;                                  // 1 sector per FAT
    b[24] = 1; b[26] = 1;                       // sectors per track, heads
    b[36] = 0x80;                               // drive number
    b[38] = 0x29;                               // extended boot signature
    b[39] = 0x12; b[40] = 0x34; b[41] = 0x56; b[42] = 0x78;
    memcpy(&b[43], "NO NAME    ", 11);
    memcpy(&b[54], "FAT12   ", 8);
    b[510] = 0x55; b[511] = 0xAA;
    for (uint8_t fat = 1; fat <= 2; fat++) {
        disk[fat][0] = 0xF8; disk[fat][1] = 0xFF; disk[fat][2] = 0xFF;
    }
}

// --- helpers -------------------------------------------------------------------
static char readBuffer[256];

// Reads a whole file into readBuffer ('\0'-terminated). Returns false if it
// cannot be opened.
static bool ReadFile(const char *name)
{
    FILEIO_OBJECT f;
    readBuffer[0] = '\0';
    if (FILEIO_Open(&f, name, FILEIO_OPEN_READ) != FILEIO_RESULT_SUCCESS) return false;
    size_t n = FILEIO_Read(readBuffer, 1, sizeof(readBuffer) - 1, &f);
    readBuffer[n] = '\0';
    FILEIO_Close(&f);
    return true;
}

static FILEIO_ERROR_TYPE Append(uint16_t year, uint8_t month, uint8_t day,
                                uint8_t hour, uint8_t minute, uint16_t lux)
{
    LuxSample s = { { year, month, day }, hour, minute, lux };
    return LuxFile_Append('A', &s);
}

// Creates (or replaces) a file with exactly this text.
static bool WriteFile(const char *name, const char *text)
{
    FILEIO_OBJECT f;
    if (FILEIO_Open(&f, name, FILEIO_OPEN_WRITE | FILEIO_OPEN_CREATE | FILEIO_OPEN_TRUNCATE)
            != FILEIO_RESULT_SUCCESS) return false;
    size_t length = strlen(text);
    bool ok = (FILEIO_Write(text, 1, length, &f) == length);
    return (FILEIO_Close(&f) == FILEIO_RESULT_SUCCESS) && ok;
}

// Creates a file with "lines" sample lines (minute i has lux i * 3), with or
// without the header, written through one open file (fast).
static bool WriteLines(const char *name, uint16_t lines, bool withHeader)
{
    FILEIO_OBJECT f;
    char line[LUXCSV_LINE_LENGTH + 1];
    bool ok = true;
    if (FILEIO_Open(&f, name, FILEIO_OPEN_WRITE | FILEIO_OPEN_CREATE | FILEIO_OPEN_TRUNCATE)
            != FILEIO_RESULT_SUCCESS) return false;
    if (withHeader) {
        ok = (FILEIO_Write(LUXCSV_HEADER, 1, sizeof(LUXCSV_HEADER) - 1, &f) == sizeof(LUXCSV_HEADER) - 1);
    }
    for (uint16_t i = 0; i < lines && ok; i++) {
        LuxSample s = { { 2026, 1, 1 }, (uint8_t)(i / 60), (uint8_t)(i % 60), (uint16_t)(i * 3) };
        uint8_t length = LuxCsv_FormatLine(&s, line);
        ok = (FILEIO_Write(line, 1, length, &f) == length);
    }
    return (FILEIO_Close(&f) == FILEIO_RESULT_SUCCESS) && ok;
}

// Records what LuxFile_ReadDay() reports.
#define MAX_SEEN 8
static struct { uint8_t hour, minute; uint16_t lux; } seen[MAX_SEEN];
static uint16_t seenCount;
static uint32_t seenSum;

static void Collect(uint8_t hour, uint8_t minute, uint16_t lux, void *context)
{
    (*(uint16_t *)context)++;           // context = call counter of the test
    if (seenCount < MAX_SEEN) {
        seen[seenCount].hour = hour;
        seen[seenCount].minute = minute;
        seen[seenCount].lux = lux;
    }
    seenCount++;
    seenSum += lux;
}

static bool Seen(uint16_t index, uint8_t hour, uint8_t minute, uint16_t lux)
{
    return seen[index].hour == hour && seen[index].minute == minute && seen[index].lux == lux;
}

static bool IsDate(const Date *d, uint16_t year, uint8_t month, uint8_t day)
{
    return d->year == year && d->month == month && d->day == day;
}

// --- tests -------------------------------------------------------------------
static void TestWritePath(void)
{
    FormatRamDisk();
    // FILEIO_Initialize() returns true (1), although its header comment says
    // FILEIO_RESULT_SUCCESS (0); only "failure" counts as an error here.
    CHECK(FILEIO_Initialize() != FILEIO_RESULT_FAILURE);
    CHECK(FILEIO_DriveMount('A', &ramDrive, NULL) == FILEIO_ERROR_NONE);
    CHECK(FILEIO_FileSystemTypeGet('A') == FILEIO_FILE_SYSTEM_TYPE_FAT12);

    // 1. New file starts with the header lines.
    CHECK(Append(2026, 1, 1, 0, 0, 5) == FILEIO_ERROR_NONE);
    CHECK(ReadFile("20260101.CSV"));
    CHECK(strcmp(readBuffer, LUXCSV_HEADER "00:00,000005\r\n") == 0);

    // 2. Further samples are appended, no second header.
    CHECK(Append(2026, 1, 1, 0, 1, LUX_MAX) == FILEIO_ERROR_NONE);
    CHECK(ReadFile("20260101.CSV"));
    CHECK(strcmp(readBuffer, LUXCSV_HEADER "00:00,000005\r\n00:01,065534\r\n") == 0);

    // 3. A line cut off in the middle (stick pulled out) gets a line break
    //    before the next sample, so only the broken line is lost.
    FILEIO_OBJECT f;
    CHECK(FILEIO_Open(&f, "20260101.CSV", FILEIO_OPEN_WRITE | FILEIO_OPEN_APPEND) == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Write("00:0", 1, 4, &f) == 4);
    CHECK(FILEIO_Close(&f) == FILEIO_RESULT_SUCCESS);
    CHECK(Append(2026, 1, 1, 0, 2, 7) == FILEIO_ERROR_NONE);
    CHECK(ReadFile("20260101.CSV"));
    CHECK(strcmp(readBuffer, LUXCSV_HEADER "00:00,000005\r\n00:01,065534\r\n00:0\r\n00:02,000007\r\n") == 0);

    // 4. A new day gets its own file; the old file stays unchanged.
    CHECK(Append(2026, 1, 2, 23, 59, 1) == FILEIO_ERROR_NONE);
    CHECK(ReadFile("20260102.CSV"));
    CHECK(strcmp(readBuffer, LUXCSV_HEADER "23:59,000001\r\n") == 0);
    CHECK(ReadFile("20260101.CSV"));
    CHECK(strcmp(readBuffer, LUXCSV_HEADER "00:00,000005\r\n00:01,065534\r\n00:0\r\n00:02,000007\r\n") == 0);

    // 5. An existing but empty file also gets the header.
    CHECK(FILEIO_Open(&f, "20260103.CSV", FILEIO_OPEN_WRITE | FILEIO_OPEN_CREATE) == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Close(&f) == FILEIO_RESULT_SUCCESS);
    CHECK(Append(2026, 1, 3, 12, 0, 300) == FILEIO_ERROR_NONE);
    CHECK(ReadFile("20260103.CSV"));
    CHECK(strcmp(readBuffer, LUXCSV_HEADER "12:00,000300\r\n") == 0);

    // 6. The data is really on the drive: unmount, mount again, read.
    CHECK(FILEIO_DriveUnmount('A') == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_DriveMount('A', &ramDrive, NULL) == FILEIO_ERROR_NONE);
    CHECK(ReadFile("20260102.CSV"));
    CHECK(strcmp(readBuffer, LUXCSV_HEADER "23:59,000001\r\n") == 0);
}

// Uses the three day files left by TestWritePath(): 1, 2 and 3 January 2026.
static void TestListDays(void)
{
    Date days[8];
    uint8_t count = 99;
    uint16_t found = 99;

    // A day file created last but dated first: the directory order is not
    // the date order.
    CHECK(WriteFile("20251231.CSV", LUXCSV_HEADER "10:00,000001\r\n"));
    // Files that are not day files and must be ignored.
    CHECK(WriteFile("NOTES.CSV", "some notes"));            // other name
    CHECK(WriteFile("2026010.CSV", "00:00,000001\r\n"));    // 7 digits
    CHECK(WriteFile("20261340.CSV", "00:00,000001\r\n"));   // month 13
    CHECK(WriteFile("20260104.TXT", "00:00,000001\r\n"));   // other extension
    CHECK(WriteFile("ABCDEFGH.CSV", "00:00,000001\r\n"));   // 8 letters
    CHECK(WriteFile("20260105.CSV", ""));                   // empty day file

    CHECK(LuxFile_ListDays('A', days, 8, &count, &found) == FILEIO_ERROR_NONE);
    CHECK(count == 4 && found == 4);
    CHECK(IsDate(&days[0], 2025, 12, 31));                  // sorted ascending
    CHECK(IsDate(&days[1], 2026, 1, 1));
    CHECK(IsDate(&days[2], 2026, 1, 2));
    CHECK(IsDate(&days[3], 2026, 1, 3));

    // Less room than days: the newest ones are kept, still ascending.
    CHECK(LuxFile_ListDays('A', days, 2, &count, &found) == FILEIO_ERROR_NONE);
    CHECK(count == 2 && found == 4);
    CHECK(IsDate(&days[0], 2026, 1, 2) && IsDate(&days[1], 2026, 1, 3));

    CHECK(LuxFile_ListDays('A', days, 1, &count, NULL) == FILEIO_ERROR_NONE);
    CHECK(count == 1 && IsDate(&days[0], 2026, 1, 3));

    CHECK(LuxFile_ListDays('A', days, 0, &count, &found) == FILEIO_ERROR_NONE);
    CHECK(count == 0 && found == 4);

    // Free the clusters again for the following tests.
    CHECK(FILEIO_Remove("20251231.CSV") == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Remove("NOTES.CSV") == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Remove("2026010.CSV") == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Remove("20261340.CSV") == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Remove("20260104.TXT") == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Remove("ABCDEFGH.CSV") == FILEIO_RESULT_SUCCESS);
    FILEIO_Remove("20260105.CSV");

    CHECK(LuxFile_ListDays('A', days, 8, &count, &found) == FILEIO_ERROR_NONE);
    CHECK(count == 3 && found == 3);
}

static void TestReadDay(void)
{
    Date day10 = { 2026, 1, 10 };
    Date day20 = { 2026, 1, 20 };
    uint16_t calls = 0, samples = 99;

    // 1. Everything a real file can contain.
    CHECK(WriteFile("20260110.CSV",
        LUXCSV_HEADER
        "00:00,000010\r\n"
        "00:01,000020\r\n"
        "00:0\r\n"                          // cut off and repaired
        "00:02,000030\n"                    // LF only (edited on a PC)
        "00:02,000031\r\n"                  // the same minute again
        "12:30,070000\r\n"                  // above LUX_MAX: saturates
        "24:00,000001\r\n"                  // impossible hour
        "12:60,000001\r\n"                  // impossible minute
        "23:58,00012\r\n"                   // 5 digits: could be a cut-off value
        "this line is much too long to be a sample line\r\n"
        "\r\n"                              // empty line
        "23:59,000099"));                   // last line without line break
    seenCount = 0; seenSum = 0;
    CHECK(LuxFile_ReadDay('A', &day10, Collect, &calls, &samples) == FILEIO_ERROR_NONE);
    CHECK(samples == 6 && calls == 6 && seenCount == 6);
    CHECK(Seen(0, 0, 0, 10) && Seen(1, 0, 1, 20) && Seen(2, 0, 2, 30));
    CHECK(Seen(3, 0, 2, 31) && Seen(4, 12, 30, LUX_MAX) && Seen(5, 23, 59, 99));

    // 2. Handler and counter are optional.
    CHECK(LuxFile_ReadDay('A', &day10, NULL, NULL, NULL) == FILEIO_ERROR_NONE);
    CHECK(FILEIO_Remove("20260110.CSV") == FILEIO_RESULT_SUCCESS);

    // 3. A day without a file is "not found", not a drive error.
    samples = 99;
    FILEIO_ERROR_TYPE error = LuxFile_ReadDay('A', &day20, Collect, &calls, &samples);
    missingFileError = (uint16_t)error;
    CHECK(error != FILEIO_ERROR_NONE && LuxFile_IsNotFound(error));
    CHECK(samples == 0);
    CHECK(!LuxFile_IsNotFound(FILEIO_ERROR_NONE) && !LuxFile_IsNotFound(FILEIO_ERROR_BAD_SECTOR_READ));

    // 4. A file over several clusters: lines cross the 64-byte read chunks
    //    and the 512-byte sectors (17 + 100 * 14 = 1417 bytes).
    CHECK(WriteLines("20260110.CSV", 100, true));
    calls = 0; seenCount = 0; seenSum = 0;
    CHECK(LuxFile_ReadDay('A', &day10, Collect, &calls, &samples) == FILEIO_ERROR_NONE);
    CHECK(samples == 100 && seenSum == 14850ul);            // 3 * (0 + 1 + ... + 99)
    CHECK(Seen(0, 0, 0, 0) && Seen(7, 0, 7, 21));

    // 5. A file that ends exactly at a sector boundary: 256 lines without
    //    header = 3584 bytes = 7 sectors. FILEIO_Read() reports an error if
    //    asked for bytes behind such an end, so the reader must not do that.
    CHECK(WriteLines("20260110.CSV", 256, false));
    calls = 0; seenCount = 0; seenSum = 0;
    CHECK(LuxFile_ReadDay('A', &day10, Collect, &calls, &samples) == FILEIO_ERROR_NONE);
    CHECK(samples == 256 && seenSum == 97920ul);            // 3 * (0 + 1 + ... + 255)

    // Probe of the library behaviour the reader is built around (reported
    // by the test runner, not checked: it documents why LuxFile_ReadDay()
    // never asks for bytes behind the end of the file).
    FILEIO_OBJECT f;
    char byte;
    CHECK(FILEIO_Open(&f, "20260110.CSV", FILEIO_OPEN_READ) == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Seek(&f, 0, FILEIO_SEEK_END) == FILEIO_RESULT_SUCCESS);
    FILEIO_ErrorClear('A');
    boundaryReadCount = (uint16_t)FILEIO_Read(&byte, 1, 1, &f);
    boundaryReadError = (uint16_t)FILEIO_ErrorGet('A');
    FILEIO_Close(&f);
    CHECK(FILEIO_Open(&f, "20260102.CSV", FILEIO_OPEN_READ) == FILEIO_RESULT_SUCCESS);
    CHECK(FILEIO_Seek(&f, 0, FILEIO_SEEK_END) == FILEIO_RESULT_SUCCESS);
    FILEIO_ErrorClear('A');
    midReadCount = (uint16_t)FILEIO_Read(&byte, 1, 1, &f);
    midReadError = (uint16_t)FILEIO_ErrorGet('A');
    FILEIO_Close(&f);

    CHECK(FILEIO_Remove("20260110.CSV") == FILEIO_RESULT_SUCCESS);
}

static void TestFullDrive(void)
{
    // Fill all free clusters with one big file.
    static const char block[64] = { 0 };
    FILEIO_OBJECT f;
    CHECK(FILEIO_Open(&f, "FILL.BIN", FILEIO_OPEN_WRITE | FILEIO_OPEN_CREATE) == FILEIO_RESULT_SUCCESS);
    uint16_t guard = 0;
    while (FILEIO_Write(block, 1, sizeof(block), &f) == sizeof(block) && ++guard < 1000) { }
    FILEIO_Close(&f);
    CHECK(guard < 1000);                    // the drive really ran full

    // A new day file needs a new cluster: must fail with "drive full".
    FILEIO_ERROR_TYPE error = Append(2026, 1, 4, 8, 0, 42);
    diskFullError = (uint16_t)error;
    CHECK(error == FILEIO_ERROR_DRIVE_FULL || error == FILEIO_ERROR_DIR_FULL);

    // An existing file whose last cluster still has room can still grow.
    CHECK(Append(2026, 1, 2, 23, 59, 2) == FILEIO_ERROR_NONE);
}

// The test runner sets a breakpoint here, so it does not have to wait longer
// than the tests really take.
void __attribute__((noinline)) TestsFinished(void)
{
    Nop();
}

int main(void)
{
    TestWritePath();
    TestListDays();
    TestReadDay();
    TestFullDrive();
#ifdef FORCE_FAIL
    CHECK(false);   // self check of the test runner: this build must be reported as failed
#endif
    testDone = 0xA5A5;
    TestsFinished();
    while (1) {
        Nop();
    }
}
