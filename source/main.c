#include <nds.h>
#include "bg.h"
#include "sub_bg.h"
#include "logo.h"
#include "cards.h"
#include "trainer.h"
#include "player.h"
#include "tree.h"
#include "shop.h"

#define WORLD_W 1024
#define WORLD_H 768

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

static inline u16 get_world_pixel(int wx, int wy, int time_of_day) {
    u16 grass_a, grass_b, grass_c, path_a, path_b;
    if (time_of_day == 0) {
        grass_a = RGB15(10, 22, 10) | BIT(15);
        grass_b = RGB15(12, 24, 11) | BIT(15);
        grass_c = RGB15(8, 19, 8)   | BIT(15);
        path_a  = RGB15(24, 21, 14) | BIT(15);
        path_b  = RGB15(22, 19, 12) | BIT(15);
    } else if (time_of_day == 1) {
        grass_a = RGB15(14, 23, 9)  | BIT(15);
        grass_b = RGB15(16, 25, 10) | BIT(15);
        grass_c = RGB15(11, 20, 7)  | BIT(15);
        path_a  = RGB15(26, 22, 14) | BIT(15);
        path_b  = RGB15(23, 19, 11) | BIT(15);
    } else {
        grass_a = RGB15(3, 8, 9)    | BIT(15);
        grass_b = RGB15(4, 10, 11)  | BIT(15);
        grass_c = RGB15(2, 6, 7)    | BIT(15);
        path_a  = RGB15(10, 10, 11) | BIT(15);
        path_b  = RGB15(8, 8, 9)    | BIT(15);
    }

    if ((wy >= 360 && wy < 408) || (wx >= 488 && wx < 536)) {
        return (((wx >> 3) + (wy >> 3)) & 1) ? path_a : path_b;
    }

    int tx = wx & 15;
    int ty = wy & 15;
    if ((tx == 3 && ty == 5) || (tx == 11 && ty == 12)) return grass_c;
    if (((wx >> 4) + (wy >> 4)) & 1) return grass_b;
    return grass_a;
}

static void draw_player(u16* fb, int px, int py, int dir, int step_frame) {
    if (dir < 0 || dir >= PLAYER_DIRS) dir = 0;
    if (step_frame < 0 || step_frame >= PLAYER_FRAMES) step_frame = 0;
    const u16* sprite = PLAYER_SPRITES[dir][step_frame];
    for (int y = 0; y < PLAYER_H; y++) {
        for (int x = 0; x < PLAYER_W; x++) {
            u16 color = sprite[y * PLAYER_W + x];
            if (color != 0) {
                put_px(fb, px + x, py + y, color);
            }
        }
    }
}

static void draw_tree_sprite(u16* fb, int sx, int sy) {
    if (sx <= -TREE_W || sx >= 256 || sy <= -TREE_H || sy >= 192) return;
    for (int y = 0; y < TREE_H; y++) {
        int dy = sy + y;
        if (dy < 0 || dy >= 192) continue;
        for (int x = 0; x < TREE_W; x++) {
            int dx = sx + x;
            if (dx < 0 || dx >= 256) continue;
            u16 color = tree_data[y * TREE_W + x];
            if (color != 0) {
                fb[dy * 256 + dx] = color;
            }
        }
    }
}

static void draw_shop_sprite(u16* fb, int sx, int sy) {
    if (sx <= -SHOP_W || sx >= 256 || sy <= -SHOP_H || sy >= 192) return;
    for (int y = 0; y < SHOP_H; y++) {
        int dy = sy + y;
        if (dy < 0 || dy >= 192) continue;
        for (int x = 0; x < SHOP_W; x++) {
            int dx = sx + x;
            if (dx < 0 || dx >= 256) continue;
            u16 color = shop_data[y * SHOP_W + x];
            if (color != 0) {
                fb[dy * 256 + dx] = color;
            }
        }
    }
}

