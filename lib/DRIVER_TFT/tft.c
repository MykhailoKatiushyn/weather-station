//Set CPU speed for proper delay functionality
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "tft.h"
#include "spi.h"
#include "assets/font.h"
#include <util/delay.h>
#include <stdarg.h>
#include <stdio.h>

static uint16_t cursor_x = 0;
static uint16_t cursor_y = 0;

static inline void CS_High(void) {
    TFT_PORT |= (1 << TFT_CS);
}

static inline void CS_Low(void) {
    TFT_PORT &= ~(1 << TFT_CS);
}
static inline void DC_High(void) {
    TFT_PORT |= (1 << TFT_DC);
}

static inline void DC_Low(void) {
    TFT_PORT &= ~(1 << TFT_DC);
}


static void TFT_SendCommand(uint8_t cmd) {
    // DC = 0 => COMMAND
    DC_Low();

    // Drop CS, start speaking
    CS_Low();
    SPI_Transfer(cmd);

    // End speaking, CS = 1
    CS_High();
}

// Отправка данных
static void TFT_SendData(uint8_t data) {
    // DC = 1 => DATA
    DC_High();  // DC = 1

    CS_Low(); // CS = 0
    SPI_Transfer(data);

    CS_High();  // CS = 1
}

void TFT_Init(void) {
    TFT_DDR |= (1 << TFT_CS) | (1 << TFT_DC) | (1 << TFT_RST);

    TFT_PORT |= (1 << TFT_CS) | (1 << TFT_RST); 
    
    // 1) RESET
    TFT_PORT &= ~(1 << TFT_RST);
    _delay_ms(50);
    TFT_PORT |= (1 << TFT_RST);
    _delay_ms(50);

    // 2) SWRESET - Software reset
    TFT_SendCommand(0x01); 
    _delay_ms(150);

    // 3) SLPOUT - Sleep out
    TFT_SendCommand(0x11); 
    _delay_ms(255);

    // 4) 
    TFT_SendCommand(0x3A);
    TFT_SendData(0x55);

    // 5) Orientation
    TFT_SendCommand(0x36);
    // NOP - No oreration
    TFT_SendData(0x70);    // MX=1, MV=1, ML=1

    // Magic
    TFT_SendCommand(0xB2);
    TFT_SendData(0x0C);
    TFT_SendData(0x0C);
    TFT_SendData(0x00);
    TFT_SendData(0x33);
    TFT_SendData(0x33);

    TFT_SendCommand(0xB7); 
    TFT_SendData(0x35);

    TFT_SendCommand(0xBB); 
    TFT_SendData(0x1F);

    TFT_SendCommand(0xC0); 
    TFT_SendData(0x2C);

    TFT_SendCommand(0xC2); 
    TFT_SendData(0x01);

    TFT_SendCommand(0xC3); 
    TFT_SendData(0x12);

    TFT_SendCommand(0xC4); 
    TFT_SendData(0x20);

    TFT_SendCommand(0xC6); 
    TFT_SendData(0x0F);

    TFT_SendCommand(0xD0); 
    TFT_SendData(0xA4);
    TFT_SendData(0xA1);
    // ---------------------------------------

    // 6) Invertion
    // INVON - Display inversion on 
    TFT_SendCommand(0x21); 
    _delay_ms(10);

    // 7) Partial off (Normal)
    TFT_SendCommand(0x13);
    _delay_ms(10);

    // DISPON - Display ON
    TFT_SendCommand(0x29);
    _delay_ms(50);
}

static void TFT_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    // Add offset
    x0 += TFT_X_OFFSET;
    x1 += TFT_X_OFFSET;
    y0 += TFT_Y_OFFSET;
    y1 += TFT_Y_OFFSET;

    TFT_SendCommand(0x2A); 
    TFT_SendData(x0 >> 8);
    TFT_SendData(x0 & 0xFF);
    TFT_SendData(x1 >> 8);
    TFT_SendData(x1 & 0xFF);

    TFT_SendCommand(0x2B); 
    TFT_SendData(y0 >> 8);
    TFT_SendData(y0 & 0xFF);
    TFT_SendData(y1 >> 8);
    TFT_SendData(y1 & 0xFF);

    TFT_SendCommand(0x2C);
}

void TFT_FillScreen(uint16_t color) {
    TFT_SetWindow(0, 0, TFT_WIDTH - 1, TFT_HEIGHT - 1);

    uint8_t color_high = color >> 8;
    uint8_t color_low = color & 0xFF;

    DC_High();
    CS_Low();

    for (uint32_t i = 0; i < 54400; i++) {
        SPI_Transfer(color_high);
        
        SPI_Transfer(color_low);
    }

    CS_High();
}

void TFT_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if ((x >= TFT_WIDTH) || (y >= TFT_HEIGHT)) return;
    if ((x + w) > TFT_WIDTH) w = TFT_WIDTH - x;
    if ((y + h) > TFT_HEIGHT) h = TFT_HEIGHT - y;
    
    TFT_SetWindow(x, y, x + w - 1, y + h - 1);

    uint32_t total_pixels = (uint32_t)w * h;
    
    uint8_t color_high = color >> 8;
    uint8_t color_low = color & 0xFF;

    DC_High();
    CS_Low();
    
    for (uint32_t i = 0; i < total_pixels; i++) {
        SPI_Transfer(color_high);
        
        SPI_Transfer(color_low);
    }

    CS_High();
}


void TFT_SetCursor(uint16_t x, uint16_t y) {
    cursor_x = x;
    cursor_y = y;
}

void TFT_DrawCharScaled(char c, uint16_t color, uint16_t bg, uint8_t scale, uint8_t padding) {

    if (c == '\n') {
        cursor_x = 0;
        cursor_y += (8 * scale) + padding;
        return;
    }

    //WRAP
    if ((cursor_x + (5 * scale) + padding) > TFT_WIDTH) {
        cursor_x = 0;
        cursor_y += (7 * scale) + padding;
    }
    
    if ((c < 32) || (c > 126)) return;



    uint16_t index = (c - 32) * 5;

    for (uint8_t col = 0; col < 5; col++) {
        uint8_t line = pgm_read_byte(&font5x7[index + col]);
        
        for (uint8_t row = 0; row < 8; row++) {
            uint16_t px_x = cursor_x + (col * scale);
            uint16_t px_y = cursor_y + (row * scale);

            if (line & (1 << row)) TFT_FillRect(px_x, px_y, scale, scale, color);
            else if (color != bg) TFT_FillRect(px_x, px_y, scale, scale, bg);
        }
    }

    cursor_x += (5 * scale) + padding;
}

void TFT_DrawString(const char *str, uint16_t color, uint16_t bg, uint8_t scale, uint8_t padding) {
    while (*str) {
        TFT_DrawCharScaled(*str, color, bg, scale, padding);
        str++;
    }
}

void TFT_Printf(uint16_t color, uint16_t bg, uint8_t scale, uint8_t padding, const char *fmt, ...) {
    // Local buffer
    char buffer[32]; 
    
    va_list args; //create pointer
    va_start(args, fmt); //args стоит на адрессе неизвестных последующих данных, тоесть мы знаем фикс значение fmt, и перескакали через него.
    
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    
    va_end(args);

    TFT_DrawString(buffer, color, bg, scale, padding);
}