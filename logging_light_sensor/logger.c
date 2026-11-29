/* logger.c
 *
 * RAM log buffer for the PIC24 Lux Logger .
 *
 * The log is a simple list in time order: index 0 is the oldest entry.
 * Note: the log is kept in RAM, so it is lost when the board is reset or unplugged.
 */

#include "logger.h"

static LogEntry entries[LOGGER_MAX_ENTRIES];  // storage for the log entries
static uint16_t count = 0;                    // number of entries currently stored

// Empties the log by resetting the counter to zero.
void Logger_Init(void) {
    count = 0;
}

// Appends a new entry (date, time and light sensor value) at the end of the log.
void Logger_AddEntry(uint8_t day, uint8_t month,
                     uint8_t hour, uint8_t minute, uint16_t lux) {

    // If the log is full, drop the oldest entry: move every entry one place
    // to the front (FIFO), which frees the last slot.
    if (count >= LOGGER_MAX_ENTRIES) {
        for (uint16_t i = 1; i < LOGGER_MAX_ENTRIES; i++) {
            entries[i - 1] = entries[i];
        }
        count = LOGGER_MAX_ENTRIES - 1;
    }

    // Store the new data in the first free slot.
    // "lux" is the raw ADC value of the light sensor (0-1023), not real lux.
    entries[count].day    = day;
    entries[count].month  = month;
    entries[count].hour   = hour;
    entries[count].minute = minute;
    entries[count].lux    = lux;

    count++;
}

// Returns the number of entries currently stored (used by parts B and C).
uint16_t Logger_GetCount(void) {
    return count;
}

// Returns the entry at the given index (used by parts B and C).
// An index that is too large returns an empty entry (all zeros)
// instead of reading outside of the log.
LogEntry Logger_GetEntry(uint16_t index) {
    if (index >= count) {
        LogEntry empty = {0, 0, 0, 0, 0};
        return empty;
    }
    return entries[index];
}