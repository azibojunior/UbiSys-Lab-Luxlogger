/* Sensor.c - light sensor (logging of the light sensor, Mehmet)
 *
 * ReadCTMU() in TouchSense.c reads analog input AN0 into _potADC (the
 * professor calls it the potentiometer). On our board both the knob and the
 * light sensor (TSL250R) change this value. 10-bit ADC: 0..1023, higher = brighter.
 *
 * Sensor_ReadLux() converts it with Mehmet's AdcToLux() (lux.c/h from the
 * branch logging_light_sensor, calibrated on 17 Dec): ADC value -> millivolts,
 * minus the dark voltage of the sensor (VD_MV, 0 since the calibration),
 * divided by its responsivity = irradiance in uW/cm^2, times LUX_FACTOR (20.2)
 * = lux. AdcToLux() returns a float; the logger and
 * the stick store whole lux, so it is rounded here, as in Mehmet's main.c.
 * Every other file only calls Sensor_ReadLux() and Sensor_MaxLux().
 */
#include "Sensor.h"
#include "TouchSense.h"     // _potADC, filled by ReadCTMU()
#include "lux.h"            // Mehmet's AdcToLux(), ADC_SAT

void Sensor_Init(void)
{
    // Nothing to do: ReadCTMU() in the main loop also reads AN0.
}

// Mehmet's lux as a decimal number -> whole lux, never LUX_NONE.
static uint16_t RoundLux(float lux)
{
    if (lux < 0.0f) {
        lux = 0.0f;
    }
    if (lux > LUX_MAX) {
        lux = LUX_MAX;      // team rule (LuxLogger.h): a real value is never LUX_NONE
    }
    return (uint16_t)(lux + 0.5f);      // round to the nearest whole lux
}

uint16_t Sensor_ReadLux(void)
{
    return RoundLux(AdcToLux(_potADC));
}

uint16_t Sensor_MaxLux(void)
{
    return RoundLux(AdcToLux(ADC_SAT));     // at the ceiling of the sensor (ADC_SAT)
}
