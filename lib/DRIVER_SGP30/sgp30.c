#include "i2c.h"
#include "sgp30.h"
#include <math.h>
#include <avr/eeprom.h>
#include <util/delay.h>

uint8_t SGP30_Init(void) {
    if (I2C_Start(SGP30_I2C_ADDR_W) != 0) return 1;
    if (I2C_Write(0x20) != 0) return 1;
    if (I2C_Write(0x03) != 0) return 1;

    I2C_Stop();

    return 0;
}

//CRC-8 magic from Sensirion
static uint8_t SGP30_CalcCRC(uint8_t data1, uint8_t data2) {
    uint8_t crc = 0xFF;
    uint8_t data[2] = {data1, data2};
    
    for (uint8_t i = 0; i < 2; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++) {
            if (crc & 0x80) crc = (crc << 1) ^ 0x31;
            else crc <<= 1;
        }
    }
    return crc;
}

uint8_t SGP30_StartIAQ(void) {
    if (I2C_Start(SGP30_I2C_ADDR_W) != 0) return 1;
    if (I2C_Write(0x20) != 0) return 1;
    if (I2C_Write(0x08) != 0) return 1;
    
    I2C_Stop();
    return 0;
}

uint8_t SGP30_FetchIAQ(uint16_t *co2, uint16_t *tvoc) {
    uint8_t data[6];
    
    if (I2C_Start(SGP30_I2C_ADDR_R) != 0) return 1;

    for (uint8_t i = 0; i < 6; i++) {
        if (i == 5) {
            if (I2C_Read_Nack(data + i) != 0) return 1;
        } else {
            if (I2C_Read_Ack(data + i) != 0) return 1;
        }
    }

    I2C_Stop();

    if ((SGP30_CalcCRC(data[0], data[1]) != data[2])
    || (SGP30_CalcCRC(data[3], data[4]) != data[5])) return 1;

    *co2 = (data[0] << 8) | data[1];
    *tvoc = (data[3] << 8) | data[4];

    return 0;
}

uint16_t SGP30_CalculateAbsoluteHumidity(int32_t temp_scaled, uint32_t hum_scaled) {
    
    float t = (float)temp_scaled / 100.0f;
    float rh = (float)hum_scaled / 1024.0f;

    float absolute_humidity = 216.7f * ((rh / 100.0f) * 6.112f * exp((17.62f * t) / (243.12f + t))) / (273.15f + t);

    uint16_t ah_fixed_point = (uint16_t)(absolute_humidity * 256.0f);

    return ah_fixed_point;
}

uint8_t SGP30_SetAbsoluteHumidity(uint16_t ah_data) {
    if (I2C_Start(SGP30_I2C_ADDR_W) != 0) return 1;
    if (I2C_Write(0x20) != 0) return 1;
    if (I2C_Write(0x61) != 0) return 1;

    uint8_t ah_msb = (ah_data >> 8);
    uint8_t ah_lsb = (ah_data & 0xFF);

    if (I2C_Write(ah_msb) != 0) return 1;
    if (I2C_Write(ah_lsb) != 0) return 1;
    if (I2C_Write(SGP30_CalcCRC(ah_msb, ah_lsb)) != 0) return 1;

    I2C_Stop();

    return 0;
}

uint8_t SGP30_GetBaseline(uint16_t *eco2_base, uint16_t *tvoc_base) {
    uint8_t data[6];

    if (I2C_Start(SGP30_I2C_ADDR_W) != 0) return 1;
    if (I2C_Write(0x20) != 0) return 1;
    if (I2C_Write(0x15) != 0) return 1;

    I2C_Stop();

    _delay_ms(10);

    if (I2C_Start(SGP30_I2C_ADDR_R) != 0) return 1;

    for (uint8_t i = 0; i < 6; i++) {
        if (i == 5) {
            if (I2C_Read_Nack(&data[i]) != 0) return 1;
        } else {
            if (I2C_Read_Ack(&data[i]) != 0) return 1;
        }
    }
    
    I2C_Stop();

    if ((SGP30_CalcCRC(data[0], data[1]) != data[2])
    || (SGP30_CalcCRC(data[3], data[4]) != data[5])) return 1;

    *eco2_base = (data[0] << 8) | data[1];
    *tvoc_base = (data[3] << 8) | data[4];
    return 0;
}

uint8_t SGP30_SetBaseline(uint16_t eco2_base, uint16_t tvoc_base) {
    uint8_t tvoc_msb = (tvoc_base >> 8);
    uint8_t tvoc_lsb = (tvoc_base & 0xFF);

    uint8_t eco2_msb = (eco2_base >> 8);
    uint8_t eco2_lsb = (eco2_base & 0xFF);

    if (I2C_Start(SGP30_I2C_ADDR_W) != 0) return 1;
    if (I2C_Write(0x20) != 0) return 1;
    if (I2C_Write(0x1E) != 0) return 1;
    
    if (I2C_Write(tvoc_msb) != 0) return 1;
    if (I2C_Write(tvoc_lsb) != 0) return 1;
    if (I2C_Write(SGP30_CalcCRC(tvoc_msb, tvoc_lsb)) != 0) return 1;

    if (I2C_Write(eco2_msb) != 0) return 1;
    if (I2C_Write(eco2_lsb) != 0) return 1;
    if (I2C_Write(SGP30_CalcCRC(eco2_msb, eco2_lsb)) != 0) return 1;

    I2C_Stop();

    return 0;
}