static void draw_pause_menu(u16* fb, int pause_idx, u16 outer, u16 gold, u16 white) {
    u16 box_bg = RGB15(7, 12, 22)  | BIT(15);
    u16 box_hi = RGB15(10, 17, 30) | BIT(15);
    u16 shadow = RGB15(1, 3, 6)    | BIT(15);

    int mx = 68;
    int my = 52;
    int mw = 120;
    int mh = 86;

    fill_rect(fb, mx + 2, my + 2, mw, mh, shadow);
    fill_rect(fb, mx, my, mw, mh, box_bg);
    draw_rect_outline(fb, mx, my, mw, mh, 2, gold);

    draw_text_centered(fb, "PAUSED", my + 8, 1, gold, outer);

    const char* opts[2] = { "RESUME", "TITLE SCREEN" };
    for (int i = 0; i < 2; i++) {
        int bx = mx + 10;
        int by = my + 24 + i * 26;
        int bw = mw - 20;
        int bh = 20;
        int sel = (i == pause_idx);

        fill_rect(fb, bx, by, bw, bh, sel ? box_hi : box_bg);
        draw_rect_outline(fb, bx, by, bw, bh, 1, sel ? gold : outer);
        draw_text_centered(fb, opts[i], by + 7, 1, sel ? gold : white, outer);
    }
}

static void draw_world_view(u16* fb, int cam_x, int cam_y, int px, int py, int dir, int step_frame, int time_of_day, int day_of_week, int actions_left, u16 outer, u16 gold) {
    for (int y = 0; y < 192; y++) {
        int wy = cam_y + y;
        for (int x = 0; x < 256; x++) {
            fb[y * 256 + x] = get_world_pixel(cam_x + x, wy, time_of_day);
        }
    }

    for (int x = 0; x < WORLD_W; x += TREE_W - 4) {
        draw_tree_sprite(fb, x - cam_x, 0 - cam_y);
        draw_tree_sprite(fb, x - cam_x, WORLD_H - TREE_H - cam_y);
    }
    for (int y = TREE_H - 12; y < WORLD_H - TREE_H; y += TREE_H - 12) {
        draw_tree_sprite(fb, 0 - cam_x, y - cam_y);
        draw_tree_sprite(fb, WORLD_W - TREE_W - cam_x, y - cam_y);
    }

    int shop_x = 380;
    int shop_y = 268;
    draw_shop_sprite(fb, shop_x - cam_x, shop_y - cam_y);

    draw_player(fb, px - cam_x, py - cam_y, dir, step_frame);
    draw_border(fb, outer, gold);
    draw_p5_hud(fb, day_of_week, time_of_day, actions_left);
}

