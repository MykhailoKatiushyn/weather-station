#include "timer.h"
#include <avr/interrupt.h>
#include <util/atomic.h>

static volatile uint32_t system_uptime_ms = 0;

void Timer1_Init(void) {
    TCCR1B |= (1 << WGM12); // Mode 4 - CTC

    TCCR1B |= (1 << CS11) | (1 << CS10);

    OCR1A = 249;

    TIMSK1 |= (1 << OCIE1A);

    sei();
}

ISR(TIMER1_COMPA_vect) {
    system_uptime_ms++;
}

uint32_t Timer_GetMillis(void) {
    uint32_t current_ms;
    
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        current_ms = system_uptime_ms;
    }
    
    return current_ms;
}