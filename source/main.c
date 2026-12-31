#include <nds.h>
#include "logo.h"

static inline void put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

// Tiny 3x5 pixel font for "PRESS START"
static const unsigned char FONT[10][5] = {
    {0x7,0x5,0x7,0x4,0x4}, // P (0)
    {0x7,0x5,0x7,0x6,0x5}, // R (1)
    {0x7,0x4,0x7,0x4,0x7}, // E (2)
    {0x7,0x4,0x7,0x1,0x7}, // S (3)
    {0x7,0x2,0x2,0x2,0x2}, // T (4)
    {0x7,0x5,0x7,0x5,0x5}, // A (5)
    {0x0,0x0,0x0,0x0,0x0}, // space (6)
};

static void draw_glyph(u16* fb, int idx, int x, int y, int scale, u16 color) {
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (FONT[idx][row] & (1 << (2 - col))) {
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        put_px(fb, x + col * scale + sx, y + row * scale + sy, color);
                    }
                }
            }
        }
    }
}

static void draw_press_start(u16* fb, int y, u16 color, u16 shadow) {
    // "PRESS START"
    const int text[] = {0,1,2,3,3,6,3,4,5,1,4};
    int len = 11;
    int scale = 2;
    int char_w = 4 * scale;
    int total_w = len * char_w - scale;
    int start_x = (256 - total_w) / 2;

    // Shadow first, then main text
    for (int i = 0; i < len; i++) {
        draw_glyph(fb, text[i], start_x + i * char_w + 1, y + 1, scale, shadow);
        draw_glyph(fb, text[i], start_x + i * char_w,     y,     scale, color);
    }
}

static void draw_decor_border(u16* fb) {
    u16 outer = RGB15(3, 8, 18) | BIT(15);   // deep navy
    u16 gold  = RGB15(31, 25, 6) | BIT(15);  // gold accent
    u16 white = RGB15(31, 31, 31) | BIT(15); // corner sparkle

    for (int x = 0; x < 256; x++) {
        put_px(fb, x, 0, outer); put_px(fb, x, 1, outer);
        put_px(fb, x, 190, outer); put_px(fb, x, 191, outer);
        put_px(fb, x, 3, gold);
        put_px(fb, x, 188, gold);
    }
    for (int y = 0; y < 192; y++) {
        put_px(fb, 0, y, outer); put_px(fb, 1, y, outer);
        put_px(fb, 254, y, outer); put_px(fb, 255, y, outer);
        put_px(fb, 3, y, gold);
        put_px(fb, 252, y, gold);
    }

    // Little corner diamonds
    int cx[4] = {10, 245, 10, 245};
    int cy[4] = {10, 10, 181, 181};
    for (int i = 0; i < 4; i++) {
        put_px(fb, cx[i], cy[i], white);
        put_px(fb, cx[i]-1, cy[i], gold);
        put_px(fb, cx[i]+1, cy[i], gold);
        put_px(fb, cx[i], cy[i]-1, gold);
        put_px(fb, cx[i], cy[i]+1, gold);
    }
}

static void draw_background(u16* fb) {
    u16 sky_light = RGB15(18, 27, 31) | BIT(15);
    u16 sky_mid   = RGB15(11, 22, 31) | BIT(15);
    u16 sky_deep  = RGB15(6, 15, 27) | BIT(15);

    int cx = 128;
    int cy = 62; // behind the logo

    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            int dx = x - cx;
            int dy = y - cy;
            // Simple fast diagonal ray pattern (no slow trig/float)
            int sum = dx + dy;
            int diff = dx - dy;
            int ray = ((sum ^ diff) >> 5) & 1;

            u16 c;
            if (y < 70)       c = ray ? sky_light : sky_mid;
            else if (y < 140) c = ray ? sky_mid   : sky_deep;
            else              c = sky_deep;

            fb[y * 256 + x] = c;
        }
    }
}

static void draw_logo(u16* fb) {
    int startX = (256 - LOGO_W) / 2;
    int startY = 18;

    for (int y = 0; y < LOGO_H; y++) {
        for (int x = 0; x < LOGO_W; x++) {
            u16 color = logo_data[y * LOGO_W + x];
            if (color != 0) {
                put_px(fb, startX + x, startY + y, color);
            }
        }
    }
}

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    // Bottom screen matching deep blue backdrop
    videoSetModeSub(MODE_0_2D);
    BG_PALETTE_SUB[0] = RGB15(5, 8, 11);

    u16* fb = VRAM_A;

    // Draw static layers once
    draw_background(fb);
    draw_decor_border(fb);
    draw_logo(fb);

    // Blinking "PRESS START" button
    int frame = 0;
    u16 text_white = RGB15(31, 31, 31) | BIT(15);
    u16 text_shadow = RGB15(3, 8, 18) | BIT(15);
    u16 sky_deep = RGB15(6, 15, 27) | BIT(15);

    while (1) {
        while (REG_VCOUNT >= 192);
        while (REG_VCOUNT < 192);

        frame++;
        if ((frame % 60) < 35) {
            draw_press_start(fb, 146, text_white, text_shadow);
        } else {
            // Clear text area to background color while hidden
            for (int y = 144; y < 162; y++) {
                for (int x = 70; x < 186; x++) {
                    fb[y * 256 + x] = sky_deep;
                }
            }
        }
    }

    return 0;
}
