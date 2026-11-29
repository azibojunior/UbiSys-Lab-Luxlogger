/* LuxLogger.h - data types shared by all modules of the lux logger
 *
 * Same declarations as LuxLogger.h of the team project (branch saving_to_USB).
 * Keep them identical, so UI.c, DayData.c and UIDraw.c can be moved into the
 * team project without changes.
 *
 * Do NOT include PIC24FStarter.h anywhere except main.c: it contains the
 * #pragma config lines, which must appear in exactly one source file.
 */
#ifndef LUXLOGGER_H
#define LUXLOGGER_H

#include <stdint.h>
#include <stdbool.h>

// Calendar date. year is the full year (e.g. 2026), month 1..12, day 1..31.
typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
} Date;

// Date plus time of day (24 h). second is needed for file timestamps.
typedef struct {
    Date    date;
    uint8_t hour;     // 0..23
    uint8_t minute;   // 0..59
    uint8_t second;   // 0..59
} DateTime;

// One logged measurement: one value per minute.
typedef struct {
    Date     date;
    uint8_t  hour;    // 0..23
    uint8_t  minute;  // 0..59
    uint16_t lux;     // 0..LUX_MAX
} LuxSample;

// Marker for "no measurement in this minute" (e.g. logger was off).
// Sensor code must therefore clamp real values to LUX_MAX.
#define LUX_NONE                0xFFFFu
#define LUX_MAX                 0xFFFEu

#define MINUTES_PER_DAY         1440u

#endif // LUXLOGGER_H
