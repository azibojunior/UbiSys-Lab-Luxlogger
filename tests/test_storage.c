/* test_storage.c - tests for Storage.c: stick states, waiting samples, errors
 *
 * TEST-SOURCES: Storage.c LuxQueue.c LuxFile.c LuxCsv.c lib/mla_fileio/src/fileio.c tests/RamDisk.c
 * TEST-INCLUDES: config lib/mla_usb/inc lib/mla_fileio/inc
 * TEST-DEFINES: STORAGE_BUFFER_SAMPLES=16
 * TEST-PRINT: writeCpuUs stackBytes
 * TEST-WAIT: 120000
 *
 * Not part of the MPLAB X project. Build and run with tools/run_tests.ps1.
 * Storage.c is compiled unchanged; only the layers below it are replaced:
 *  - the USB host stack by the functions at the end of this file. The test
 *    decides when a stick is plugged in or pulled out and sends the same
 *    events to USB_ApplicationEventHandler() as the real stack does,
 *  - the stick by the RAM disk (tests/RamDisk.c), which can be told to fail.
 * So the decisions of Storage.c (states, waiting samples and their order,
 * retries after a failed write, full stick, broken file system) are checked
 * without a board. The buffer holds 16 samples here instead of 240, so it is
 * full quickly; tests/test_luxqueue.c checks the queue with 240.
 *
 * writeCpuUs: longest Storage_Tasks() call that wrote one sample, in
 *   microseconds at 16 MHz. Without the USB transfers: the RAM disk only
 *   copies memory, a real stick needs more time (measured on the board).
 * stackBytes: the most stack the tests needed, measured by filling the free
 *   stack with a pattern first.
 */
#include <xc.h>
#include <string.h>
#include "../Storage.h"
#include "../LuxCsv.h"
#include "../Clock.h"
#include "usb.h"
#include "usb_host_msd.h"
#include "usb_host_msd_scsi.h"
#include "fileio.h"
#include "RamDisk.h"

volatile uint16_t testsRun = 0;
volatile uint16_t testsFailed = 0;
volatile uint16_t firstFailedLine = 0;
volatile uint16_t testDone = 0;
volatile uint16_t writeCpuUs = 0;
volatile uint16_t stackBytes = 0;

#define CHECK(condition) Check((condition), __LINE__)

static void Check(bool ok, uint16_t line)
{
    testsRun++;
    if (!ok) {
        if (testsFailed == 0) firstFailedLine = line;
        testsFailed++;
    }
}

// --- the fake USB stick -------------------------------------------------------------
#define STICK_ADDRESS   1
static bool     stickPresent = false;
static uint16_t mountAttempts = 0;      // media initialisations = mount attempts

static void PlugIn(void)
{
    stickPresent = true;
    USB_ApplicationEventHandler(STICK_ADDRESS, (USB_EVENT)EVENT_MSD_ATTACH, NULL, 0);
}

static void PullOut(void)
{
    stickPresent = false;
    USB_ApplicationEventHandler(STICK_ADDRESS, EVENT_VBUS_RELEASE_POWER, NULL, 0);
}

// --- instruction cycle counter (Timer2 + Timer3 as one 32-bit timer) ----------------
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

// --- helpers --------------------------------------------------------------------------
static uint32_t maxWriteCycles = 0;

// Calls Storage_Tasks() like the main loop does, and measures the calls that
// wrote a sample.
static void Tasks(uint16_t calls)
{
    while (calls-- > 0) {
        StorageInfo before, after;
        Storage_GetInfo(&before);
        uint32_t start = Cycles();
        Storage_Tasks();
        uint32_t used = Cycles() - start;
        Storage_GetInfo(&after);
        if (after.samplesSaved != before.samplesSaved && used > maxWriteCycles) {
            maxWriteCycles = used;
        }
    }
}

static StorageInfo Info(void)
{
    StorageInfo i;
    Storage_GetInfo(&i);
    return i;
}

// A sample of 2026-01-<day> at the given minute of the day.
static bool Add(uint8_t day, uint16_t minuteOfDay, uint16_t lux)
{
    LuxSample s = { { 2026, 1, day }, (uint8_t)(minuteOfDay / 60u), (uint8_t)(minuteOfDay % 60u), lux };
    return Storage_Append(&s);
}

// What Storage_ReadDay() reports.
#define MAX_READ 32
static uint16_t readMinute[MAX_READ], readLux[MAX_READ];
static uint16_t readCount;

