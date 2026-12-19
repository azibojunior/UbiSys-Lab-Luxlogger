/* Sensor.h - light sensor (logging of the light sensor, Mehmet)
 *
 * Interface written by Lopez for the team project. Integration branch:
 * Sensor_ReadLux() returns Mehmet's AdcToLux() of the ADC value (lux.c/h,
 * 14 Dec), rounded to whole lux. With LUX_FACTOR = 20 the values go from 0
 * (dark, ADC up to 45) to about 306 (the sensor saturates from ADC 694 up);
 * the knob and the light sensor both change it.
 * Precondition: ReadCTMU() is called in every pass of the main loop, because
 * it also reads AN0 into _potADC (see TouchSense.c).
 */
#ifndef SENSOR_H
#define SENSOR_H

#include "LuxLogger.h"

void     Sensor_Init(void);
uint16_t Sensor_ReadLux(void);  // lux now (0..about 306); never LUX_NONE
uint16_t Sensor_MaxLux(void);   // lux at the ceiling of the sensor (about 306)

#endif // SENSOR_H
