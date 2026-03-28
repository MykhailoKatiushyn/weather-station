#include "tft.h"
#include "gui.h"
#include <inttypes.h>
#include "types.h"

// Theme Neon Dark
#define THEME_NEON_BG         0x0000 // Черный
#define THEME_NEON_TEXT_MAIN  0xFFFF // Белый
#define THEME_NEON_ACCENT_1   0x07FF // Неоновый голубой (Cyan)
#define THEME_NEON_ACCENT_2   0xF81F // Неоновый розовый (Magenta)

// ТЕМА 2: Deep Ocean
#define THEME_OCEAN_BG        0x0825 // Глубокий темно-синий
#define THEME_OCEAN_TEXT_MAIN 0xFFDF // Кремово-белый
#define THEME_OCEAN_ACCENT_1  0xFEA0 // Золотисто-желтый (Amber)
#define THEME_OCEAN_ACCENT_2  0x07EA // Мятно-зеленый

// ТЕМА 3: Clean Light
#define THEME_LIGHT_BG        0xFFFF // Белый
#define THEME_LIGHT_TEXT_MAIN 0x18E3 // Темно-серый (почти черный)
#define THEME_LIGHT_ACCENT_1  0xD000 // Насыщенный красный
#define THEME_LIGHT_ACCENT_2  0x0210 // Глубокий синий
 
#define COLOR_TVOC_EXCELLENT  0x07FF // Cyan (Голубой)
#define COLOR_TVOC_GOOD       0x07E0 // Green (Зеленый)
#define COLOR_TVOC_ACCEPTABLE 0xAFE5 // Yellow-Green (Салатовый)
#define COLOR_TVOC_MODERATE   0xFFE0 // Yellow (Желтый)
#define COLOR_TVOC_POOR       0xFD20 // Orange (Оранжевый)
#define COLOR_TVOC_UNHEALTHY  0xF800 // Red (Красный)
#define COLOR_TVOC_SEVERE     0xF81F // Magenta (Ярко-пурпурный)

typedef struct {
    uint16_t color_bg;
    uint16_t color_bg_second;
    uint16_t color_main;
    uint16_t color_accent_1;
    uint16_t color_accent_2;
    uint16_t color_error;
    uint16_t color_succes;
} Theme_t;

Theme_t colors;

void GUI_Select_Theme(WeatherStation_t *sys) {
    switch (sys->theme) {
        case THEME_NEON:
            colors.color_bg        = THEME_NEON_BG;
            colors.color_bg_second = THEME_NEON_ACCENT_2;
            colors.color_main      = THEME_NEON_TEXT_MAIN;
            colors.color_accent_1  = THEME_NEON_ACCENT_1;
            colors.color_accent_2  = THEME_NEON_ACCENT_2;
            colors.color_error     = 0xF800; 
            colors.color_succes    = 0x07E0; 
            break;

        case THEME_OCEAN:
            colors.color_bg       = THEME_OCEAN_BG;
            colors.color_bg_second = THEME_NEON_ACCENT_2;
            colors.color_main     = THEME_OCEAN_TEXT_MAIN;
            colors.color_accent_1 = THEME_OCEAN_ACCENT_1;
            colors.color_accent_2 = THEME_OCEAN_ACCENT_2;
            colors.color_error    = 0xF800;
            colors.color_succes   = 0x07E0;
            break;

        case THEME_LIGHT:
            colors.color_bg       = THEME_LIGHT_BG;
            colors.color_bg_second = THEME_NEON_ACCENT_2;
            colors.color_main     = THEME_LIGHT_TEXT_MAIN;
            colors.color_accent_1 = THEME_LIGHT_ACCENT_1;
            colors.color_accent_2 = THEME_LIGHT_ACCENT_2;
            colors.color_error    = 0xF800;
            colors.color_succes   = 0x07E0;
            break;
            
        default:
            break;
    }
}

static inline void GUI_DrawHeader(void) {
    TFT_FillScreen(colors.color_bg);
    TFT_SetCursor(10, 0);
    TFT_Printf(colors.color_accent_2, colors.color_bg, 2, 2, "MeteoStation v0.1");
    TFT_FillRect(1, 20, TFT_WIDTH - 1, 3, colors.color_accent_1);
}

