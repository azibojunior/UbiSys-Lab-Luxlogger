/* LuxCsv.c - file format of the lux data on the USB stick (part B), see LuxCsv.h */
#include "LuxCsv.h"

// Writes value with exactly "digits" digits (leading zeros) to dst and
// returns a pointer behind the last written character. No printf on purpose:
// the C libraries of XC16 and XC-DSC differ, this code behaves the same.
static char *PutUInt(char *dst, uint32_t value, uint8_t digits)
{
    for (int8_t i = (int8_t)digits - 1; i >= 0; i--) {
        dst[i] = (char)('0' + (value % 10u));
        value /= 10u;
    }
    return dst + digits;
}

static bool IsLeapYear(uint16_t year)
{
    return ((year % 4u) == 0u && (year % 100u) != 0u) || ((year % 400u) == 0u);
}

bool LuxCsv_IsValidDate(const Date *d)
{
    static const uint8_t daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (d->year < LUXCSV_YEAR_MIN || d->year > LUXCSV_YEAR_MAX) return false;
    if (d->month < 1u || d->month > 12u) return false;

    uint8_t lastDay = daysInMonth[d->month - 1u];
    if (d->month == 2u && IsLeapYear(d->year)) lastDay = 29u;
    return d->day >= 1u && d->day <= lastDay;
}

bool LuxCsv_IsValidSample(const LuxSample *s)
{
    return LuxCsv_IsValidDate(&s->date)
        && s->hour <= 23u
        && s->minute <= 59u
        && s->lux <= LUX_MAX;           // LUX_NONE is not a measurement
}

void LuxCsv_FileName(const Date *d, char name[LUXCSV_FILE_NAME_SIZE])
{
    char *p = name;
    p = PutUInt(p, d->year, 4);
    p = PutUInt(p, d->month, 2);
    p = PutUInt(p, d->day, 2);
    *p++ = '.';
    *p++ = 'C';
    *p++ = 'S';
    *p++ = 'V';
    *p = '\0';
}

uint8_t LuxCsv_FormatLine(const LuxSample *s, char line[LUXCSV_LINE_LENGTH + 1])
{
    char *p = line;
    p = PutUInt(p, s->hour, 2);
    *p++ = ':';
    p = PutUInt(p, s->minute, 2);
    *p++ = ',';
    p = PutUInt(p, s->lux, LUXCSV_LUX_DIGITS);
    *p++ = '\r';
    *p++ = '\n';
    *p = '\0';
    return (uint8_t)(p - line);
}
