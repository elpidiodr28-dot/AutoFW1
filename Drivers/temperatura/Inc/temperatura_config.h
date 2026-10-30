#ifndef TEMPERATURA_CONFIG_H
#define TEMPERATURA_CONFIG_H

/* Sensor confirmado: NTC 10k a 25 C, B3950, tolerancia 1%.
 * Divisor previsto con resistencia fija de 10k: verificar el montaje real.
 * 3V3 -- R fija -- PA0 -- NTC -- GND (NTC_A_GND = 1).
 * Para 3V3 -- NTC -- PA0 -- R fija -- GND usar NTC_A_GND = 0.
 * Alimentar el divisor desde la misma referencia del ADC (VDDA).
 */
#define TEMPERATURA_NTC_R25_OHM 10000.0f
#define TEMPERATURA_NTC_BETA_K 3950.0f
#define TEMPERATURA_R_FIJA_OHM 10000.0f
#ifndef TEMPERATURA_NTC_A_GND
#define TEMPERATURA_NTC_A_GND 1
#endif
#define TEMPERATURA_ADC_MAX 4095U
#define TEMPERATURA_ADC_MARGEN 4U
#define TEMPERATURA_VDDA_MV 3300U /* Solo para mostrar tension aproximada. */
#define TEMPERATURA_PROMEDIO 8U
#define TEMPERATURA_MIN_DC (-400)
#define TEMPERATURA_MAX_DC 1500

#endif
