/* test_luxcsv.c - unit tests for LuxCsv.c, run in the MPLAB simulator
 *
 * Not part of the MPLAB X project. Build and run with tools/run_tests.ps1.
 * The results are left in global variables, which the script reads with the
 * MPLAB command-line debugger:
 *   testDone == 0xA5A5 when all tests ran, testsFailed == 0 when all passed,
 *   firstFailedLine = source line of the first failed check.
 */
#include <xc.h>
#include <string.h>
#include "../LuxCsv.h"

volatile uint16_t testsRun = 0;
volatile uint16_t testsFailed = 0;
volatile uint16_t firstFailedLine = 0;
volatile uint16_t testDone = 0;

#define CHECK(condition) Check((condition), __LINE__)

static void Check(bool ok, uint16_t line)
{
    testsRun++;
    if (!ok) {
        if (testsFailed == 0) firstFailedLine = line;
        testsFailed++;
    }
}

static Date MakeDate(uint16_t year, uint8_t month, uint8_t day)
{
    Date d = { year, month, day };
    return d;
}

static LuxSample MakeSample(uint16_t year, uint8_t month, uint8_t day,
                            uint8_t hour, uint8_t minute, uint16_t lux)
{
    LuxSample s = { { year, month, day }, hour, minute, lux };
    return s;
}

static void TestFileName(void)
{
    char name[LUXCSV_FILE_NAME_SIZE];
    Date d;

    d = MakeDate(2026, 11, 30);
    LuxCsv_FileName(&d, name);
    CHECK(strcmp(name, "20261130.CSV") == 0);

    d = MakeDate(2000, 1, 1);
    LuxCsv_FileName(&d, name);
    CHECK(strcmp(name, "20000101.CSV") == 0);

    d = MakeDate(2099, 12, 31);
    LuxCsv_FileName(&d, name);
    CHECK(strcmp(name, "20991231.CSV") == 0);
    CHECK(strlen(name) == LUXCSV_FILE_NAME_SIZE - 1);
}

static void TestFormatLine(void)
{
    char line[LUXCSV_LINE_LENGTH + 1];
    LuxSample s;

    s = MakeSample(2026, 11, 30, 14, 32, 523);
    CHECK(LuxCsv_FormatLine(&s, line) == LUXCSV_LINE_LENGTH);
    CHECK(strcmp(line, "14:32,000523\r\n") == 0);

    s = MakeSample(2026, 11, 30, 0, 0, 0);
    CHECK(LuxCsv_FormatLine(&s, line) == LUXCSV_LINE_LENGTH);
    CHECK(strcmp(line, "00:00,000000\r\n") == 0);

    s = MakeSample(2026, 11, 30, 23, 59, LUX_MAX);
    CHECK(LuxCsv_FormatLine(&s, line) == LUXCSV_LINE_LENGTH);
    CHECK(strcmp(line, "23:59,065534\r\n") == 0);
}

static void TestValidDate(void)
{
    Date d;
    d = MakeDate(2026, 12, 31); CHECK(LuxCsv_IsValidDate(&d));
    d = MakeDate(2024, 2, 29);  CHECK(LuxCsv_IsValidDate(&d));     // leap year
    d = MakeDate(2026, 2, 29);  CHECK(!LuxCsv_IsValidDate(&d));    // no leap year
    d = MakeDate(2000, 2, 29);  CHECK(LuxCsv_IsValidDate(&d));     // divisible by 400
    d = MakeDate(2026, 4, 31);  CHECK(!LuxCsv_IsValidDate(&d));    // April has 30 days
    d = MakeDate(2026, 0, 10);  CHECK(!LuxCsv_IsValidDate(&d));
    d = MakeDate(2026, 13, 10); CHECK(!LuxCsv_IsValidDate(&d));
    d = MakeDate(2026, 5, 0);   CHECK(!LuxCsv_IsValidDate(&d));
    d = MakeDate(1999, 12, 31); CHECK(!LuxCsv_IsValidDate(&d));    // below LUXCSV_YEAR_MIN
    d = MakeDate(2100, 1, 1);   CHECK(!LuxCsv_IsValidDate(&d));    // above LUXCSV_YEAR_MAX
    d = MakeDate(0, 0, 0);      CHECK(!LuxCsv_IsValidDate(&d));    // unset clock
}

static void TestValidSample(void)
{
    LuxSample s;
    s = MakeSample(2026, 11, 30, 23, 59, LUX_MAX);  CHECK(LuxCsv_IsValidSample(&s));
    s = MakeSample(2026, 11, 30, 24, 0, 100);       CHECK(!LuxCsv_IsValidSample(&s));
    s = MakeSample(2026, 11, 30, 12, 60, 100);      CHECK(!LuxCsv_IsValidSample(&s));
    s = MakeSample(2026, 11, 30, 12, 0, LUX_NONE);  CHECK(!LuxCsv_IsValidSample(&s));
    s = MakeSample(2026, 2, 30, 12, 0, 100);        CHECK(!LuxCsv_IsValidSample(&s));
}

static void TestHeader(void)
{
    CHECK(sizeof(LUXCSV_HEADER) - 1 == 17);
    CHECK(strncmp(LUXCSV_HEADER, "sep=,\r\n", 7) == 0);
}

