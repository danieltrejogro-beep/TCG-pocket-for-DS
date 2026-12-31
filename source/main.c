#include <nds.h>
#include "bg.h"
#include "logo.h"
#include "cards.h"
#include "card_back.h"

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

static void draw_rect_outline(u16* fb, int x, int y, int w, int h, u16 color) {
    for (int i = 0; i < w; i++) {
        put_px(fb, x + i, y, color);
        put_px(fb, x + i, y + h - 1, color);
    }
    for (int i = 0; i < h; i++) {
        put_px(fb, x, y + i, color);
        put_px(fb, x + w - 1, y + i, color);
    }
}

// 3x5 pixel font for uppercase letters + space + >
static const unsigned char FONT[28][5] = {
    {0x7,0x5,0x7,0x5,0x5}, // 0: A
    {0x6,0x5,0x6,0x5,0x6}, // 1: B
    {0x7,0x4,0x4,0x4,0x7}, // 2: C
    {0x6,0x5,0x5,0x5,0x6}, // 3: D
    {0x7,0x4,0x7,0x4,0x7}, // 4: E
    {0x7,0x4,0x7,0x4,0x4}, // 5: F
    {0x7,0x4,0x5,0x5,0x7}, // 6: G
    {0x5,0x5,0x7,0x5,0x5}, // 7: H
    {0x7,0x2,0x2,0x2,0x7}, // 8: I
    {0x1,0x1,0x1,0x5,0x7}, // 9: J
    {0x5,0x5,0x6,0x5,0x5}, // 10: K
    {0x4,0x4,0x4,0x4,0x7}, // 11: L
    {0x5,0x7,0x5,0x5,0x5}, // 12: M
    {0x5,0x7,0x7,0x5,0x5}, // 13: N
    {0x7,0x5,0x5,0x5,0x7}, // 14: O
    {0x7,0x5,0x7,0x4,0x4}, // 15: P
    {0x7,0x5,0x5,0x7,0x1}, // 16: Q
    {0x7,0x5,0x7,0x6,0x5}, // 17: R
    {0x7,0x4,0x7,0x1,0x7}, // 18: S
    {0x7,0x2,0x2,0x2,0x2}, // 19: T
    {0x5,0x5,0x5,0x5,0x7}, // 20: U
    {0x5,0x5,0x5,0x5,0x2}, // 21: V
    {0x5,0x5,0x5,0x7,0x5}, // 22: W
    {0x5,0x5,0x2,0x5,0x5}, // 23: X
    {0x5,0x5,0x2,0x2,0x2}, // 24: Y
    {0x7,0x1,0x2,0x4,0x7}, // 25: Z
    {0x0,0x0,0x0,0x0,0x0}, // 26: space
    {0x4,0x2,0x1,0x2,0x4}, // 27: >
};

static int char_to_idx(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c == '>') return 27;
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

static const int SPIN_WIDTHS[32] = {
    100, 98, 92, 83, 71, 56, 38, 20,
      6, 20, 38, 56, 71, 83, 92, 98,
    100, 98, 92, 83, 71, 56, 38, 20,
      6, 20, 38, 56, 71, 83, 92, 98
};

static const int BOB_Y[32] = {
     0,  1,  2,  2,  3,  3,  2,  2,
     1,  0, -1, -2, -2, -3, -3, -2,
    -2, -1,  0,  1,  2,  2,  3,  3,
     2,  2,  1,  0, -1, -2, -2, -3
};

static void draw_title_top(u16* fb, u16 outer, u16 gold) {
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = bg_data[i];
    }
    draw_border(fb, outer, gold);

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

