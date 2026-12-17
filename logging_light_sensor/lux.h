/*
 * Irradiance calculation (TSL250R + 10-bit ADC at 3.3 V):
 * 1. V_out_mV = (adc * ADC_VREF_MV) / ADC_MAX
 * 2. V_net_mV = V_out_mV - VD_MV
 * 3. Irradiance (uW/cm^2) = V_net_mV / TSL_RESP
 * Lux is approximated as Irradiance * LUX_FACTOR.
 */

#ifndef LUX_H
#define LUX_H

#include <stdint.h>

// ADC limits
#define ADC_DARK     0          // Measured reading with the sensor covered
#define ADC_SAT      694        // Highest reading observed (output saturates)

// ADC configuration
#define ADC_MAX      1023       // Full-scale count of the 10-bit ADC
#define ADC_VREF_MV  3300       // ADC reference voltage in mV

// Dark offset in mV, derived from ADC_DARK
#define VD_MV        ((uint32_t)ADC_DARK * ADC_VREF_MV / ADC_MAX)

// TSL250R typical responsivity at 635 nm: 137 mV / (uW/cm^2)
#define TSL_RESP     137

// Empirical factor, calibrated against a phone lux meter app
#define LUX_FACTOR   20.2f

uint32_t AdcToIrradiance(uint16_t adc);
float AdcToLux(uint16_t adc);
uint8_t IrradianceSaturated(uint16_t adc);

#endif
