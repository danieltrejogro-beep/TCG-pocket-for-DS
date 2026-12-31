#include <nds.h>
#include "bg.h"
#include "sub_bg.h"
#include "logo.h"
#include "cards.h"

static inline void put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

static void fill_screen(u16* buf, u16 color) {
    for (int i = 0; i < 256 * 192; i++) {
        buf[i] = color;
    }
}

static const unsigned char FONT[27][5] = {
    {0x7,0x5,0x7,0x5,0x5}, // A
    {0x6,0x5,0x6,0x5,0x6}, // B
    {0x7,0x4,0x4,0x4,0x7}, // C
    {0x6,0x5,0x5,0x5,0x6}, // D
    {0x7,0x4,0x7,0x4,0x7}, // E
    {0x7,0x4,0x7,0x4,0x4}, // F
    {0x7,0x4,0x5,0x5,0x7}, // G
    {0x5,0x5,0x7,0x5,0x5}, // H
    {0x7,0x2,0x2,0x2,0x7}, // I
    {0x1,0x1,0x1,0x5,0x7}, // J
    {0x5,0x5,0x6,0x5,0x5}, // K
    {0x4,0x4,0x4,0x4,0x7}, // L
    {0x5,0x7,0x5,0x5,0x5}, // M
    {0x5,0x7,0x7,0x5,0x5}, // N
    {0x7,0x5,0x5,0x5,0x7}, // O
    {0x7,0x5,0x7,0x4,0x4}, // P
    {0x7,0x5,0x5,0x7,0x1}, // Q
    {0x7,0x5,0x7,0x6,0x5}, // R
    {0x7,0x4,0x7,0x1,0x7}, // S
    {0x7,0x2,0x2,0x2,0x2}, // T
    {0x5,0x5,0x5,0x5,0x7}, // U
    {0x5,0x5,0x5,0x5,0x2}, // V
    {0x5,0x5,0x5,0x7,0x5}, // W
    {0x5,0x5,0x2,0x5,0x5}, // X
    {0x5,0x5,0x2,0x2,0x2}, // Y
    {0x7,0x1,0x2,0x4,0x7}, // Z
    {0x0,0x0,0x0,0x0,0x0}, // space
};

static int char_to_idx(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    return 26;
}

static void draw_text(u16* fb, const char* str, int x, int y, int scale, u16 color) {
    int cx = x;
    for (int i = 0; str[i] != '\0'; i++) {
        int idx = char_to_idx(str[i]);
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 3; col++) {
                if (FONT[idx][row] & (1 << (2 - col))) {
                    for (int sy = 0; sy < scale; sy++) {
                        for (int sx = 0; sx < scale; sx++) {
                            put_px(fb, cx + col * scale + sx, y + row * scale + sy, color);
                        }
                    }
                }
            }
        }
        cx += 4 * scale;
    }
}

static void draw_text_centered(u16* fb, const char* str, int y, int scale, u16 color, u16 shadow) {
    int len = 0;
    while (str[len] != '\0' && len < 64) len++;
    int total_w = len * (4 * scale) - scale;
    int x = (256 - total_w) / 2;
    draw_text(fb, str, x + 1, y + 1, scale, shadow);
    draw_text(fb, str, x, y, scale, color);
}

static void draw_border(u16* fb, u16 outer, u16 gold) {
    for (int x = 0; x < 256; x++) {
        fb[0 * 256 + x]   = outer;
        fb[1 * 256 + x]   = outer;
        fb[190 * 256 + x] = outer;
        fb[191 * 256 + x] = outer;
        fb[3 * 256 + x]   = gold;
        fb[188 * 256 + x] = gold;
    }
    for (int y = 0; y < 192; y++) {
        fb[y * 256 + 0]   = outer;
        fb[y * 256 + 1]   = outer;
        fb[y * 256 + 254] = outer;
        fb[y * 256 + 255] = outer;
        fb[y * 256 + 3]   = gold;
        fb[y * 256 + 252] = gold;
    }
}

// Smooth bob offsets (pixels up/down)
static const int BOB_OFFSETS[16] = {
    -4, -4, -3, -2, -1, 0, 1, 2,
     3,  3,  2,  1,  0, -1, -2, -3
};

static void draw_shadow_oval(u16* sub_fb, int cx, int cy, int rx, int ry, u16 color) {
    for (int dy = -ry; dy <= ry; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            if ((dx * dx) * (ry * ry) + (dy * dy) * (rx * rx) <= (rx * rx) * (ry * ry)) {
                put_px(sub_fb, cx + dx, cy + dy, color);
            }
        }
    }
}

