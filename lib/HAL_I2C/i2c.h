#ifndef I2C_H
#define I2C_H

#include <stdint.h>

void I2C_Init(void);
uint8_t I2C_Start(uint8_t address);
void I2C_Stop(void);

uint8_t I2C_Write(uint8_t data);

uint8_t I2C_Read_Ack(uint8_t *data);
uint8_t I2C_Read_Nack(uint8_t *data);

#endif