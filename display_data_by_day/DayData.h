// DayData.h - turns one day of minute values into 24 hourly values
#ifndef DAYDATA_H
#define DAYDATA_H

#include "LuxLogger.h"

// Average of every hour. Minutes that are LUX_NONE (no measurement) are skipped.
// An hour without any measurement becomes LUX_NONE.
void DayData_Hourly(const uint16_t minutes[MINUTES_PER_DAY], uint16_t hourly[24]);

// The largest hourly value that is not LUX_NONE (0 if there is none).
uint16_t DayData_Max(const uint16_t hourly[24]);

// Height of a bar in pixels: the largest value of the day gets maxHeight,
// every other value gets a height in proportion (at least 2). LUX_NONE gets 0.
uint8_t DayData_BarHeight(uint16_t value, uint16_t maxValue, uint8_t maxHeight);

// ---- Saving RAM: 24 sums instead of 1440 minute values ----------------------
// When the values of a day arrive one by one (entry by entry from Mehmet's
// log, or later line by line from the file on the USB stick), only these 24
// sums are needed, not a buffer of 1440 values. The result is the same as
// DayData_Hourly().
typedef struct {
    uint32_t sum[24];      // sum of the values of every hour
    uint16_t count[24];    // how many values every hour has
} DaySums;                 // 24 * 4 + 24 * 2 = 144 bytes instead of 1440 * 2 = 2880

void DayData_Clear(DaySums *sums);                                // start a new day
void DayData_Add(DaySums *sums, uint8_t hour, uint16_t value);    // one minute value
void DayData_Averages(const DaySums *sums, uint16_t hourly[24]);  // the 24 averages

#endif
