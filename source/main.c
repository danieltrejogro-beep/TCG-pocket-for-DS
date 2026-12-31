#include <nds.h>
#include "bg.h"
#include "logo.h"
#include "cards.h"

static inline void put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

// 3x5 pixel font for P R E S T A space
static const unsigned char FONT[7][5] = {
    {0x7,0x5,0x7,0x4,0x4}, // P (0)
    {0x7,0x5,0x7,0x6,0x5}, // R (1)
    {0x7,0x4,0x7,0x4,0x7}, // E (2)
    {0x7,0x4,0x7,0x1,0x7}, // S (3)
    {0x7,0x2,0x2,0x2,0x2}, // T (4)
    {0x7,0x5,0x7,0x5,0x5}, // A (5)
    {0x0,0x0,0x0,0x0,0x0}, // space (6)
};

static const u16 TEST_COLORS[6] = {
    RGB15(31,  0,  0) | BIT(15), // Red
    RGB15( 0, 31,  0) | BIT(15), // Green
    RGB15( 0,  0, 31) | BIT(15), // Blue
    RGB15(31, 31,  0) | BIT(15), // Yellow
    RGB15(31,  0, 31) | BIT(15), // Magenta
    RGB15( 0, 31, 31) | BIT(15)  // Cyan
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
    const int text[11] = {0,1,2,3,3,6,3,4,5,1,4};
    int scale = 2;
    int char_w = 4 * scale;
    int total_w = 11 * char_w - scale;
    int start_x = (256 - total_w) / 2;

    for (int i = 0; i < 11; i++) {
        draw_glyph(fb, text[i], start_x + i * char_w + 1, y + 1, scale, shadow);
        draw_glyph(fb, text[i], start_x + i * char_w,     y,     scale, color);
    }
}

static void fill_screen(u16* buf, u16 color) {
    for (int i = 0; i < 256 * 192; i++) {
        buf[i] = color;
    }
}

static void draw_card_static(u16* sub_fb, int idx, u16 bg_col) {
    fill_screen(sub_fb, bg_col);

    if (NUM_CARDS <= 0 || idx < 0 || idx >= NUM_CARDS) return;

    int w = CARDS[idx].w;
    int h = CARDS[idx].h;
    const u16* data = CARDS[idx].data;
    if (w <= 0 || h <= 0 || data == 0) return;

    int cardX = (256 - w) / 2;
    int cardY = (192 - h) / 2;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            u16 color = data[y * w + x];
            if (color != 0) {
                put_px(sub_fb, cardX + x, cardY + y, color);
            }
        }
    }
}

static void wait_tick(void) {
    for (volatile int i = 0; i < 20000; i++) {}
}

int main(void) {
    powerOn(POWER_ALL_2D);
    lcdMainOnTop();

    // --- TOP SCREEN (Main Engine, VRAM_A) ---
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    u16* fb = VRAM_A;
    u16 outer = RGB15(3, 8, 18)   | BIT(15);
    u16 gold  = RGB15(31, 25, 6)  | BIT(15);
    u16 white = RGB15(31, 31, 31) | BIT(15);

    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = bg_data[i];
    }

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

    draw_press_start(fb, 146, white, outer);

    // --- BOTTOM SCREEN (Sub Engine, direct VRAM_C 16-bit bitmap) ---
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
    u16 sub_bg_col = RGB15(5, 8, 11) | BIT(15);

    int active_card = 0;
    draw_card_static(sub_fb, active_card, sub_bg_col);

    int game_started = 0;
    int color_idx = 0;
    int color_tick = 0;

    const u32 START_MASK = KEY_A | KEY_B | KEY_X | KEY_Y |
                           KEY_START | KEY_SELECT | KEY_L | KEY_R;

    int frame = 0;
    int last_show = 1;

    while (1) {
        wait_tick();
        scanKeys();
        u32 down = keysDown();

        if (!game_started) {
            if (down & START_MASK) {
                game_started = 1;
                color_idx = 0;
                color_tick = 0;
                fill_screen(fb, TEST_COLORS[0]);
                fill_screen(sub_fb, TEST_COLORS[1]);
            } else {
                if (NUM_CARDS > 1) {
                    if (down & KEY_RIGHT) {
                        active_card++;
                        if (active_card >= NUM_CARDS) active_card = 0;
                        draw_card_static(sub_fb, active_card, sub_bg_col);
                    } else if (down & KEY_LEFT) {
                        active_card--;
                        if (active_card < 0) active_card = NUM_CARDS - 1;
                        draw_card_static(sub_fb, active_card, sub_bg_col);
                    }
                }

                frame++;
                if (frame >= 80) frame = 0;

                int show = (frame < 45);
                if (show != last_show) {
                    last_show = show;
                    if (show) {
                        draw_press_start(fb, 146, white, outer);
                    } else {
                        for (int y = 144; y < 162; y++) {
                            for (int x = 68; x < 188; x++) {
                                fb[y * 256 + x] = bg_data[y * 256 + x];
                            }
                        }
                    }
                }
            }
        } else {
            color_tick++;
            if (color_tick >= 40) {
                color_tick = 0;
                color_idx++;
                if (color_idx >= 6) color_idx = 0;
                fill_screen(fb, TEST_COLORS[color_idx]);
                fill_screen(sub_fb, TEST_COLORS[(color_idx + 3) % 6]);
            }
        }
    }

    return 0;
}