static void Collect(uint8_t hour, uint8_t minute, uint16_t lux, void *context)
{
    (void)context;
    if (readCount < MAX_READ) {
        readMinute[readCount] = (uint16_t)(hour * 60u + minute);
        readLux[readCount] = lux;
    }
    readCount++;
}

static bool ReadDay(uint8_t day)
{
    Date d = { 2026, 1, day };
    uint16_t samples = 0xFFFF;
    readCount = 0;
    bool ok = Storage_ReadDay(d, Collect, NULL, &samples);
    return ok && samples == readCount;
}

// True if the file of the day holds exactly the minutes first..last, each once
// and in order, with lux = luxBase + minute.
static bool DayHolds(uint8_t day, uint16_t first, uint16_t last, uint16_t luxBase)
{
    if (!ReadDay(day) || readCount != last - first + 1u || readCount > MAX_READ) {
        return false;
    }
    for (uint16_t i = 0; i < readCount; i++) {
        if (readMinute[i] != first + i || readLux[i] != luxBase + first + i) {
            return false;
        }
    }
    return true;
}

// --- tests ------------------------------------------------------------------------------
static void TestNoStick(void)
{
    RamDisk_Format();
    stickPresent = false;
    Storage_Init();
    Tasks(3);
    CHECK(Info().state == STORAGE_NO_STICK);

    // Without a stick the samples are taken and wait in RAM.
    CHECK(Add(1, 0, 0));
    CHECK(Add(1, 1, 1));
    CHECK(Add(1, 2, 2));
    StorageInfo i = Info();
    CHECK(i.samplesWaiting == 3 && i.samplesSaved == 0 && i.samplesMissed == 0);

    // Invalid samples are refused and counted, the waiting ones stay.
    LuxSample bad = { { 2026, 13, 1 }, 0, 0, 0 };
    CHECK(!Storage_Append(&bad));
    CHECK(!Storage_Append(NULL));
    i = Info();
    CHECK(i.samplesWaiting == 3 && i.samplesMissed == 2);
    CHECK(i.lastError == STORAGE_ERR_INVALID_SAMPLE);

    // Nothing to read without a stick.
    Date days[4];
    CHECK(Storage_ListDays(days, 4) == 0);
    CHECK(!ReadDay(1));
    Tasks(3);
    CHECK(Info().samplesWaiting == 3);
}

static void TestFirstStick(void)
{
    PlugIn();
    Tasks(1);                                   // this call only mounts
    StorageInfo i = Info();
    CHECK(i.state == STORAGE_READY && i.mountCount == 1 && i.fatType == 12);
    CHECK(i.samplesWaiting == 3 && i.samplesSaved == 0);
    CHECK(i.lastError == STORAGE_ERR_NONE);     // the mount cleared the old message

    Tasks(1);                                   // one sample per call
    i = Info();
    CHECK(i.samplesSaved == 1 && i.samplesWaiting == 2);
    CHECK(strcmp(i.lastFile, "20260101.CSV") == 0);
    Tasks(2);
    i = Info();
    CHECK(i.samplesSaved == 3 && i.samplesWaiting == 0);
    Tasks(2);                                   // nothing left to write
    CHECK(Info().samplesSaved == 3);
    CHECK(DayHolds(1, 0, 2, 0));

    // Normal operation: written in the next call.
    CHECK(Add(1, 3, 3));
    CHECK(Info().samplesWaiting == 1);
    Tasks(1);
    i = Info();
    CHECK(i.samplesWaiting == 0 && i.samplesSaved == 4);
}

static void TestPulledOutWhileCatchingUp(void)
{
    PullOut();
    Tasks(1);
    CHECK(Info().state == STORAGE_NO_STICK);
    CHECK(!ReadDay(1));

    bool accepted = true;
    for (uint16_t m = 4; m <= 9; m++) accepted &= Add(1, m, m);
    CHECK(accepted);
    CHECK(Info().samplesWaiting == 6);

    PlugIn();
    Tasks(1);                                   // mount
    CHECK(Info().state == STORAGE_READY && Info().mountCount == 2);
    Tasks(2);                                   // minutes 4 and 5
    CHECK(Info().samplesWaiting == 4);

    PullOut();                                  // pulled out before it caught up
    Tasks(1);
    CHECK(Info().state == STORAGE_NO_STICK && Info().samplesWaiting == 4);
    CHECK(Add(1, 10, 10));

    PlugIn();
    Tasks(1 + 5);
    StorageInfo i = Info();
    CHECK(i.mountCount == 3 && i.samplesWaiting == 0);
    CHECK(i.samplesSaved == 11 && i.samplesMissed == 2);    // 2 = the invalid ones
    CHECK(DayHolds(1, 0, 10, 0));               // every minute once, in order
}

