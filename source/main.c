#include <nds.h>
#include "bg.h"
#include "sub_bg.h"
#include "logo.h"
#include "cards.h"
#include "trainer.h"
#include "player.h"
#include "tree.h"
#include "shop.h"
#include "movement.h"
#include "world.h"

static u16 top_buf[256 * 192];

static void present_top(u16* fb) {
    dmaCopy(top_buf, fb, sizeof(top_buf));
}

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

static void draw_rect_outline(u16* fb, int x, int y, int w, int h, int thick, u16 color) {
    for (int t = 0; t < thick; t++) {
        for (int px = x - t; px < x + w + t; px++) {
            put_px(fb, px, y - t, color);
            put_px(fb, px, y + h - 1 + t, color);
        }
        for (int py = y - t; py < y + h + t; py++) {
            put_px(fb, x - t, py, color);
            put_px(fb, x + w - 1 + t, py, color);
        }
    }
}

static void fill_rect(u16* fb, int x, int y, int w, int h, u16 color) {
    for (int py = y; py < y + h; py++) {
        if (py < 0 || py >= 192) continue;
        for (int px = x; px < x + w; px++) {
            if (px < 0 || px >= 256) continue;
            fb[py * 256 + px] = color;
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

static const char* DAY_NAMES[7]  = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
static const char* TIME_NAMES[3] = { "MORNING", "NOON", "NIGHT" };

static void advance_time(int* day_of_week, int* time_of_day, int* actions_left) {
    *actions_left = 3;
    (*time_of_day)++;
    if (*time_of_day >= 3) {
        *time_of_day = 0;
        *day_of_week = (*day_of_week + 1) % 7;
    }
}

static void draw_p5_hud(u16* fb, int day_of_week, int time_of_day, int actions_left) {
    u16 black    = RGB15(1, 1, 2)    | BIT(15);
    u16 white    = RGB15(31, 31, 31) | BIT(15);
    u16 red      = RGB15(29, 4, 5)   | BIT(15);
    u16 gold     = RGB15(31, 25, 6)  | BIT(15);
    u16 dim_pip  = RGB15(7, 7, 9)    | BIT(15);
    u16 badge_bg = (day_of_week == 5) ? red : black;

    for (int y = 0; y < 34; y++) {
        int slant = (34 - y) / 6;
        int row_y = 6 + y;
        for (int x = 6; x < 92 + slant; x++) {
            put_px(fb, x, row_y, white);
        }
        for (int x = 8; x < 90 + slant; x++) {
            put_px(fb, x, row_y, (y >= 2 && y < 32) ? black : white);
        }
    }

    fill_rect(fb, 10, 9, 28, 13, badge_bg);
    draw_text(fb, DAY_NAMES[day_of_week], 13, 12, 1, (day_of_week == 5) ? white : gold);
    draw_text(fb, TIME_NAMES[time_of_day], 42, 12, 1, white);

    draw_text(fb, "ACT", 13, 27, 1, white);
    for (int i = 0; i < 3; i++) {
        int px = 38 + i * 16;
        int py = 26;
        u16 pip_col = (i < actions_left) ? gold : dim_pip;
        fill_rect(fb, px, py, 10, 6, white);
        fill_rect(fb, px + 1, py + 1, 8, 4, pip_col);
    }
}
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

static void draw_card_scaled(u16* fb, int idx, int dst_x, int dst_y, int dst_w, int dst_h) {
    if (idx < 0 || idx >= NUM_CARDS || !CARDS[idx].data) return;
    int sw = CARDS[idx].w;
    int sh = CARDS[idx].h;
    for (int y = 0; y < dst_h; y++) {
        int sy = (y * sh) / dst_h;
        for (int x = 0; x < dst_w; x++) {
            int sx = (x * sw) / dst_w;
            u16 color = CARDS[idx].data[sy * sw + sx];
            if (color != 0) {
                put_px(fb, dst_x + x, dst_y + y, color);
            }
        }
    }
}

static void draw_card_bob(u16* sub_fb, int idx, int offset_y, u16 shadow_col) {
    if (NUM_CARDS <= 0 || idx < 0 || idx >= NUM_CARDS || !CARDS[idx].data) return;

    int w = CARDS[idx].w;
    int h = CARDS[idx].h;
    int cardX = (256 - w) / 2;
    int baseY = (192 - h) / 2 - 4;
    int cardY = baseY + offset_y;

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

    int shadow_rx = (w / 2) - 4 + (offset_y / 2);
    int shadow_ry = 4;
    int shadow_cy = baseY + h + 10;
    draw_shadow_oval(sub_fb, 128, shadow_cy, shadow_rx, shadow_ry, shadow_col);

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            u16 color = CARDS[idx].data[y * w + x];
            if (color != 0) {
                put_px(sub_fb, cardX + x, cardY + y, color);
            }
        }
    }
}

static void draw_title(u16* fb, u16* sub_fb, int title_card, u16 outer, u16 gold, u16 white, u16 shadow_col) {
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
    draw_card_bob(sub_fb, title_card, BOB_OFFSETS[0], shadow_col);
}

static void draw_menu_top(u16* fb, int menu_idx, u16 outer, u16 gold, u16 white) {
    u16 navy     = RGB15(3, 6, 12)   | BIT(15);
    u16 navy_alt = RGB15(4, 7, 14)   | BIT(15);
    u16 box_bg   = RGB15(7, 12, 22)  | BIT(15);
    u16 box_hi   = RGB15(10, 17, 30) | BIT(15);
    u16 shadow   = RGB15(1, 3, 6)    | BIT(15);

    for (int y = 0; y < 192; y++) {
        u16 row_col = (y & 3) == 0 ? navy_alt : navy;
        for (int x = 0; x < 256; x++) {
            fb[y * 256 + x] = row_col;
        }
    }
    draw_border(fb, outer, gold);

    fill_rect(fb, 54, 14, 148, 22, shadow);
    fill_rect(fb, 52, 12, 148, 22, box_bg);
    draw_rect_outline(fb, 52, 12, 148, 22, 1, gold);
    draw_text_centered(fb, "MAIN MENU", 18, 2, gold, outer);

    const char* labels[3] = {
        "START GAME",
        "CARD BINDER",
        "TITLE SCREEN"
    };

    for (int i = 0; i < 3; i++) {
        int bx = 42;
        int by = 48 + i * 38;
        int bw = 172;
        int bh = 28;
        int sel = (i == menu_idx);

        fill_rect(fb, bx + 2, by + 2, bw, bh, shadow);
        fill_rect(fb, bx, by, bw, bh, sel ? box_hi : box_bg);
        for (int x = bx + 1; x < bx + bw - 1; x++) {
            put_px(fb, x, by + 1, sel ? gold : (RGB15(12, 19, 31) | BIT(15)));
        }

        if (sel) {
            draw_rect_outline(fb, bx - 1, by - 1, bw + 2, bh + 2, 2, gold);
            fill_rect(fb, bx + 8,  by + 10, 2, 8, gold);
            fill_rect(fb, bx + 10, by + 11, 2, 6, gold);
            fill_rect(fb, bx + 12, by + 12, 2, 4, gold);
            draw_text_centered(fb, labels[i], by + 9, 2, gold, outer);
        } else {
            draw_rect_outline(fb, bx, by, bw, bh, 1, outer);
            draw_text_centered(fb, labels[i], by + 9, 2, white, outer);
        }
    }

    draw_text_centered(fb, "A SELECT   B BACK", 168, 1, white, outer);
}

static void draw_trainer_id(u16* sub_fb, int day_of_week, int time_of_day, u16 outer, u16 gold, u16 white) {
    u16 navy      = RGB15(3, 6, 12)   | BIT(15);
    u16 border_dk = RGB15(7, 16, 12)  | BIT(15);
    u16 border_md = RGB15(14, 24, 19) | BIT(15);
    u16 body_a    = RGB15(27, 30, 28) | BIT(15);
    u16 body_b    = RGB15(25, 29, 26) | BIT(15);
    u16 line_col  = RGB15(16, 22, 18) | BIT(15);
    u16 circ_a    = RGB15(12, 21, 16) | BIT(15);
    u16 circ_b    = RGB15(9, 17, 13)  | BIT(15);
    u16 slot_bg   = RGB15(18, 22, 20) | BIT(15);
    u16 slot_bar  = RGB15(12, 18, 15) | BIT(15);
    u16 txt_dk    = RGB15(5, 8, 7)    | BIT(15);
    u16 txt_red   = RGB15(24, 5, 5)   | BIT(15);

    fill_screen(sub_fb, navy);
    draw_border(sub_fb, outer, gold);

    fill_rect(sub_fb, 10, 14, 236, 164, border_dk);
    fill_rect(sub_fb, 12, 16, 232, 160, border_md);

    fill_rect(sub_fb, 20, 22, 108, 16, white);
    draw_rect_outline(sub_fb, 20, 22, 108, 16, 1, border_dk);
    draw_text(sub_fb, "TRAINER CARD", 26, 27, 1, txt_dk);
    draw_text(sub_fb, "IDNO KANTO", 162, 27, 1, txt_dk);

    for (int y = 44; y < 138; y++) {
        u16 row_c = (y & 1) ? body_b : body_a;
        for (int x = 16; x < 240; x++) {
            put_px(sub_fb, x, y, row_c);
        }
    }
    draw_rect_outline(sub_fb, 16, 44, 224, 94, 1, border_dk);

    int cx = 198;
    int cy = 91;
    int r  = 34;
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r) {
                put_px(sub_fb, cx + dx, cy + dy, (dy & 2) ? circ_b : circ_a);
            }
        }
    }

    int trainer_total = (int)(sizeof(trainer_data) / sizeof(trainer_data[0]));
    int tx = cx - (TRAINER_W / 2);
    int ty = cy - (TRAINER_H / 2);
    for (int y = 0; y < TRAINER_H; y++) {
        for (int x = 0; x < TRAINER_W; x++) {
            int idx = y * TRAINER_W + x;
            if (idx >= trainer_total) break;
            u16 color = trainer_data[idx];
            if (color != 0) {
                put_px(sub_fb, tx + x, ty + y, color);
            }
        }
    }

    fill_rect(sub_fb, 24, 54, 4, 6, border_dk);
    draw_text(sub_fb, "NAME  PLAYER", 32, 54, 1, txt_dk);
    fill_rect(sub_fb, 24, 63, 128, 1, line_col);

    fill_rect(sub_fb, 24, 74, 4, 6, border_dk);
    draw_text(sub_fb, "MONEY", 32, 74, 1, txt_dk);
    draw_text(sub_fb, "NONE",  112, 74, 1, txt_dk);
    fill_rect(sub_fb, 24, 83, 128, 1, line_col);

    fill_rect(sub_fb, 24, 94, 4, 6, border_dk);
    draw_text(sub_fb, "CARDS", 32, 94, 1, txt_dk);
    draw_text(sub_fb, "BINDER", 104, 94, 1, txt_dk);
    fill_rect(sub_fb, 24, 103, 128, 1, line_col);

    fill_rect(sub_fb, 24, 114, 4, 6, border_dk);
    draw_text(sub_fb, "TIME", 32, 114, 1, txt_dk);
    draw_text(sub_fb, DAY_NAMES[day_of_week], 68, 114, 1, txt_red);
    draw_text(sub_fb, TIME_NAMES[time_of_day], 96, 114, 1, txt_dk);
    fill_rect(sub_fb, 24, 123, 128, 1, line_col);

    draw_text(sub_fb, "BADGES", 24, 141, 1, white);
    fill_rect(sub_fb, 20, 149, 216, 20, slot_bar);
    for (int i = 0; i < 5; i++) {
        int sx = 34 + i * 38;
        int sy = 152;
        fill_rect(sub_fb, sx, sy, 24, 14, slot_bg);
        draw_rect_outline(sub_fb, sx, sy, 24, 14, 1, border_dk);
    }
}
static void draw_binder_preview(u16* fb, int cursor, u16 outer, u16 gold, u16 white) {
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = bg_data[i];
    }
    draw_border(fb, outer, gold);
    draw_text_centered(fb, "CARD BINDER", 10, 2, white, outer);

    if (NUM_CARDS > 0 && cursor >= 0 && cursor < NUM_CARDS) {
        int w = CARDS[cursor].w;
        int h = CARDS[cursor].h;
        int cardX = (256 - w) / 2;
        int cardY = 30;
        draw_rect_outline(fb, cardX - 2, cardY - 2, w + 4, h + 4, 2, outer);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                u16 color = CARDS[cursor].data[y * w + x];
                if (color != 0) {
                    put_px(fb, cardX + x, cardY + y, color);
                }
            }
        }
    }

    draw_text_centered(fb, "A SET TITLE   B BACK", 170, 1, white, outer);
}

