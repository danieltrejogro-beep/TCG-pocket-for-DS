#include <nds.h>

// Helper to convert 8-bit HTML RGB (#RRGGBB) to DS 15-bit RGB
#define RGB8(r, g, b) (RGB15((r) >> 3, (g) >> 3, (b) >> 3) | BIT(15))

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

// 16x16 Bulbasaur sprite directly from your SVG colors:
// 0=none, 1=outline, 2=bulbDark, 3=bulbLight, 4=body, 5=bodyLight, 6=spot, 7=white, 8=eye
const unsigned char BULBASAUR_16X16[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,2,2,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,1,3,3,2,2,1,0,0,0,0},
    {0,0,0,0,0,1,1,3,3,1,3,1,0,0,0,0},
    {0,0,0,1,5,5,5,4,1,1,1,1,1,0,0,0},
    {0,0,1,4,5,6,5,4,4,4,4,4,1,0,0,0},
    {0,0,1,4,7,8,4,4,6,4,4,4,1,0,0,0},
    {0,0,1,4,4,4,4,4,4,4,4,4,1,0,0,0},
    {0,0,0,1,4,4,4,4,1,1,1,1,0,0,0,0},
    {0,0,0,1,4,4,1,0,0,4,4,1,0,0,0,0},
    {0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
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

void drawTextShadow(u16* fb, const char* str, int x, int y, int scale, u16 fg, u16 shadow) {
    drawText(fb, str, x + 2, y + 2, scale, shadow);
    drawText(fb, str, x, y, scale, fg);
}

void clearScreen(u16* fb, u16 color) {
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = color;
    }
}

// Fast diagonal sky stripes matching #6bc4ff / #a3dcff from your HTML
void drawSkyBackdrop(u16* fb) {
    u16 c1 = RGB8(0x6b, 0xc4, 0xff);
    u16 c2 = RGB8(0xa3, 0xdc, 0xff);
    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            fb[y * 256 + x] = (((x + y) >> 4) & 1) ? c1 : c2;
        }
    }
}

void drawTitleScreen(u16* fb) {
    u16 colYellow  = RGB8(0xff, 0xcb, 0x05);
    u16 colBlueOut = RGB8(0x1d, 0x4e, 0x9e);
    u16 colNavy    = RGB8(0x0f, 0x29, 0x57);
    u16 colRedTop  = RGB8(0xe6, 0x22, 0x22);
    u16 colRedBot  = RGB8(0xb3, 0x12, 0x12);
    u16 colWhite   = RGB8(0xff, 0xff, 0xff);
    u16 colDark    = RGB8(0x18, 0x23, 0x38);

    drawSkyBackdrop(fb);

    // POKEMON logo text with crisp blue outline shadow
    drawTextShadow(fb, "POKEMON", 44, 22, 4, colYellow, colBlueOut);

    // Red TRADING CARD GAME banner
    fillRect(fb, 26, 62, 204, 26, colWhite);
    fillRect(fb, 28, 64, 200, 22, colBlueOut);
    fillRect(fb, 30, 66, 196, 9,  colRedTop);
    fillRect(fb, 30, 75, 196, 9,  colRedBot);
    drawText(fb, "TRADING CARD GAME", 44, 71, 1, colWhite);

    // Subtitle
    drawTextShadow(fb, "POCKET FOR DS", 48, 102, 2, colYellow, colNavy);

    // Version footer
    drawTextShadow(fb, "V0 1 PROTOTYPE", 68, 174, 1, colWhite, colDark);
}

