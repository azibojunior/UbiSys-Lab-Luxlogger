/* main.c - lux logger main loop
 *
 * Based on main.c of pic24fStarter by kvl@eti.uni-siegen.de (July 2025):
 * delay() is unchanged, the circle demo was replaced by the module calls.
 *
 * The same code as main.c in intergration_test: Lopez's main.c from
 * saving_to_USB (2 December), with my three additions so that all three
 * parts run in one program:
 *   1. Stack_Paint() as the very first line (the stack meter, StackCheck.c)
 *   2. Logger_Init(): Mehmet's RAM log (logger.c/h from logging_light_sensor)
 *   3. Logger_AddEntry() in LogSampleEveryMinute(): every sample goes into
 *      Mehmet's log in RAM and, as before, to Storage_Append() for the stick.
 * On this branch StorageStub.c stands in for the USB stick: Storage_Init(),
 * Storage_Tasks() and Storage_Append() do nothing, and the "stick" has six
 * test days. Without the light sensor, the light value comes from the knob
 * of the board (analog input AN0, _potADC in TouchSense.c).
 * The clock is still Lopez's stub (Clock.c): it starts at 1 January 2026,
 * 00:00, after every power-up.
 */

#include "PIC24FStarter.h"      // only here: contains the #pragma config lines
#include "LuxLogger.h"
#include "Clock.h"
#include "Sensor.h"
#include "Storage.h"
#include "UI.h"
#include "logger.h"             // Mehmet's RAM log
#include "StackCheck.h"         // the stack meter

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

// Lopez's logging step: one sample whenever a new minute has started. The
// first sample is taken right after power-up. If the loop is ever slower than
// one minute (only possible with the fast test clock), the skipped minutes
// simply have no value.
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
    Logger_AddEntry(now.date.day, now.date.month,
                    now.hour, now.minute, sample.lux);   // RAM log (Mehmet)
    Storage_Append(&sample);        // USB stick (Lopez): false = not saved, counted in StorageInfo
}

int main(void) {
    Stack_Paint();      // FIRST: mark the free stack while no interrupt is on

    INIT_CLOCK();       // 96 MHz PLL: also provides the 48 MHz USB clock
    CTMUInit();         // touch pads + potentiometer
    RGBMapColorPins();
    RGBTurnOnLED();
    ResetDevice();      // OLED

    Logger_Init();      // Mehmet's log in RAM: empty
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
