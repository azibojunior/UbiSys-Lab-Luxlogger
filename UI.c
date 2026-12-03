/* UI.c - user interface of the lux logger: display data by selecting days
 *
 * Integration branch: two screens with real data from all three parts:
 * Mehmet's logger (from GitHub) and Lopez's code that saves every value to the
 * USB stick. Same interface as UI.h of the team project (UI_Init, UI_Update).
 *
 * LIVE (start screen)                                     RIGHT -> GRAPH
 *   row 0  2026-01-01   00:40:23    date and time (Clock.c, Lopez's stub)
 *   row 1  Light now   512          light value now, raw 0..1023 (Sensor.c)
 *   row 2  ###########......        the same value as a bar
 *   row 3  Logged       42          entries in Mehmet's log (logger.c)
 *   row 4  Last 18:04   498         the newest log entry: time and value
 *   row 5  USB  20261202.CSV        the file of the last saved value (Lopez's
 *                                   Storage.c), or READY / no stick / ERROR
 *   row 6  Saved 42  miss 0         values written to the stick / not written,
 *                                   or what is wrong with the stick
 *   row 7  Stack  3456   R:graph    free stack (StackCheck.c) and the pad to press
 *
 * GRAPH: today's light per hour, from Mehmet's log         LEFT -> LIVE
 *   row 0     Today 01.12. max  812
 *   rows 1-6  24 bars, one per hour: the average of that hour (DayData.c);
 *             a small dot = no value in that hour (yet)
 *   row 7     0    6    12   18   h
 *   The graph is drawn again when the logger adds an entry (once a minute).
 *
 * A pad counts after 3 passes touched in a row, and again only after it was
 * free for 3 passes (Pressed()). Every part of the LIVE screen is drawn again
 * only when its value changed (one text row takes 10-20 ms to draw).
 * ErrorText(), SetLed() and SameInfo() are taken over from Lopez's stub UI.c.
 */
#include <stdio.h>
#include "UI.h"
#include "LuxLogger.h"
#include "Clock.h"
#include "Sensor.h"
#include "Storage.h"
#include "logger.h"
#include "DayData.h"
#include "UIDraw.h"
#include "StackCheck.h"
#include "TextDisplay.h"
#include "TouchSense.h"
#include "SH1101A.h"
#include "RGBLeds.h"

// 1 = at start-up, fill Mehmet's log with an invented light curve for every
// minute of today before now, to see a full graph at once (it then says TEST).
// Must be 0 in a commit.
#define TEST_DAY_DATA  0

// the five touch pads, in the order of buttons[] in TouchSense.c
#define UP      0
#define RIGHT   1
#define DOWN    2
#define LEFT    3
#define CENTER  4

// the screens
#define SCREEN_LIVE   0
#define SCREEN_GRAPH  1

#define LED_LEVEL   40      // 0..255, kept low so the LED does not dazzle
#define BAR_TOP     17      // top pixel row of the light bar (inside text row 2)
#define BAR_HEIGHT  6       // the light bar is 6 pixels high
#define BAR_WIDTH   126     // light 1023 = a light bar of 126 pixels
#define LIGHT_STEP  3       // draw the light again only if it changed by 3 or more

// fileioError values (lib/mla_fileio/inc/fileio.h) that mean "this stick has
// no FAT file system", for example because it is formatted as exFAT or NTFS
#define FILEIO_NOT_FORMATTED   3
#define FILEIO_BAD_PARTITION   4
#define FILEIO_UNSUPPORTED_FS  5

static uint8_t     screen = SCREEN_LIVE;    // the screen that is shown at the moment
static uint8_t     touchCount[5];           // how many passes in a row each pad is touched
static uint8_t     freeCount[5];            // how many passes in a row each pad is free

// what is on the LIVE screen now, so only changes are drawn
static uint8_t     shownSecond = 99;        // the second on the screen
static uint16_t    shownLight  = 0xFFFF;    // the light value (0xFFFF = not drawn yet)
static uint8_t     shownBar    = 0;         // width of the light bar in pixels
static uint16_t    shownCount  = 0xFFFF;    // number of log entries already drawn
static LogEntry    shownLast;               // the newest log entry already drawn
static StorageInfo shownUsb;                // the stick state known to the screen
static uint8_t     usbKnown    = 0;         // 0 = the stick state was not read yet
static uint8_t     usbShown    = 0;         // 0 = the stick rows are not drawn yet
static uint16_t    shownStack  = 0xFFFF;    // the free stack on the screen

