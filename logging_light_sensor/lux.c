#include "lux.h"

/*
- Irradiance calculation steps (TSL250R + 10-bit ADC at 3.3V):
- 1. Clamp raw ADC reading to [ADC_DARK, ADC_SAT] to filter dark noise and clamp saturation.
- 2. Convert ADC count to sensor output voltage in millivolts:
-      voltage_mV = (adc * ADC_VREF_MV) / ADC_MAX
- 3. Subtract dark offset voltage (VD_MV) to isolate light-induced signal:
-      net_mV = voltage_mV - VD_MV
- 4. Divide net voltage by sensor responsivity (TSL_RESP, in mV per uW/cm^2)
-    to get irradiance in uW/cm^2:
-      irradiance (uW/cm^2) = net_mV / TSL_RESP
 */
uint32_t AdcToIrradiance(uint16_t adc)
{
    // Treat readings at or below dark threshold as zero irradiance
    if (adc <= ADC_DARK)
        return 0;

    // Clamp ADC at saturation count (~2.24V output at 3.3V VDD)
    if (adc >= ADC_SAT)
        adc = ADC_SAT;

    // Convert 10-bit ADC count to millivolts using 32-bit math to avoid overflow
    uint32_t voltage_mV = ((uint32_t)adc * ADC_VREF_MV) / ADC_MAX;

    // Ignore residual output at or below dark offset voltage
    if (voltage_mV <= VD_MV)
        return 0;

    // Convert net millivolts to irradiance in uW/cm^2
    return (voltage_mV - VD_MV) / TSL_RESP;
}

/*
- Lux approximation steps:
- 1. Compute floating-point irradiance in uW/cm^2 after removing dark offset (VD_MV).
- 2. Multiply irradiance by LUX_FACTOR to estimate illuminance in Lux for the target light source.
 */
float AdcToLux(uint16_t adc)
{
    if (adc <= ADC_DARK)
        return 0.0f;

    if (adc >= ADC_SAT)
        adc = ADC_SAT;

    uint32_t voltage_mV = ((uint32_t)adc * ADC_VREF_MV) / ADC_MAX;

    if (voltage_mV <= VD_MV)
        return 0.0f;

    // Floating-point irradiance in uW/cm^2
    float irradiance_uW_cm2 = (float)(voltage_mV - VD_MV) / (float)TSL_RESP;

    // Scale irradiance by calibrated/assumed Lux multiplier
    return irradiance_uW_cm2 * LUX_FACTOR;
}

// Returns 1 when ADC reaches or exceeds saturation threshold, otherwise 0
uint8_t IrradianceSaturated(uint16_t adc)
{
    return (adc >= ADC_SAT) ? 1 : 0;
}
