#include "spi.h"
#include "tft.h"
#include "i2c.h"
#include "bme280.h"
#include "sgp30.h"
#include "timer.h"

#include <stdio.h>
#include <inttypes.h>

#include <avr/eeprom.h>

#include "types.h"
#include "gui.h"
#include "button.h"

WeatherStation_t system;

static uint32_t last_display_time = 0;
static uint32_t sgp_timer = 0;
static uint32_t baseline_timer = 0;
#define DELAY_TIME 1500
#define BASELINE_UPDATE_TIME 3600000UL

int main(void) {
    system.current_state = STATE_INIT;

    while (1) {

        uint8_t button_state = Button_GetAction();

        if (button_state == 1) {
            if (system.current_screen == SCREEN_DASHBOARD) system.current_screen = SCREEN_DETAILS;
            else system.current_screen = SCREEN_DASHBOARD;
    
            system.force_redraw = 1;
        }else if (button_state == 2) {
            if (system.theme == THEME_NEON) system.theme = THEME_OCEAN;
            else if (system.theme == THEME_OCEAN) system.theme = THEME_LIGHT;
            else system.theme = THEME_NEON;

            GUI_Select_Theme(&system);
            system.force_redraw = 1;
        }

        switch (system.current_state) {
            
            case STATE_INIT:
                SPI_Init();
                TFT_Init();
                Timer1_Init();
                Button_Init();

                I2C_Init();
                
                if (BME280_Init() == 0) system.bme.status = 1;
                else system.bme.status = 0;

                if (SGP30_Init() == 0) system.sgp.status = 1;
                else system.sgp.status = 0;

                system.sgp.saved_eco2 = eeprom_read_word((const uint16_t *)0x00);
                system.sgp.saved_tvoc = eeprom_read_word((const uint16_t *)0x02);

                if (system.sgp.saved_eco2 != 0xFFFF && system.sgp.saved_tvoc != 0xFFFF) {
                    system.sgp.baseline_status = 1;
                    SGP30_SetBaseline(system.sgp.saved_eco2, system.sgp.saved_tvoc);
                } else system.sgp.baseline_status = 0;

                system.theme = THEME_OCEAN;
                GUI_Init(&system);
                last_display_time = Timer_GetMillis();

                system.current_state = STATE_BOOT_WAIT;

                break;
            
            case STATE_BOOT_WAIT:
                if ((Timer_GetMillis() - last_display_time) >= 2000) {
                    system.force_redraw = 1;
                    system.current_state = STATE_HANDLE_BME;
                }

                break;
            case STATE_HANDLE_BME:
                if (BME280_ReadAll(&system.bme.raw_t, &system.bme.raw_p, &system.bme.raw_h) == 0) {
                        system.bme.real_t = BME280_Compensate_T(system.bme.raw_t);
                        system.bme.real_p = BME280_Compensate_P(system.bme.raw_p);
                        system.bme.real_h = BME280_Compensate_H(system.bme.raw_h);
                        system.bme.status = 1;
                    } else {
                        system.bme.status = 0;
                    }
                    
                    system.current_state = STATE_SGP_CMD;
                    break;

            case STATE_SGP_CMD: {
            
                uint16_t absolute_humidity = SGP30_CalculateAbsoluteHumidity(system.bme.real_t, system.bme.real_h);
                
                SGP30_SetAbsoluteHumidity(absolute_humidity);

                if (SGP30_StartIAQ() == 0 || system.sgp.status == 0) {
                    system.sgp.status = 1;
                    sgp_timer = Timer_GetMillis();
                    system.current_state = STATE_SGP_WAIT;
                }
                else {
                    system.sgp.status = 0;
                    system.current_state = STATE_DISPLAY;
                }
                
                break;
            }
            case STATE_SGP_WAIT:
                if ((Timer_GetMillis() - sgp_timer) >= 15) {
                    system.current_state = STATE_SGP_FETCH;
                }

                break;
            
            case STATE_SGP_FETCH:
                if (SGP30_FetchIAQ(&system.sgp.co2, &system.sgp.tvoc) == 0) {
                    system.sgp.status = 1;
                }
                else {
                    system.sgp.status = 0;
                }

                system.current_state = STATE_DISPLAY;
                break;

            case STATE_DISPLAY:
                if ((Timer_GetMillis() - last_display_time) >= DELAY_TIME) {
                    last_display_time = Timer_GetMillis();

                    GUI_Update(&system);

                    if ((Timer_GetMillis() - baseline_timer) >= BASELINE_UPDATE_TIME) {
                        baseline_timer = Timer_GetMillis();
                        uint16_t current_eco2, current_tvoc;
                        
                        if (SGP30_GetBaseline(&current_eco2, &current_tvoc) == 0) {
                            eeprom_update_word((uint16_t *)0x00, current_eco2);
                            eeprom_update_word((uint16_t *)0x02, current_tvoc);
                        }
                    }

                    system.current_state = STATE_HANDLE_BME; 
                }
                break;

            case STATE_ERROR:
                break;

            default:
                system.current_state = STATE_INIT;
                break;
        }
    }
}