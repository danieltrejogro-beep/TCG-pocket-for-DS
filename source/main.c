#include <nds.h>

// Simple 3x5 pixel font (zero libnds console dependencies!)
const unsigned char FONT_3X5[37][5] = {
    {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1}, // 0-4
    {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,2,2}, {7,5,7,5,7}, {7,5,7,1,7}, // 5-9
    {2,5,7,5,5}, {6,5,6,5,6}, {7,4,4,4,7}, {6,5,5,5,6}, {7,4,6,4,7}, // A-E
    {7,4,6,4,4}, {7,4,5,5,7}, {5,5,7,5,5}, {7,2,2,2,7}, {1,1,1,5,7}, // F-J
    {5,5,6,5,5}, {4,4,4,4,7}, {5,7,7,5,5}, {5,7,7,7,5}, {7,5,5,5,7}, // K-O
    {7,5,7,4,4}, {7,5,5,7,3}, {7,5,6,5,5}, {7,4,7,1,7}, {7,2,2,2,2}, // P-T
    {5,5,5,5,7}, {5,5,5,5,2}, {5,5,7,7,5}, {5,5,2,5,5}, {5,5,2,2,2}, // U-Y
    {7,1,2,4,7}, {0,0,0,0,0}                                        // Z, space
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

void clearScreen(u16* fb, u16 color) {
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = color;
    }
}

void drawChar(u16* fb, char c, int x, int y, int scale, u16 color) {
    int idx = charIndex(c);
    for (int row = 0; row < 5; row++) {
        unsigned char bits = FONT_3X5[idx][row];
        for (int col = 0; col < 3; col++) {
            if (bits & (1 << (2 - col))) {
                fillRect(fb, x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

void drawText(u16* fb, const char* str, int x, int y, int scale, u16 color) {
    int cx = x;
    while (*str) {
        drawChar(fb, *str, cx, y, scale, color);
        cx += 4 * scale;
        str++;
    }
}

int main(void) {
    // Proven working direct-VRAM setup!
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    // Bottom screen uses solid color feedback (keeps it simple & crash-proof)
    videoSetModeSub(MODE_0_2D);

    u16* fb = VRAM_A;

    u16 colDarkBlue = RGB15(2, 6, 20) | BIT(15);
    u16 colMidBlue  = RGB15(4, 12, 28) | BIT(15);
    u16 colGold     = RGB15(31, 24, 4) | BIT(15);
    u16 colWhite    = RGB15(31, 31, 31) | BIT(15);
    u16 colGreen    = RGB15(4, 28, 10) | BIT(15);
    u16 colBlack    = RGB15(1, 2, 4) | BIT(15);

    int state = 0; // 0 = LOADING, 1 = TITLE, 2 = MAIN HUB
    int frameCount = 0;

    // --- Initial Loading Screen ---
    clearScreen(fb, colDarkBlue);
    BG_PALETTE_SUB[0] = RGB15(1, 3, 10);

    drawText(fb, "LOADING", 74, 58, 3, colWhite);
    // Bar outline
    fillRect(fb, 38, 92, 180, 22, colWhite);
    fillRect(fb, 40, 94, 176, 18, colBlack);

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCount++;
        int down = keysDown();

        if (state == 0) {
            // Animate gold loading bar over ~2 seconds (120 frames)
            int fillW = (frameCount * 176) / 120;
            if (fillW > 176) fillW = 176;
            fillRect(fb, 40, 94, fillW, 18, colGold);

            if (frameCount >= 135) {
                state = 1;
                frameCount = 0;

                // --- Title Screen ---
                clearScreen(fb, colDarkBlue);
                fillRect(fb, 14, 18, 228, 156, colMidBlue);
                fillRect(fb, 18, 22, 220, 148, colDarkBlue);

                drawText(fb, "POKEMON", 58, 42, 4, colGold);
                drawText(fb, "TCG POCKET", 38, 76, 3, colWhite);
                drawText(fb, "FOR DS", 92, 104, 2, colGold);

                BG_PALETTE_SUB[0] = RGB15(2, 6, 16);
            }
        }
        else if (state == 1) {
            // Blink "PRESS START" on the top screen + gentle pulse on bottom
            if ((frameCount / 30) % 2 == 0) {
                drawText(fb, "PRESS START", 52, 136, 2, colWhite);
                BG_PALETTE_SUB[0] = RGB15(2, 8, 20);
            } else {
                fillRect(fb, 50, 134, 160, 14, colDarkBlue);
                BG_PALETTE_SUB[0] = RGB15(2, 6, 16);
            }

            if ((down & KEY_START) || (down & KEY_A) || (down & KEY_TOUCH)) {
                state = 2;

                // --- Main Hub Preview ---
                clearScreen(fb, colDarkBlue);
                drawText(fb, "MAIN HUB", 66, 24, 3, colGold);
                drawText(fb, "CASH 15", 68, 76, 3, colGreen);
                drawText(fb, "NEXT STEP", 58, 128, 2, colWhite);
                drawText(fb, "PACK OPENING", 44, 150, 2, colGold);

                BG_PALETTE_SUB[0] = RGB15(2, 16, 8); // Green = hub ready
            }
        }
        else if (state == 2) {
            // Press SELECT anytime to jump back to Title Screen
            if (down & KEY_SELECT) {
                state = 1;
                frameCount = 0;
                clearScreen(fb, colDarkBlue);
                fillRect(fb, 14, 18, 228, 156, colMidBlue);
                fillRect(fb, 18, 22, 220, 148, colDarkBlue);

                drawText(fb, "POKEMON", 58, 42, 4, colGold);
                drawText(fb, "TCG POCKET", 38, 76, 3, colWhite);
                drawText(fb, "FOR DS", 92, 104, 2, colGold);
            }
        }
    }

    return 0;
}