static void draw_binder_grid(u16* sub_fb, int cursor, u16 outer, u16 gold, u16 white) {
    u16 navy     = RGB15(3, 6, 12)  | BIT(15);
    u16 slot_bg  = RGB15(6, 10, 18) | BIT(15);
    u16 slot_dim = RGB15(4, 7, 13)  | BIT(15);

    fill_screen(sub_fb, navy);
    draw_border(sub_fb, outer, gold);
    draw_text_centered(sub_fb, "SELECT CARD", 10, 1, white, outer);

    int page = cursor / 6;
    int start_idx = page * 6;

    int thumb_w = 50;
    int thumb_h = 70;
    int gap_x = 18;
    int gap_y = 14;
    int grid_x0 = (256 - (3 * thumb_w + 2 * gap_x)) / 2;
    int grid_y0 = 26;

    for (int slot = 0; slot < 6; slot++) {
        int col = slot % 3;
        int row = slot / 3;
        int sx = grid_x0 + col * (thumb_w + gap_x);
        int sy = grid_y0 + row * (thumb_h + gap_y);
        int card_idx = start_idx + slot;

        if (card_idx < NUM_CARDS) {
            fill_rect(sub_fb, sx, sy, thumb_w, thumb_h, slot_bg);
            draw_card_scaled(sub_fb, card_idx, sx + 2, sy + 2, thumb_w - 4, thumb_h - 4);
            if (card_idx == cursor) {
                draw_rect_outline(sub_fb, sx - 2, sy - 2, thumb_w + 4, thumb_h + 4, 2, gold);
            } else {
                draw_rect_outline(sub_fb, sx, sy, thumb_w, thumb_h, 1, outer);
            }
        } else {
            fill_rect(sub_fb, sx, sy, thumb_w, thumb_h, slot_dim);
            draw_rect_outline(sub_fb, sx, sy, thumb_w, thumb_h, 1, outer);
        }
    }
}
static void draw_pause_menu(u16* fb, int pause_idx, u16 outer, u16 gold, u16 white) {
    u16 box_bg = RGB15(7, 12, 22)  | BIT(15);
    u16 box_hi = RGB15(10, 17, 30) | BIT(15);
    u16 shadow = RGB15(1, 3, 6)    | BIT(15);

    int bx = 152;
    int by = 18;
    int bw = 96;
    int bh = 126;

    fill_rect(fb, bx + 2, by + 2, bw, bh, shadow);
    fill_rect(fb, bx, by, bw, bh, box_bg);
    draw_rect_outline(fb, bx, by, bw, bh, 2, gold);

    const char* items[4] = {
        "RESUME",
        "TIME PASS",
        "BINDER",
        "TITLE"
    };

    for (int i = 0; i < 4; i++) {
        int ix = bx + 6;
        int iy = by + 10 + i * 27;
        int iw = bw - 12;
        int ih = 22;
        int sel = (i == pause_idx);

        fill_rect(fb, ix, iy, iw, ih, sel ? box_hi : box_bg);
        if (sel) {
            draw_rect_outline(fb, ix, iy, iw, ih, 1, gold);
            fill_rect(fb, ix + 4, iy + 7, 2, 8, gold);
            fill_rect(fb, ix + 6, iy + 8, 2, 6, gold);
            fill_rect(fb, ix + 8, iy + 9, 2, 4, gold);
            draw_text(fb, items[i], ix + 14, iy + 8, 1, gold);
        } else {
            draw_text(fb, items[i], ix + 14, iy + 8, 1, white);
        }
    }
}