static void TestBufferFull(void)
{
    PullOut();
    Tasks(1);
    uint16_t missedBefore = Info().samplesMissed;
    bool accepted = true;
    for (uint16_t m = 0; m < STORAGE_BUFFER_SAMPLES + 5u; m++) accepted &= Add(2, m, 100 + m);
    CHECK(accepted);                            // a new sample is always taken
    StorageInfo i = Info();
    CHECK(i.samplesWaiting == STORAGE_BUFFER_SAMPLES);
    CHECK(i.samplesMissed == missedBefore + 5u); // ... and the 5 oldest were dropped

    PlugIn();
    Tasks(1 + STORAGE_BUFFER_SAMPLES);
    CHECK(Info().samplesWaiting == 0);
    CHECK(DayHolds(2, 5, STORAGE_BUFFER_SAMPLES + 4u, 100));
}

static void TestDayChange(void)
{
    CHECK(Add(2, 1439, 100 + 1439));            // 23:59 of 2 January
    CHECK(Add(3, 0, 200));                      // 00:00 of 3 January
    Tasks(2);
    CHECK(strcmp(Info().lastFile, "20260103.CSV") == 0);
    CHECK(ReadDay(2) && readCount == STORAGE_BUFFER_SAMPLES + 1u
          && readMinute[readCount - 1u] == 1439 && readLux[readCount - 1u] == 100 + 1439);
    CHECK(DayHolds(3, 0, 0, 200));

    Date days[4];
    uint8_t n = Storage_ListDays(days, 4);
    CHECK(n == 3 && days[0].day == 1 && days[1].day == 2 && days[2].day == 3);
}

static void TestWriteFails(void)
{
    uint16_t missedBefore = Info().samplesMissed;
    ramDiskFailWrites = true;
    CHECK(Add(3, 1, 201));
    Tasks(1);                                   // first failed write
    StorageInfo i = Info();
    CHECK(i.state == STORAGE_READY && i.lastError == STORAGE_ERR_FILE);
    CHECK(i.samplesWaiting == 1);               // the sample is not lost

    // No new attempt before the next sample arrives.
    uint16_t writes = ramDiskWrites, reads = ramDiskReads;
    Tasks(5);
    CHECK(ramDiskWrites == writes && ramDiskReads == reads);
    CHECK(Info().state == STORAGE_READY);

    CHECK(Add(3, 2, 202));
    Tasks(1);                                   // second failed write
    CHECK(Info().state == STORAGE_READY);
    CHECK(Add(3, 3, 203));
    Tasks(1);                                   // third: the stick counts as unusable
    i = Info();
    CHECK(i.state == STORAGE_ERROR && i.samplesWaiting == 3);
    // FILEIO reports the later attempts as "directory full"; Storage.c saw
    // the failed sector writes and reports what really happened.
    CHECK(i.lastError == STORAGE_ERR_FILE && i.fileioError == FILEIO_ERROR_WRITE);
    CHECK(i.samplesMissed == missedBefore);     // failed writes lose nothing

    ramDiskFailWrites = false;
    Tasks(3);                                   // no writes in STORAGE_ERROR
    CHECK(Info().state == STORAGE_ERROR && Info().samplesWaiting == 3);

    // Taking the stick out and in again gives it a new chance.
    PullOut();
    Tasks(1);
    PlugIn();
    Tasks(1 + 3);
    i = Info();
    CHECK(i.state == STORAGE_READY && i.samplesWaiting == 0);
    CHECK(i.lastError == STORAGE_ERR_NONE);
    CHECK(DayHolds(3, 0, 3, 200));              // 00:00 to 00:03, each once
}

