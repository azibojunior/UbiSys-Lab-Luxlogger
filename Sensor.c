/* Sensor.c - light sensor (logging of the light sensor, Mehmet)
 *
 * ReadCTMU() in TouchSense.c reads analog input AN0 into _potADC (the
 * professor calls it the potentiometer). On our board both the knob and the
 * light sensor (TSL250R) change this value. 10-bit ADC: 0..1023, higher = brighter.
 *
 * Sensor_ReadLux() converts it with Mehmet's AdcToLux() (lux.c/h from the
 * branch logging_light_sensor): lux = (ADC - ADC_DARK) * LUX_MUL / LUX_DIV.
 * LUX_MUL and LUX_DIV are still 1 and 1 until his calibration against a lux
 * meter, so for now the result is the ADC value minus 3, not real lux yet.
 * Every other file only calls Sensor_ReadLux(), so nothing else changes.
 */
#include "Sensor.h"
#include "TouchSense.h"     // _potADC, filled by ReadCTMU()
#include "lux.h"            // Mehmet's AdcToLux()

void Sensor_Init(void)
{
    // Nothing to do: ReadCTMU() in the main loop also reads AN0.
}

uint16_t Sensor_ReadLux(void)
{
    uint16_t lux = AdcToLux(_potADC);

    if (lux > LUX_MAX) {
        lux = LUX_MAX;      // team rule (LuxLogger.h): a real value is never LUX_NONE
    }
    return lux;
}
