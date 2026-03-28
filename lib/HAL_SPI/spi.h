#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include <avr/io.h>

void SPI_Init(void);

static inline uint8_t SPI_Transfer(uint8_t data) {
    SPDR = data;
    while (!(SPSR & (1 << SPIF)));
    return SPDR;
}

#endif