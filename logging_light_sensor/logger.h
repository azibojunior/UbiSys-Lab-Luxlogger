/* logger.h
 *
 * Log storage for the PIC24F Lux Logger
 */

#ifndef LOGGER_H
#define LOGGER_H

#include <stdint.h>

// Maximum number of entries the log can hold (the log lives in RAM).
// When the log is full, the oldest entry is dropped for every new one.
#define LOGGER_MAX_ENTRIES 200

// One log entry: a timestamp and the measured light level.
typedef struct {
    uint8_t  day;      // day of month, 1-31
    uint8_t  month;    // month, 1-12
    uint8_t  hour;     // hour, 0-23 (24 hour clock)
    uint8_t  minute;   // minute, 0-59
    uint16_t lux;      // approximate illuminance in lux (converted from the ADC value)
} LogEntry;

// Empties the log. Call once at start-up (part A).
void     Logger_Init(void);

// Appends one new entry at the end of the log (part A).
// If the log is full, the oldest entry is dropped first.
void     Logger_AddEntry(uint8_t day, uint8_t month,
                         uint8_t hour, uint8_t minute, uint16_t lux);

// Returns the number of entries currently stored, 0 to LOGGER_MAX_ENTRIES
// (used by parts B and C).
uint16_t Logger_GetCount(void);

// Returns the entry at the given index (used by parts B and C).
// Entries are in time order: index 0 is the oldest entry, and
// index Logger_GetCount() - 1 is the newest.
// If the index is out of range, an empty entry (all zeros) is returned.
LogEntry Logger_GetEntry(uint16_t index);

#endif
