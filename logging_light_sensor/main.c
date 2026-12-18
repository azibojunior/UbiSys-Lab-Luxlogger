#include "PIC24FStarter.h"
#include "SH1101A.h"
#include "lux.h"
#include "logger.h"
#include <xc.h>

// Approximate number of main loop passes per log entry
#define LOG_EVERY_LOOPS 100

// Raw ADC reading updated by ReadCTMU() from the TSL250R light sensor channel
extern uint16_t _potADC;

// 3x5 bitmap font table for decimal digits '0' through '9'
static const uint8_t s_d3x5[10][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}
};

// Returns a 5-row bitmap pattern for characters used in "LUX:" and "LOG:" labels
static uint8_t Glyph(char ch, uint8_t r) {
    switch (ch) {
        case 'L': return (const uint8_t[]){4,4,4,4,7}[r];
        case 'U': return (const uint8_t[]){5,5,5,5,7}[r];
        case 'X': return (const uint8_t[]){5,5,2,5,5}[r];
        case 'O': return (const uint8_t[]){7,5,5,5,7}[r];
        case 'G': return (const uint8_t[]){7,4,5,5,7}[r];
        case ':': return (const uint8_t[]){0,2,0,2,0}[r];
        default:  return 0;
    }
}

// Draws a filled rectangle at (x, y) with width w, height h, and color c (BLACK/WHITE)
static void Rect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) {
    SetColor(c);
    for (int16_t dy = 0; dy < h; dy++)
        for (int16_t dx = 0; dx < w; dx++) PutPixel(x + dx, y + dy);
}

// Clears a 6x10 cell and scales a 3x5 character/digit bitmap by 2x horizontally and vertically
static void DrawRows(int16_t x, int16_t y, const uint8_t rows[5]) {
    Rect(x, y, 6, 10, BLACK);
    for (uint8_t r = 0; r < 5; r++)
        for (uint8_t c = 0; c < 3; c++)
            if ((rows[r] >> (2 - c)) & 1) Rect(x + c * 2, y + r * 2, 2, 2, WHITE);
}

// Renders a string starting at (x, y) using 8-pixel horizontal character spacing
static void Text2x(int16_t x, int16_t y, const char *s) {
    for (; *s; s++, x += 8) {
        uint8_t rows[5];
        for (uint8_t r = 0; r < 5; r++) rows[r] = Glyph(*s, r);
        DrawRows(x, y, rows);
    }
}

// Draws a 4-digit unsigned integer with leading zeros starting at (x, y)
static void Num4(int16_t x, int16_t y, uint16_t v) {
    for (int8_t i = 3; i >= 0; i--, v /= 10)
        DrawRows(x + i * 8, y, s_d3x5[v % 10]);
}

int main(void) {
    // Initialize MCU clock, CTMU/ADC acquisition, SH1101A OLED display, and RAM logger
    INIT_CLOCK();
    CTMUInit();
    ResetDevice();
    Rect(0, 0, 128, 64, BLACK);
    Logger_Init();

    // Draw static labels on the OLED: LUX readout in the middle, LOG counter below
    Text2x(4, 20, "LUX:");
    Text2x(4, 44, "LOG:");

    // Track previous rendered values to avoid unnecessary OLED redraws
    uint16_t oldLux = 9999;
    uint8_t  oldSat = 255;
    uint16_t oldLog = 9999;

    // Loop counter and simulated timestamp for periodic RAM logging
    uint16_t logCounter = 0;
    uint8_t  day = 14, month = 12;
    uint8_t  hour = 0, minute = 0;

    while (1) {
        // Average 8 ADC samples to reduce measurement noise
        uint32_t sum = 0;
        for (uint8_t i = 0; i < 8; i++) {
            ReadCTMU();
            for (volatile uint32_t d = 0; d < 2000; d++) {}
            sum += _potADC;
        }
        uint16_t adc = (uint16_t)(sum / 8);

        // Convert averaged ADC reading to rounded Lux clamped to [0, 9999]
        float lx = AdcToLux(adc);
        if (lx < 0) lx = 0;
        if (lx > 9999) lx = 9999;
        uint16_t luxInt = (uint16_t)(lx + 0.5);

        // Check whether the TSL250R output has reached the saturation threshold
        uint8_t sat = IrradianceSaturated(adc);

        // Add one log entry every LOG_EVERY_LOOPS cycles.
        // The time stamp is not real: minute counts up with every entry.
        // A real clock (RTCC) will be added later.
        logCounter++;
        if (logCounter >= LOG_EVERY_LOOPS) {
            logCounter = 0;
            Logger_AddEntry(day, month, hour, minute, luxInt);

            minute++;
            if (minute >= 60) {
                minute = 0;
                hour++;
                if (hour >= 24) {
                    hour = 0;
                }
            }
        }

        // Update LUX value and saturation indicator when either changes
        if (luxInt != oldLux || sat != oldSat) {
            oldLux = luxInt;
            oldSat = sat;
            Num4(40, 20, luxInt);
            Rect(104, 20, 14, 10, sat ? WHITE : BLACK);
        }

        // Update 4-digit LOG entry count when a new entry is stored
        uint16_t logCount = Logger_GetCount();
        if (logCount > 9999) logCount = 9999;
        if (logCount != oldLog) {
            oldLog = logCount;
            Num4(40, 44, logCount);
        }

        // Delay loop between measurement cycles
        for (volatile uint32_t d = 0; d < 80000; d++) {}
    }
    
}
