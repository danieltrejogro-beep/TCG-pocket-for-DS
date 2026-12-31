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

static void draw_box(u16* fb, int x, int y, int w, int h, u16 color) {
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            put_px(fb, x + dx, y + dy, color);
        }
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
    {0x4,0x2,0x1,0x2,0x4}, // >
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

static void draw_title_top(u16* fb, u16 outer, u16 gold) {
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
            if (idx >= logo_total) return;
            u16 color = logo_data[idx];
            if (color != 0) {
                put_px(fb, startX + x, startY + y, color);
            }
        }
    }
}

static void draw_card_static(u16* sub_fb, int idx, u16 bg_col) {
    fill_screen(sub_fb, bg_col);

    // Tall red center box if NUM_CARDS is 0
    if (NUM_CARDS <= 0) {
        draw_box(sub_fb, 90, 50, 76, 92, RGB15(31, 0, 0) | BIT(15));
        return;
    }
    if (idx < 0 || idx >= NUM_CARDS) idx = 0;

    int w = CARDS[idx].w;
    int h = CARDS[idx].h;
    const u16* data = CARDS[idx].data;

    // Tall green center box if card dimensions/pointer are bad
    if (w <= 0 || w > 256 || h <= 0 || h > 192 || !data) {
        draw_box(sub_fb, 90, 50, 76, 92, RGB15(0, 31, 0) | BIT(15));
        return;
    }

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
    u16 red        = RGB15(31, 0, 0)   | BIT(15);
    u16 green      = RGB15(0, 31, 0)   | BIT(15);
    u16 blue       = RGB15(0, 12, 31)  | BIT(15);
    u16 yellow     = RGB15(31, 31, 0)  | BIT(15);

    int state = STATE_TITLE;
    int display_card = 0;
    int menu_idx = 0;
    int binder_idx = 0;

    // 1. RED: sub_fb alive
    fill_screen(sub_fb, sub_bg_col);
    draw_box(sub_fb, 8, 8, 14, 14, red);

    // 2. YELLOW: top screen finished
    // draw_title_top(fb, outer, gold);
    draw_box(sub_fb, 26, 8, 14, 14, yellow);


    // 3. GREEN: card draw finished (also redraws status boxes so they stay visible)
    draw_card_static(sub_fb, display_card, sub_bg_col);
    draw_box(sub_fb, 8, 8, 14, 14, red);
    draw_box(sub_fb, 26, 8, 14, 14, yellow);
    draw_box(sub_fb, 44, 8, 14, 14, green);

    // 4. BLUE: text draw finished
    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
    draw_box(sub_fb, 62, 8, 14, 14, blue);

    const u32 START_MASK = KEY_A | KEY_B | KEY_X | KEY_Y |
                           KEY_START | KEY_SELECT | KEY_L | KEY_R;

    // 5. WHITE: inside main loop
    draw_box(sub_fb, 80, 8, 14, 14, white);

    while (1) {
        wait_tick();
        scanKeys();
        u32 down = keysDown();

        if (state == STATE_TITLE) {
            if (down & START_MASK) {
                state = STATE_MENU;
                menu_idx = 0;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            }
        } else if (state == STATE_MENU) {
            if (down & (KEY_UP | KEY_DOWN)) {
                menu_idx ^= 1;
                draw_menu_screen(fb, sub_fb, menu_idx, sub_bg_col, outer, gold, white);
            } else if (down & KEY_B) {
                state = STATE_TITLE;
                draw_title_top(fb, outer, gold);
                draw_card_static(sub_fb, display_card, sub_bg_col);
                draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
            } else if (down & (KEY_A | KEY_START)) {
                if (menu_idx == 0) {
                    state = STATE_BINDER;
                    binder_idx = display_card;
                    draw_binder_screen(fb, sub_fb, binder_idx, display_card, sub_bg_col, outer, gold, white);
                } else {
                    state = STATE_TITLE;
                    draw_title_top(fb, outer, gold);
                    draw_card_static(sub_fb, display_card, sub_bg_col);
                    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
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
