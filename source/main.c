#include <nds.h>

// --- Crisp 5x7 Pixel Font ---
const unsigned char FONT_5X7[37][7] = {
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // 0
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // 1
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, // 2
    {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, // 3
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // 4
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // 5
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // 6
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // 7
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // 8
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, // 9
    {0x04,0x0A,0x11,0x11,0x1F,0x11,0x11}, // A
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // B
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // C
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, // D
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // E
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // F
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, // G
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // H
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // I
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, // J
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // K
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // L
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // M
    {0x11,0x11,0x19,0x15,0x13,0x11,0x11}, // N
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // O
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // P
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // Q
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // R
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, // S
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // T
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // U
    {0x11,0x11,0x11,0x11,0x0A,0x0A,0x04}, // V
    {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}, // W
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // X
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, // Y
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, // Z
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00}  // space
};

int charIndex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10 + (c - 'A');
    if (c >= 'a' && c <= 'z') return 10 + (c - 'a');
    return 36;
}

void drawPixel(u16* fb, int x, int y, u16 color) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = color;
    }
}

void fillRect(u16* fb, int x, int y, int w, int h, u16 color) {
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            drawPixel(fb, px, py, color);
        }
    }
}

void drawChar(u16* fb, char c, int x, int y, int scale, u16 color) {
    int idx = charIndex(c);
    for (int row = 0; row < 7; row++) {
        unsigned char bits = FONT_5X7[idx][row];
        for (int col = 0; col < 5; col++) {
            if (bits & (1 << (4 - col))) {
                fillRect(fb, x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

void drawText(u16* fb, const char* str, int x, int y, int scale, u16 color) {
    int cx = x;
    while (*str) {
        drawChar(fb, *str, cx, y, scale, color);
        cx += 6 * scale;
        str++;
    }
}

// Draw the sunburst background ray pattern directly
void drawSunburst(u16* fb, u16 c1, u16 c2) {
    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            int dx = x - 128;
            int dy = y - 96;
            // Simple angular pattern for ray effect
            int angle = (dx * dx + dy * dy > 0) ? (dx * 32 / (abs(dx) + abs(dy))) : 0;
            if ((angle / 4) % 2 == 0) {
                fb[y * 256 + x] = c1;
            } else {
                fb[y * 256 + x] = c2;
            }
        }
    }
}

// Simple pixel-art Bulbasaur sprite draw
void drawBulbasaurCard(u16* fb, int x, int y) {
    u16 borderGold = RGB15(28, 22, 5) | BIT(15);
    u16 cardGreen  = RGB15(12, 22, 10) | BIT(15);
    u16 frameWhite = RGB15(30, 31, 28) | BIT(15);
    u16 bulbDark   = RGB15(2, 8, 4) | BIT(15);
    u16 bulbGreen  = RGB15(6, 22, 12) | BIT(15);

    // Card boundary
    fillRect(fb, x, y, 96, 128, borderGold);
    fillRect(fb, x + 4, y + 4, 88, 120, cardGreen);

    // Art frame
    fillRect(fb, x + 10, y + 14, 76, 52, frameWhite);
    
    // Pixel Bulbasaur block
    fillRect(fb, x + 34, y + 34, 28, 22, bulbGreen);
    fillRect(fb, x + 42, y + 26, 12, 12, bulbDark); // bulb
    fillRect(fb, x + 52, y + 38, 4, 4, RGB15(31, 0, 0) | BIT(15)); // eye
}

void clearScreen(u16* fb, u16 color) {
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = color;
    }
}

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    videoSetModeSub(MODE_0_2D);

    u16* fb = VRAM_A;

    u16 colSky       = RGB15(12, 22, 31) | BIT(15);
    u16 colDarkBlue  = RGB15(2, 6, 20) | BIT(15);
    u16 colNavy      = RGB15(1, 4, 12) | BIT(15);
    u16 colGold      = RGB15(31, 24, 4) | BIT(15);
    u16 colWhite     = RGB15(31, 31, 31) | BIT(15);
    u16 colGreen     = RGB15(4, 28, 10) | BIT(15);
    u16 colBlack     = RGB15(1, 2, 4) | BIT(15);

    int state = 0; // 0 = LOADING, 1 = TITLE, 2 = HUB
    int frameCount = 0;

    // Loading screen setup
    clearScreen(fb, colNavy);
    BG_PALETTE_SUB[0] = RGB15(1, 3, 10);

    drawText(fb, "LOADING", 80, 60, 2, colWhite);
    fillRect(fb, 38, 92, 180, 22, colWhite);
    fillRect(fb, 40, 94, 176, 18, colBlack);

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCount++;
        int down = keysDown();

        if (state == 0) {
            int fillW = (frameCount * 176) / 120;
            if (fillW > 176) fillW = 176;
            fillRect(fb, 40, 94, fillW, 18, colGold);

            if (frameCount >= 135) {
                state = 1;
                frameCount = 0;

                // Title Screen
                drawSunburst(fb, colSky, RGB15(20, 26, 31) | BIT(15));
                
                // Border frame for logo text
                fillRect(fb, 12, 20, 232, 54, colDarkBlue);
                fillRect(fb, 14, 22, 228, 50, colNavy);

                drawText(fb, "POKEMON", 54, 28, 3, colGold);
                drawText(fb, "TRADING CARD GAME", 28, 56, 1, colWhite);
                drawText(fb, "POCKET FOR DS", 46, 84, 2, colGold);

                BG_PALETTE_SUB[0] = RGB15(2, 6, 16);
            }
        }
        else if (state == 1) {
            if ((frameCount / 30) % 2 == 0) {
                drawText(fb, "PRESS START", 60, 134, 2, colWhite);
            } else {
                fillRect(fb, 55, 132, 150, 16, colSky);
            }

            if ((down & KEY_START) || (down & KEY_A) || (down & KEY_TOUCH)) {
                state = 2;
                clearScreen(fb, colDarkBlue);
                drawText(fb, "MAIN HUB", 72, 24, 2, colGold);
                drawText(fb, "CASH 15", 80, 60, 2, colGreen);
                drawText(fb, "CARD PACKS", 68, 110, 2, colWhite);
                
                // Draw Bulbasaur preview card
                drawBulbasaurCard(fb, 80, 140);
                BG_PALETTE_SUB[0] = RGB15(2, 16, 8);
            }
        }
        else if (state == 2) {
            if (down & KEY_SELECT) {
                state = 1;
                frameCount = 0;
                drawSunburst(fb, colSky, RGB15(20, 26, 31) | BIT(15));
                fillRect(fb, 12, 20, 232, 54, colDarkBlue);
                fillRect(fb, 14, 22, 228, 50, colNavy);
                drawText(fb, "POKEMON", 54, 28, 3, colGold);
                drawText(fb, "TRADING CARD GAME", 28, 56, 1, colWhite);
                drawText(fb, "POCKET FOR DS", 46, 84, 2, colGold);
            }
        }
    }

    return 0;
}
