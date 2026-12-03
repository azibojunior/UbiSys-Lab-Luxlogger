/* Sensor.c - light sensor (logging of the light sensor, Mehmet)
 *
 * ReadCTMU() in TouchSense.c reads analog input AN0 into _potADC (the
 * professor calls it the potentiometer). On our board both the knob and the
 * light sensor change this value. 10-bit ADC: 0..1023, higher = brighter.
 *
 * This version returns the RAW ADC value, not lux. How to turn it into lux
 * depends on the sensor and its data sheet, which is still open (Mehmet).
 * Every other file only calls Sensor_ReadLux(), so the conversion can be
 * added here later without changing anything else.
 * (Lopez's stub multiplied by 64. Mehmet's logger test on GitHub logs the raw
 * _potADC, and his logger.h says 0-1023, so this version returns it raw.)
 */
#include "Sensor.h"
#include "TouchSense.h"     // _potADC, filled by ReadCTMU()

void Sensor_Init(void)
{
    // Nothing to do: ReadCTMU() in the main loop also reads AN0.
}

uint16_t Sensor_ReadLux(void)
{
    return _potADC;         // raw 0..1023: always below LUX_MAX, never LUX_NONE
}