#define EXIT_X 78
#define EXIT_Y 80
#define EXIT_W 100
#define EXIT_H 32

// Inside the shop: blank top screen, EXIT button on the touch screen
static void draw_shop_screens(u16* fb, u16* sub_fb, u16 outer, u16 gold, u16 white) {
    u16 black  = RGB15(0, 0, 0)   | BIT(15);
    u16 box_bg = RGB15(7, 12, 22) | BIT(15);

    fill_screen(fb, black);
    fill_screen(sub_fb, black);
    fill_rect(sub_fb, EXIT_X, EXIT_Y, EXIT_W, EXIT_H, box_bg);
    draw_rect_outline(sub_fb, EXIT_X, EXIT_Y, EXIT_W, EXIT_H, 2, gold);
    draw_text_centered(sub_fb, "EXIT", EXIT_Y + 11, 2, white, outer);
}

// Fade both screens: level 0 = normal, 16 = fully black
static void set_fade(int level) {
    setBrightness(3, -level);
}

// Advance the walk animation and move 1px (used by the door cutscenes)
static void script_step(Player* p, int dir) {
    p->dir = dir;
    p->moving = 1;
    p->running = 0;
    p->y += (dir == 1) ? -1 : 1;
    p->step_px++;
    if (p->step_px >= 16) {
        p->step_px = 0;
        p->step_parity ^= 1;
    }
}

