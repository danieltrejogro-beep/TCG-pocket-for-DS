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

// Cosine-like scale table (0..256) for a smooth 3D Y-axis card spin
static const int SPIN_LUT[32] = {
    256, 254, 249, 240, 229, 214, 196, 176,
    154, 130, 105,  79,  52,  26,   8,   2,
      2,   8,  26,  52,  79, 105, 130, 154,
    176, 196, 214, 229, 240, 249, 254, 256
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

static void draw_spinning_card(u16* sub_fb, int idx, int spin_step, u16 bg_col) {
    if (NUM_CARDS <= 0 || idx < 0 || idx >= NUM_CARDS) return;

    CardInfo c = CARDS[idx];
    if (c.w <= 0 || c.h <= 0 || !c.data) return;

    int scale = SPIN_LUT[spin_step & 31];
    int draw_w = (c.w * scale) >> 8;
    if (draw_w < 2) draw_w = 2;
    if (draw_w > c.w) draw_w = c.w;

    int start_x = (256 - draw_w) / 2;
    int start_y = (192 - c.h) / 2;
    int max_x_start = (256 - c.w) / 2;
    int max_x_end   = max_x_start + c.w;

    if (max_x_start < 0) max_x_start = 0;
    if (max_x_end > 256) max_x_end = 256;

    for (int y = start_y; y < start_y + c.h; y++) {
        if (y < 0 || y >= 192) continue;
        for (int x = max_x_start; x < start_x; x++) {
            sub_fb[y * 256 + x] = bg_col;
        }
        for (int x = start_x + draw_w; x < max_x_end; x++) {
            sub_fb[y * 256 + x] = bg_col;
        }
    }

    for (int y = 0; y < c.h; y++) {
        int dst_y = start_y + y;
        if (dst_y < 0 || dst_y >= 192) continue;
        for (int dx = 0; dx < draw_w; dx++) {
            int dst_x = start_x + dx;
            if (dst_x < 0 || dst_x >= 256) continue;
            int src_x = (dx * c.w) / draw_w;
            if (src_x >= c.w) src_x = c.w - 1;
            u16 color = c.data[y * c.w + src_x];
            if (color != 0) {
                sub_fb[dst_y * 256 + dst_x] = color;
            }
        }
    }
}

int main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);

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

    for (int i = 0; i < 256 * 192; i++) {
        sub_fb[i] = sub_bg_col;
    }

    int active_card = 0;
    int spin_step = 0;
    int spin_tick = 0;
    draw_spinning_card(sub_fb, active_card, spin_step, sub_bg_col);

    // State & test screen colors
    int game_started = 0;
    int color_idx = 0;
    int color_tick = 0;
    const u16 test_colors[6] = {
        RGB15(31,  5,  5) | BIT(15), // Red
        RGB15( 5, 31,  5) | BIT(15), // Green
        RGB15( 5,  5, 31) | BIT(15), // Blue
        RGB15(31, 31,  5) | BIT(15), // Yellow
        RGB15(31,  5, 31) | BIT(15), // Magenta
        RGB15( 5, 31, 31) | BIT(15)  // Cyan
    };

    const u32 START_MASK = KEY_A | KEY_B | KEY_X | KEY_Y |
                           KEY_START | KEY_SELECT | KEY_L | KEY_R;

    int frame = 0;
    int last_show = -1;

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        u32 down = keysDown();

        if (!game_started) {
            if (down & START_MASK) {
                game_started = 1;
                color_idx = 0;
                color_tick = 0;
                continue;
            }

            if (NUM_CARDS > 1) {
                if (down & KEY_RIGHT) {
                    active_card = (active_card + 1) % NUM_CARDS;
                } else if (down & KEY_LEFT) {
                    active_card = (active_card - 1 + NUM_CARDS) % NUM_CARDS;
                }
            }

            spin_tick++;
            if (spin_tick >= 4) {
                spin_tick = 0;
                spin_step = (spin_step + 1) & 31;
                draw_spinning_card(sub_fb, active_card, spin_step, sub_bg_col);
            }

            frame++;
            if (frame >= 60) frame = 0;

            int show = (frame < 35);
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
        } else {
            if (color_tick == 0) {
                u16 top_col = test_colors[color_idx % 6];
                u16 bot_col = test_colors[(color_idx + 3) % 6];
                for (int i = 0; i < 256 * 192; i++) {
                    fb[i] = top_col;
                    sub_fb[i] = bot_col;
                }
            }

            color_tick++;
            if (color_tick >= 30) {
                color_tick = 0;
                color_idx = (color_idx + 1) % 6;
            }
        }
    }

    return 0;
}
