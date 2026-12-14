/*
 * Irradiance calculation overview (TSL250R + 10-bit ADC at 3.3V):
 * 1. Convert raw ADC count (0..1023) to sensor output voltage in mV:
 *      V_out_mV = (adc * ADC_VREF_MV) / ADC_MAX
 * 2. Subtract dark offset voltage (VD_MV) to remove zero-light baseline:
 *      V_net_mV = V_out_mV - VD_MV
 * 3. Divide net voltage by responsivity (TSL_RESP, in mV per uW/cm^2)
 *    to obtain irradiance in uW/cm^2:
 *      Irradiance (uW/cm^2) = V_net_mV / TSL_RESP
 *
 */

#ifndef LUX_H
#define LUX_H

#include <stdint.h>

// ADC limits (3.3V VDD & VREF, 10-bit ADC)
#define ADC_DARK     45
#define ADC_SAT      694        // Output saturates near VOM ~ 2.24V at 3.3V VDD (Figure 4)
#define VD_MV        145          // Typical dark output voltage (mV) from datasheet

// ADC configuration
#define ADC_MAX      1023       // Full-scale count for a 10-bit ADC (2^10 - 1)
#define ADC_VREF_MV  3300       // ADC reference voltage in millivolts (3.3V)

// TSL250R responsivity at 635 nm: 137 mV / (uW/cm^2)
#define TSL_RESP     137

// Approximate multiplier to convert irradiance (uW/cm^2) to Lux for the target light source
#define LUX_FACTOR   20

// Function declarations
uint32_t AdcToIrradiance(uint16_t adc);
float AdcToLux(uint16_t adc);
uint8_t IrradianceSaturated(uint16_t adc);

#endif
