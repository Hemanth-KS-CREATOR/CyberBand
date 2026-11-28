#include "fitband_ui.h"
#include "sh8501.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// Color Palette matched to the reference image (RGB565)
#define C_BLACK         0x0000
#define C_WHITE         0xFFFF
#define C_GRAY_LIGHT    0xBDF7
#define C_GRAY_DIM      0x6B4D
#define C_DARK_PILL     0x18E3

// Rainbow Arch Watchface Colors
#define C_ARCH_RED      0xF986  // Coral Red outer arch
#define C_ARCH_YELLOW   0xFE40  // Warm Golden Yellow middle arch
#define C_ARCH_BLUE     0x2D7F  // Vibrant Sky Blue inner arch

// Widget Card & Accent Colors
#define C_SLEEP_CARD    0x6B5F  // Periwinkle Indigo (#6868FF)
#define C_HR_CARD       0xF8AA  // Vibrant Rose Red (#FF1450)
#define C_TEAL_BG       0x1C93  // Deep Mint Teal
#define C_TEAL_BRIGHT   0x2F78  // Bright Mint
#define C_SPO2_RED      0xF888  // Oxygen Red
#define C_SPO2_BLUE     0x24DF  // Oxygen Blue
#define C_MUSIC_GREEN   0x2EEB  // Spotify-style Emerald Green
#define C_SUN_YELLOW    0xFE60  // Sun Yellow
static void renderWatchFace(const FitbandState_t *st);
static void renderVitals(const FitbandState_t *st);
static void renderWeather(const FitbandState_t *st);
static void renderSpO2(const FitbandState_t *st);
static void renderStress(const FitbandState_t *st);
static void renderMusic(const FitbandState_t *st);

// ==================== Drawing Primitives ====================

static void fillRoundRect(int x, int y, int w, int h, int r, uint16_t color) {
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    OLED_FillRect(x + r, y, w - 2 * r, h, color);
    OLED_FillRect(x, y + r, r, h - 2 * r, color);
    OLED_FillRect(x + w - r, y + r, r, h - 2 * r, color);

    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r) {
                OLED_DrawPixel(x + r + dx,         y + r + dy,         color);
                OLED_DrawPixel(x + w - r - 1 + dx, y + r + dy,         color);
                OLED_DrawPixel(x + r + dx,         y + h - r - 1 + dy, color);
                OLED_DrawPixel(x + w - r - 1 + dx, y + h - r - 1 + dy, color);
            }
        }
    }
}

static void fillCircle(int cx, int cy, int r, uint16_t color) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            if (x * x + y * y <= r * r) {
                OLED_DrawPixel(cx + x, cy + y, color);
            }
        }
    }
}

// Draws a 180-degree top U-arch band from rInner to rOuter
static void drawTopArch(int cx, int cy, int rOuter, int rInner, uint16_t color) {
    int rOutSq = rOuter * rOuter;
    int rInSq  = rInner * rInner;
    for (int y = -rOuter; y <= 0; y++) {
        for (int x = -rOuter; x <= rOuter; x++) {
            int d = x * x + y * y;
            if (d <= rOutSq && d >= rInSq) {
                OLED_DrawPixel(cx + x, cy + y, color);
            }
        }
    }
}

static void drawProgressRing(int cx, int cy, int rOuter, int thickness, int pct, uint16_t fg, uint16_t bg) {
    int fillAngle = (pct * 360) / 100;
    int rInner = rOuter - thickness;
    int rOutSq = rOuter * rOuter;
    int rInSq  = rInner * rInner;

    for (int y = -rOuter; y <= rOuter; y++) {
        for (int x = -rOuter; x <= rOuter; x++) {
            int d = x * x + y * y;
            if (d <= rOutSq && d >= rInSq) {
                float rad = atan2f((float)x, (float)(-y));
                int deg = (int)(rad * 57.2957795f);
                if (deg < 0) deg += 360;
                OLED_DrawPixel(cx + x, cy + y, (deg <= fillAngle) ? fg : bg);
            }
        }
    }
}

