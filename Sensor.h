/* Sensor.h - light sensor (logging of the light sensor, Mehmet)
 *
 * Interface written by Lopez for the team project. Integration branch:
 * Sensor_ReadLux() returns Mehmet's AdcToLux() of the ADC value (lux.c/h,
 * calibrated on 17 Dec), rounded to whole lux. The values go from 0 (dark) up
 * to Sensor_MaxLux(), the ceiling of the sensor: it saturates from ADC_SAT =
 * 694 up, which is about 330 lux with LUX_FACTOR 20.2. The knob and the light
 * sensor both change it.
 * Precondition: ReadCTMU() is called in every pass of the main loop, because
 * it also reads AN0 into _potADC (see TouchSense.c).
 */
#ifndef SENSOR_H
#define SENSOR_H

#include "LuxLogger.h"

void     Sensor_Init(void);
uint16_t Sensor_ReadLux(void);  // lux now (0..Sensor_MaxLux()); never LUX_NONE
uint16_t Sensor_MaxLux(void);   // lux at the ceiling of the sensor (ADC_SAT)

#endif // SENSOR_H