void drawBulbasaurCard(u16* fb, int x, int y) {
    u16 palette[9] = {
        0,
        RGB8(0x1b, 0x26, 0x1d), // 1 outline
        RGB8(0x38, 0x8e, 0x3c), // 2 bulbDark
        RGB8(0x66, 0xbb, 0x6a), // 3 bulbLight
        RGB8(0x4d, 0xb6, 0xac), // 4 body
        RGB8(0x80, 0xcb, 0xc4), // 5 bodyLight
        RGB8(0x00, 0x69, 0x5c), // 6 spot
        RGB8(0xff, 0xff, 0xff), // 7 white
        RGB8(0xd3, 0x2f, 0x2f)  // 8 eye
    };

    // Classic yellow card border (#f2ce3b) & grass green fill (#6ea843)
    fillRect(fb, x, y, 86, 114, RGB8(0xf2, 0xce, 0x3b));
    fillRect(fb, x + 5, y + 5, 76, 104, RGB8(0x6e, 0xa8, 0x43));

    // Card header bar & HP 60
    fillRect(fb, x + 10, y + 10, 22, 3, RGB8(0x3d, 0x5c, 0x24));
    drawText(fb, "HP 60", x + 10, y + 16, 1, RGB8(0x24, 0x3b, 0x12));
    // Grass orb
    fillRect(fb, x + 64, y + 10, 10, 10, RGB8(0x1e, 0x6b, 0x18));
    fillRect(fb, x + 66, y + 12, 4, 4, RGB8(0x7c, 0xe8, 0x68));

    // Art window (#f4f7f2) with gold frame (#e6c645)
    fillRect(fb, x + 8, y + 26, 70, 50, RGB8(0xe6, 0xc6, 0x45));
    fillRect(fb, x + 11, y + 29, 64, 44, RGB8(0xf4, 0xf7, 0xf2));

    // Draw your 16x16 Bulbasaur sprite at 2x scale
    int sx = x + 27;
    int sy = y + 35;
    for (int r = 0; r < 16; r++) {
        for (int c = 0; c < 16; c++) {
            unsigned char p = BULBASAUR_16X16[r][c];
            if (p != 0) {
                fillRect(fb, sx + c * 2, sy + r * 2, 2, 2, palette[p]);
            }
        }
    }

    // Move divider lines
    fillRect(fb, x + 10, y + 86, 48, 2, RGB8(0x28, 0x42, 0x14));
    fillRect(fb, x + 10, y + 92, 62, 2, RGB8(0x3d, 0x5c, 0x24));
    fillRect(fb, x + 10, y + 100, 40, 2, RGB8(0x28, 0x42, 0x14));
}

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);
    videoSetModeSub(MODE_0_2D);

    u16* fb = VRAM_A;
    int state = 0; // 0 = LOADING, 1 = TITLE, 2 = HUB
    int frameCount = 0;

    // Loading screen
    clearScreen(fb, RGB8(0x0b, 0x0d, 0x10));
    BG_PALETTE_SUB[0] = RGB15(1, 3, 10);

    drawText(fb, "LOADING", 86, 62, 2, RGB8(0xff, 0xff, 0xff));
    fillRect(fb, 38, 92, 180, 22, RGB8(0xff, 0xff, 0xff));
    fillRect(fb, 40, 94, 176, 18, RGB8(0x14, 0x17, 0x1c));

    while (1) {
        while (REG_VCOUNT >= 192);
        while (REG_VCOUNT < 192);

        scanKeys();
        frameCount++;
        int down = keysDown();

        if (state == 0) {
            int fillW = (frameCount * 176) / 90;
            if (fillW > 176) fillW = 176;
            fillRect(fb, 40, 94, fillW, 18, RGB8(0xff, 0xcb, 0x05));

            if (frameCount >= 100) {
                state = 1;
                frameCount = 0;
                drawTitleScreen(fb);
                BG_PALETTE_SUB[0] = RGB15(5, 8, 11); // matches #2b445c
            }
        }
        else if (state == 1) {
            if ((frameCount / 30) % 2 == 0) {
                drawTextShadow(fb, "PRESS START", 62, 138, 2, RGB8(0xff, 0xff, 0xff), RGB8(0x18, 0x23, 0x38));
            } else {
                // Redraw small strip of sky behind PRESS START
                u16 c1 = RGB8(0x6b, 0xc4, 0xff);
                u16 c2 = RGB8(0xa3, 0xdc, 0xff);
                for (int y = 136; y < 158; y++) {
                    for (int x = 58; x < 204; x++) {
                        fb[y * 256 + x] = (((x + y) >> 4) & 1) ? c1 : c2;
                    }
                }
            }

            if ((down & KEY_START) || (down & KEY_A) || (down & KEY_TOUCH)) {
                state = 2;
                clearScreen(fb, RGB8(0x2b, 0x44, 0x5c));
                drawTextShadow(fb, "MAIN HUB", 80, 12, 2, RGB8(0xff, 0xcb, 0x05), RGB8(0x14, 0x17, 0x1c));
                drawTextShadow(fb, "CASH 15", 86, 36, 2, RGB8(0x66, 0xbb, 0x6a), RGB8(0x14, 0x17, 0x1c));
                drawBulbasaurCard(fb, 85, 62);
                BG_PALETTE_SUB[0] = RGB15(5, 8, 11);
            }
        }
        else if (state == 2) {
            if (down & KEY_SELECT) {
                state = 1;
                frameCount = 0;
                drawTitleScreen(fb);
            }
        }
    }

    return 0;
}
