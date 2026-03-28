#ifndef BME280_H
#define BME280_H

#include <stdint.h>

#define BME280_I2C_ADDR_W (0x76 << 1) | 0
#define BME280_I2C_ADDR_R (0x76 << 1) | 1

#define BME280_REG_ID        0xD0
#define BME280_REG_CTRL_MEAS 0xF4
#define BME280_REG_CTRL_HUM  0xF2

uint8_t BME280_Init(void);

uint8_t BME280_ReadAll(int32_t *raw_t, int32_t *raw_p, int32_t *raw_h);

int32_t BME280_Compensate_T(int32_t adc_T);
uint32_t BME280_Compensate_P(int32_t adc_P);
uint32_t BME280_Compensate_H(int32_t adc_H);
#endif