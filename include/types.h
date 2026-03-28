#ifndef TYPES_H
#define TYPES_H

#include <inttypes.h>

typedef struct {
    uint16_t co2;
    uint16_t tvoc;
    uint16_t saved_eco2;
    uint16_t saved_tvoc;

    uint8_t status;
    uint8_t baseline_status;
} SGP30_Data_t;

typedef struct {
    int32_t raw_t;
    int32_t raw_p;
    int32_t raw_h;
    
    int32_t real_t;
    uint32_t real_p;
    uint32_t real_h;
    
    uint8_t status;
} BME280_Data_t;

typedef enum {
    STATE_INIT = 0,
    STATE_BOOT_WAIT,
    STATE_HANDLE_BME,
    STATE_SGP_CMD,
    STATE_SGP_WAIT,
    STATE_SGP_FETCH,
    STATE_DISPLAY,
    STATE_ERROR
} SystemState_t;

typedef enum {
    THEME_NEON = 0,
    THEME_OCEAN,
    THEME_LIGHT
} ColorTheme_t;

typedef enum {
    SCREEN_DASHBOARD = 0, 
    SCREEN_DETAILS        
} ScreenType_t;

typedef struct {
    BME280_Data_t bme;
    SGP30_Data_t  sgp;
    SystemState_t current_state;
    ColorTheme_t theme;
    uint8_t force_redraw;
    ScreenType_t current_screen;
} WeatherStation_t;



#endif
