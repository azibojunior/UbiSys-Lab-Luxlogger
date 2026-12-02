/* test_luxfile.c - tests for LuxFile.c with the real FILEIO library on a RAM disk
 *
 * TEST-SOURCES: LuxFile.c LuxCsv.c lib/mla_fileio/src/fileio.c
 * TEST-INCLUDES: config lib/mla_fileio/inc
 * TEST-PRINT: diskFullError
 *
 * Not part of the MPLAB X project. Build and run with tools/run_tests.ps1.
 * A tiny FAT12 drive (22 sectors of 512 bytes = 11 KB) lives in RAM, so the
 * whole write path (open, header, repair of a cut-off line, day change, full
 * drive) runs through the same FILEIO code as on the USB stick.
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

int main(void)
{
    TestWritePath();
    TestFullDrive();
#ifdef FORCE_FAIL
    CHECK(false);   // self check of the test runner: this build must be reported as failed
#endif
    testDone = 0xA5A5;
    while (1) {
        Nop();
    }
}
