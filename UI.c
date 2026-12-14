/* UI.c - screens, touch input and status LED (part C)
 *
 * >>> STUB <<<  See UI.h. Replace this file with the real user interface.
 *
 * Two test screens for the USB part; the CENTER pad switches between them.
 *
 * Status screen (text rows 0..7):
 *   0  UI STUB   CENTER:days     (or "FAST x60 CENTER:days" in the fast test)
 *   1  Wait <n> Write <n>ms      samples waiting in RAM / time of one write
 *   2  USB: <state>
 *   3  <last error, if any>
 *   4  Saved <n> Miss <n>        samples written / lost (invalid or buffer full)
 *   5  File <name of the last written file>
 *   6  Lux <value> (pot)
 *   7  <date> <time>
 *
 * Days screen: the days found on the stick, one at a time.
 *   0  DAY <n> OF <count>
 *   1  <date>
 *   2  Samples <n>
 *   3  Min <n> Max <n>
 *   4  Avg <n>
 *   5  Load <n> ms               time Storage_ReadDay() took for this day
 *   6  LEFT/RIGHT:other day
 *   7  UP:reload CENTER:back     UP reads the list of days again
 * The pad names are written in full: the abbreviations "U" and "C" were not
 * understood in the test on the board.
 *
 * Hardware resources used by the stub: Timer3 (stopwatch for the load time
 * and for the write time).
 */
#include <xc.h>
#include <stddef.h>
#include <string.h>
#include "UI.h"
#include "TextDisplay.h"
#include "SH1101A.h"
#include "RGBLeds.h"
#include "TouchSense.h"     // buttons[]: up, right, down, left, center
#include "Storage.h"
#include "Sensor.h"
#include "Clock.h"

#define LED_LEVEL       40      // 0..255, kept low so the LED does not dazzle
#define LINE_BUFFER     32      // longer than a row (21): Text_PrintLine() cuts off
#define MAX_DAYS        16      // the newest days shown on the days screen
#define PRESS_PASSES    3       // a pad counts as pressed after this many passes in a row
#define DAYS_HINT_ROW   6       // days screen: rows 6 and 7 name the pads, rows 0..5 show the day

enum { PAD_UP = 0, PAD_RIGHT, PAD_DOWN, PAD_LEFT, PAD_CENTER };

// CLOCK_STUB_SPEEDUP is only visible here when it is passed to the compiler
// (tools\build.ps1 -FastClock). Then the clock runs 60 times faster and the
// time row is redrawn once per simulated minute instead of every second.
#define STRINGIFY_(x)   #x
#define STRINGIFY(x)    STRINGIFY_(x)
#if defined(CLOCK_STUB_SPEEDUP) && (CLOCK_STUB_SPEEDUP > 1)
#define FAST_CLOCK  1
#define TITLE       "FAST x" STRINGIFY(CLOCK_STUB_SPEEDUP) " CENTER:days"
#else
#define FAST_CLOCK  0
#define TITLE       "UI STUB   CENTER:days"
#endif

typedef enum { SCREEN_STATUS, SCREEN_DAYS } Screen;

static Screen      screen = SCREEN_STATUS;
static StorageInfo shownInfo;                   // what the status screen shows
static uint8_t     shownTimeKey = 0xFF;
static bool        infoValid = false;
static StorageState ledState;                   // what the LED shows (on both screens)
static bool        ledValid = false;

// Write time (row 1), measured from outside: the stopwatch runs from the end
// of one UI_Update() to the start of the next, i.e. over the rest of the main
// loop (delay(10), touch pads, Storage_Tasks(), logging). A pass in which
// Storage_Tasks() wrote one sample, minus the shortest pass without a write,
// is the time of one write. Reset at every mount: the value is for this stick.
static bool        passTimed = false;           // the stopwatch runs since the last UI_Update()
static uint16_t    idlePassMs = 0xFFFF;         // shortest pass without a write
static uint16_t    writePassMs = 0;             // longest pass with a write, 0 = none yet
static uint16_t    lastSaved, lastMounts;
static uint16_t    shownWait = 0xFFFF, shownWriteMs = 0xFFFF;

static uint8_t     pressCount[NUM_TOUCHPADS];
static Date        days[MAX_DAYS];
static uint8_t     dayCount = 0;
static uint8_t     daySelected = 0;

