#include <nds.h>
#include "bg.h"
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

static void fill_rect(u16* buf, int x, int y, int w, int h, u16 color) {
    for (int py = y; py < y + h; py++) {
        if (py < 0 || py >= 192) continue;
        for (int px = x; px < x + w; px++) {
            if (px < 0 || px >= 256) continue;
            buf[py * 256 + px] = color;
        }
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

static void draw_card_bob(u16* sub_fb, int idx, int offset_y, u16 bg_col, u16 shadow_col) {
    if (NUM_CARDS <= 0 || !CARDS[idx].data) return;

    int w = CARDS[idx].w;
    int h = CARDS[idx].h;
    int cardX = (256 - w) / 2;
    int baseY = (192 - h) / 2 - 4;
    int cardY = baseY + offset_y;

    // Clear only the area around the card + shadow
    fill_rect(sub_fb, cardX - 8, baseY - 8, w + 16, h + 28, bg_col);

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
    u16 sub_bg_col = RGB15(5, 8, 11)   | BIT(15);
    u16 shadow_col = RGB15(2, 4, 6)    | BIT(15);

    // 1. Sky background + border
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = bg_data[i];
    }
    draw_border(fb, outer, gold);

    // 2. Logo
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

    // 3. Initial text
    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);

    // 4. Solid navy bottom screen + initial Bulbasaur card with shadow
    fill_screen(sub_fb, sub_bg_col);
    draw_card_bob(sub_fb, 0, BOB_OFFSETS[0], sub_bg_col, shadow_col);

    int blink_tick = 0;
    int last_show = 1;
    int bob_tick = 0;
    int bob_idx = 0;

    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();

        // Gentle card bob every 4 frames
        bob_tick++;
        if (bob_tick >= 4) {
            bob_tick = 0;
            bob_idx = (bob_idx + 1) & 15;
            draw_card_bob(sub_fb, 0, BOB_OFFSETS[bob_idx], sub_bg_col, shadow_col);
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
    }

    return 0;
}