static void draw_spinning_card(u16* sub_fb, int idx, int spin_step, u16 bg_col, u16 shadow_col) {
    for (int y = 16; y < 180; y++) {
        for (int x = 56; x < 200; x++) {
            sub_fb[y * 256 + x] = bg_col;
        }
    }

    if (NUM_CARDS <= 0 || idx < 0 || idx >= NUM_CARDS) return;

    int step = spin_step & 31;
    int show_back = (step >= 9 && step <= 23);

    int w = show_back ? CARD_BACK_W : CARDS[idx].w;
    int h = show_back ? CARD_BACK_H : CARDS[idx].h;
    const u16* data = show_back ? card_back_data : CARDS[idx].data;
    if (w <= 0 || w > 256 || h <= 0 || h > 192 || !data) return;

    int pct = SPIN_WIDTHS[step];
    int draw_w = (w * pct) / 100;
    if (draw_w < 2) draw_w = 2;

    int bob = BOB_Y[step];
    int cardX = (256 - draw_w) / 2;
    int cardY = (192 - h) / 2 + bob - 4;

    int shadow_w = (draw_w * (90 + bob * 4)) / 100;
    if (shadow_w < 4) shadow_w = 4;
    int shadow_x = (256 - shadow_w) / 2;
    int shadow_y = (192 + h) / 2 + 4;
    for (int sy = 0; sy < 4; sy++) {
        int inset = (sy == 0 || sy == 3) ? 4 : 0;
        for (int sx = inset; sx < shadow_w - inset; sx++) {
            put_px(sub_fb, shadow_x + sx, shadow_y + sy, shadow_col);
        }
    }

    for (int y = 0; y < h; y++) {
        int dst_y = cardY + y;
        if (dst_y < 0 || dst_y >= 192) continue;
        for (int x = 0; x < draw_w; x++) {
            int src_x = (x * w) / draw_w;
            u16 color = data[y * w + src_x];
            if (color != 0) {
                put_px(sub_fb, cardX + x, dst_y, color);
            }
        }
    }
}

static void draw_card_scaled(u16* fb, int idx, int dst_x, int dst_y, int dst_w, int dst_h) {
    if (NUM_CARDS <= 0 || idx < 0 || idx >= NUM_CARDS) return;
    int w = CARDS[idx].w;
    int h = CARDS[idx].h;
    const u16* data = CARDS[idx].data;
    if (w <= 0 || h <= 0 || !data) return;

    for (int y = 0; y < dst_h; y++) {
        int src_y = (y * h) / dst_h;
        for (int x = 0; x < dst_w; x++) {
            int src_x = (x * w) / dst_w;
            u16 color = data[src_y * w + src_x];
            if (color != 0) {
                put_px(fb, dst_x + x, dst_y + y, color);
            }
        }
    }
}

static void draw_menu_screen(u16* fb, u16* sub_fb, int menu_idx, u16 bg_col, u16 outer, u16 gold, u16 white) {
    fill_screen(fb, bg_col);
    draw_border(fb, outer, gold);
    draw_text_centered(fb, "MAIN MENU", 72, 3, gold, outer);
    draw_text_centered(fb, "UP DOWN TO CHOOSE", 120, 1, white, outer);

    fill_screen(sub_fb, bg_col);
    draw_border(sub_fb, outer, gold);

    u16 c0 = (menu_idx == 0) ? gold : white;
    u16 c1 = (menu_idx == 1) ? gold : white;

    if (menu_idx == 0) draw_text(sub_fb, ">", 48, 66, 2, gold);
    draw_text(sub_fb, "BINDER", 68, 66, 2, c0);

    if (menu_idx == 1) draw_text(sub_fb, ">", 48, 108, 2, gold);
    draw_text(sub_fb, "BACK TO TITLE", 68, 108, 2, c1);

    draw_text_centered(sub_fb, "A SELECT   B TITLE", 164, 1, white, outer);
}

