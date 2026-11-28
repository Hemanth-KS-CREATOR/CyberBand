#include "sh8501.h"
#include "init_seq.h"
#include "pic.h"
#include "font6x12.h"
#include <stdlib.h>
#include <stdio.h>

static SPI_HandleTypeDef *oled_spi;
static uint16_t fb[OLED_W * OLED_H];   // 57.6 KB RGB565 framebuffer
static uint8_t brightness = 0xFF;

static inline void csLow(void)  { HAL_GPIO_WritePin(OLED_CS_GPIO_Port, OLED_CS_Pin, GPIO_PIN_RESET); }
static inline void csHigh(void) { HAL_GPIO_WritePin(OLED_CS_GPIO_Port, OLED_CS_Pin, GPIO_PIN_SET); }
static inline void dcLow(void)  { HAL_GPIO_WritePin(OLED_DC_GPIO_Port, OLED_DC_Pin, GPIO_PIN_RESET); }
static inline void dcHigh(void) { HAL_GPIO_WritePin(OLED_DC_GPIO_Port, OLED_DC_Pin, GPIO_PIN_SET); }

void OLED_WriteCmd(uint8_t c) {
    dcLow();
    csLow();
    HAL_SPI_Transmit(oled_spi, &c, 1, HAL_MAX_DELAY);
    csHigh();
}

static void writeCmdParams(uint8_t c, const uint8_t *p, size_t n) {
    dcLow();
    csLow();
    HAL_SPI_Transmit(oled_spi, &c, 1, HAL_MAX_DELAY);
    if (n > 0) {
        dcHigh();
        HAL_SPI_Transmit(oled_spi, (uint8_t *)p, n, HAL_MAX_DELAY);
    }
    csHigh();
}

void OLED_WriteCmd1(uint8_t c, uint8_t v) {
    writeCmdParams(c, &v, 1);
}

void OLED_SetBrightness(uint8_t val) {
    brightness = val;
    OLED_WriteCmd1(0x51, brightness);
}

uint8_t OLED_GetBrightness(void) {
    return brightness;
}

static void runInitSequence(const uint8_t *seq) {
    size_t i = 0;
    for (;;) {
        uint8_t c = seq[i++];
        uint8_t n = seq[i++];
        if (c == 0x00 && n == 0xFE) break;
        if (c == 0xFF) {
            HAL_Delay(n);
            continue;
        }
        writeCmdParams(c, &seq[i], n);
        i += n;
    }
}

// x0 and (x1 - x0 + 1) must be multiples of 4
static void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t ca[4] = { (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1 };
    uint8_t ra[4] = { (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1 };
    writeCmdParams(0x2A, ca, 4);
    writeCmdParams(0x2B, ra, 4);
    OLED_WriteCmd(0x2C);
    HAL_Delay(1);
    OLED_WriteCmd(0x2C);
}

void OLED_Init(SPI_HandleTypeDef *hspi) {
    oled_spi = hspi;
    csHigh();
    dcHigh();

    // Hardware reset
    HAL_GPIO_WritePin(OLED_RST_GPIO_Port, OLED_RST_Pin, GPIO_PIN_SET);   HAL_Delay(20);
    HAL_GPIO_WritePin(OLED_RST_GPIO_Port, OLED_RST_Pin, GPIO_PIN_RESET); HAL_Delay(20);
    HAL_GPIO_WritePin(OLED_RST_GPIO_Port, OLED_RST_Pin, GPIO_PIN_SET);   HAL_Delay(50);

    runInitSequence(OLED_INIT_SEQ);
#if !KEEP_VENDOR_IDLE_MODE
    OLED_WriteCmd(0x38); // Idle mode off -> full colour depth
#endif
}

void OLED_ClearScreen(uint16_t color) {
    static uint8_t line[OLED_W * 2];
    for (int i = 0; i < OLED_W; i++) {
        line[2 * i]     = color >> 8;
        line[2 * i + 1] = color & 0xFF;
    }
    for (int i = 0; i < OLED_W * OLED_H; i++) {
        fb[i] = color;
    }

    setWindow(0, 0, OLED_W - 1, OLED_H - 1);
    dcHigh();
    csLow();
    for (int y = 0; y < OLED_H; y++) {
        HAL_SPI_Transmit(oled_spi, line, sizeof(line), HAL_MAX_DELAY);
    }
    csHigh();
}

void OLED_Display(void) {
    static uint8_t line[OLED_W * 2];
    setWindow(0, 0, OLED_W - 1, OLED_H - 1);
    dcHigh();
    csLow();
    for (int y = 0; y < OLED_H; y++) {
        const uint16_t *row = &fb[y * OLED_W];
        for (int x = 0; x < OLED_W; x++) {
            line[2 * x]     = row[x] >> 8;
            line[2 * x + 1] = row[x] & 0xFF;
        }
        HAL_SPI_Transmit(oled_spi, line, sizeof(line), HAL_MAX_DELAY);
    }
    csHigh();
}

void OLED_FillScreenFB(uint16_t c) {
    for (int i = 0; i < OLED_W * OLED_H; i++) fb[i] = c;
}

void OLED_DrawPixel(int x, int y, uint16_t c) {
    if ((unsigned)x < OLED_W && (unsigned)y < OLED_H) {
        fb[y * OLED_W + x] = c;
    }
}

void OLED_FillRect(int x, int y, int w, int h, uint16_t c) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            OLED_DrawPixel(i, j, c);
}

