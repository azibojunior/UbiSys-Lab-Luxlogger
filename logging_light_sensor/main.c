/* Test of the logger module (logger.h / logger.c) on the starter project.
 *
 * The circle demo of the course is unchanged. The additions are marked with
 * "LOGGER TEST":
 *   - every LOG_EVERY loop passes one entry (fake date and time, value of
 *     the potentiometer input) is added to the log with Logger_AddEntry()
 *   - the number of stored entries is drawn as a line on the top row of the
 *     OLED (one pixel per entry), so the logging can be seen on the board
 *
 * Expected result on the board: the circle moves with the touch pads as
 * before, and a thin line on the top row of the display gets longer with
 * every new entry .
 */

#include "PIC24FStarter.h"
#include "logger.h"                      // LOGGER TEST: log module to be tested

extern uint16_t _potADC;                 // LOGGER TEST: value read by ReadCTMU() in TouchSense.c

#define LOG_EVERY 100                    // LOGGER TEST: loop passes between two entries

void delay(unsigned int milliseconds) {
    T1CONbits.TCKPS = 0b11; // Prescale 1:256
    PR1 = 47; TMR1 = 0; // Reset timer counter
    T1CONbits.TON = 1; // Turn on Timer1
    unsigned int count = 0;
    while (count < milliseconds) {
        while (!IFS0bits.T1IF); // Wait for Timer1 interrupt flag
        IFS0bits.T1IF = 0; // Clear Timer1 interrupt flag
        count++;
    }
    T1CONbits.TON = 0; // Turn off Timer1
}

// helper function for drawing a circle
void plotPoints(uint8_t xctr, uint8_t yctr, uint8_t x, uint8_t y) {
    PutPixel(xctr + x, yctr + y ); PutPixel(xctr - x, yctr + y );
    PutPixel(xctr + x, yctr - y ); PutPixel(xctr - x, yctr - y );
    PutPixel(xctr + y, yctr + x ); PutPixel(xctr - y, yctr + x );
    PutPixel(xctr + y, yctr - x ); PutPixel(xctr - y, yctr - x );
}
// draw a circle at (x,y) with radius r
void drawCircle(uint8_t x1, uint8_t y1, uint8_t r) {
    uint8_t x = 0, y = r;
    uint8_t p = 1 - r;
    plotPoints(x1, y1, x, y);
    while (x < y) {
        x++;
        if (p < 0) p += 2 * x + 1;
        else p += 2 * (x - --y) + 1;
        plotPoints(x1, y1, x, y);
    }
}


int main(void) {
    INIT_CLOCK(); CTMUInit(); RGBMapColorPins();
    uint16_t timeout=10;  // milliseconds
    uint8_t x = 63, y = 32;  // circle middle
    RGBTurnOnLED();
    ResetDevice();
    ClearDevice();
    int16_t aggr[5]; aggr[0]=aggr[1]=aggr[2]=aggr[3]=0;

    // LOGGER TEST: setup
    Logger_Init();                            // start with an empty log
    uint16_t logTimer = 0;                    // counts loop passes since the last entry
    uint16_t shownCount = 0xFFFF;             // entry count that is drawn on the screen
                                              // (0xFFFF = nothing drawn yet)
    uint8_t fakeMinute = 0, fakeHour = 12;    // fake clock (the real clock follows later)
    // LOGGER TEST: setup end

    while(1) { 
        ReadCTMU();  // fills _potADC and buttons

        // LOGGER TEST: add one entry every LOG_EVERY passes
        logTimer++;
        if (logTimer >= LOG_EVERY) {
            logTimer = 0;
            // entry: day 22, month 11, fake time, value of the potentiometer input
            Logger_AddEntry(22, 11, fakeHour, fakeMinute, _potADC);
            fakeMinute += 10;                 // the fake clock advances 10 minutes per entry
            if (fakeMinute >= 60) { fakeMinute = 0; fakeHour++; }
            if (fakeHour >= 24) fakeHour = 0;
        }
        // LOGGER TEST: end

        SetColor(BLACK);  // erase old circle:
        drawCircle(x,y, 9);drawCircle(x,y, 8);drawCircle(x,y, 7);
        SetColor(WHITE);  // draw circle:
        x = 63 + aggr[1] - aggr[3]; y = 32 - aggr[0] + aggr[2];        
        drawCircle(x,y, 9);drawCircle(x,y, 8);drawCircle(x,y, 7);

        // LOGGER TEST: show the number of stored entries as a line on the top row
        // (one pixel per entry, full line = 128 entries or more).
        // The circle never reaches the top row, so it does not erase the line.
        uint16_t count = Logger_GetCount();
        if (count != shownCount) {            // redraw only when the count changed
            shownCount = count;
            SetColor(WHITE);
            for (uint16_t i = 0; i < count && i < DISP_HOR_RESOLUTION; i++) {
                PutPixel(i, 0);
            }
        }
        // LOGGER TEST: end

        delay(timeout);
        for (uint8_t i=0; i<5; i++) {
            if (buttons[i]) aggr[i]++; else aggr[i]--;
            if (aggr[i] < 0) aggr[i]=0; 
            if (i==0 || i==2) { if (aggr[i]>22) aggr[i]=22; }
            else { if (aggr[i]>54) aggr[i]=54; }
        }
        SetRGBs(aggr[0]*4,aggr[1]*4,aggr[2]*4);
    }
    RGBTurnOffLED();
}
