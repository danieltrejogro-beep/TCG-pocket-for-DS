#include <nds.h>
#include <stdint.h>

// Simple 3x5 pixel font for clean, zero-dependency DS text
// Each character is 5 rows of 3 bits (top-left to bottom-right)
const unsigned char FONT_3X5[37][5] = {
    {7,5,5,5,7}, // 0
    {2,6,2,2,7}, // 1
    {7,1,7,4,7}, // 2
    {7,1,7,1,7}, // 3
    {5,5,7,1,1}, // 4
    {7,4,7,1,7}, // 5
    {7,4,7,5,7}, // 6
    {7,1,1,2,2}, // 7
    {7,5,7,5,7}, // 8
    {7,5,7,1,7}, // 9
    {2,5,7,5,5}, // A
    {6,5,6,5,6}, // B
    {7,4,4,4,7}, // C
    {6,5,5,5,6}, // D
    {7,4,6,4,7}, // E
    {7,4,6,4,4}, // F
    {7,4,5,5,7}, // G
    {5,5,7,5,5}, // H
    {7,2,2,2,7}, // I
    {1,1,1,5,7}, // J
    {5,5,6,5,5}, // K
    {4,4,4,4,7}, // L
    {5,7,7,5,5}, // M
    {5,7,7,7,5}, // N
    {7,5,5,5,7}, // O
    {7,5,7,4,4}, // P
    {7,5,5,7,3}, // Q
    {7,5,6,5,5}, // R
    {7,4,7,1,7}, // S
    {7,2,2,2,2}, // T
    {5,5,5,5,7}, // U
    {5,5,5,5,2}, // V
    {5,5,7,7,5}, // W
    {5,5,2,5,5}, // X
    {5,5,2,2,2}, // Y
    {7,1,2,4,7}, // Z
    {0,0,0,0,0}  // space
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

void clearScreen(u16* fb, u16 color) {
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = color;
    }
}

int main(void) {
    // 1. Direct bitmap mode on BOTH screens (zero consoleInit / consoleDemoInit!)
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG_0x06000000);
    vramSetBankC(VRAM_C_SUB_BG_0x06200000);

    int bgTop = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    int bgSub = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);

    u16* topFB = bgGetGfxPtr(bgTop);
    u16* subFB = bgGetGfxPtr(bgSub);

    u16 colDarkBlue = RGB15(2, 5, 14) | BIT(15);
    u16 colMidBlue  = RGB15(4, 10, 24) | BIT(15);
    u16 colGold     = RGB15(31, 24, 4) | BIT(15);
    u16 colWhite    = RGB15(31, 31, 31) | BIT(15);
    u16 colGreen    = RGB15(4, 26, 10) | BIT(15);
    u16 colBlack    = RGB15(1, 2, 4) | BIT(15);

    int state = 0; // 0 = LOADING, 1 = TITLE, 2 = HUB
    int frameCount = 0;

    // Initial loading screen
    clearScreen(topFB, colBlack);
    clearScreen(subFB, colBlack);
    drawText(topFB, "LOADING", 78, 60, 3, colWhite);
    drawText(subFB, "TCG POCKET DS", 46, 86, 3, colGold);

    // Draw loading bar outline
    fillRect(topFB, 38, 110, 180, 18, colWhite);
    fillRect(topFB, 40, 112, 176, 14, colBlack);

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCount++;
        int down = keysDown();

        if (state == 0) {
            // Animate loading bar over ~2 seconds (120 frames)
            int fillW = (frameCount * 176) / 120;
            if (fillW > 176) fillW = 176;
            fillRect(topFB, 40, 112, fillW, 14, colGreen);

            if (frameCount >= 135) {
                state = 1;
                frameCount = 0;

                // Draw Title Screen
                clearScreen(topFB, colDarkBlue);
                fillRect(topFB, 16, 28, 224, 136, colMidBlue);
                fillRect(topFB, 20, 32, 216, 128, colDarkBlue);
                drawText(topFB, "POKEMON", 60, 52, 4, colGold);
                drawText(topFB, "TCG POCKET", 38, 86, 3, colWhite);
                drawText(topFB, "FOR DS", 92, 118, 2, colGold);

                clearScreen(subFB, colDarkBlue);
            }
        }
        else if (state == 1) {
            // Blink "PRESS START" on bottom screen
            if ((frameCount / 30) % 2 == 0) {
                drawText(subFB, "PRESS START", 50, 86, 3, colWhite);
            } else {
                fillRect(subFB, 45, 84, 175, 22, colDarkBlue);
            }

            if ((down & KEY_START) || (down & KEY_A) || (down & KEY_TOUCH)) {
                state = 2;
                clearScreen(topFB, colDarkBlue);
                drawText(topFB, "MAIN HUB", 66, 24, 3, colGold);
                drawText(topFB, "CASH 15", 68, 80, 3, colGreen);

                clearScreen(subFB, colDarkBlue);
                drawText(subFB, "PACKS NEXT", 56, 86, 3, colWhite);
            }
        }
    }

    return 0;
}