static void TestParseFileName(void)
{
    Date d = { 0, 0, 0 };

    CHECK(LuxCsv_ParseFileName("20261130.CSV", &d));
    CHECK(d.year == 2026 && d.month == 11 && d.day == 30);
    CHECK(LuxCsv_ParseFileName("20240229.csv", &d));        // lower case, leap day
    CHECK(d.year == 2024 && d.month == 2 && d.day == 29);

    // Everything else is not a day file; d must stay untouched.
    d = MakeDate(1, 2, 3);
    CHECK(!LuxCsv_ParseFileName("NOTES.CSV", &d));           // too short
    CHECK(!LuxCsv_ParseFileName("2026113.CSV", &d));         // 7 digits
    CHECK(!LuxCsv_ParseFileName("202611301.CSV", &d));       // 9 digits
    CHECK(!LuxCsv_ParseFileName("20261130.TXT", &d));        // other extension
    CHECK(!LuxCsv_ParseFileName("20261130CSV1", &d));        // no dot
    CHECK(!LuxCsv_ParseFileName("2026113O.CSV", &d));        // letter O instead of 0
    CHECK(!LuxCsv_ParseFileName("20261340.CSV", &d));        // month 13
    CHECK(!LuxCsv_ParseFileName("20260230.CSV", &d));        // 30 February
    CHECK(!LuxCsv_ParseFileName("19991231.CSV", &d));        // before LUXCSV_YEAR_MIN
    CHECK(!LuxCsv_ParseFileName("", &d));
    CHECK(d.year == 1 && d.month == 2 && d.day == 3);

    // Round trip: every name written by LuxCsv_FileName() is read back.
    char name[LUXCSV_FILE_NAME_SIZE];
    Date in = MakeDate(2099, 12, 31), out;
    LuxCsv_FileName(&in, name);
    CHECK(LuxCsv_ParseFileName(name, &out) && LuxCsv_CompareDates(&in, &out) == 0);
}

static bool Parse(const char *text, uint8_t *hour, uint8_t *minute, uint16_t *lux)
{
    return LuxCsv_ParseLine(text, (uint8_t)strlen(text), hour, minute, lux);
}

static void TestParseLine(void)
{
    uint8_t hour = 99, minute = 99;
    uint16_t lux = 9;

    CHECK(Parse("14:32,000523", &hour, &minute, &lux));
    CHECK(hour == 14 && minute == 32 && lux == 523);
    CHECK(Parse("00:00,000000", &hour, &minute, &lux));
    CHECK(hour == 0 && minute == 0 && lux == 0);
    CHECK(Parse("23:59,065534", &hour, &minute, &lux));
    CHECK(hour == 23 && minute == 59 && lux == LUX_MAX);
    CHECK(Parse("12:00,999999", &hour, &minute, &lux));      // above LUX_MAX: saturates
    CHECK(lux == LUX_MAX);
    CHECK(Parse("12:00,065535", &hour, &minute, &lux));      // would be LUX_NONE: saturates
    CHECK(lux == LUX_MAX);

    // Lines that must be rejected; the outputs must stay untouched.
    hour = 7; minute = 8; lux = 9;
    CHECK(!Parse("sep=,", &hour, &minute, &lux));            // header line 1
    CHECK(!Parse("time,lux", &hour, &minute, &lux));         // header line 2
    CHECK(!Parse("", &hour, &minute, &lux));
    CHECK(!Parse("14:32,0005", &hour, &minute, &lux));       // number cut off
    CHECK(!Parse("14:3", &hour, &minute, &lux));             // time cut off
    CHECK(!Parse("14:32,0005231", &hour, &minute, &lux));    // one digit too many
    CHECK(!Parse("14:32,000523\r", &hour, &minute, &lux));   // line break not removed
    CHECK(!Parse("24:00,000001", &hour, &minute, &lux));     // hour 24
    CHECK(!Parse("12:60,000001", &hour, &minute, &lux));     // minute 60
    CHECK(!Parse("14.32,000523", &hour, &minute, &lux));     // wrong separator
    CHECK(!Parse("14:32;000523", &hour, &minute, &lux));     // semicolon (Excel re-save)
    CHECK(!Parse("14:32,00 523", &hour, &minute, &lux));     // blank inside the number
    CHECK(!Parse("14:32,-00523", &hour, &minute, &lux));     // sign
    CHECK(hour == 7 && minute == 8 && lux == 9);

    // Round trip: every line written by LuxCsv_FormatLine() is read back.
    char line[LUXCSV_LINE_LENGTH + 1];
    LuxSample s = MakeSample(2026, 11, 30, 9, 5, 40000);
    uint8_t length = LuxCsv_FormatLine(&s, line);
    CHECK(LuxCsv_ParseLine(line, length - 2, &hour, &minute, &lux));    // without CR LF
    CHECK(hour == 9 && minute == 5 && lux == 40000);
}

static void TestCompareDates(void)
{
    Date a = MakeDate(2026, 6, 15);
    Date b;
    b = MakeDate(2026, 6, 15); CHECK(LuxCsv_CompareDates(&a, &b) == 0);
    b = MakeDate(2026, 6, 16); CHECK(LuxCsv_CompareDates(&a, &b) < 0);
    b = MakeDate(2026, 6, 14); CHECK(LuxCsv_CompareDates(&a, &b) > 0);
    b = MakeDate(2026, 7, 1);  CHECK(LuxCsv_CompareDates(&a, &b) < 0);   // month beats day
    b = MakeDate(2025, 12, 31); CHECK(LuxCsv_CompareDates(&a, &b) > 0);  // year beats month
}

// The test runner sets a breakpoint here, so it does not have to wait longer
// than the tests really take.
void __attribute__((noinline)) TestsFinished(void)
{
    Nop();
}

int main(void)
{
    TestFileName();
    TestFormatLine();
    TestValidDate();
    TestValidSample();
    TestHeader();
    TestParseFileName();
    TestParseLine();
    TestCompareDates();
#ifdef FORCE_FAIL
    CHECK(false);   // self check of the test runner: this build must be reported as failed
#endif
    testDone = 0xA5A5;
    TestsFinished();
    while (1) {
        Nop();
    }
}
