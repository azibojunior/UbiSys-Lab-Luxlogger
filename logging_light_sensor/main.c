/* Author: kvl@eti.uni-siegen.de
 * Created on July 25, 2025, 11:18 AM
 *
 * Test of the lux module (lux.h / lux.c) and the logger module
 * (logger.h / logger.c) on the starter project.
 *
 * The circle demo of the course was removed. delay() is from the course.
 * The test uses only the drivers of the starter project, no other module.
 *
 * What the test does:
 *   - the light sensor value (_potADC) is converted to lux with AdcToLux()
 *   - every LOG_EVERY loop passes one entry (fake date and time, lux value)
 *     is stored with Logger_AddEntry() and read back with Logger_GetEntry()
 *
 * What to see on the OLED (rows in pixels from the top):
 *   row 0       line = number of stored entries (1 pixel per entry)
 *   rows 6-9    bar  = current lux value (full width = BAR_FULL_LUX)
 *   rows 12-13  line = shown only while the sensor is saturated
 *   rows 16-19  block at the left = last entry was read back correctly
 *
 * Test steps:
 *   1. cover the sensor: the bar gets very short
 *   2. add light: the bar grows, the saturation line appears at the ceiling
 *   3. wait: the line on row 0 grows with every new entry
 */

#include "PIC24FStarter.h"
#include "logger.h"
#include "lux.h"

extern uint16_t _potADC;        // sensor value, updated by ReadCTMU() in TouchSense.c

#define LOG_EVERY    20         // loop passes between two log entries
#define BAR_FULL_LUX 700        // lux value that fills the whole bar
                                // (set it to the highest lux value of the calibration)

// Waits for the given number of milliseconds using Timer1.
void delay(unsigned int milliseconds) {
    T1CONbits.TCKPS = 0b11; // Prescale 1:256
    PR1 = 47; TMR1 = 0;     // Reset timer counter
    T1CONbits.TON = 1;      // Turn on Timer1
    unsigned int count = 0;
    while (count < milliseconds) {
        while (!IFS0bits.T1IF); // Wait for Timer1 interrupt flag
        IFS0bits.T1IF = 0;      // Clear Timer1 interrupt flag
        count++;
    }
    T1CONbits.TON = 0;      // Turn off Timer1
}

// Draws a horizontal line of the given length (0-128) from the left edge,
// rows y to y + height - 1. Pixels from length to the right edge are erased.
static void DrawBarLine(uint8_t y, uint8_t height, uint16_t length) {
    for (uint16_t x = 0; x < DISP_HOR_RESOLUTION; x++) {
        SetColor(x < length ? WHITE : BLACK);
        for (uint8_t row = 0; row < height; row++) {
            PutPixel(x, y + row);
        }
    }
}

int main(void) {

    // ----- hardware initialisation -----
    INIT_CLOCK();
    CTMUInit();
    ResetDevice();
    SetColor(BLACK);                // clear with black
    ClearDevice();

    Logger_Init();                  // empty log

    // ----- variables of the test -----
    uint16_t logTimer = 0;          // loop passes since the last entry
    uint8_t fakeDay = 22, fakeMonth = 11;    // fake date
    uint8_t fakeHour = 12, fakeMinute = 0;   // fake clock, +10 minutes per entry
    uint8_t readbackOk = 0;         // 1 = last entry was read back correctly

    // values that are drawn on the screen (0xFFFF = nothing drawn yet)
    uint16_t shownCount = 0xFFFF;
    uint16_t shownBar   = 0xFFFF;
    uint8_t  shownSat   = 0xFF;
    uint8_t  shownOk    = 0xFF;

    while (1) {

        ReadCTMU();                                   // updates _potADC

        uint16_t lux = AdcToLux(_potADC);             // sensor value in lux
        uint8_t  saturated = LuxSaturated(_potADC);   // 1 = sensor at its ceiling

        // --- logging: add one entry every LOG_EVERY loop passes ---
        logTimer++;
        if (logTimer >= LOG_EVERY) {
            logTimer = 0;

            Logger_AddEntry(fakeDay, fakeMonth, fakeHour, fakeMinute, lux);

            // read the newest entry back: it must be what was just stored
            LogEntry last = Logger_GetEntry(Logger_GetCount() - 1);
            readbackOk = (last.day == fakeDay && last.month == fakeMonth &&
                          last.hour == fakeHour && last.minute == fakeMinute &&
                          last.lux == lux) ? 1 : 0;

            // the fake clock advances 10 minutes per entry
            fakeMinute += 10;
            if (fakeMinute >= 60) { fakeMinute = 0; fakeHour++; }
            if (fakeHour >= 24)   { fakeHour = 0; }
        }

        // --- display: redraw each item only when its value changed ---

        // row 0: number of stored entries (1 pixel per entry)
        uint16_t count = Logger_GetCount();
        if (count != shownCount) {
            shownCount = count;
            DrawBarLine(0, 1, count);
        }

        // rows 6-9: lux value as a bar (full width = BAR_FULL_LUX)
        uint32_t barLen = ((uint32_t)lux * DISP_HOR_RESOLUTION) / BAR_FULL_LUX;
        if (barLen > DISP_HOR_RESOLUTION) barLen = DISP_HOR_RESOLUTION;
        if ((uint16_t)barLen != shownBar) {
            shownBar = (uint16_t)barLen;
            DrawBarLine(6, 4, shownBar);
        }

        // rows 12-13: full line while the sensor is saturated
        if (saturated != shownSat) {
            shownSat = saturated;
            DrawBarLine(12, 2, saturated ? DISP_HOR_RESOLUTION : 0);
        }

        // rows 16-19: block at the left when the read-back of the log is correct
        if (readbackOk != shownOk) {
            shownOk = readbackOk;
            DrawBarLine(16, 4, readbackOk ? 8 : 0);
        }

        delay(50);
    }
}
