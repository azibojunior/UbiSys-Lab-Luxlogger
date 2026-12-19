// DayData.c - turns one day of minute values into 24 hourly values
#include "DayData.h"

void DayData_Hourly(const uint16_t minutes[MINUTES_PER_DAY], uint16_t hourly[24])
{
    uint8_t hour, minute, count;
    uint16_t value;
    uint32_t sum;                    // 60 values together can be more than 65535

    for (hour = 0; hour < 24; hour++) {
        sum = 0;
        count = 0;
        for (minute = 0; minute < 60; minute++) {
            value = minutes[hour * 60 + minute];
            if (value != LUX_NONE) {     // skip minutes without a measurement
                sum = sum + value;
                count++;
            }
        }
        if (count > 0) {
            hourly[hour] = sum / count;
        } else {
            hourly[hour] = LUX_NONE;     // no measurement in the whole hour
        }
    }
}

uint16_t DayData_Max(const uint16_t hourly[24])
{
    uint8_t hour;
    uint16_t max = 0;

    for (hour = 0; hour < 24; hour++) {
        if (hourly[hour] != LUX_NONE && hourly[hour] > max) {
            max = hourly[hour];
        }
    }
    return max;
}

uint8_t DayData_BarHeight(uint16_t value, uint16_t maxValue, uint8_t maxHeight)
{
    if (value == LUX_NONE) {
        return 0;                    // no bar for an hour without data
    }
    if (maxValue == 0) {
        return 2;                    // a completely dark day: flat bars
    }
    return 2 + (uint32_t)value * (maxHeight - 2) / maxValue;
}

void DayData_Clear(DaySums *sums)
{
    uint8_t hour;

    for (hour = 0; hour < 24; hour++) {
        sums->sum[hour] = 0;
        sums->count[hour] = 0;
    }
}

void DayData_Add(DaySums *sums, uint8_t hour, uint16_t value)
{
    if (hour >= 24 || value == LUX_NONE) {
        return;                      // wrong hour or no measurement: skip it
    }
    sums->sum[hour] = sums->sum[hour] + value;
    sums->count[hour]++;
}

void DayData_Averages(const DaySums *sums, uint16_t hourly[24])
{
    uint8_t hour;

    for (hour = 0; hour < 24; hour++) {
        if (sums->count[hour] > 0) {
            hourly[hour] = sums->sum[hour] / sums->count[hour];
        } else {
            hourly[hour] = LUX_NONE;     // no measurement in the whole hour
        }
    }
}