// the GRAPH screen
static uint16_t    hourly[24];              // average light of every hour, LUX_NONE = no value
static uint16_t    maxValue = 0;            // the largest of the 24 values
static uint16_t    todayCount = 0;          // how many log entries are from today

/* ---------------------------------------------------------- touch pads -- */

// Returns 1 once when a pad has been touched for 3 passes in a row.
// Holding the pad longer does not count again, and a short glitch of
// 1 or 2 passes does not count at all. The pad must be free for 3 passes
// before it can count again, so a short flicker while holding it is ignored.
static uint8_t Pressed(uint8_t pad)
{
    if (buttons[pad]) {               // touched in this pass
        freeCount[pad] = 0;
        if (touchCount[pad] < 255) {
            touchCount[pad]++;
        }
        if (touchCount[pad] == 3) {
            return 1;                 // touched for 3 passes: this is a press
        }
    } else {                          // not touched in this pass
        if (freeCount[pad] < 255) {
            freeCount[pad]++;
        }
        if (freeCount[pad] == 3) {
            touchCount[pad] = 0;      // free for 3 passes: the pad is released
        }
    }
    return 0;
}

/* -------------------------------------------------------- test values -- */

#if TEST_DAY_DATA
// Invented light for one minute of the day: dark at night, light from 8:00
// to 16:30 with a peak at 12:15 (raw values like the real sensor, 0..1023).
static uint16_t TestValue(uint16_t minuteOfDay)
{
    int16_t fromNoon;

    if (minuteOfDay < 8 * 60 || minuteOfDay > 16 * 60 + 30) {
        return 25 + (minuteOfDay % 7);                    // night: a little lamp light
    }
    fromNoon = (int16_t)minuteOfDay - (12 * 60 + 15);     // minutes away from 12:15
    if (fromNoon < 0) {
        fromNoon = -fromNoon;
    }
    return 900 - (uint16_t)fromNoon * 3 + (minuteOfDay % 23);
}

// Puts an invented value for every minute of today before now into Mehmet's log.
static void FillTestDay(void)
{
    DateTime now;
    uint16_t minute;
    uint16_t nowMinute;

    Clock_Now(&now);
    nowMinute = now.hour * 60u + now.minute;
    for (minute = 0; minute < nowMinute; minute++) {
        Logger_AddEntry(now.date.day, now.date.month, minute / 60, minute % 60,
                        TestValue(minute));
    }
}
#endif

/* ----------------------------------------------------------------- log -- */

// Notes the newest log entry as "already drawn".
static void RememberNewest(void)
{
    shownCount = Logger_GetCount();
    if (shownCount > 0) {
        shownLast = Logger_GetEntry(shownCount - 1);    // index count-1 = the newest entry
    }
}

// 1 if the log has an entry that is not drawn yet. When the log is full, the
// count stays at LOGGER_MAX_ENTRIES, so the newest entry is compared too.
static uint8_t LogChanged(void)
{
    uint16_t count = Logger_GetCount();
    LogEntry last;

    if (count != shownCount) {
        return 1;
    }
    if (count == 0) {
        return 0;
    }
    last = Logger_GetEntry(count - 1);
    return last.minute != shownLast.minute || last.hour != shownLast.hour
        || last.day != shownLast.day || last.lux != shownLast.lux;
}

/* ---------------------------------------------------- USB stick and LED -- */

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

static void SetLed(StorageState state)
{
    switch (state) {
        case STORAGE_READY: SetRGBs(0, LED_LEVEL, 0); break;   // green
        case STORAGE_ERROR: SetRGBs(LED_LEVEL, 0, 0); break;   // red
        default:            SetRGBs(0, 0, 0);         break;   // off
    }
}

static uint8_t SameInfo(const StorageInfo *a, const StorageInfo *b)
{
    return a->state == b->state && a->lastError == b->lastError
        && a->fileioError == b->fileioError && a->fatType == b->fatType
        && a->mountCount == b->mountCount && a->samplesSaved == b->samplesSaved
        && a->samplesMissed == b->samplesMissed;
}