static void draw_world_ui(u16* sub_fb, int day_of_week, u16 outer, u16 gold, u16 white) {
    u16 navy = RGB15(3, 6, 12) | BIT(15);
    fill_screen(sub_fb, navy);
    draw_border(sub_fb, outer, gold);
    draw_text_centered(sub_fb, (day_of_week == 5) ? "TOURNAMENT DAY" : "TOWN TEST", 24, 2, gold, outer);
    draw_text_centered(sub_fb, "DPAD TO WALK", 66, 1, white, outer);
    draw_text_centered(sub_fb, "HOLD B TO RUN", 84, 1, white, outer);
    draw_text_centered(sub_fb, "A USE ACTION PIP", 102, 1, white, outer);
    draw_text_centered(sub_fb, "X NAP SKIP TIME", 120, 1, white, outer);
    draw_text_centered(sub_fb, "START FOR MENU", 148, 1, gold, outer);
}
int main(void) {
    irqEnable(IRQ_VBLANK);
    powerOn(POWER_ALL_2D);
    lcdMainOnTop();

    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);
    u16* fb = VRAM_A;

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

    int state = 0;
    int title_card = 0;
    int menu_idx = 0;
    int cursor = 0;

    int blink_tick = 0;
    int last_show = 1;
    int bob_tick = 0;
    int bob_idx = 0;

    int px = (WORLD_W / 2) - (PLAYER_W / 2);
    int py = (WORLD_H / 2) - (PLAYER_H / 2);
    int dir = 0;
    int step_tick = 0;
    int step_frame = 0;
    int day_of_week = 0;
    int time_of_day = 0;
    int actions_left = 3;
    int pause_open = 0;
    int pause_idx = 0;

    draw_title(fb, sub_fb, title_card, outer, gold, white, shadow_col);

    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        u32 down = keysDown();
        u32 held = keysHeld();

        if (state == 0) {
            if (down != 0) {
                state = 1;
                menu_idx = 0;
                draw_menu_top(fb, menu_idx, outer, gold, white);
                draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
                continue;
            }

            bob_tick++;
            if (bob_tick >= 4) {
                bob_tick = 0;
                bob_idx = (bob_idx + 1) & 15;
                draw_card_bob(sub_fb, title_card, BOB_OFFSETS[bob_idx], shadow_col);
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
        } else if (state == 1) {
            int moved = 0;
            if (down & KEY_DOWN) {
                menu_idx = (menu_idx + 1) % 3;
                moved = 1;
            } else if (down & KEY_UP) {
                menu_idx = (menu_idx + 2) % 3;
                moved = 1;
            }

            if (moved) {
                draw_menu_top(fb, menu_idx, outer, gold, white);
            } else if (down & KEY_A) {
                if (menu_idx == 0) {
                    state = 3;
                    pause_open = 0;
                    pause_idx = 0;
                    px = (WORLD_W / 2) - (PLAYER_W / 2);
                    py = (WORLD_H / 2) - (PLAYER_H / 2);
                    dir = 0;
                    step_tick = 0;
                    step_frame = 0;
                    int cam_x = px + (PLAYER_W / 2) - 128;
                    int cam_y = py + (PLAYER_H / 2) - 96;
                    if (cam_x < 0) cam_x = 0;
                    if (cam_y < 0) cam_y = 0;
                    if (cam_x > WORLD_W - 256) cam_x = WORLD_W - 256;
                    if (cam_y > WORLD_H - 192) cam_y = WORLD_H - 192;
                    draw_world_view(top_buf, cam_x, cam_y, px, py, dir, step_frame, time_of_day, day_of_week, actions_left, outer, gold);
                    swiWaitForVBlank();
                    present_top(fb);
                    draw_world_ui(sub_fb, day_of_week, outer, gold, white);
                } else if (menu_idx == 1) {
                    state = 2;
                    cursor = title_card;
                    draw_binder_preview(fb, cursor, outer, gold, white);
                    draw_binder_grid(sub_fb, cursor, outer, gold, white);
                } else {
                    state = 0;
                    blink_tick = 0;
                    last_show = 1;
                    bob_tick = 0;
                    bob_idx = 0;
                    draw_title(fb, sub_fb, title_card, outer, gold, white, shadow_col);
                }
            } else if (down & KEY_B) {
                state = 0;
                blink_tick = 0;
                last_show = 1;
                bob_tick = 0;
                bob_idx = 0;
                draw_title(fb, sub_fb, title_card, outer, gold, white, shadow_col);
            }
        } else if (state == 2) {
            int moved = 0;
            if (NUM_CARDS > 0) {
                if (down & KEY_RIGHT) {
                    cursor = (cursor + 1) % NUM_CARDS;
                    moved = 1;
                } else if (down & KEY_LEFT) {
                    cursor = (cursor - 1 + NUM_CARDS) % NUM_CARDS;
                    moved = 1;
                } else if (down & KEY_DOWN) {
                    if (cursor + 3 < NUM_CARDS) {
                        cursor += 3;
                        moved = 1;
                    }
                } else if (down & KEY_UP) {
                    if (cursor - 3 >= 0) {
                        cursor -= 3;
                        moved = 1;
                    }
                }
            }

            if (moved) {
                draw_binder_preview(fb, cursor, outer, gold, white);
                draw_binder_grid(sub_fb, cursor, outer, gold, white);
            } else if (down & KEY_A) {
                title_card = cursor;
                state = 1;
                draw_menu_top(fb, menu_idx, outer, gold, white);
                draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
            } else if (down & KEY_B) {
                state = 1;
                draw_menu_top(fb, menu_idx, outer, gold, white);
                draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
            }
        } else if (state == 3) {
            int cam_x = px + (PLAYER_W / 2) - 128;
            int cam_y = py + (PLAYER_H / 2) - 96;
            if (cam_x < 0) cam_x = 0;
            if (cam_y < 0) cam_y = 0;
            if (cam_x > WORLD_W - 256) cam_x = WORLD_W - 256;
            if (cam_y > WORLD_H - 192) cam_y = WORLD_H - 192;

            if (pause_open) {
                int redraw_pause = 0;
                if (down & KEY_UP || down & KEY_DOWN) {
                    pause_idx = (pause_idx + 1) & 1;
                    redraw_pause = 1;
                } else if (down & KEY_START || down & KEY_B) {
                    pause_open = 0;
                    draw_world_view(top_buf, cam_x, cam_y, px, py, dir, step_frame, time_of_day, day_of_week, actions_left, outer, gold);
                    swiWaitForVBlank();
                    present_top(fb);
                } else if (down & KEY_A) {
                    pause_open = 0;
                    if (pause_idx == 0) {
                        draw_world_view(top_buf, cam_x, cam_y, px, py, dir, step_frame, time_of_day, day_of_week, actions_left, outer, gold);
                        swiWaitForVBlank();
                        present_top(fb);
                    } else {
                        state = 0;
                        blink_tick = 0;
                        last_show = 1;
                        bob_tick = 0;
                        bob_idx = 0;
                        draw_title(fb, sub_fb, title_card, outer, gold, white, shadow_col);
                    }
                }

                if (redraw_pause) {
                    draw_world_view(top_buf, cam_x, cam_y, px, py, dir, step_frame, time_of_day, day_of_week, actions_left, outer, gold);
                    draw_pause_menu(top_buf, pause_idx, outer, gold, white);
                    swiWaitForVBlank();
                    present_top(fb);
                }
                continue;
            }

            if (down & KEY_START) {
                pause_open = 1;
                pause_idx = 0;
                draw_world_view(top_buf, cam_x, cam_y, px, py, dir, step_frame, time_of_day, day_of_week, actions_left, outer, gold);
                draw_pause_menu(top_buf, pause_idx, outer, gold, white);
                swiWaitForVBlank();
                present_top(fb);
                continue;
            }

            int need_redraw = 0;

            if (down & KEY_A) {
                actions_left--;
                if (actions_left <= 0) {
                    advance_time(&day_of_week, &time_of_day, &actions_left);
                    draw_world_ui(sub_fb, day_of_week, outer, gold, white);
                }
                need_redraw = 1;
            }

            if (down & KEY_X) {
                advance_time(&day_of_week, &time_of_day, &actions_left);
                draw_world_ui(sub_fb, day_of_week, outer, gold, white);
                need_redraw = 1;
            }

            int speed = (held & KEY_B) ? 4 : 2;
            int step_limit = (held & KEY_B) ? 5 : 8;
            int dx = 0;
            int dy = 0;

            if (held & KEY_LEFT)       { dx = -speed; dir = 2; }
            else if (held & KEY_RIGHT) { dx =  speed; dir = 3; }
            else if (held & KEY_UP)    { dy = -speed; dir = 1; }
            else if (held & KEY_DOWN)  { dy =  speed; dir = 0; }

            if (dx != 0 || dy != 0) {
                px += dx;
                py += dy;

                if (px < TREE_W - 4) px = TREE_W - 4;
                if (px > WORLD_W - TREE_W + 4 - PLAYER_W) px = WORLD_W - TREE_W + 4 - PLAYER_W;
                if (py < TREE_H - 10) py = TREE_H - 10;
                if (py > WORLD_H - TREE_H + 6 - PLAYER_H) py = WORLD_H - TREE_H + 6 - PLAYER_H;

                int s_left = 380;
                int s_top = 268 + 18;
                int s_right = 380 + SHOP_W;
                int s_bottom = 268 + SHOP_H - 8;

                if (px + PLAYER_W > s_left && px < s_right && py + PLAYER_H > s_top && py < s_bottom) {
                    if (dir == 0) py = s_top - PLAYER_H;
                    else if (dir == 1) py = s_bottom;
                    else if (dir == 2) px = s_right;
                    else if (dir == 3) px = s_left - PLAYER_W;
                }

                step_tick++;
                if (step_tick >= step_limit) {
                    step_tick = 0;
                    step_frame = (step_frame == 1) ? 2 : 1;
                }
                need_redraw = 1;
            } else if (step_frame != 0) {
                step_frame = 0;
                step_tick = 0;
                need_redraw = 1;
            }

            if (need_redraw) {
                cam_x = px + (PLAYER_W / 2) - 128;
                cam_y = py + (PLAYER_H / 2) - 96;
                if (cam_x < 0) cam_x = 0;
                if (cam_y < 0) cam_y = 0;
                if (cam_x > WORLD_W - 256) cam_x = WORLD_W - 256;
                if (cam_y > WORLD_H - 192) cam_y = WORLD_H - 192;
                draw_world_view(top_buf, cam_x, cam_y, px, py, dir, step_frame, time_of_day, day_of_week, actions_left, outer, gold);
                swiWaitForVBlank();
                present_top(fb);
            }
        }
    }

    return 0;
}