static void TestStickFull(void)
{
    // Fill all free clusters with one big file, through the drive of Storage.c.
    static const char block[64] = { 0 };
    FILEIO_OBJECT f;
    CHECK(FILEIO_Open(&f, "FILL.BIN", FILEIO_OPEN_WRITE | FILEIO_OPEN_CREATE) == FILEIO_RESULT_SUCCESS);
    uint16_t guard = 0;
    while (FILEIO_Write(block, 1, sizeof(block), &f) == sizeof(block) && ++guard < 1000) { }
    FILEIO_Close(&f);
    CHECK(guard < 1000);                        // the drive really ran full

    CHECK(Add(4, 0, 300));                      // a new day needs a new cluster
    Tasks(1);
    StorageInfo i = Info();
    CHECK(i.state == STORAGE_ERROR && i.lastError == STORAGE_ERR_STICK_FULL);
    CHECK(i.fileioError == FILEIO_ERROR_DRIVE_FULL || i.fileioError == FILEIO_ERROR_DIR_FULL);
    CHECK(i.samplesWaiting == 1);
    CHECK(DayHolds(1, 0, 10, 0));               // a full stick can still be read

    CHECK(Add(4, 1, 301));
    Tasks(2);
    CHECK(Info().state == STORAGE_ERROR && Info().samplesWaiting == 2);

    // An empty stick takes the waiting samples.
    PullOut();
    Tasks(1);
    RamDisk_Format();
    PlugIn();
    Tasks(1 + 2);
    i = Info();
    CHECK(i.state == STORAGE_READY && i.samplesWaiting == 0);
    CHECK(DayHolds(4, 0, 1, 300));
}

static void TestReadFails(void)
{
    // A stick that cannot be read must still be written to.
    ramDiskFailReads = true;
    bool allFailed = true;
    for (uint8_t k = 0; k < 2u * STORAGE_MAX_FILE_ERRORS; k++) allFailed &= !ReadDay(4);
    ramDiskFailReads = false;
    StorageInfo i = Info();
    CHECK(allFailed);
    CHECK(i.state == STORAGE_READY);            // failed reads never lock out the stick
    // ... but they are reported, although FILEIO calls them "file not found".
    CHECK(i.lastError == STORAGE_ERR_FILE && i.fileioError == FILEIO_ERROR_BAD_SECTOR_READ);

    // The same for the list of days: FILEIO reports "end of directory".
    Date days[4];
    ramDiskFailReads = true;
    uint8_t listed = Storage_ListDays(days, 4);
    ramDiskFailReads = false;
    i = Info();
    CHECK(listed == 0 && i.lastError == STORAGE_ERR_FILE && i.state == STORAGE_READY);
    CHECK(Storage_ListDays(days, 4) == 1 && days[0].day == 4);
    CHECK(DayHolds(4, 0, 1, 300));              // and reading works again

    CHECK(Add(4, 2, 302));
    Tasks(1);
    i = Info();
    CHECK(i.samplesWaiting == 0 && i.lastError == STORAGE_ERR_NONE);   // a good write clears it
    CHECK(DayHolds(4, 0, 2, 300));
}

static void TestBrokenFileSystem(void)
{
    PullOut();
    Tasks(1);
    RamDisk_Erase();                            // e.g. an exFAT or unformatted stick
    CHECK(Add(5, 0, 400));

    uint16_t attempts = mountAttempts;
    PlugIn();
    Tasks(1);
    StorageInfo i = Info();
    CHECK(i.state == STORAGE_ERROR && i.lastError == STORAGE_ERR_MOUNT);
    CHECK(mountAttempts > attempts);
    attempts = mountAttempts;
    Tasks(5);
    CHECK(mountAttempts == attempts);           // no new attempt with the same stick
    CHECK(Info().state == STORAGE_ERROR && Info().samplesWaiting == 1);
    CHECK(!ReadDay(1));                         // nothing mounted, nothing to read

    PullOut();
    Tasks(1);
    CHECK(Info().state == STORAGE_NO_STICK);
    RamDisk_Format();
    PlugIn();
    Tasks(1 + 1);
    i = Info();
    CHECK(i.state == STORAGE_READY && i.samplesWaiting == 0);
    CHECK(DayHolds(5, 0, 0, 400));
}

