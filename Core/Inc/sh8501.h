#ifndef INC_SH8501_H_
#define INC_SH8501_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

#define OLED_W 120
#define OLED_H 240
#define KEEP_VENDOR_IDLE_MODE 1

// RGB565 colours
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define CYAN    0x07FF
#define YELLOW  0xFFE0
#define MAGENTA 0xF81F
#define BLACK   0x0000
#define WHITE   0xFFFF

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void OLED_Init(SPI_HandleTypeDef *hspi);
void OLED_WriteCmd(uint8_t cmd);
void OLED_WriteCmd1(uint8_t cmd, uint8_t val);
void OLED_SetBrightness(uint8_t val);
uint8_t OLED_GetBrightness(void);

void OLED_ClearScreen(uint16_t color);
void OLED_Display(void);
void OLED_FillScreenFB(uint16_t color);
void OLED_DrawPixel(int x, int y, uint16_t color);
void OLED_FillRect(int x, int y, int w, int h, uint16_t color);
void OLED_DrawLine(int x0, int y0, int x1, int y1, uint16_t color);
void OLED_DrawRect(int x, int y, int w, int h, uint16_t color);
void OLED_DrawCircle(int x0, int y0, int r, uint16_t color);
void OLED_DrawChar(int x, int y, char ch, uint16_t fg, uint16_t bg, int scale);
void OLED_DrawText(int x, int y, const char *s, uint16_t fg, uint16_t bg, int scale);

// Demo screens
void OLED_DispRGBGray(void);
void OLED_ShowPicture(void);
void OLED_TextDemo(void);
void OLED_ShowScreen(int s);

#endif /* INC_SH8501_H_ */
