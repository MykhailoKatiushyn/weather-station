#include "i2c.h"
#include <avr/io.h>

#define I2C_TIMEOUT_CYCLES 10000

#define I2C_OK 0
#define I2C_ERR_TIMEOUT 1
#define I2C_ERR_NACK 2

void I2C_Init(void) {
    TWBR = 72;
}

uint8_t I2C_Start(uint8_t address) {
    
    uint16_t timeout = I2C_TIMEOUT_CYCLES;

    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);

    while (!(TWCR & (1<<TWINT))) {
        if (--timeout == 0) {
            return I2C_ERR_TIMEOUT;
        }
    }
    
    TWDR = address;
    
    TWCR = (1 << TWINT) | (1 << TWEN);

    timeout = I2C_TIMEOUT_CYCLES;

    while (!(TWCR & (1<<TWINT))) {
        if (--timeout == 0) {
            return I2C_ERR_TIMEOUT;
        }
    }
    
    uint8_t status = TWSR & 0xF8;
    if ((status != 0x18) && (status != 0x40)) {
        return I2C_ERR_NACK;
    }
    
    return I2C_OK;
}

void I2C_Stop(void) {
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

uint8_t I2C_Write(uint8_t data) {
    uint16_t timeout = I2C_TIMEOUT_CYCLES;

    TWDR = data;
    
    TWCR = (1 << TWINT) | (1 << TWEN);
    
    while (!(TWCR & (1<<TWINT))) {
        if (--timeout == 0) {
            return I2C_ERR_TIMEOUT;
        }
    }
    
    if ((TWSR & 0xF8) != 0x28) {
        return I2C_ERR_NACK;
    }
    
    return I2C_OK;
}

uint8_t I2C_Read_Ack(uint8_t *data) {
    uint16_t timeout = I2C_TIMEOUT_CYCLES;

    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
    
    while (!(TWCR & (1<<TWINT))) {
        if (--timeout == 0) {
            return I2C_ERR_TIMEOUT;
        }
    }

    *data = TWDR;
    return I2C_OK;
}

uint8_t I2C_Read_Nack(uint8_t *data) {
    uint16_t timeout = I2C_TIMEOUT_CYCLES;

    TWCR = (1 << TWINT) | (1 << TWEN);
        while (!(TWCR & (1<<TWINT))) {
        if (--timeout == 0) {
            return I2C_ERR_TIMEOUT;
        }
    }

    *data = TWDR;
    return I2C_OK;
}