// --- small text helpers (no printf, see LuxCsv.c) ----------------------------
static char *PutUInt(char *dst, uint16_t value, uint8_t digits)
{
    for (int8_t i = (int8_t)digits - 1; i >= 0; i--) {
        dst[i] = (char)('0' + (value % 10u));
        value /= 10u;
    }
    return dst + digits;
}

static char *PutText(char *dst, const char *text)
{
    while (*text) *dst++ = *text++;
    return dst;
}

static char *PutDate(char *dst, const Date *d)
{
    dst = PutUInt(dst, d->year, 4);  *dst++ = '-';
    dst = PutUInt(dst, d->month, 2); *dst++ = '-';
    return PutUInt(dst, d->day, 2);
}

// --- touch pads ----------------------------------------------------------------
// True exactly once per touch: when the pad has been seen pressed for
// PRESS_PASSES passes in a row (filters short glitches).
static bool Pressed(uint8_t pad)
{
    if (!buttons[pad]) {
        pressCount[pad] = 0;
        return false;
    }
    if (pressCount[pad] < 255) pressCount[pad]++;
    return pressCount[pad] == PRESS_PASSES;
}

// --- stopwatch (Timer3, 16 us per tick at FCY = 16 MHz) --------------------------
static void StopwatchStart(void)
{
    T3CON = 0;
    T3CONbits.TCKPS = 0b11;     // prescaler 1:256
    PR3 = 0xFFFF;
    TMR3 = 0;
    IFS0bits.T3IF = 0;
    T3CONbits.TON = 1;
}

// Returns the milliseconds since StopwatchStart(), 0xFFFF if more than 1048 ms.
static uint16_t StopwatchStopMs(void)
{
    T3CONbits.TON = 0;
    if (IFS0bits.T3IF) return 0xFFFF;
    return (uint16_t)((uint32_t)TMR3 * 2u / 125u);      // ticks * 16 / 1000
}

// --- write time ------------------------------------------------------------------
// Called at the start of UI_Update() with the current storage info.
static void MeasurePass(const StorageInfo *info)
{
    if (passTimed) {
        uint16_t ms = StopwatchStopMs();
        uint16_t written = (uint16_t)(info->samplesSaved - lastSaved);
        if (info->mountCount != lastMounts) {
            writePassMs = 0;                // new stick; the mount pass itself does not count
        } else if (written == 1) {
            if (ms > writePassMs) writePassMs = ms;
        } else if (written == 0) {
            if (ms < idlePassMs) idlePassMs = ms;
        }
    }
    lastSaved = info->samplesSaved;
    lastMounts = info->mountCount;
}

// The longest write on this stick in ms; 0 = none yet, 0xFFFF = more than 1 s.
static uint16_t WriteMs(void)
{
    if (writePassMs == 0 || idlePassMs == 0xFFFF) return 0;
    if (writePassMs == 0xFFFF) return 0xFFFF;
    return (writePassMs > idlePassMs) ? (uint16_t)(writePassMs - idlePassMs) : 1u;
}

// --- status screen ---------------------------------------------------------------
static const char *ErrorText(StorageError error)
{
    switch (error) {
        case STORAGE_ERR_NONE:               return "";
        case STORAGE_ERR_UNSUPPORTED_DEVICE: return "ERR NOT A STICK";
        case STORAGE_ERR_CANNOT_ENUMERATE:   return "ERR ENUMERATION";
        case STORAGE_ERR_HUB:                return "ERR HUB UNSUPPORTED";
        case STORAGE_ERR_CLIENT_INIT:        return "ERR MSD DRIVER";
        case STORAGE_ERR_OUT_OF_MEMORY:      return "ERR OUT OF HEAP";
        case STORAGE_ERR_USB_OTHER:          return "ERR USB";
        case STORAGE_ERR_MOUNT:              return "ERR MOUNT FILEIO";
        case STORAGE_ERR_FILE:               return "ERR FILE FILEIO";
        case STORAGE_ERR_STICK_FULL:         return "ERR STICK FULL";
        case STORAGE_ERR_INVALID_SAMPLE:     return "ERR BAD SAMPLE";
    }
    return "ERR ?";
}

