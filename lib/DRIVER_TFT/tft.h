#ifndef TFT_H
#define TFT_H

#include <avr/io.h>
#include <stdint.h>


#define TFT_PORT PORTB
#define TFT_DDR  DDRB
#define TFT_RST  PB5
#define TFT_DC   PB4
#define TFT_CS   PB0
#define TFT_SCL  PB1
#define TFT_MOSI PB2

#define TFT_WIDTH    320
#define TFT_HEIGHT   170
#define TFT_X_OFFSET 0
#define TFT_Y_OFFSET 35

void TFT_Init(void);
void TFT_FillScreen(uint16_t color);
void TFT_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void TFT_DrawChar(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg);
void TFT_SetCursor(uint16_t x, uint16_t y);

void TFT_DrawCharScaled(char c, uint16_t color, uint16_t bg, uint8_t scale, uint8_t padding);
void TFT_DrawString(const char *str, uint16_t color, uint16_t bg, uint8_t scale, uint8_t padding);

void TFT_Printf(uint16_t color, uint16_t bg, uint8_t scale, uint8_t padding, const char *fmt, ...);
#endif