typedef enum {
    STATE_TITLE = 0,
    STATE_MENU,
    STATE_BINDER,
    STATE_OVERWORLD,
    STATE_PAUSE,
    STATE_ENTERING,
    STATE_SHOP,
    STATE_LEAVING_SHOP,
    STATE_EXITING
} GameState;

int main(void) {
    // Main (top) screen: 256x192 16-bit bitmap
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bg_main = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16* fb = bgGetGfxPtr(bg_main);

    // Sub (bottom) screen: 256x192 16-bit bitmap
    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg_sub = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16* sub_fb = bgGetGfxPtr(bg_sub);

    u16 outer      = RGB15(1, 2, 4)    | BIT(15);
    u16 gold       = RGB15(31, 25, 6)  | BIT(15);
    u16 white      = RGB15(31, 31, 31) | BIT(15);
    u16 shadow_col = RGB15(4, 7, 12)   | BIT(15);

    int title_card   = 0;
    int binder_idx   = 0;
    int menu_idx     = 0;
    int pause_idx    = 0;
    int day_of_week  = 0;
    int time_of_day  = 0;
    int actions_left = 3;
    int bob_tick     = 0;
    int frame_tick   = 0;
    int door_open    = 0;
    int enter_timer  = 0;
    GameState binder_return_state = STATE_MENU;

    world_init();

    Player player;
    player_init(&player, SHOP_DOOR_TX * TILE_SIZE, (SHOP_DOOR_TY + 1) * TILE_SIZE);

    int cam_x = 0;
    int cam_y = 0;

    GameState state = STATE_TITLE;
    draw_title(top_buf, sub_fb, title_card, outer, gold, white, shadow_col);
    present_top(fb);

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        u32 down = keysDown();
        u32 held = keysHeld();
        frame_tick++;

        if (state == STATE_TITLE) {
            if ((frame_tick & 3) == 0) {
                bob_tick = (bob_tick + 1) & 15;
                draw_card_bob(sub_fb, title_card, BOB_OFFSETS[bob_tick], shadow_col);
            }
            if ((down & KEY_START) || (down & KEY_A)) {
                state = STATE_MENU;
                menu_idx = 0;
                draw_menu_top(top_buf, menu_idx, outer, gold, white);
                present_top(fb);
                draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
            }
        }
        else if (state == STATE_MENU) {
            int dirty = 0;
            if (down & KEY_UP)   { menu_idx = (menu_idx + 2) % 3; dirty = 1; }
            if (down & KEY_DOWN) { menu_idx = (menu_idx + 1) % 3; dirty = 1; }

            if (dirty) {
                draw_menu_top(top_buf, menu_idx, outer, gold, white);
                present_top(fb);
            }

            if (down & KEY_B) {
                state = STATE_TITLE;
                draw_title(top_buf, sub_fb, title_card, outer, gold, white, shadow_col);
                present_top(fb);
            } else if ((down & KEY_A) || (down & KEY_START)) {
                if (menu_idx == 0) {
                    state = STATE_OVERWORLD;
                    draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
                } else if (menu_idx == 1) {
                    binder_return_state = STATE_MENU;
                    state = STATE_BINDER;
                    draw_binder_preview(top_buf, binder_idx, outer, gold, white);
                    present_top(fb);
                    draw_binder_grid(sub_fb, binder_idx, outer, gold, white);
                } else {
                    state = STATE_TITLE;
                    draw_title(top_buf, sub_fb, title_card, outer, gold, white, shadow_col);
                    present_top(fb);
                }
            }
        }
        else if (state == STATE_BINDER) {
            int dirty = 0;
            if (NUM_CARDS > 0) {
                if (down & KEY_LEFT)  { binder_idx = (binder_idx + NUM_CARDS - 1) % NUM_CARDS; dirty = 1; }
                if (down & KEY_RIGHT) { binder_idx = (binder_idx + 1) % NUM_CARDS; dirty = 1; }
                if (down & KEY_UP)    { binder_idx = (binder_idx + NUM_CARDS - 3) % NUM_CARDS; dirty = 1; }
                if (down & KEY_DOWN)  { binder_idx = (binder_idx + 3) % NUM_CARDS; dirty = 1; }
            }
            if (dirty) {
                draw_binder_preview(top_buf, binder_idx, outer, gold, white);
                present_top(fb);
                draw_binder_grid(sub_fb, binder_idx, outer, gold, white);
            }
            if (down & KEY_A) {
                title_card = binder_idx;
            }
            if (down & KEY_B) {
                state = binder_return_state;
                if (state == STATE_MENU) {
                    draw_menu_top(top_buf, menu_idx, outer, gold, white);
                    present_top(fb);
                }
                draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
            }
        }
        else if (state == STATE_OVERWORLD) {
            if (down & KEY_START) {
                state = STATE_PAUSE;
                pause_idx = 0;
            } else {
                // Trigger door BEFORE player_update() steps upward into the shop wall
                // Works from the mat, or from the tile just below it (like FireRed)
                if ((held & KEY_UP) && !player.moving &&
                    (world_is_door(player.x, player.y) ||
                     world_is_door(player.x, player.y - TILE_SIZE))) {
                    player.dir = 1;
                    state = STATE_ENTERING;
                    door_open = 0;
                    enter_timer = 0;
                } else {
                    player_update(&player, held, WORLD_W, WORLD_H);
                    player_get_camera(&player, WORLD_W, WORLD_H, &cam_x, &cam_y);
                }
            }

            world_draw_ground(top_buf, cam_x, cam_y, frame_tick);
            world_draw_props(top_buf, cam_x, cam_y, door_open);
            player_draw(top_buf, &player, cam_x, cam_y);
            world_draw_front(top_buf, player.x, player.y, cam_x, cam_y, frame_tick);
            draw_p5_hud(top_buf, day_of_week, time_of_day, actions_left);

            if (state == STATE_PAUSE) {
                draw_pause_menu(top_buf, pause_idx, outer, gold, white);
            }
            present_top(fb);
        }
        else if (state == STATE_ENTERING) {
            // Door opens, player walks in, door shuts, screen fades to black
            const int inside_y = SHOP_DOOR_TY * TILE_SIZE - 8;
            int visible = 1;
            enter_timer++;

            if (enter_timer <= 24) {
                door_open = enter_timer / 3;
            } else if (player.y > inside_y) {
                script_step(&player, 1);
                player_get_camera(&player, WORLD_W, WORLD_H, &cam_x, &cam_y);
                enter_timer = 24;
            } else {
                visible = 0;
                player.moving = 0;
                // enter_timer 25.. : door closes, then fade
                door_open = 8 - (enter_timer - 24) / 3;
                if (door_open < 0) door_open = 0;
                if (enter_timer > 48) set_fade(enter_timer - 48);
                if (enter_timer >= 64) {
                    state = STATE_SHOP;
                    enter_timer = 0;
                    draw_shop_screens(top_buf, sub_fb, outer, gold, white);
                    present_top(fb);
                    continue;
                }
            }

            world_draw_ground(top_buf, cam_x, cam_y, frame_tick);
            world_draw_props(top_buf, cam_x, cam_y, door_open);
            if (visible) {
                player_draw(top_buf, &player, cam_x, cam_y);
                world_draw_overhang(top_buf, cam_x, cam_y);
            }
            draw_p5_hud(top_buf, day_of_week, time_of_day, actions_left);
            present_top(fb);
        }
        else if (state == STATE_SHOP) {
            // Fade the blank shop screen in before accepting input
            if (enter_timer < 16) {
                enter_timer++;
                set_fade(16 - enter_timer);
                continue;
            }

            int tapped = 0;
            if (down & KEY_TOUCH) {
                touchPosition t;
                touchRead(&t);
                tapped = t.px >= EXIT_X && t.px < EXIT_X + EXIT_W &&
                         t.py >= EXIT_Y && t.py < EXIT_Y + EXIT_H;
            }
            if (tapped || (down & (KEY_A | KEY_B))) {
                state = STATE_LEAVING_SHOP;
                enter_timer = 0;
            }
        }
        else if (state == STATE_LEAVING_SHOP) {
            enter_timer++;
            set_fade(enter_timer);
            if (enter_timer >= 16) {
                // Swap back to the overworld while the screen is black
                player_init(&player, SHOP_DOOR_TX * TILE_SIZE, SHOP_DOOR_TY * TILE_SIZE);
                player.y -= 8;
                player_get_camera(&player, WORLD_W, WORLD_H, &cam_x, &cam_y);
                draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
                world_draw_ground(top_buf, cam_x, cam_y, frame_tick);
                world_draw_props(top_buf, cam_x, cam_y, 0);
                draw_p5_hud(top_buf, day_of_week, time_of_day, actions_left);
                present_top(fb);
                state = STATE_EXITING;
                enter_timer = 0;
            }
        }
        else if (state == STATE_EXITING) {
            // Fade in, door opens, player walks out, door shuts
            const int outside_y = (SHOP_DOOR_TY + 1) * TILE_SIZE;
            int visible = 0;
            enter_timer++;

            if (enter_timer <= 16) {
                set_fade(16 - enter_timer);
                door_open = 0;
            } else if (enter_timer <= 40) {
                door_open = (enter_timer - 16) / 3;
            } else if (player.y < outside_y) {
                visible = 1;
                door_open = 8;
                script_step(&player, 0);
                player_get_camera(&player, WORLD_W, WORLD_H, &cam_x, &cam_y);
                enter_timer = 40;
            } else {
                visible = 1;
                player.moving = 0;
                door_open = 8 - (enter_timer - 40) / 3;
                if (door_open <= 0) {
                    door_open = 0;
                    player.step_px = 0;
                    state = STATE_OVERWORLD;
                }
            }

            world_draw_ground(top_buf, cam_x, cam_y, frame_tick);
            world_draw_props(top_buf, cam_x, cam_y, door_open);
            if (visible) {
                player_draw(top_buf, &player, cam_x, cam_y);
                world_draw_overhang(top_buf, cam_x, cam_y);
            }
            draw_p5_hud(top_buf, day_of_week, time_of_day, actions_left);
            present_top(fb);
        }
        else if (state == STATE_PAUSE) {
            if (down & KEY_UP)   pause_idx = (pause_idx + 3) % 4;
            if (down & KEY_DOWN) pause_idx = (pause_idx + 1) % 4;

            if ((down & KEY_B) || (down & KEY_START)) {
                state = STATE_OVERWORLD;
            } else if (down & KEY_A) {
                if (pause_idx == 0) {
                    state = STATE_OVERWORLD;
                } else if (pause_idx == 1) {
                    advance_time(&day_of_week, &time_of_day, &actions_left);
                    draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
                    state = STATE_OVERWORLD;
                } else if (pause_idx == 2) {
                    binder_return_state = STATE_OVERWORLD;
                    state = STATE_BINDER;
                    draw_binder_preview(top_buf, binder_idx, outer, gold, white);
                    present_top(fb);
                    draw_binder_grid(sub_fb, binder_idx, outer, gold, white);
                    continue;
                } else {
                    state = STATE_TITLE;
                    draw_title(top_buf, sub_fb, title_card, outer, gold, white, shadow_col);
                    present_top(fb);
                    continue;
                }
            }

            world_draw_ground(top_buf, cam_x, cam_y, frame_tick);
            world_draw_props(top_buf, cam_x, cam_y, 0);
            player_draw(top_buf, &player, cam_x, cam_y);
            world_draw_front(top_buf, player.x, player.y, cam_x, cam_y, frame_tick);
            draw_p5_hud(top_buf, day_of_week, time_of_day, actions_left);
            draw_pause_menu(top_buf, pause_idx, outer, gold, white);
            present_top(fb);
        }
    }

    return 0;
}
