#include <inttypes.h>
#include <avr/io.h>
#include "timer.h"

#define BUTTON_PIN PB6

#define DOUBLE_CLICK_TIME 250

void Button_Init(void) {
    DDRB &= ~(1 << BUTTON_PIN);
    PORTB |= (1 << BUTTON_PIN);
}

uint8_t Button_GetAction(void) {
    static uint32_t last_debounce_time = 0;
    static uint8_t last_button_state = 1;
    static uint8_t button_state = 1;

    static uint8_t click_count = 0;
    static uint32_t last_click_time = 0;

    uint8_t current_raw = (PINB & (1 << BUTTON_PIN)) ? 1 : 0;

    uint8_t old_raw = last_button_state;
    last_button_state = current_raw;

    uint8_t result = 0;

    if (click_count > 0 && (Timer_GetMillis() - last_click_time) > DOUBLE_CLICK_TIME) {
        if (click_count == 1) result = 1;
        else if (click_count == 2) result = 2;
        
        click_count = 0;

        return result;
    }

    if (current_raw != old_raw) {
        last_debounce_time = Timer_GetMillis();
    }


    if ((Timer_GetMillis() - last_debounce_time) > 50) {
        
        if (current_raw != button_state) {
            button_state = current_raw;
            
            if (button_state == 0) {

                click_count++;
                last_click_time = Timer_GetMillis();
            }
        }
    }

    return 0;
}