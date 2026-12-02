/* main.c - lux logger main loop (owner: part A, integration)
 *
 * Based on main.c of pic24fStarter by kvl@eti.uni-siegen.de (July 2025):
 * delay() is unchanged, the circle demo was replaced by the module calls.
 *
 * Current state: the loop runs the USB stack, the stub status screen and a
 * minimal logging step (one sample per minute) so the USB part can be tested.
 * Part A replaces LogSampleEveryMinute() with the real logger.
 */

#include "PIC24FStarter.h"      // only here: contains the #pragma config lines
#include "LuxLogger.h"
#include "Clock.h"
#include "Sensor.h"
#include "Storage.h"
#include "UI.h"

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

// PLACEHOLDER for part A's logger: stores one sample whenever a new minute
// has started. The first sample is taken right after power-up. If the loop
// is ever slower than one minute (only possible with the fast test clock),
// the skipped minutes simply have no value.
static void LogSampleEveryMinute(void) {
    static bool     started = false;
    static Date     lastDate;
    static uint8_t  lastHour, lastMinute;

    DateTime now;
    Clock_Now(&now);
    if (started && now.minute == lastMinute && now.hour == lastHour
            && now.date.day == lastDate.day && now.date.month == lastDate.month
            && now.date.year == lastDate.year) {
        return;                     // still the same minute
    }
    started    = true;
    lastDate   = now.date;
    lastHour   = now.hour;
    lastMinute = now.minute;

    LuxSample sample;
    sample.date   = now.date;
    sample.hour   = now.hour;
    sample.minute = now.minute;
    sample.lux    = Sensor_ReadLux();
    Storage_Append(&sample);        // false = not saved, counted in StorageInfo
}

int main(void) {
    INIT_CLOCK();       // 96 MHz PLL: also provides the 48 MHz USB clock
    CTMUInit();         // touch pads + potentiometer
    RGBMapColorPins();
    RGBTurnOnLED();
    ResetDevice();      // OLED

    Clock_Init();       // before Storage_Init(): files get time stamps
    Sensor_Init();
    UI_Init();
    Storage_Init();     // switches on USB host mode (VBUS)

    while (1) {
        ReadCTMU();         // touch buttons[] and potentiometer _potADC
        Storage_Tasks();    // USB host stack: must run in every pass
        LogSampleEveryMinute();
        UI_Update();
        delay(10);          // same loop pace as the original demo (touch filter)
    }
}