static void draw_card_bob(u16* sub_fb, int idx, int offset_y, u16 shadow_col) {
    if (NUM_CARDS <= 0 || !CARDS[idx].data) return;

    int w = CARDS[idx].w;
    int h = CARDS[idx].h;
    int cardX = (256 - w) / 2;
    int baseY = (192 - h) / 2 - 4;
    int cardY = baseY + offset_y;

    // Restore just the background strip behind the card + shadow from sub_bg_data
    int cx0 = cardX - 8;
    int cx1 = cardX + w + 8;
    int cy0 = baseY - 8;
    int cy1 = baseY + h + 20;
    if (cx0 < 4) cx0 = 4;
    if (cx1 > 252) cx1 = 252;
    if (cy0 < 4) cy0 = 4;
    if (cy1 > 188) cy1 = 188;

    for (int py = cy0; py < cy1; py++) {
        for (int px = cx0; px < cx1; px++) {
            sub_fb[py * 256 + px] = sub_bg_data[py * 256 + px];
        }
    }

    // Shadow slightly narrows when the card floats higher
    int shadow_rx = (w / 2) - 4 + (offset_y / 2);
    int shadow_ry = 4;
    int shadow_cy = baseY + h + 10;
    draw_shadow_oval(sub_fb, 128, shadow_cy, shadow_rx, shadow_ry, shadow_col);

    // Draw the card
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            u16 color = CARDS[idx].data[y * w + x];
            if (color != 0) {
                put_px(sub_fb, cardX + x, cardY + y, color);
            }
        }
    }
}

static void draw_title(u16* fb, u16* sub_fb, u16 outer, u16 gold, u16 white, u16 shadow_col) {
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = bg_data[i];
    }
    draw_border(fb, outer, gold);

    int logo_total = (int)(sizeof(logo_data) / sizeof(logo_data[0]));
    int startX = (256 - LOGO_W) / 2;
    int startY = 18;
    for (int y = 0; y < LOGO_H; y++) {
        for (int x = 0; x < LOGO_W; x++) {
            int idx = y * LOGO_W + x;
            if (idx >= logo_total) break;
            u16 color = logo_data[idx];
            if (color != 0) {
                put_px(fb, startX + x, startY + y, color);
            }
        }
    }

    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);

    for (int i = 0; i < 256 * 192; i++) {
        sub_fb[i] = sub_bg_data[i];
    }
    draw_card_bob(sub_fb, 0, BOB_OFFSETS[0], shadow_col);
}

int main(void) {
    irqEnable(IRQ_VBLANK);
    powerOn(POWER_ALL_2D);
    lcdMainOnTop();

    // --- TOP SCREEN ---
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);
    u16* fb = VRAM_A;

    // --- BOTTOM SCREEN ---
    videoSetModeSub(MODE_5_2D | DISPLAY_BG2_ACTIVE);
    vramSetBankC(VRAM_C_SUB_BG);
    REG_BG2CNT_SUB = BG_BMP16_256x256 | BG_BMP_BASE(0);
    REG_BG2PA_SUB = 1 << 8;
    REG_BG2PB_SUB = 0;
    REG_BG2PC_SUB = 0;
    REG_BG2PD_SUB = 1 << 8;
    REG_BG2X_SUB = 0;
    REG_BG2Y_SUB = 0;
    u16* sub_fb = BG_BMP_RAM_SUB(0);

    u16 outer      = RGB15(3, 8, 18)   | BIT(15);
    u16 gold       = RGB15(31, 25, 6)  | BIT(15);
    u16 white      = RGB15(31, 31, 31) | BIT(15);
    u16 shadow_col = RGB15(2, 4, 6)    | BIT(15);
    u16 test_green = RGB15(4, 18, 6)   | BIT(15);
    u16 test_blue  = RGB15(4, 8, 22)   | BIT(15);

    int in_test = 0;
    int blink_tick = 0;
    int last_show = 1;
    int bob_tick = 0;
    int bob_idx = 0;

    draw_title(fb, sub_fb, outer, gold, white, shadow_col);

    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        u32 down = keysDown();

        if (!in_test) {
            if (down != 0) {
                in_test = 1;
                fill_screen(fb, test_green);
                draw_border(fb, outer, gold);
                draw_text_centered(fb, "TOP SCREEN OK", 88, 2, white, outer);

                fill_screen(sub_fb, test_blue);
                draw_border(sub_fb, outer, gold);
                draw_text_centered(sub_fb, "BOTTOM SCREEN OK", 80, 2, white, outer);
                draw_text_centered(sub_fb, "PRESS B TO RETURN", 116, 1, white, outer);
                continue;
            }

            // Gentle card bob every 4 frames
            bob_tick++;
            if (bob_tick >= 4) {
                bob_tick = 0;
                bob_idx = (bob_idx + 1) & 15;
                draw_card_bob(sub_fb, 0, BOB_OFFSETS[bob_idx], shadow_col);
            }

            // Blinking PRESS START
            blink_tick++;
            if (blink_tick >= 40) blink_tick = 0;
            int show = (blink_tick < 24);
            if (show != last_show) {
                last_show = show;
                if (show) {
                    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
                } else {
                    for (int y = 144; y < 162; y++) {
                        for (int x = 68; x < 188; x++) {
                            fb[y * 256 + x] = bg_data[y * 256 + x];
                        }
                    }
                }
            }
        } else {
            if (down & KEY_B) {
                in_test = 0;
                blink_tick = 0;
                last_show = 1;
                bob_tick = 0;
                bob_idx = 0;
                draw_title(fb, sub_fb, outer, gold, white, shadow_col);
            }
        }
    }

    return 0;
}