static void draw_binder_screen(u16* fb, u16* sub_fb, int selected, int display_card,
                               u16 bg_col, u16 outer, u16 gold, u16 white) {
    fill_screen(fb, bg_col);
    draw_border(fb, outer, gold);
    draw_text_centered(fb, "BINDER PREVIEW", 12, 2, gold, outer);

    if (NUM_CARDS > 0) {
        int pw = CARDS[selected].w;
        int ph = CARDS[selected].h;
        int px = (256 - pw) / 2;
        int py = 36 + (136 - ph) / 2;
        draw_card_scaled(fb, selected, px, py, pw, ph);
    }

    fill_screen(sub_fb, bg_col);
    draw_border(sub_fb, outer, gold);
    draw_text_centered(sub_fb, "A SET DISPLAY   B BACK", 166, 1, white, outer);

    int count = NUM_CARDS < 3 ? NUM_CARDS : 3;
    int tw = 64;
    int th = 89;
    int gap = 14;
    int total_w = count * tw + (count - 1) * gap;
    int start_x = (256 - total_w) / 2;
    int y = 44;

    for (int i = 0; i < count; i++) {
        int x = start_x + i * (tw + gap);
        draw_card_scaled(sub_fb, i, x, y, tw, th);

        if (i == selected) {
            draw_rect_outline(sub_fb, x - 3, y - 3, tw + 6, th + 6, gold);
            draw_rect_outline(sub_fb, x - 2, y - 2, tw + 4, th + 4, gold);
        }
        if (i == display_card) {
            draw_text(sub_fb, "SET", x + 19, y - 14, 1, gold);
        }
    }
}

static void wait_tick(void) {
    for (volatile int i = 0; i < 4000; i++) {}
}

enum {
    STATE_TITLE  = 0,
    STATE_MENU   = 1,
    STATE_BINDER = 2
};

