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

// --- Reading ---------------------------------------------------------------

// Reads exactly "digits" decimal digits. Returns false if one of the
// characters is not a digit.
static bool GetUInt(const char *text, uint8_t digits, uint32_t *value)
{
    uint32_t result = 0;
    for (uint8_t i = 0; i < digits; i++) {
        if (text[i] < '0' || text[i] > '9') return false;
        result = result * 10u + (uint32_t)(text[i] - '0');
    }
    *value = result;
    return true;
}

static char ToUpper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

bool LuxCsv_ParseFileName(const char *name, Date *d)
{
    // Stop at the first '\0', so shorter names are never read past their end.
    for (uint8_t i = 0; i < LUXCSV_FILE_NAME_SIZE - 1; i++) {
        if (name[i] == '\0') return false;
    }
    if (name[LUXCSV_FILE_NAME_SIZE - 1] != '\0') return false;      // too long

    uint32_t year, month, day;
    if (!GetUInt(&name[0], 4, &year) || !GetUInt(&name[4], 2, &month)
            || !GetUInt(&name[6], 2, &day)) {
        return false;
    }
    if (name[8] != '.' || ToUpper(name[9]) != 'C' || ToUpper(name[10]) != 'S'
            || ToUpper(name[11]) != 'V') {
        return false;
    }

    Date date;
    date.year  = (uint16_t)year;
    date.month = (uint8_t)month;
    date.day   = (uint8_t)day;
    if (!LuxCsv_IsValidDate(&date)) return false;
    *d = date;
    return true;
}

bool LuxCsv_ParseLine(const char *line, uint8_t length,
                      uint8_t *hour, uint8_t *minute, uint16_t *lux)
{
    uint32_t h, m, value;

    if (length != LUXCSV_DATA_LENGTH) return false;
    if (line[2] != ':' || line[5] != ',') return false;
    if (!GetUInt(&line[0], 2, &h) || !GetUInt(&line[3], 2, &m)
            || !GetUInt(&line[6], LUXCSV_LUX_DIGITS, &value)) {
        return false;
    }
    if (h > 23u || m > 59u) return false;

    *hour   = (uint8_t)h;
    *minute = (uint8_t)m;
    *lux    = (value > LUX_MAX) ? LUX_MAX : (uint16_t)value;
    return true;
}

int8_t LuxCsv_CompareDates(const Date *a, const Date *b)
{
    if (a->year  != b->year)  return (a->year  < b->year)  ? -1 : 1;
    if (a->month != b->month) return (a->month < b->month) ? -1 : 1;
    if (a->day   != b->day)   return (a->day   < b->day)   ? -1 : 1;
    return 0;
}
