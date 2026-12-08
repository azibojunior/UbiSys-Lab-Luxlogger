/* test_luxday.c - reads a complete day (1440 lines) and measures the CPU time
 *
 * TEST-SOURCES: LuxFile.c LuxCsv.c lib/mla_fileio/src/fileio.c
 * TEST-INCLUDES: config lib/mla_fileio/inc
 * TEST-PRINT: loadCpuMs readCpuMs sectorReads
 * TEST-WAIT: 180000
 *
 * Not part of the MPLAB X project. Build and run with tools/run_tests.ps1.
 * A full day file has 20177 bytes, more than the 16 KB of RAM of the PIC24,
 * so this drive is read-only and its sectors are calculated when they are
 * read: a FAT12 drive with one file, 20260101.CSV, whose minute m has the lux
 * value Value(m).
 *
 * loadCpuMs / readCpuMs: time the PIC24 needs for the file system and the
 * parsing of one day at 16 million instructions per second, WITHOUT the time
 * of the drive itself (here: calculating the sectors; on the board: the USB
 * transfers, which can only be measured on the board).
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
volatile uint16_t loadCpuMs = 0;         // LuxFile_LoadDay(): array of 1440 values
volatile uint16_t readCpuMs = 0;         // LuxFile_ReadDay(): one call per sample
volatile uint16_t sectorReads = 0;       // sector reads for one LuxFile_LoadDay()
static uint16_t readCounter = 0;         // counts every GeneratedRead()

#define CHECK(condition) Check((condition), __LINE__)

static void Check(bool ok, uint16_t line)
{
    testsRun++;
    if (!ok) {
        if (testsFailed == 0) firstFailedLine = line;
        testsFailed++;
    }
}

// --- instruction cycle counter (Timer2 + Timer3 as one 32-bit timer) ----------
#define CYCLES_PER_MS   16000ul         // FCY = 16 MHz on the board

static void CyclesStart(void)
{
    T2CON = 0;
    T3CON = 0;
    T2CONbits.T32 = 1;                  // prescaler 1:1, counts instruction cycles
    PR2 = 0xFFFF;
    PR3 = 0xFFFF;
    TMR3 = 0;
    TMR2 = 0;
    T2CONbits.TON = 1;
}

static uint32_t Cycles(void)
{
    uint16_t low = TMR2;                // reading TMR2 latches the high word
    uint16_t high = TMR3HLD;
    return ((uint32_t)high << 16) | low;
}

// --- generated read-only drive -------------------------------------------------
#define SECTOR_SIZE     512
#define HEADER_LENGTH   (sizeof(LUXCSV_HEADER) - 1)
#define FILE_BYTES      (HEADER_LENGTH + (uint32_t)MINUTES_PER_DAY * LUXCSV_LINE_LENGTH)   // 20177
#define FILE_CLUSTERS   ((FILE_BYTES + SECTOR_SIZE - 1) / SECTOR_SIZE)                      // 40
#define FIRST_DATA_SECTOR 4             // 1 boot + 2 FAT + 1 root directory
#define DISK_SECTORS    (FIRST_DATA_SECTOR + FILE_CLUSTERS)

static FILEIO_MEDIA_INFORMATION mediaInfo;
static uint32_t diskCycles;             // cycles spent inside GeneratedRead()

// The lux value of minute m in the generated file.
static uint16_t Value(uint16_t minute)
{
    return (uint16_t)(((uint32_t)minute * 37u + 11u) % 60000u);
}

static void SetFat12(uint8_t *fat, uint16_t entry, uint16_t value)
{
    uint16_t offset = entry + entry / 2;        // 1.5 bytes per entry
    if (entry & 1u) {
        fat[offset]     = (uint8_t)((fat[offset] & 0x0F) | ((value << 4) & 0xF0));
        fat[offset + 1] = (uint8_t)(value >> 4);
    } else {
        fat[offset]     = (uint8_t)(value & 0xFF);
        fat[offset + 1] = (uint8_t)((fat[offset + 1] & 0xF0) | ((value >> 8) & 0x0F));
    }
}

static bool GeneratedRead(void *p, uint32_t sector, uint8_t *b)
{
    (void)p;
    uint32_t start = Cycles();
    if (sector >= DISK_SECTORS) return false;
    readCounter++;
    memset(b, 0, SECTOR_SIZE);

    if (sector == 0) {                          // boot sector, see test_luxfile.c
        b[0] = 0xEB; b[1] = 0x3C; b[2] = 0x90;
        memcpy(&b[3], "MSDOS5.0", 8);
        b[11] = 0x00; b[12] = 0x02;
        b[13] = 1; b[14] = 1; b[16] = 2; b[17] = 16;
        b[19] = (uint8_t)DISK_SECTORS;
        b[21] = 0xF8; b[22] = 1; b[24] = 1; b[26] = 1;
        b[36] = 0x80; b[38] = 0x29;
        memcpy(&b[43], "NO NAME    ", 11);
        memcpy(&b[54], "FAT12   ", 8);
        b[510] = 0x55; b[511] = 0xAA;
    } else if (sector <= 2) {                   // both FAT copies: one chain 2 -> 3 -> ... -> end
        SetFat12(b, 0, 0xFF8);
        SetFat12(b, 1, 0xFFF);
        for (uint16_t cluster = 2; cluster < 2 + FILE_CLUSTERS; cluster++) {
            SetFat12(b, cluster, (cluster == 2 + FILE_CLUSTERS - 1) ? 0xFFF : cluster + 1);
        }
    } else if (sector == 3) {                   // root directory with the one file
        memcpy(&b[0], "20260101CSV", 11);
        b[11] = 0x20;                           // archive attribute
        b[26] = 2;                              // first cluster
        b[28] = (uint8_t)(FILE_BYTES & 0xFF);
        b[29] = (uint8_t)((FILE_BYTES >> 8) & 0xFF);
        b[30] = (uint8_t)((FILE_BYTES >> 16) & 0xFF);
    } else {                                    // file content
        uint32_t offset = (sector - FIRST_DATA_SECTOR) * (uint32_t)SECTOR_SIZE;
        char line[LUXCSV_LINE_LENGTH + 1];
        uint16_t lineInBuffer = 0xFFFF;
        for (uint16_t i = 0; i < SECTOR_SIZE && offset < FILE_BYTES; i++, offset++) {
            if (offset < HEADER_LENGTH) {
                b[i] = (uint8_t)LUXCSV_HEADER[offset];
                continue;
            }
            uint16_t minute = (uint16_t)((offset - HEADER_LENGTH) / LUXCSV_LINE_LENGTH);
            if (minute != lineInBuffer) {
                LuxSample s = { { 2026, 1, 1 }, (uint8_t)(minute / 60), (uint8_t)(minute % 60), Value(minute) };
                LuxCsv_FormatLine(&s, line);
                lineInBuffer = minute;
            }
            b[i] = (uint8_t)line[(offset - HEADER_LENGTH) % LUXCSV_LINE_LENGTH];
        }
    }
    diskCycles += Cycles() - start;
    return true;
}

static bool GeneratedDetect(void *p) { (void)p; return true; }
static bool GeneratedDeinit(void *p) { (void)p; return true; }
static bool GeneratedWriteProtect(void *p) { (void)p; return true; }
static uint8_t GeneratedWrite(void *p, uint32_t sector, uint8_t *buffer, bool allowWriteToZero)
{
    (void)p; (void)sector; (void)buffer; (void)allowWriteToZero;
    return false;                               // read-only drive
}

static FILEIO_MEDIA_INFORMATION *GeneratedInit(void *p)
{
    (void)p;
    mediaInfo.errorCode = MEDIA_NO_ERROR;
    mediaInfo.validityFlags.value = 0;
    mediaInfo.validityFlags.bits.sectorSize = 1;
    mediaInfo.sectorSize = SECTOR_SIZE;
    mediaInfo.maxLUN = 0;
    return &mediaInfo;
}

static const FILEIO_DRIVE_CONFIG generatedDrive =
{
    NULL, GeneratedDetect, GeneratedInit, GeneratedDeinit, GeneratedRead, GeneratedWrite, GeneratedWriteProtect
};

// --- tests -------------------------------------------------------------------
static uint16_t lux[MINUTES_PER_DAY];
static uint32_t streamSum;
static uint16_t streamOutOfOrder;
static uint16_t streamNext;

static void CheckStream(uint8_t hour, uint8_t minute, uint16_t value, void *context)
{
    (void)context;
    uint16_t minuteOfDay = (uint16_t)hour * 60u + minute;
    if (minuteOfDay != streamNext) streamOutOfOrder++;      // must come in file order
    streamNext = minuteOfDay + 1;
    streamSum += value;
}

// The test runner sets a breakpoint here, so it does not have to wait longer
// than the tests really take.
void __attribute__((noinline)) TestsFinished(void)
{
    Nop();
}

int main(void)
{
    Date day = { 2026, 1, 1 };
    Date days[4];
    uint8_t count = 0;
    uint16_t found = 0, samples = 0;

    CyclesStart();
    FILEIO_Initialize();
    CHECK(FILEIO_DriveMount('A', &generatedDrive, NULL) == FILEIO_ERROR_NONE);
    CHECK(FILEIO_FileSystemTypeGet('A') == FILEIO_FILE_SYSTEM_TYPE_FAT12);

    CHECK(LuxFile_ListDays('A', days, 4, &count, &found) == FILEIO_ERROR_NONE);
    CHECK(count == 1 && found == 1);
    CHECK(days[0].year == 2026 && days[0].month == 1 && days[0].day == 1);

#ifndef FORCE_FAIL  // the self check of the runner does not need the slow part
    // 1. The whole day into an array: every single minute must be right.
    readCounter = 0;
    diskCycles = 0;
    uint32_t start = Cycles();
    FILEIO_ERROR_TYPE error = LuxFile_LoadDay('A', &day, lux, &samples);
    uint32_t total = Cycles() - start;
    loadCpuMs = (uint16_t)((total - diskCycles) / CYCLES_PER_MS);
    sectorReads = readCounter;
    CHECK(error == FILEIO_ERROR_NONE);
    CHECK(samples == MINUTES_PER_DAY);
    uint16_t wrong = 0;
    uint32_t expectedSum = 0;
    for (uint16_t m = 0; m < MINUTES_PER_DAY; m++) {
        if (lux[m] != Value(m)) wrong++;
        expectedSum += Value(m);
    }
    CHECK(wrong == 0);
    CHECK(sectorReads >= FILE_CLUSTERS);        // every sector of the file was read

    // 2. The same day sample by sample, without the array.
    diskCycles = 0;
    streamSum = 0; streamOutOfOrder = 0; streamNext = 0;
    start = Cycles();
    error = LuxFile_ReadDay('A', &day, CheckStream, NULL, &samples);
    total = Cycles() - start;
    readCpuMs = (uint16_t)((total - diskCycles) / CYCLES_PER_MS);
    CHECK(error == FILEIO_ERROR_NONE);
    CHECK(samples == MINUTES_PER_DAY);
    CHECK(streamSum == expectedSum);
    CHECK(streamOutOfOrder == 0 && streamNext == MINUTES_PER_DAY);

    // 3. A day without a file.
    Date other = { 2026, 1, 2 };
    error = LuxFile_LoadDay('A', &other, lux, &samples);
    CHECK(LuxFile_IsNotFound(error) && samples == 0);
    CHECK(lux[0] == LUX_NONE && lux[MINUTES_PER_DAY - 1] == LUX_NONE);
#endif

#ifdef FORCE_FAIL
    (void)day; (void)samples; (void)lux; (void)CheckStream;     // unused in this build
    CHECK(false);   // self check of the test runner: this build must be reported as failed
#endif
    testDone = 0xA5A5;
    TestsFinished();
    while (1) {
        Nop();
    }
}
