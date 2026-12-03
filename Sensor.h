/* Sensor.h - light sensor (logging of the light sensor, Mehmet)
 *
 * Interface written by Lopez for the team project. Integration branch:
 * Sensor_ReadLux() returns the raw ADC value 0..1023 (higher = brighter; the
 * knob and the light sensor both change it). The conversion to real lux
 * (data sheet) is still open.
 * Precondition: ReadCTMU() is called in every pass of the main loop, because
 * it also reads AN0 into _potADC (see TouchSense.c).
 */
#ifndef SENSOR_H
#define SENSOR_H

#include "LuxLogger.h"

void     Sensor_Init(void);
uint16_t Sensor_ReadLux(void);  // raw 0..1023 for now; never LUX_NONE

#endif // SENSOR_H
