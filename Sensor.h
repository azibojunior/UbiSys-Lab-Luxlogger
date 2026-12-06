/* Sensor.h - light sensor (logging of the light sensor, Mehmet)
 *
 * Interface written by Lopez for the team project. Integration branch:
 * Sensor_ReadLux() returns Mehmet's AdcToLux() of the ADC value (lux.c/h).
 * Until his calibration (LUX_MUL / LUX_DIV = 1 / 1) that is the ADC value
 * minus 3: 0..1020, higher = brighter; the knob and the light sensor both
 * change it.
 * Precondition: ReadCTMU() is called in every pass of the main loop, because
 * it also reads AN0 into _potADC (see TouchSense.c).
 */
#ifndef SENSOR_H
#define SENSOR_H

#include "LuxLogger.h"

void     Sensor_Init(void);
uint16_t Sensor_ReadLux(void);  // lux (0..1020 until the calibration); never LUX_NONE

#endif // SENSOR_H