static void DrawStorage(const StorageInfo *s)
{
    char line[LINE_BUFFER];
    char *p;

    p = PutText(line, "USB: ");
    switch (s->state) {
        case STORAGE_NO_STICK: p = PutText(p, "NO STICK"); break;
        case STORAGE_READY:    p = PutText(p, "READY FAT"); p = PutUInt(p, s->fatType, 2); break;
        case STORAGE_ERROR:    p = PutText(p, "ERROR"); break;
    }
    *p = '\0';
    Text_PrintLine(2, line);

    p = PutText(line, ErrorText(s->lastError));
    if (s->fileioError != 0) {
        *p++ = ' ';
        p = PutUInt(p, s->fileioError, 2);
    }
    *p = '\0';
    Text_PrintLine(3, line);

    p = PutText(line, "Saved ");
    p = PutUInt(p, s->samplesSaved, 5);
    p = PutText(p, " Miss ");
    p = PutUInt(p, s->samplesMissed, 4);
    *p = '\0';
    Text_PrintLine(4, line);

    p = PutText(line, "File ");
    p = PutText(p, (s->lastFile[0] != '\0') ? s->lastFile : "-");
    *p = '\0';
    Text_PrintLine(5, line);
}

static void DrawWaitAndWrite(uint16_t waiting, uint16_t writeMs)
{
    char line[LINE_BUFFER];
    char *p;

    p = PutText(line, "Wait ");
    p = PutUInt(p, waiting, 3);             // at most STORAGE_BUFFER_SAMPLES (240)
    p = PutText(p, " Write ");
    if (writeMs == 0) {
        p = PutText(p, "-");
    } else if (writeMs == 0xFFFF) {
        p = PutText(p, ">1s");
    } else {
        p = PutUInt(p, writeMs, 4);
        p = PutText(p, "ms");
    }
    *p = '\0';
    Text_PrintLine(1, line);
}

static void DrawLuxAndTime(const DateTime *now, uint16_t lux)
{
    char line[LINE_BUFFER];
    char *p;

    p = PutText(line, "Lux ");
    p = PutUInt(p, lux, 5);
    p = PutText(p, " (pot)");
    *p = '\0';
    Text_PrintLine(6, line);

    p = PutDate(line, &now->date);         *p++ = ' ';
    p = PutUInt(p, now->hour, 2);          *p++ = ':';
    p = PutUInt(p, now->minute, 2);        *p++ = ':';
    p = PutUInt(p, now->second, 2);
    *p = '\0';
    Text_PrintLine(7, line);
}

static void SetLed(StorageState state)
{
    switch (state) {
        case STORAGE_READY: SetRGBs(0, LED_LEVEL, 0); break;
        case STORAGE_ERROR: SetRGBs(LED_LEVEL, 0, 0); break;
        default:            SetRGBs(0, 0, 0);         break;
    }
}

static bool SameInfo(const StorageInfo *a, const StorageInfo *b)
{
    return a->state == b->state && a->lastError == b->lastError
        && a->fileioError == b->fileioError && a->fatType == b->fatType
        && a->mountCount == b->mountCount && a->samplesSaved == b->samplesSaved
        && a->samplesMissed == b->samplesMissed
        && strncmp(a->lastFile, b->lastFile, sizeof(a->lastFile)) == 0;
}

static void ShowStatusScreen(void)
{
    SetColor(BLACK);
    ClearDevice();
    SetColor(WHITE);
    Text_PrintLine(0, TITLE);
    infoValid = false;          // forces a redraw of the storage rows,
    shownWait = 0xFFFF;         // of the wait/write row
    shownTimeKey = 0xFF;        // and of lux and time
    screen = SCREEN_STATUS;
}

static void UpdateStatusScreen(const StorageInfo *info)
{
    if (!infoValid || !SameInfo(info, &shownInfo)) {
        DrawStorage(info);
        shownInfo = *info;
        infoValid = true;
    }

    uint16_t writeMs = WriteMs();
    if (info->samplesWaiting != shownWait || writeMs != shownWriteMs) {
        DrawWaitAndWrite(info->samplesWaiting, writeMs);
        shownWait = info->samplesWaiting;
        shownWriteMs = writeMs;
    }

    // Lux and time: drawing a row takes ~10-20 ms, so only on change of the
    // second (fast test: of the simulated minute, which is one real second).
    DateTime now;
    Clock_Now(&now);
    uint8_t timeKey = FAST_CLOCK ? now.minute : now.second;
    if (timeKey != shownTimeKey) {
        DrawLuxAndTime(&now, Sensor_ReadLux());
        shownTimeKey = timeKey;
    }
}

// --- days screen -----------------------------------------------------------------
typedef struct {
    uint16_t count;
    uint16_t min;
    uint16_t max;
    uint32_t sum;
} DayStatistics;