void GUI_Init(WeatherStation_t *sys) {
    GUI_Select_Theme(sys);
    
    GUI_DrawHeader();

    TFT_SetCursor(10, 40);
    if (sys->bme.status == 1) TFT_Printf(colors.color_succes, colors.color_bg, 2, 2, "BME280 OK");
    else TFT_Printf(colors.color_error, colors.color_bg, 2, 2, "BME280 ERR");

    TFT_SetCursor(10, 70);

    if (sys->sgp.status == 1) TFT_Printf(colors.color_succes, colors.color_bg, 2, 2, "SGP30 OK");
    else TFT_Printf(colors.color_error, colors.color_bg, 2, 2, "SGP30 ERR");

    TFT_SetCursor(10, 100);

    if (sys->sgp.baseline_status == 1) {
        TFT_Printf(colors.color_succes, colors.color_bg, 2, 2, "BASELINE FOUND");
        TFT_SetCursor(10, 120);
        TFT_Printf(colors.color_succes, colors.color_bg, 2, 2, "eCO2: 0x%04" PRIX16 " ", sys->sgp.saved_eco2);
        TFT_Printf(colors.color_succes, colors.color_bg, 2, 3, "TVOC: 0x%04" PRIX16, sys->sgp.saved_tvoc);
    
    } else TFT_Printf(colors.color_error, colors.color_bg, 2, 2, "BASELINE NOT FOUND");

    
}

static uint16_t Get_TVOC_Color(uint16_t tvoc) {
    if (tvoc <= 150) return COLOR_TVOC_EXCELLENT;
    if (tvoc <= 250) return COLOR_TVOC_GOOD;
    if (tvoc <= 400) return COLOR_TVOC_ACCEPTABLE;
    if (tvoc <= 1000) return COLOR_TVOC_MODERATE;
    if (tvoc <= 2500) return COLOR_TVOC_POOR;
    if (tvoc <= 5000) return COLOR_TVOC_UNHEALTHY;
    return COLOR_TVOC_SEVERE;
}

static void GUI_DrawDashboard(WeatherStation_t *sys) {
    static uint8_t prev_bme_status = 255; 
    static uint8_t prev_sgp_status = 255;

    //FORCE REDRAW
    if (sys->force_redraw) {
        GUI_DrawHeader();

        TFT_FillRect(20, 25, TFT_WIDTH - 40, 30, colors.color_bg_second);

        prev_bme_status = 255; 
        prev_sgp_status = 255;
    }

    //CLEAR BME SECTION
    if (sys->bme.status != prev_bme_status) {
        TFT_FillRect(0, 55, 160, 100, colors.color_bg);
        prev_bme_status = sys->bme.status;
    }

    //WTIRE BME DATA
    TFT_SetCursor(5, 90);
    if (sys->bme.status == 0) {
        TFT_Printf(colors.color_error, colors.color_bg, 3, 3, "BME ERR"); 
    } else {
        TFT_Printf(colors.color_main, colors.color_bg, 3, 3, "T:%" PRId32 ".%02" PRId32, sys->bme.real_t / 100, sys->bme.real_t % 100);
        
        TFT_SetCursor(5,130);

        TFT_Printf(colors.color_main, colors.color_bg, 3, 2, "H:%" PRIu32 " %%", sys->bme.real_h / 1024);
    }

    //CLEAR SGP SECTION
    if (sys->sgp.status != prev_sgp_status) {
        TFT_FillRect(165, 55, 155, 100, colors.color_bg); 
        prev_sgp_status = sys->sgp.status;
    }

    //WTIRE SGP DATA
    TFT_SetCursor(150,90);
    if (sys->sgp.status == 0) {
        TFT_Printf(colors.color_error, colors.color_bg, 3, 3, "SGP ERR");
    } else { 
        TFT_Printf(colors.color_main, colors.color_bg, 3, 2, "eCO2:%" PRIu16, sys->sgp.co2);
        TFT_SetCursor(150,130);
        TFT_Printf(colors.color_main, colors.color_bg, 3, 2, "TVOC: ");
        TFT_Printf(Get_TVOC_Color(sys->sgp.tvoc), colors.color_bg, 3, 2, "%" PRIu16, sys->sgp.tvoc);
    }
}

static void GUI_DrawDetails(WeatherStation_t *sys) {
    if (sys->force_redraw) {
        TFT_FillScreen(colors.color_bg);
    }

    TFT_SetCursor(150,60);
    TFT_Printf(colors.color_main, colors.color_bg, 3, 2, "P:%" PRIu32, sys->bme.real_p / 100);
}

void GUI_Update(WeatherStation_t *sys) {
    switch (sys->current_screen) {
        case SCREEN_DASHBOARD:
            GUI_DrawDashboard(sys);
            break;
            
        case SCREEN_DETAILS:
            GUI_DrawDetails(sys);
            break;
    }

    if (sys->force_redraw) {
        sys->force_redraw = 0;
    }
}
