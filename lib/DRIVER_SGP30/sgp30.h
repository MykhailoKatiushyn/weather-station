#ifndef SGP30_H
#define SGP30_H

#include <stdint.h>

#define SGP30_I2C_ADDR_W (0x58 << 1) | 0
#define SGP30_I2C_ADDR_R (0x58 << 1) | 1

uint8_t SGP30_Init(void);

uint8_t SGP30_StartIAQ(void);
uint8_t SGP30_FetchIAQ(uint16_t *co2, uint16_t *tvoc);
uint16_t SGP30_CalculateAbsoluteHumidity(int32_t temp_scaled, uint32_t hum_scaled);

uint8_t SGP30_SetAbsoluteHumidity(uint16_t ah_data);

uint8_t SGP30_GetBaseline(uint16_t *eco2_base, uint16_t *tvoc_base);
uint8_t SGP30_SetBaseline(uint16_t eco2_base, uint16_t tvoc_base);

uint16_t Get_TVOC_Color(uint16_t *tvoc);
#endif