int main(void) {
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

    int state = STATE_TITLE;
    int display_card = 0;
    int menu_idx = 0;
    int binder_idx = 0;

    int spin_step = 0;
    int spin_tick = 0;
    int blink_tick = 0;
    int last_show = 1;

    // Fill bottom screen first so we immediately see it's alive
    fill_screen(sub_fb, sub_bg_col);

    // Draw top screen
    draw_title_top(fb, outer, gold);
    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);

    // Draw initial spinning card
    draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);

    const u32 START_MASK = KEY_A | KEY_B | KEY_X | KEY_Y |
                           KEY_START | KEY_SELECT | KEY_L | KEY_R;

    while (1) {
        wait_tick();
        scanKeys();
        u32 down = keysDown();

        if (state == STATE_TITLE) {
            if (down & START_MASK) {
                state = STATE_MENU;
                menu_idx = 0;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
                continue;
            }

            spin_tick++;
            if (spin_tick >= 4) {
                spin_tick = 0;
                spin_step = (spin_step + 1) & 31;
                draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
            }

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
        } else if (state == STATE_MENU) {
            if (down & (KEY_UP | KEY_DOWN)) {
                menu_idx ^= 1;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            } else if (down & KEY_B) {
                state = STATE_TITLE;
                last_show = 1;
                blink_tick = 0;
                draw_title_top(fb, outer, gold);
                draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
                fill_screen(sub_fb, sub_bg_col);
                draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
            } else if (down & (KEY_A | KEY_START)) {
                if (menu_idx == 0) {
                    state = STATE_BINDER;
                    binder_idx = display_card;
                    draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
                } else {
                    state = STATE_TITLE;
                    last_show = 1;
                    blink_tick = 0;
                    draw_title_top(fb, outer, gold);
                    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
                    fill_screen(sub_fb, sub_bg_col);
                    draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
                }
            }
        } else if (state == STATE_BINDER) {
            int max_cards = NUM_CARDS < 3 ? NUM_CARDS : 3;
            if (max_cards > 1 && (down & KEY_RIGHT)) {
                binder_idx = (binder_idx + 1) % max_cards;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (max_cards > 1 && (down & KEY_LEFT)) {
                binder_idx = (binder_idx - 1 + max_cards) % max_cards;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (down & (KEY_A | KEY_START)) {
                display_card = binder_idx;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (down & KEY_B) {
                state = STATE_MENU;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            }
        }
    }

    return 0;
}
 // Draw initial spinning card
    draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);

    const u32 START_MASK = KEY_A | KEY_B | KEY_X | KEY_Y |
                           KEY_START | KEY_SELECT | KEY_L | KEY_R;

    while (1) {
        wait_tick();
        scanKeys();
        u32 down = keysDown();

        if (state == STATE_TITLE) {
            if (down & START_MASK) {
                state = STATE_MENU;
                menu_idx = 0;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
                continue;
            }

            spin_tick++;
            if (spin_tick >= 4) {
                spin_tick = 0;
                spin_step = (spin_step + 1) & 31;
                draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
            }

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
        } else if (state == STATE_MENU) {
            if (down & (KEY_UP | KEY_DOWN)) {
                menu_idx ^= 1;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            } else if (down & KEY_B) {
                state = STATE_TITLE;
                last_show = 1;
                blink_tick = 0;
                draw_title_top(fb, outer, gold);
                draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
                fill_screen(sub_fb, sub_bg_col);
                draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
            } else if (down & (KEY_A | KEY_START)) {
                if (menu_idx == 0) {
                    state = STATE_BINDER;
                    binder_idx = display_card;
                    draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
                } else {
                    state = STATE_TITLE;
                    last_show = 1;
                    blink_tick = 0;
                    draw_title_top(fb, outer, gold);
                    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
                    fill_screen(sub_fb, sub_bg_col);
                    draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
                }
            }
        } else if (state == STATE_BINDER) {
            int max_cards = NUM_CARDS < 3 ? NUM_CARDS : 3;
            if (max_cards > 1 && (down & KEY_RIGHT)) {
                binder_idx = (binder_idx + 1) % max_cards;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (max_cards > 1 && (down & KEY_LEFT)) {
                binder_idx = (binder_idx - 1 + max_cards) % max_cards;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (down & (KEY_A | KEY_START)) {
                display_card = binder_idx;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (down & KEY_B) {
                state = STATE_MENU;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            }
        }
    }

    return 0;
}
;

    int state = STATE_TITLE;
    int display_card = 0;
    int menu_idx = 0;
    int binder_idx = 0;

    int spin_step = 0;
    int spin_tick = 0;
    int blink_tick = 0;
    int last_show = 1;

    // Initial Title Screen draw
    draw_title_top(fb, outer, gold);
    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
    fill_screen(sub_fb, sub_bg_col);
    draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);

    const u32 START_MASK = KEY_A | KEY_B | KEY_X | KEY_Y |
                           KEY_START | KEY_SELECT | KEY_L | KEY_R;

    while (1) {
        wait_tick();
        scanKeys();
        u32 down = keysDown();

        if (state == STATE_TITLE) {
            if (down & START_MASK) {
                state = STATE_MENU;
                menu_idx = 0;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
                continue;
            }

            // Animate spinning + bobbing card
            spin_tick++;
            if (spin_tick >= 4) {
                spin_tick = 0;
                spin_step = (spin_step + 1) & 31;
                draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
            }

            // Blink PRESS START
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
        } else if (state == STATE_MENU) {
            if (down & (KEY_UP | KEY_DOWN)) {
                menu_idx ^= 1;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            } else if (down & KEY_B) {
                state = STATE_TITLE;
                last_show = 1;
                blink_tick = 0;
                draw_title_top(fb, outer, gold);
                draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
                fill_screen(sub_fb, sub_bg_col);
                draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
            } else if (down & (KEY_A | KEY_START)) {
                if (menu_idx == 0) {
                    state = STATE_BINDER;
                    binder_idx = display_card;
                    draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
                } else {
                    state = STATE_TITLE;
                    last_show = 1;
                    blink_tick = 0;
                    draw_title_top(fb, outer, gold);
                    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
                    fill_screen(sub_fb, sub_bg_col);
                    draw_spinning_card(sub_fb, display_card, spin_step, sub_bg_col, shadow_col);
                }
            }
        } else if (state == STATE_BINDER) {
            int max_cards = NUM_CARDS < 3 ? NUM_CARDS : 3;
            if (max_cards > 1 && (down & KEY_RIGHT)) {
                binder_idx = (binder_idx + 1) % max_cards;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (max_cards > 1 && (down & KEY_LEFT)) {
                binder_idx = (binder_idx - 1 + max_cards) % max_cards;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (down & (KEY_A | KEY_START)) {
                display_card = binder_idx;
                draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
            } else if (down & KEY_B) {
                state = STATE_MENU;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            }
        }
    }

    return 0;
}
