#include "bme280.h"
#include "i2c.h"

#define I2C_OK 0
#define I2C_ERR_TIMEOUT 1
#define I2C_ERR_NACK 2

int32_t t_fine; 

uint16_t dig_T1;
int16_t  dig_T2;
int16_t  dig_T3;

uint16_t dig_P1;
int16_t  dig_P2;
int16_t  dig_P3;
int16_t  dig_P4;
int16_t  dig_P5;
int16_t  dig_P6;
int16_t  dig_P7;
int16_t  dig_P8;
int16_t  dig_P9;

uint16_t dig_H1;
int16_t dig_H2;
uint16_t dig_H3;
int16_t dig_H4;
int16_t dig_H5;
int16_t dig_H6;

static uint8_t BME280_WriteRegister(uint8_t reg, uint8_t value) {
    if (I2C_Start(BME280_I2C_ADDR_W) != I2C_OK) return 1;
    if (I2C_Write(reg) != I2C_OK) return 1;
    if (I2C_Write(value) != I2C_OK) return 1;

    I2C_Stop();
    return 0;
}

static uint8_t BME280_ReadRegister(uint8_t reg, uint8_t *value) {
    if (I2C_Start(BME280_I2C_ADDR_W) != I2C_OK) return 1;
    if (I2C_Write(reg) != I2C_OK) return 1;
    if (I2C_Start(BME280_I2C_ADDR_R) != I2C_OK) return 1;
    
    if (I2C_Read_Nack(value) != I2C_OK) return 1;
    
    I2C_Stop();
    return 0;
}

static uint8_t BME280_ReadBlock(uint8_t reg, uint8_t *buffer, uint8_t length) {
    if (I2C_Start(BME280_I2C_ADDR_W) != I2C_OK) return 1;
    if (I2C_Write(reg) != I2C_OK) return 1;
    if (I2C_Start(BME280_I2C_ADDR_R) != I2C_OK) return 1;
    
    for (uint8_t i = 0; i < length; i++) {
        if (i == (length - 1)) {
            if (I2C_Read_Nack(buffer + i) != I2C_OK) return 1;
        } else {
            if (I2C_Read_Ack(buffer + i) != I2C_OK) return 1;
        }
    }
    
    I2C_Stop();
    return 0;
}

uint8_t BME280_Init(void) {
    uint8_t id;
    if (BME280_ReadRegister(0xD0, &id) != I2C_OK) return 1;
    if (id != 0x60) return 1;

    BME280_WriteRegister(BME280_REG_CTRL_HUM, 0x01); //CNTRL HUM overssampling x1
    BME280_WriteRegister(BME280_REG_CTRL_MEAS, 0x23);

    uint8_t calib1[26];

    if (BME280_ReadBlock(0x88, calib1, 26) != 0) return 1;

    // Reading Temp calib
    dig_T1 = (uint16_t)( ((uint16_t)calib1[1] << 8) | calib1[0] );
    dig_T2 = (int16_t)( ((uint16_t)calib1[3] << 8) | calib1[2] );
    dig_T3 = (int16_t)( ((uint16_t)calib1[5] << 8) | calib1[4] );

    // Reading Press calib
    dig_P1 = (uint16_t)( ((uint16_t)calib1[7] << 8) | calib1[6] );
    dig_P2 = (int16_t)( ((uint16_t)calib1[9] << 8) | calib1[8] );
    dig_P3 = (int16_t)( ((uint16_t)calib1[11] << 8) | calib1[10] );
    dig_P4 = (int16_t)( ((uint16_t)calib1[13] << 8) | calib1[12] );
    dig_P5 = (int16_t)( ((uint16_t)calib1[15] << 8) | calib1[14] );
    dig_P6 = (int16_t)( ((uint16_t)calib1[17] << 8) | calib1[16] );
    dig_P7 = (int16_t)( ((uint16_t)calib1[19] << 8) | calib1[18] );
    dig_P8 = (int16_t)( ((uint16_t)calib1[21] << 8) | calib1[20] );
    dig_P9 = (int16_t)( ((uint16_t)calib1[23] << 8) | calib1[22] );

    // Reading Hum calib (calib1)
    dig_H1 = calib1[25]; // uint8_t

    uint8_t calib2[7];
    if (BME280_ReadBlock(0xE1, calib2, 7) != 0) return 1;

    dig_H2 = (int16_t)( ((uint16_t)calib2[1] << 8) | calib2[0] );
    dig_H3 = calib2[2]; // uint8_t
    dig_H4 = (int16_t)( ((uint16_t)calib2[3] << 4) | (calib2[4] & 0x0F) );
    dig_H5 = (int16_t)( ((uint16_t)calib2[5] << 4) | (calib2[4] >> 4) );
    dig_H6 = (int8_t)calib2[6]; // Строго через int8_t для правильного минуса!

    return 0;
}


uint8_t BME280_ReadAll(int32_t *raw_t, int32_t *raw_p, int32_t *raw_h) {
    uint8_t data[8];

    if (BME280_ReadBlock(0xF7, data, 8) != 0 ) return 1;

    *raw_p = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | (data[2] >> 4);
    *raw_t = ((int32_t)data[3] << 12) | ((int32_t)data[4] << 4) | (data[5] >> 4);
    *raw_h = ((int32_t)data[6] << 8) | data[7];

    return 0;
}

//COMPENSATIONS

int32_t BME280_Compensate_T(int32_t adc_T) {
    int32_t var1, var2, T;
    
    var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) * ((int32_t)dig_T3)) >> 14;
    
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    
    return T;
}

uint32_t BME280_Compensate_P(int32_t adc_P) {
    int32_t var1, var2;
    uint32_t p;
    
    var1 = (((int32_t)t_fine) >> 1) - (int32_t)64000;
    var2 = (((var1>>2) * (var1>>2)) >> 11 ) * ((int32_t)dig_P6);
    var2 = var2 + ((var1*((int32_t)dig_P5)) << 1);
    var2 = (var2>>2)+(((int32_t)dig_P4) << 16);
    var1 = (((dig_P3 * (((var1>>2) * (var1>>2)) >> 13 )) >> 3) + ((((int32_t)dig_P2) * var1)>>1))>>18;
    var1 = ((((32768+var1))*((int32_t)dig_P1))>>15);
    
    if (var1 == 0) return 0;
    
    p = (((uint32_t)(((int32_t)1048576)-adc_P)-(uint32_t)(var2>>12)))*3125;
    if (p < 0x80000000) p = (p << 1) / ((uint32_t)var1);
    else p = (p / (uint32_t)var1) * 2;
    
    var1 = (((int32_t)dig_P9) * ((int32_t)(((p>>3) * (p>>3))>>13)))>>12;
    var2 = (((int32_t)(p>>2)) * ((int32_t)dig_P8))>>13;
    p = (uint32_t)((int32_t)p + ((var1 + var2 + dig_P7) >> 4));
    
    return p;
}

uint32_t BME280_Compensate_H(int32_t adc_H) {
    int32_t v_x1_u32r;
    
    v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)dig_H4) << 20) - (((int32_t)dig_H5) * v_x1_u32r)) + 
                ((int32_t)16384)) >> 15) * (((((((v_x1_u32r * ((int32_t)dig_H6)) >> 10) * (((v_x1_u32r * ((int32_t)dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) * ((int32_t)dig_H2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    
    return (uint32_t)(v_x1_u32r >> 12);
}