// 1 if the stick could not be mounted because it has no FAT file system.
static uint8_t StickNotFat(const StorageInfo *s)
{
    return s->lastError == STORAGE_ERR_MOUNT
        && (s->fileioError == FILEIO_NOT_FORMATTED || s->fileioError == FILEIO_BAD_PARTITION
            || s->fileioError == FILEIO_UNSUPPORTED_FS);
}

/* --------------------------------------------------------- LIVE screen -- */

static uint16_t Difference(uint16_t a, uint16_t b)
{
    if (a > b) {
        return a - b;
    }
    return b - a;
}

static void DrawTime(const DateTime *now)
{
    char line[32];

    sprintf(line, "%04u-%02u-%02u   %02u:%02u:%02u", now->date.year, now->date.month,
            now->date.day, now->hour, now->minute, now->second);
    Text_PrintLine(0, line);
}

// Makes the light bar "width" pixels wide. Only the columns that change
// are drawn: white ones when it grows, black ones when it shrinks.
static void DrawLightBar(uint8_t width)
{
    uint8_t x, y;

    if (width > shownBar) {
        SetColor(WHITE);
        for (x = shownBar; x < width; x++) {
            for (y = 0; y < BAR_HEIGHT; y++) {
                PutPixel(1 + x, BAR_TOP + y);
            }
        }
    } else {
        SetColor(BLACK);
        for (x = width; x < shownBar; x++) {
            for (y = 0; y < BAR_HEIGHT; y++) {
                PutPixel(1 + x, BAR_TOP + y);
            }
        }
    }
    shownBar = width;
}

static void DrawLight(uint16_t light)
{
    char line[32];

    sprintf(line, "Light now  %4u", light);
    Text_PrintLine(1, line);
    if (light > 1023) {
        light = 1023;                    // raw values never go higher
    }
    DrawLightBar((uint32_t)light * BAR_WIDTH / 1023);
}

static void DrawLog(void)
{
    char line[32];

    RememberNewest();
    sprintf(line, "Logged     %4u", shownCount);
    Text_PrintLine(3, line);
    if (shownCount == 0) {
        Text_PrintLine(4, "Last  -");
        return;
    }
    sprintf(line, "Last %02u:%02u  %4u", shownLast.hour, shownLast.minute, shownLast.lux);
    Text_PrintLine(4, line);
}

static void DrawUsb(const StorageInfo *s)
{
    char line[32];

    if (s->state == STORAGE_READY) {
        if (s->lastFile[0] != '\0') {
            sprintf(line, "USB  %s", s->lastFile);         // e.g. "USB  20261202.CSV"
        } else {
            sprintf(line, "USB  READY FAT%u", s->fatType); // nothing saved yet
        }
        Text_PrintLine(5, line);
        sprintf(line, "Saved %u  miss %u", s->samplesSaved, s->samplesMissed);
        Text_PrintLine(6, line);
    } else if (s->state == STORAGE_ERROR) {
        Text_PrintLine(5, "USB  ERROR");
        if (StickNotFat(s)) {
            sprintf(line, "Not FAT32 (err %u)", s->fileioError);
        } else if (s->lastError == STORAGE_ERR_STICK_FULL) {
            sprintf(line, "Stick is full");
        } else {
            sprintf(line, "%s %u", ErrorText(s->lastError), s->fileioError);
        }
        Text_PrintLine(6, line);
    } else {
        Text_PrintLine(5, "USB  no stick");
        sprintf(line, "Saved %u  miss %u", s->samplesSaved, s->samplesMissed);
        Text_PrintLine(6, line);
    }
}

static void DrawStack(uint16_t freeBytes)
{
    char line[32];

    sprintf(line, "Stack %5u   R:graph", freeBytes);
    Text_PrintLine(7, line);
}

// Clears the display and forgets what was shown, so all of LIVE is drawn again.
static void ShowLive(void)
{
    screen = SCREEN_LIVE;
    SetColor(BLACK);
    ClearDevice();
    shownSecond = 99;
    shownLight  = 0xFFFF;
    shownBar    = 0;
    shownCount  = 0xFFFF;
    usbShown    = 0;
    shownStack  = 0xFFFF;
}

