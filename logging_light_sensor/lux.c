/* lux.c
 *
 * Conversion of the ADC value of the light sensor to lux.
 * See lux.h for the calibration steps and the constants.
 */

#include "lux.h"

// Linear conversion: subtract the dark value, then multiply by the factor
// LUX_MUL / LUX_DIV from the calibration. The calculation uses 32 bits so
// that large values do not overflow.
uint16_t AdcToLux(uint16_t adc) {
    if (adc <= ADC_DARK) {
        return 0;                   // dark: no light measured
    }
    return (uint16_t)(((uint32_t)(adc - ADC_DARK) * LUX_MUL) / LUX_DIV);
}

// The sensor output cannot go above a ceiling (limited by the supply voltage).
// At or above ADC_SAT the real light can be brighter than the value shown.
uint8_t LuxSaturated(uint16_t adc) {
    return (adc >= ADC_SAT) ? 1 : 0;
}