static void drawTextCentered(int y, const char *str, uint16_t fg, uint16_t bg, int scale) {
    int w = (int)strlen(str) * 6 * scale;
    int x = (OLED_W - w) / 2;
    if (x < 0) x = 0;
    OLED_DrawText(x, y, str, fg, bg, scale);
}

// Mini top status bar used on secondary widget screens
static void drawMiniTopBar(const FitbandState_t *st) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%02u:%02u", st->hours, st->minutes);
    drawTextCentered(4, buf, C_GRAY_LIGHT, C_BLACK, 1);

    // Tiny battery indicator on top right
    OLED_DrawRect(96, 5, 16, 7, C_GRAY_DIM);
    int bw = (st->batteryPct * 12) / 100;
    if (bw > 0) OLED_FillRect(98, 7, bw, 3, (st->batteryPct > 20) ? C_MUSIC_GREEN : C_HR_CARD);
}

// ==================== Screen 0: Rainbow Arch Watch Face ====================
static void renderWatchFace(const FitbandState_t *st) {
    char buf[32];
    OLED_FillScreenFB(C_BLACK);

    // 1. Three-band Rainbow Arch (Center x=60, y=58)
    drawTopArch(60, 58, 52, 43, C_ARCH_RED);
    drawTopArch(60, 58, 40, 31, C_ARCH_YELLOW);
    drawTopArch(60, 58, 28, 19, C_ARCH_BLUE);

    // Left vertical extensions of the 3 rainbow stripes down to y=172
    OLED_FillRect(8,  58, 10, 114, C_ARCH_RED);
    OLED_FillRect(20, 58, 10, 114, C_ARCH_YELLOW);
    OLED_FillRect(32, 58, 10, 114, C_ARCH_BLUE);

    // Right vertical stubs down to y=74
    OLED_FillRect(102, 58, 10, 16, C_ARCH_RED);
    OLED_FillRect(90,  58, 10, 16, C_ARCH_YELLOW);
    OLED_FillRect(78,  58, 10, 16, C_ARCH_BLUE);

    // Rounded bottom caps on the left stripes
    fillCircle(13, 172, 4, C_ARCH_RED);
    fillCircle(25, 172, 4, C_ARCH_YELLOW);
    fillCircle(37, 172, 4, C_ARCH_BLUE);

    // 2. Bold Stacked Time on the Right Side (x=52..114)
    snprintf(buf, sizeof(buf), "%02u", st->hours);
    OLED_DrawText(52, 82, buf, C_WHITE, C_BLACK, 3);

    snprintf(buf, sizeof(buf), "%02u", st->minutes);
    OLED_DrawText(52, 124, buf, C_WHITE, C_BLACK, 3);

    // 3. Bottom Date, Weather & Steps Footer (y=186..232)
    snprintf(buf, sizeof(buf), "%s %s", st->dateShort, st->isAM ? "AM" : "PM");
    drawTextCentered(186, buf, C_WHITE, C_BLACK, 1);

    // Sun icon + Day + Temp
    fillCircle(36, 205, 4, C_SUN_YELLOW);
    snprintf(buf, sizeof(buf), "%s   %dC", st->dayStr, st->tempC);
    OLED_DrawText(12, 200, buf, C_GRAY_LIGHT, C_BLACK, 1);

    // Step count pill at very bottom
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)st->steps);
    drawTextCentered(218, buf, C_GRAY_DIM, C_BLACK, 1);
}