void OLED_DrawLine(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        OLED_DrawPixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void OLED_DrawRect(int x, int y, int w, int h, uint16_t c) {
    OLED_DrawLine(x, y, x + w - 1, y, c);
    OLED_DrawLine(x, y + h - 1, x + w - 1, y + h - 1, c);
    OLED_DrawLine(x, y, x, y + h - 1, c);
    OLED_DrawLine(x + w - 1, y, x + w - 1, y + h - 1, c);
}

void OLED_DrawCircle(int x0, int y0, int r, uint16_t c) {
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        OLED_DrawPixel(x0 + x, y0 + y, c); OLED_DrawPixel(x0 + y, y0 + x, c);
        OLED_DrawPixel(x0 - y, y0 + x, c); OLED_DrawPixel(x0 - x, y0 + y, c);
        OLED_DrawPixel(x0 - x, y0 - y, c); OLED_DrawPixel(x0 - y, y0 - x, c);
        OLED_DrawPixel(x0 + y, y0 - x, c); OLED_DrawPixel(x0 + x, y0 - y, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

void OLED_DrawChar(int x, int y, char ch, uint16_t fg, uint16_t bg, int scale) {
    if (ch < FONT_FIRST || ch >= FONT_FIRST + FONT_COUNT) ch = '?';
    const uint8_t *g = &FONT6x12[(ch - FONT_FIRST) * FONT_H];
    for (int row = 0; row < FONT_H; row++) {
        for (int col = 0; col < FONT_W; col++) {
            uint16_t c = (g[row] & (0x80 >> col)) ? fg : bg;
            if (c == fg || bg != fg) {
                OLED_FillRect(x + col * scale, y + row * scale, scale, scale, c);
            }
        }
    }
}

void OLED_DrawText(int x, int y, const char *s, uint16_t fg, uint16_t bg, int scale) {
    int x0 = x;
    for (; *s; s++) {
        if (*s == '\n') { x = x0; y += FONT_H * scale; continue; }
        OLED_DrawChar(x, y, *s, fg, bg, scale);
        x += FONT_W * scale;
    }
}

void OLED_DispRGBGray(void) {
    for (int band = 0; band < 4; band++) {
        for (int y = band * 60; y < band * 60 + 60; y++) {
            for (int x = 0; x < OLED_W; x++) {
                int step = (x / 7 < 15) ? (x / 7) : 15;
                uint16_t r = step * 2, g = step * 4, b = step * 2;
                uint16_t c;
                switch (band) {
                    case 0:  c = (r << 11) | (g << 5) | b; break;
                    case 1:  c = (r << 11);                break;
                    case 2:  c = (g << 5);                 break;
                    default: c = b;                        break;
                }
                fb[y * OLED_W + x] = c;
            }
        }
    }
    OLED_Display();
}

void OLED_ShowPicture(void) {
    OLED_FillScreenFB(BLACK);
    for (int y = 0; y < PIC_H; y++) {
        for (int x = 0; x < PIC_W; x++) {
            fb[y * OLED_W + x] = PIC[y * PIC_W + x];
        }
    }
    OLED_Display();
}

void OLED_TextDemo(void) {
    OLED_FillScreenFB(BLACK);
    OLED_DrawText(4, 4, "ER-OLED0.95", WHITE, BLACK, 1);
    OLED_DrawText(4, 18, "STM32 + SH8501", CYAN, BLACK, 1);
    OLED_DrawText(4, 40, "Hello", YELLOW, BLACK, 3);
    OLED_DrawRect(2, 80, 116, 60, GREEN);
    OLED_DrawCircle(60, 110, 25, MAGENTA);
    OLED_DrawLine(2, 80, 117, 139, RED);
    OLED_DrawLine(117, 80, 2, 139, BLUE);
    for (int i = 0; i < 6; i++) {
        OLED_FillRect(4 + i * 19, 150, 16, 16, rgb565(255 - i * 40, i * 40, 128));
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "Brightness %3u", brightness);
    OLED_DrawText(4, 180, buf, WHITE, BLACK, 1);
    snprintf(buf, sizeof(buf), "Uptime %lus", HAL_GetTick() / 1000);
    OLED_DrawText(4, 196, buf, WHITE, BLACK, 1);
    OLED_Display();
}

static const uint16_t solidColors[] = { RED, GREEN, BLUE, CYAN, YELLOW, MAGENTA, BLACK, WHITE };

void OLED_ShowScreen(int s) {
    if (s < 8)       OLED_ClearScreen(solidColors[s]);
    else if (s == 8) OLED_DispRGBGray();
    else if (s == 9) OLED_ShowPicture();
    else             OLED_TextDemo();
}