static void UpdateLive(void)
{
    DateTime now;
    uint16_t light;
    uint16_t freeBytes;

    // date and time, and the free stack: once per second
    Clock_Now(&now);
    if (now.second != shownSecond) {
        DrawTime(&now);
        shownSecond = now.second;

        freeBytes = Stack_FreeBytes();
        if (freeBytes != shownStack) {
            DrawStack(freeBytes);
            shownStack = freeBytes;
        }
    }

    // light: as soon as it changed by LIGHT_STEP or more
    light = Sensor_ReadLux();
    if (shownLight == 0xFFFF || Difference(light, shownLight) >= LIGHT_STEP) {
        DrawLight(light);
        shownLight = light;
    }

    // log: when Mehmet's logger has a new entry
    if (LogChanged()) {
        DrawLog();
    }

    // stick rows: when they are not drawn yet
    if (usbShown == 0) {
        DrawUsb(&shownUsb);
        usbShown = 1;
    }
}

/* -------------------------------------------------------- GRAPH screen -- */

// Collects today's entries from Mehmet's log into 24 hourly averages.
// Only 24 sums are needed (DaySums, 144 bytes), not a buffer of 1440 values.
static void LoadToday(void)
{
    DaySums sums;
    DateTime now;
    LogEntry entry;
    uint16_t i;
    uint16_t count;

    Clock_Now(&now);
    DayData_Clear(&sums);
    todayCount = 0;
    count = Logger_GetCount();
    for (i = 0; i < count; i++) {
        entry = Logger_GetEntry(i);
        if (entry.day == now.date.day && entry.month == now.date.month) {
            DayData_Add(&sums, entry.hour, entry.lux);
            todayCount++;
        }
    }
    DayData_Averages(&sums, hourly);
    maxValue = DayData_Max(hourly);
    RememberNewest();          // the graph is drawn again only for a newer entry
}

static void DrawGraph(void)
{
    char line[32];
    DateTime now;
    uint8_t hour;

    Clock_Now(&now);
    SetColor(BLACK);
    ClearDevice();
    sprintf(line, "%s %02u.%02u. max %4u", TEST_DAY_DATA ? "TEST " : "Today",
            now.date.day, now.date.month, maxValue);
    Text_PrintLine(0, line);

    if (todayCount == 0) {
        Text_PrintLine(3, "No values today yet");
    }
    // 24 bars of 4 pixels with a 1 pixel gap; the bottom of every bar is pixel row 55
    for (hour = 0; hour < 24; hour++) {
        if (hourly[hour] == LUX_NONE) {
            UIDraw_Dot(5 + hour * 5, 55);        // no value in this hour: a small dot
        } else {
            UIDraw_Bar(4 + hour * 5, 55, 4, DayData_BarHeight(hourly[hour], maxValue, 46));
        }
    }
    Text_PrintLine(7, "0    6    12   18   h");  // hour labels under the bars
}

static void ShowGraph(void)
{
    screen = SCREEN_GRAPH;
    LoadToday();
    DrawGraph();
}

/* -------------------------------------------------------------- public -- */

void UI_Init(void)
{
    uint8_t i;

    for (i = 0; i < 5; i++) {
        touchCount[i] = 0;
        freeCount[i] = 0;
    }
#if TEST_DAY_DATA
    FillTestDay();
#endif
    ShowLive();
}

// Called in every pass of the main loop.
void UI_Update(void)
{
    StorageInfo usb;
    uint8_t right = Pressed(RIGHT);
    uint8_t left = Pressed(LEFT);

    // the USB stick: the LED shows its state on every screen
    Storage_GetInfo(&usb);
    if (usbKnown == 0 || SameInfo(&usb, &shownUsb) == 0) {
        shownUsb = usb;
        usbKnown = 1;
        SetLed(usb.state);
        usbShown = 0;                   // the LIVE screen draws the stick rows again
    }

    if (screen == SCREEN_LIVE) {
        if (right) {
            ShowGraph();
        } else {
            UpdateLive();
        }
    } else {
        if (left) {
            ShowLive();
        } else if (LogChanged()) {
            ShowGraph();                // a new entry: the current hour changed
        }
    }
}