// ==================== Screen 1: Sleep & Heart Rate Cards ====================
static void renderVitals(const FitbandState_t *st) {
    char buf[32];
    OLED_FillScreenFB(C_BLACK);
    drawMiniTopBar(st);

    // Top Card: Sleep (Periwinkle Blue)
    fillRoundRect(6, 24, 108, 98, 16, C_SLEEP_CARD);
    // Crescent Moon Icon
    fillCircle(26, 44, 9, C_WHITE);
    fillCircle(30, 41, 8, C_SLEEP_CARD);
    // Sleep Hours Value
    int whole = (int)st->sleepHours;
    int frac  = (int)((st->sleepHours - whole) * 10 + 0.5f);
    snprintf(buf, sizeof(buf), "%d.%d", whole, frac);
    OLED_DrawText(16, 74, buf, C_WHITE, C_SLEEP_CARD, 2);
    OLED_DrawText(74, 82, "hrs", C_WHITE, C_SLEEP_CARD, 1);

    // Bottom Card: Heart Rate (Crimson Pink)
    fillRoundRect(6, 130, 108, 98, 16, C_HR_CARD);
    // Heart Icon
    fillCircle(23, 148, 5, C_WHITE);
    fillCircle(31, 148, 5, C_WHITE);
    for (int i = 0; i < 9; i++) {
        OLED_DrawLine(18 + i, 150 + i, 36 - i, 150 + i, C_WHITE);
    }
    // BPM Value
    snprintf(buf, sizeof(buf), "%u", st->heartRate);
    OLED_DrawText(16, 178, buf, C_WHITE, C_HR_CARD, 2);
    OLED_DrawText(74, 186, "BPM", C_WHITE, C_HR_CARD, 1);
}

// ==================== Screen 2: Weather Widget ====================
static void renderWeather(const FitbandState_t *st) {
    char buf[32];
    OLED_FillScreenFB(C_BLACK);
    drawMiniTopBar(st);

    drawTextCentered(22, st->city, C_WHITE, C_BLACK, 1);
    drawTextCentered(36, "Updated 1m ago", C_GRAY_DIM, C_BLACK, 1);

    // Sun + Cloud Icon
    fillCircle(46, 72, 11, C_SUN_YELLOW);
    fillRoundRect(42, 74, 34, 14, 7, C_WHITE);
    fillCircle(52, 72, 8, C_WHITE);

    // Large Temp
    snprintf(buf, sizeof(buf), "%dC", st->tempC);
    drawTextCentered(104, buf, C_WHITE, C_BLACK, 3);

    // High / Low
    snprintf(buf, sizeof(buf), "%dC/%dC", st->tempHigh, st->tempLow);
    drawTextCentered(148, buf, C_GRAY_LIGHT, C_BLACK, 1);

    // AQI Footer
    snprintf(buf, sizeof(buf), "AQI %u", st->aqi);
    drawTextCentered(186, buf, C_GRAY_DIM, C_BLACK, 1);
    drawTextCentered(202, "Excellent", C_MUSIC_GREEN, C_BLACK, 1);
}

// ==================== Screen 3: SpO2 Monitor ====================
static void renderSpO2(const FitbandState_t *st) {
    char buf[32];
    OLED_FillScreenFB(C_BLACK);
    drawMiniTopBar(st);
    drawTextCentered(22, "SpO2", C_WHITE, C_BLACK, 1);

    // Overlapping Red & Blue Blood/Oxygen Droplets
    fillCircle(54, 68, 14, C_SPO2_RED);
    fillCircle(70, 56, 8, C_SPO2_BLUE);

    // Percentage
    snprintf(buf, sizeof(buf), "%u%%", st->spo2);
    drawTextCentered(106, buf, C_WHITE, C_BLACK, 3);
    drawTextCentered(148, "1m ago", C_GRAY_DIM, C_BLACK, 1);

    // Measure Pill Button
    fillRoundRect(16, 194, 88, 30, 15, 0x4842);
    drawTextCentered(203, "Measure", C_HR_CARD, 0x4842, 1);
}