static void TestReportedFailedButWritten(void)
{
    // How many sector writes one sample needs (the file of day 5 exists).
    uint16_t before = ramDiskWrites;
    CHECK(Add(5, 1, 401));
    Tasks(1);
    uint16_t writesPerSample = ramDiskWrites - before;
    CHECK(writesPerSample > 0 && Info().samplesWaiting == 0);

    // The last write of the next sample reaches the stick, but the stick
    // reports a failure (on the board: pulled out at the end of the write).
    ramDiskStoredButFailedWrite = ramDiskWrites + writesPerSample;
    CHECK(Add(5, 2, 402));
    Tasks(1);
    ramDiskStoredButFailedWrite = 0;
    StorageInfo i = Info();
    CHECK(i.samplesWaiting == 1 && i.lastError == STORAGE_ERR_FILE);

    // The next attempt finds the line already in the file and does not
    // write it again.
    CHECK(Add(5, 3, 403));
    Tasks(2);
    i = Info();
    CHECK(i.samplesWaiting == 0 && i.lastError == STORAGE_ERR_NONE);
    CHECK(DayHolds(5, 0, 3, 400));              // 00:02 only once
}

// --- stack meter --------------------------------------------------------------------------
#define STACK_PATTERN   0x5AA5u
#define STACK_MARGIN    64u             // bytes above the stack pointer left untouched
static uint16_t stackStart;

// Fills the free stack above the current stack pointer with the pattern.
// Inline in main(): a function of its own would overwrite its own frame.
#define PAINT_STACK() do {                                                  \
        __asm__ volatile ("mov w15, %0" : "=r"(stackStart));                \
        for (uint16_t *p = (uint16_t *)(stackStart + STACK_MARGIN);         \
             p < (uint16_t *)SPLIM; p++) *p = STACK_PATTERN;                \
    } while (0)

// The highest word that no longer holds the pattern = the deepest point.
static uint16_t StackUsed(void)
{
    uint16_t *p = (uint16_t *)SPLIM - 1;
    while (p > (uint16_t *)(stackStart + STACK_MARGIN) && *p == STACK_PATTERN) p--;
    return (uint16_t)((uint16_t)p + 2u - stackStart);
}

// The test runner sets a breakpoint here, so it does not have to wait longer
// than the tests really take.
void __attribute__((noinline)) TestsFinished(void)
{
    Nop();
}

int main(void)
{
    PAINT_STACK();
    CyclesStart();
    TestNoStick();
    TestFirstStick();
    TestPulledOutWhileCatchingUp();
    TestBufferFull();
    TestDayChange();
    TestWriteFails();
    TestStickFull();
    TestReadFails();
    TestBrokenFileSystem();
    TestReportedFailedButWritten();
    writeCpuUs = (uint16_t)(maxWriteCycles / 16u);
    stackBytes = StackUsed();
#ifdef FORCE_FAIL
    CHECK(false);   // self check of the test runner: this build must be reported as failed
#endif
    testDone = 0xA5A5;
    TestsFinished();
    while (1) {
        Nop();
    }
}

// --- replacements for the USB host stack ------------------------------------------------
// Storage.c calls these; on the board they come from lib/mla_usb.
bool USBHostInit(unsigned long flags) { (void)flags; return true; }
void USBHostTasks(void) { }
void USBHostMSDTasks(void) { }
void USB_HostInterruptHandler(void) { }

uint8_t USBHostMSDSCSIMediaDetect(uint8_t *address)
{
    (void)address;
    return stickPresent;
}

FILEIO_MEDIA_INFORMATION *USBHostMSDSCSIMediaInitialize(uint8_t *address)
{
    (void)address;
    mountAttempts++;
    return RamDisk_MediaInitialize();
}

bool USBHostMSDSCSIMediaDeinitialize(void *mediaConfig)
{
    (void)mediaConfig;
    return true;
}

uint8_t USBHostMSDSCSISectorRead(uint8_t *address, uint32_t sectorAddress, uint8_t *dataBuffer)
{
    (void)address;
    return stickPresent && RamDisk_Read(sectorAddress, dataBuffer);
}

uint8_t USBHostMSDSCSISectorWrite(uint8_t *address, uint32_t sectorAddress, uint8_t *dataBuffer,
                                  uint8_t allowWriteToZero)
{
    (void)address;
    return stickPresent && RamDisk_Write(sectorAddress, dataBuffer, allowWriteToZero != 0);
}

uint8_t USBHostMSDSCSIWriteProtectState(uint8_t *address)
{
    (void)address;
    return 0;
}

// Storage.c stamps the files with the time of the clock.
void Clock_Now(DateTime *now)
{
    now->date.year = 2026;
    now->date.month = 1;
    now->date.day = 1;
    now->hour = 12;
    now->minute = 0;
    now->second = 0;
}
