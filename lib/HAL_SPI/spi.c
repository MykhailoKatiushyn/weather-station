#include "spi.h"
#include <avr/io.h>

void SPI_Init(void) {
    // SCK (PB1), MOSI (PB2), CS (PB0) out
    DDRB |= (1 << PB1) | (1 << PB2) | (1 << PB0);
    
    // MISO (PB3) out
    DDRB &= ~(1 << PB3); 
    
    SPCR = (1 << SPE) | (1 << MSTR);
}