/* StorageStub.c - test days instead of the USB stick (only on this branch)
 *
 * My screens get the saved days through Lopez's interface, Storage.h. This
 * branch has no USB code, so this file has the same functions with test data:
 * six days with invented light values. So my part runs on the board on its
 * own, without a USB stick and without Lopez's code. In intergration_test,
 * Lopez's real Storage.c is used and this file is not there.
 *
 * What the screens show with it:
 *   LIVE  "USB  test days", and the LED is green (the test days count as a stick)
 *   DAYS  the six test days, 26 to 31 December 2025 (the clock starts at
 *         1 January 2026 after power-up, so these are the six days before)
 *   DAY   the graph of the chosen test day
 * Storage_Append() saves nothing: there is no stick.
 * Storage_LoadDay() is not here, because my screens do not use it.
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "Storage.h"
#include "Sensor.h"         // Sensor_MaxLux(): the ceiling of the light sensor

// One test day. The light is a hill from 8:00 to 16:00 with its top at 12:00,
// like a day in December, and 0 at night.
typedef struct {
    Date     date;
    uint16_t top;       // the light at 12:00 in lux (above the ceiling it is cut off)
    uint8_t  from;      // the first hour with values (the logger was switched on)
    uint8_t  to;        // the first hour without values again (24 = until midnight)
    uint16_t lamp;      // a lamp adds this much light from 17:00 to 21:59 (0 = no lamp)
} TestDay;

#define TEST_DAYS  6

static const TestDay testDays[TEST_DAYS] = {    // oldest first, like Storage_ListDays()
    //  date           top  from  to  lamp
    { {2025, 12, 26},  290,   0,  24,    0 },   // a sunny day
    { {2025, 12, 27},   90,   0,  24,  160 },   // a cloudy day, a lamp in the evening
    { {2025, 12, 28},  260,  10,  24,    0 },   // the logger was switched on at 10:00
    { {2025, 12, 29},  230,   0,  14,    0 },   // the logger was switched off at 14:00
    { {2025, 12, 30},  280,   0,  24,  120 },   // a sunny day, a lamp in the evening
    { {2025, 12, 31},  420,   0,  24,    0 },   // very bright: flat at the ceiling
};

// The light of test day t at one minute of the day (0..1439).
static uint16_t TestLux(const TestDay *t, uint16_t minuteOfDay, uint16_t ceiling)
{
    int32_t fromNoon = (int32_t)minuteOfDay - 12 * 60;     // minutes away from 12:00
    int32_t lux = 0;                                        // night: dark

    if (fromNoon > -240 && fromNoon < 240) {                // 8:00 to 16:00: the hill
        lux = t->top - (int32_t)t->top * fromNoon * fromNoon / (240L * 240L);
    }
    if (minuteOfDay >= 17 * 60 && minuteOfDay < 22 * 60) {
        lux = lux + t->lamp;                                // the lamp in the evening
    }
    if (lux > ceiling) {
        lux = ceiling;                                      // the sensor cannot show more
    }
    return (uint16_t)lux;
}

// The test day with date d, or NULL if there is none ("no file for this day").
static const TestDay *FindDay(Date d)
{
    uint8_t i;

    for (i = 0; i < TEST_DAYS; i++) {
        if (testDays[i].date.year == d.year && testDays[i].date.month == d.month
                && testDays[i].date.day == d.day) {
            return &testDays[i];
        }
    }
    return NULL;
}

void Storage_Init(void)
{
    // nothing to switch on: no USB
}

void Storage_Tasks(void)
{
    // nothing to do: no USB
}

StorageState Storage_GetState(void)
{
    return STORAGE_READY;                   // the test days are always there
}

void Storage_GetInfo(StorageInfo *info)
{
    memset(info, 0, sizeof(*info));         // no errors, nothing saved, nothing missed
    info->state = STORAGE_READY;
    strcpy(info->lastFile, "test days");    // the LIVE screen shows "USB  test days"
}

bool Storage_Append(const LuxSample *s)
{
    (void)s;                                // nothing is saved: there is no stick
    return false;
}

// Like Lopez's version: oldest first, and the newest max days if there are more.
uint8_t Storage_ListDays(Date *days, uint8_t max)
{
    uint8_t first = 0;
    uint8_t n = 0;

    if (TEST_DAYS > max) {
        first = TEST_DAYS - max;            // more days than fit: keep the newest
    }
    while (first + n < TEST_DAYS) {
        days[n] = testDays[first + n].date;
        n++;
    }
    return n;
}

// Like Lopez's version: handler() gets every value of the day, one at a time.
bool Storage_ReadDay(Date d, StorageSampleHandler handler, void *context, uint16_t *samples)
{
    const TestDay *t = FindDay(d);
    uint16_t ceiling = Sensor_MaxLux();
    uint16_t minute;
    uint16_t count = 0;

    if (t != NULL) {
        for (minute = t->from * 60u; minute < t->to * 60u; minute++) {
            if (handler != NULL) {
                handler(minute / 60, minute % 60, TestLux(t, minute, ceiling), context);
            }
            count++;
        }
    }
    if (samples != NULL) {
        *samples = count;
    }
    return t != NULL;                       // false: this day has no file
}
