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

#endif