// ==================== Screen 4: Stress Monitor ====================
static void renderStress(const FitbandState_t *st) {
    char buf[32];
    OLED_FillScreenFB(C_BLACK);
    drawMiniTopBar(st);
    drawTextCentered(22, "Stress", C_WHITE, C_BLACK, 1);

    // Teal Smiley Circle
    fillCircle(60, 66, 18, C_TEAL_BRIGHT);
    fillCircle(54, 62, 2, C_BLACK);
    fillCircle(66, 62, 2, C_BLACK);
    OLED_DrawLine(54, 71, 66, 71, C_BLACK);
    OLED_DrawLine(55, 72, 65, 72, C_BLACK);

    // Stress Value
    snprintf(buf, sizeof(buf), "%u", st->stress);
    drawTextCentered(104, buf, C_WHITE, C_BLACK, 3);
    drawTextCentered(146, "Relaxed", C_TEAL_BRIGHT, C_BLACK, 1);
    drawTextCentered(162, "2m ago", C_GRAY_DIM, C_BLACK, 1);

    // Measure Pill Button
    fillRoundRect(16, 194, 88, 30, 15, C_TEAL_BG);
    drawTextCentered(203, "Measure", C_TEAL_BRIGHT, C_TEAL_BG, 1);
}

// ==================== Screen 5: Music Player ====================
static void renderMusic(const FitbandState_t *st) {
    OLED_FillScreenFB(C_BLACK);

    // 1. Top Previous Track Icon (|<)
    OLED_FillRect(51, 14, 3, 12, C_WHITE);
    for (int i = 0; i <= 6; i++) {
        OLED_DrawLine(55 + i, 20 - i, 55 + i, 20 + i, C_WHITE);
    }

    // 2. Center Green Progress Ring + Pause/Play Icon
    drawProgressRing(60, 74, 28, 4, st->songProgress, C_MUSIC_GREEN, C_DARK_PILL);
    if (st->isPlaying) {
        // Solid Pause Bars
        OLED_FillRect(53, 66, 5, 16, C_WHITE);
        OLED_FillRect(63, 66, 5, 16, C_WHITE);
    } else {
        // Solid Play Triangle
        for (int i = 0; i <= 8; i++) {
            OLED_DrawLine(55 + i, 66 + i / 2, 55 + i, 82 - i / 2, C_WHITE);
        }
    }

    // 3. Track Title & Artist Name
    drawTextCentered(116, st->trackName, C_WHITE, C_BLACK, 1);
    drawTextCentered(132, st->artistName, C_GRAY_DIM, C_BLACK, 1);

    // 4. Volume Speaker Icon + Sound Wave Arc
    OLED_FillRect(51, 166, 5, 8, C_WHITE);
    for (int i = 0; i <= 4; i++) {
        OLED_DrawLine(56 + i, 166 - i, 56 + i, 173 + i, C_WHITE);
    }
    OLED_DrawLine(64, 167, 64, 172, C_WHITE);
    OLED_DrawLine(67, 165, 67, 174, C_WHITE);

    // 5. Bottom Next Track Icon (>|)
    for (int i = 0; i <= 6; i++) {
        OLED_DrawLine(54 + i, 210 + i, 54 + i, 222 - i, C_WHITE);
    }
    OLED_FillRect(63, 210, 3, 12, C_WHITE);
}

// ==================== Master Dispatcher ====================
void Fitband_Render(FitbandScreen_t screen, const FitbandState_t *st) {
    if (st == NULL) {
        return;
    }

    switch (screen) {
        case UI_SCREEN_WATCHFACE:
            renderWatchFace(st);
            break;
        case UI_SCREEN_VITALS:
            renderVitals(st);
            break;
        case UI_SCREEN_WEATHER:
            renderWeather(st);
            break;
        case UI_SCREEN_SPO2:
            renderSpO2(st);
            break;
        case UI_SCREEN_STRESS:
            renderStress(st);
            break;
        case UI_SCREEN_MUSIC:
            renderMusic(st);
            break;
        default:
            renderWatchFace(st);
            break;
    }

    OLED_Display();
}
