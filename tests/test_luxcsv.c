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

int main(void)
{
    TestFileName();
    TestFormatLine();
    TestValidDate();
    TestValidSample();
    TestHeader();
#ifdef FORCE_FAIL
    CHECK(false);   // self check of the test runner: this build must be reported as failed
#endif
    testDone = 0xA5A5;
    while (1) {
        Nop();
    }
}