// Called by Storage_ReadDay() for every sample: no buffer for the day needed.
static void AddToStatistics(uint8_t hour, uint8_t minute, uint16_t lux, void *context)
{
    DayStatistics *s = (DayStatistics *)context;
    (void)hour;
    (void)minute;
    if (s->count == 0 || lux < s->min) s->min = lux;
    if (s->count == 0 || lux > s->max) s->max = lux;
    s->sum += lux;
    s->count++;
}

static void DrawSelectedDay(void)
{
    char line[LINE_BUFFER];
    char *p;

    for (uint8_t row = 0; row < DAYS_HINT_ROW; row++) {
        Text_PrintLine(row, "");
    }
    if (dayCount == 0) {
        Text_PrintLine(0, "DAYS");
        Text_PrintLine(2, (Storage_GetState() == STORAGE_NO_STICK) ? "NO STICK" : "NO DAY FILES");
        return;
    }

    p = PutText(line, "DAY ");
    p = PutUInt(p, daySelected + 1u, 2);
    p = PutText(p, " OF ");
    p = PutUInt(p, dayCount, 2);
    *p = '\0';
    Text_PrintLine(0, line);

    p = PutDate(line, &days[daySelected]);
    *p = '\0';
    Text_PrintLine(1, line);

    DayStatistics statistics = { 0, 0, 0, 0 };
    StopwatchStart();
    bool ok = Storage_ReadDay(days[daySelected], AddToStatistics, &statistics, NULL);
    uint16_t milliseconds = StopwatchStopMs();

    if (!ok) {
        Text_PrintLine(2, "READ FAILED");
    }
    p = PutText(line, "Samples ");
    p = PutUInt(p, statistics.count, 4);
    *p = '\0';
    Text_PrintLine(ok ? 2 : 3, line);
    if (ok && statistics.count > 0) {
        p = PutText(line, "Min ");
        p = PutUInt(p, statistics.min, 5);
        p = PutText(p, " Max ");
        p = PutUInt(p, statistics.max, 5);
        *p = '\0';
        Text_PrintLine(3, line);

        p = PutText(line, "Avg ");
        p = PutUInt(p, (uint16_t)(statistics.sum / statistics.count), 5);
        *p = '\0';
        Text_PrintLine(4, line);
    }

    p = PutText(line, "Load ");
    if (milliseconds == 0xFFFF) {
        p = PutText(p, ">1048");
    } else {
        p = PutUInt(p, milliseconds, 4);
    }
    p = PutText(p, " ms");
    *p = '\0';
    Text_PrintLine(5, line);
}

// Reads the list of days from the stick and shows the newest one.
static void ShowDaysScreen(void)
{
    SetColor(BLACK);
    ClearDevice();
    SetColor(WHITE);
    Text_PrintLine(DAYS_HINT_ROW,      "LEFT/RIGHT:other day");
    Text_PrintLine(DAYS_HINT_ROW + 1u, "UP:reload CENTER:back");
    dayCount = Storage_ListDays(days, MAX_DAYS);
    daySelected = (dayCount > 0) ? (uint8_t)(dayCount - 1u) : 0;
    DrawSelectedDay();
    screen = SCREEN_DAYS;
}

// --- interface -------------------------------------------------------------------
void UI_Init(void)
{
    memset(pressCount, 0, sizeof(pressCount));
    ledValid = false;
    ShowStatusScreen();
}

void UI_Update(void)
{
    StorageInfo info;
    Storage_GetInfo(&info);
    MeasurePass(&info);
    if (!ledValid || info.state != ledState) {
        SetLed(info.state);
        ledState = info.state;
        ledValid = true;
    }

    // Read all pads in every pass, so each one keeps its own press counter.
    bool up = Pressed(PAD_UP), left = Pressed(PAD_LEFT), right = Pressed(PAD_RIGHT);
    bool center = Pressed(PAD_CENTER);

    if (screen == SCREEN_STATUS) {
        if (center) {
            ShowDaysScreen();
        } else {
            UpdateStatusScreen(&info);
        }
    } else if (center) {            // days screen
        ShowStatusScreen();
    } else if (up) {
        ShowDaysScreen();
    } else if (left && dayCount > 0 && daySelected > 0) {
        daySelected--;
        DrawSelectedDay();
    } else if (right && dayCount > 0 && daySelected + 1u < dayCount) {
        daySelected++;
        DrawSelectedDay();
    }

    // Last: time the rest of the main loop until the next call (MeasurePass()).
    // The days screen uses the stopwatch above as well; it is done by now.
    StopwatchStart();
    passTimed = true;
}
