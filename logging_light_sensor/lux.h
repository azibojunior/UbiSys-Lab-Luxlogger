/* lux.h
 *
 * Conversion of the ADC value of the light sensor (TSL250R) to lux.
 *
 * The sensor output voltage is proportional to the light power on the sensor.
 * Lux depends on the colour of the light as well (the eye reacts differently
 * from the sensor), so the factor cannot be calculated from the datasheet.
 * It has to be found with a calibration against a reference lux meter:
 *
 *   1. Keep LUX_MUL and LUX_DIV at 1. The value shown by the board is then
 *      (ADC value - ADC_DARK).
 *   2. Measure the same light with the board and with the lux meter at 8 to 10
 *      different brightness levels. Use the same kind of light and the same
 *      diffuser (if any) for all of them. Do not use values near ADC_SAT.
 *   3. Divide lux by the board value for every measurement and take the average.
 *      Write the result as a fraction, for example 0.8 = 4 / 5.
 *   4. Enter the fraction in LUX_MUL (numerator) and LUX_DIV (denominator).
 */

#ifndef LUX_H
#define LUX_H

#include <stdint.h>

// ADC reading in the dark (dark voltage of the sensor, about 10 mV).
#define ADC_DARK  3

// At this ADC value or above the sensor output is at its ceiling (about 2.2 V
// at a 3.3 V supply), so the real light is at least as bright as shown.
#define ADC_SAT   690

// Calibration factor: lux = (adc - ADC_DARK) * LUX_MUL / LUX_DIV
// PLACEHOLDER: with 1 and 1 the result is NOT lux yet. Replace both values
// with the factor from the calibration.
#define LUX_MUL   1
#define LUX_DIV   1

// Converts the raw ADC value (0-1023) of the light sensor to lux.
// Values at or below ADC_DARK give 0.
uint16_t AdcToLux(uint16_t adc);

// Returns 1 if the sensor is saturated (the lux value is then not reliable),
// otherwise 0.
uint8_t  LuxSaturated(uint16_t adc);

#endif