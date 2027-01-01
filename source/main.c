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

// Top screen only: stops bottom screen from flashing on Up/Down!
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

// Bottom screen only: Unbound-style portrait + Trainer ID Card
static void draw_trainer_id(u16* sub_fb, int day_of_week, int time_of_day, u16 outer, u16 gold, u16 white) {
    u16 navy     = RGB15(3, 6, 12)   | BIT(15);
    u16 shadow   = RGB15(1, 3, 6)    | BIT(15);
    u16 card_bg  = RGB15(25, 25, 27) | BIT(15);
    u16 card_ln  = RGB15(22, 22, 25) | BIT(15);
    u16 header_r = RGB15(25, 5, 5)   | BIT(15);
    u16 dark_r   = RGB15(16, 3, 3)   | BIT(15);
    u16 dark_txt = RGB15(4, 5, 8)    | BIT(15);
    u16 port_top = RGB15(10, 18, 28) | BIT(15);
    u16 port_bot = RGB15(6, 12, 20)  | BIT(15);

    fill_screen(sub_fb, navy);
    draw_border(sub_fb, outer, gold);

    fill_rect(sub_fb, 18, 22, 224, 152, shadow);
    fill_rect(sub_fb, 16, 20, 224, 152, card_bg);
    for (int y = 50; y < 140; y += 18) {
        for (int x = 24; x < 160; x++) {
            put_px(sub_fb, x, y, card_ln);
        }
    }
    draw_rect_outline(sub_fb, 16, 20, 224, 152, 2, gold);

    fill_rect(sub_fb, 18, 22, 220, 20, header_r);
    fill_rect(sub_fb, 18, 42, 220, 4,  dark_r);
    draw_text(sub_fb, "TRAINER ID", 28, 28, 2, white);

    draw_text(sub_fb, "NAME  PLAYER", 28, 56, 1, dark_txt);
    draw_text(sub_fb, "TOWN  KANTO",  28, 74, 1, dark_txt);
    draw_text(sub_fb, "DAY",          28, 92, 1, dark_txt);
    draw_text(sub_fb, DAY_NAMES[day_of_week], 60, 92, 1, header_r);
    draw_text(sub_fb, TIME_NAMES[time_of_day], 88, 92, 1, dark_txt);
    draw_text(sub_fb, "SAT WINS  O",  28, 110, 1, dark_txt);
    draw_text(sub_fb, "TROPHIES  O",  28, 128, 1, dark_txt);

    // Portrait frame
    fill_rect(sub_fb, 166, 56, 62, 37, port_top);
    fill_rect(sub_fb, 166, 93, 62, 37, port_bot);
    draw_rect_outline(sub_fb, 166, 56, 62, 74, 2, outer);
    draw_rect_outline(sub_fb, 168, 58, 58, 70, 1, white);

    // Unbound-inspired trainer bust portrait (cap, spiky hair, shaded face, dark hoodie)
    int px = 175;
    int py = 62;
    u16 cap_r   = RGB15(26, 4, 5)   | BIT(15);
    u16 cap_dk  = RGB15(16, 2, 3)   | BIT(15);
    u16 hair    = RGB15(4, 3, 5)    | BIT(15);
    u16 hair_hi = RGB15(8, 7, 11)   | BIT(15);
    u16 skin    = RGB15(30, 22, 17) | BIT(15);
    u16 skin_sh = RGB15(25, 17, 13) | BIT(15);
    u16 eye_c   = RGB15(3, 5, 10)   | BIT(15);
    u16 hoodie  = RGB15(5, 7, 13)   | BIT(15);
    u16 hood_hi = RGB15(9, 12, 20)  | BIT(15);
    u16 scarf   = RGB15(28, 22, 5)  | BIT(15);

    // Cap crown & visor
    fill_rect(sub_fb, px + 8,  py + 2,  28, 10, cap_r);
    fill_rect(sub_fb, px + 10, py + 0,  24, 3,  cap_r);
    fill_rect(sub_fb, px + 6,  py + 12, 32, 4,  cap_dk);
    fill_rect(sub_fb, px + 16, py + 5,  12, 5,  white); // emblem
    fill_rect(sub_fb, px + 18, py + 7,  8,  2,  cap_r);

    // Spiky hair peeking under cap
    fill_rect(sub_fb, px + 6,  py + 16, 6,  14, hair);
    fill_rect(sub_fb, px + 32, py + 16, 6,  14, hair);
    fill_rect(sub_fb, px + 4,  py + 22, 4,  6,  hair_hi);
    fill_rect(sub_fb, px + 36, py + 22, 4,  6,  hair_hi);
    fill_rect(sub_fb, px + 12, py + 16, 6,  4,  hair);
    fill_rect(sub_fb, px + 26, py + 16, 6,  4,  hair);

    // Shaded face
    fill_rect(sub_fb, px + 12, py + 18, 20, 16, skin);
    fill_rect(sub_fb, px + 12, py + 18, 20, 2,  skin_sh);
    fill_rect(sub_fb, px + 14, py + 32, 16, 3,  skin_sh);
    // Eyes
    fill_rect(sub_fb, px + 15, py + 23, 4,  5,  white);
    fill_rect(sub_fb, px + 25, py + 23, 4,  5,  white);
    fill_rect(sub_fb, px + 16, py + 24, 3,  4,  eye_c);
    fill_rect(sub_fb, px + 25, py + 24, 3,  4,  eye_c);
    put_px(sub_fb, px + 16, py + 24, white);
    put_px(sub_fb, px + 25, py + 24, white);
    // Smirk
    fill_rect(sub_fb, px + 19, py + 30, 6,  1,  skin_sh);

    // Neck & gold collar/scarf
    fill_rect(sub_fb, px + 17, py + 35, 10, 4,  skin_sh);
    fill_rect(sub_fb, px + 10, py + 39, 24, 6,  scarf);
    fill_rect(sub_fb, px + 12, py + 41, 20, 2,  gold);

    // Dark Unbound-style hoodie shoulders
    fill_rect(sub_fb, px + 4,  py + 45, 36, 20, hoodie);
    fill_rect(sub_fb, px + 8,  py + 45, 28, 4,  hood_hi);
    fill_rect(sub_fb, px + 19, py + 45, 6,  20, cap_r); // inner shirt stripe
    fill_rect(sub_fb, px + 21, py + 45, 2,  20, white); // zipper/highlight

    fill_rect(sub_fb, 28, 152, 200, 6, outer);
    fill_rect(sub_fb, 122, 151, 12, 8, gold);
    draw_text_centered(sub_fb, "TCG LEAGUE PASS", 141, 1, outer, card_bg);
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

static inline u16 get_grass_pixel(int x, int y, int time_of_day) {
    u16 grass_a, grass_b, grass_c;
    if (time_of_day == 0) {
        grass_a = RGB15(10, 22, 10) | BIT(15);
        grass_b = RGB15(12, 24, 11) | BIT(15);
        grass_c = RGB15(8, 19, 8)   | BIT(15);
    } else if (time_of_day == 1) {
        grass_a = RGB15(14, 23, 9)  | BIT(15);
        grass_b = RGB15(16, 25, 10) | BIT(15);
        grass_c = RGB15(11, 20, 7)  | BIT(15);
    } else {
        grass_a = RGB15(3, 8, 9)    | BIT(15);
        grass_b = RGB15(4, 10, 11)  | BIT(15);
        grass_c = RGB15(2, 6, 7)    | BIT(15);
    }

    int tx = x & 15;
    int ty = y & 15;
    if ((tx == 3 && ty == 5) || (tx == 11 && ty == 12)) return grass_c;
    if (((x >> 4) + (y >> 4)) & 1) return grass_b;
    return grass_a;
}

static void draw_tree(u16* fb, int x, int y, int time_of_day) {
    u16 leaf_dk, leaf_md, leaf_hi, trunk;
    if (time_of_day == 0) {
        leaf_dk = RGB15(3, 12, 4)  | BIT(15);
        leaf_md = RGB15(5, 17, 6)  | BIT(15);
        leaf_hi = RGB15(8, 22, 8)  | BIT(15);
        trunk   = RGB15(12, 7, 3)  | BIT(15);
    } else if (time_of_day == 1) {
        leaf_dk = RGB15(5, 13, 3)  | BIT(15);
        leaf_md = RGB15(8, 19, 5)  | BIT(15);
        leaf_hi = RGB15(12, 24, 7) | BIT(15);
        trunk   = RGB15(14, 8, 3)  | BIT(15);
    } else {
        leaf_dk = RGB15(1, 4, 5)   | BIT(15);
        leaf_md = RGB15(2, 6, 7)   | BIT(15);
        leaf_hi = RGB15(3, 9, 9)   | BIT(15);
        trunk   = RGB15(6, 4, 3)   | BIT(15);
    }

    // Trunk
    fill_rect(fb, x + 7, y + 18, 6, 6, trunk);
    // Foliage layers
    fill_rect(fb, x + 2, y + 10, 16, 10, leaf_dk);
    fill_rect(fb, x + 1, y + 6,  18, 10, leaf_md);
    fill_rect(fb, x + 4, y + 2,  12, 6,  leaf_md);
    fill_rect(fb, x + 6, y + 3,  8,  4,  leaf_hi);
    fill_rect(fb, x + 3, y + 7,  6,  4,  leaf_hi);
}

static void draw_grass_field(u16* fb, int time_of_day, u16 outer, u16 gold) {
    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            fb[y * 256 + x] = get_grass_pixel(x, y, time_of_day);
        }
    }
    // Trees along bottom, right, and top-right edges
    for (int x = 6; x < 240; x += 22) {
        draw_tree(fb, x, 164, time_of_day);
        if (x >= 106) draw_tree(fb, x, 4, time_of_day);
    }
    for (int y = 30; y < 160; y += 26) {
        draw_tree(fb, 232, y, time_of_day);
        if (y >= 46) draw_tree(fb, 4, y, time_of_day);
    }
    draw_border(fb, outer, gold);
}

static void restore_grass_patch(u16* fb, int x0, int y0, int w, int h, int time_of_day) {
    for (int y = y0; y < y0 + h; y++) {
        if (y < 4 || y >= 188) continue;
        for (int x = x0; x < x0 + w; x++) {
            if (x < 4 || x >= 252) continue;
            fb[y * 256 + x] = get_grass_pixel(x, y, time_of_day);
        }
    }
}

// dir: 0=DOWN, 1=UP, 2=LEFT, 3=RIGHT
static void draw_player(u16* fb, int px, int py, int dir, int step_frame) {
    u16 shadow = RGB15(4, 10, 5)   | BIT(15);
    u16 red    = RGB15(28, 4, 4)   | BIT(15);
    u16 white  = RGB15(31, 31, 31) | BIT(15);
    u16 skin   = RGB15(30, 22, 16) | BIT(15);
    u16 hair   = RGB15(5, 4, 3)    | BIT(15);
    u16 blue   = RGB15(5, 10, 26)  | BIT(15);
    u16 shoes  = RGB15(8, 5, 3)    | BIT(15);

    fill_rect(fb, px + 1, py + 14, 10, 3, shadow);
    // Cap
    fill_rect(fb, px + 2, py + 0, 8, 3, red);
    fill_rect(fb, px + 1, py + 3, 10, 2, red);

    if (dir == 0) {
        // DOWN
        fill_rect(fb, px + 4, py + 2, 4, 1, white);
        fill_rect(fb, px + 2, py + 5, 8, 4, skin);
        fill_rect(fb, px + 1, py + 5, 1, 3, hair);
        fill_rect(fb, px + 10, py + 5, 1, 3, hair);
        put_px(fb, px + 4, py + 7, hair);
        put_px(fb, px + 7, py + 7, hair);
        fill_rect(fb, px + 2, py + 9, 8, 4, red);
        fill_rect(fb, px + 5, py + 9, 2, 4, white);
        fill_rect(fb, px + 1, py + 9, 1, 3, skin);
        fill_rect(fb, px + 10, py + 9, 1, 3, skin);
    } else if (dir == 1) {
        // UP
        fill_rect(fb, px + 2, py + 5, 8, 4, hair);
        fill_rect(fb, px + 1, py + 5, 10, 3, hair);
        fill_rect(fb, px + 2, py + 9, 8, 4, red);
        fill_rect(fb, px + 1, py + 9, 1, 3, skin);
        fill_rect(fb, px + 10, py + 9, 1, 3, skin);
    } else if (dir == 2) {
        // LEFT
        fill_rect(fb, px + 1, py + 2, 3, 1, white);
        fill_rect(fb, px + 2, py + 5, 7, 4, skin);
        fill_rect(fb, px + 7, py + 5, 3, 4, hair);
        put_px(fb, px + 4, py + 7, hair);
        fill_rect(fb, px + 3, py + 9, 6, 4, red);
        fill_rect(fb, px + 2, py + 10, 2, 2, skin);
    } else {
        // RIGHT
        fill_rect(fb, px + 8, py + 2, 3, 1, white);
        fill_rect(fb, px + 3, py + 5, 7, 4, skin);
        fill_rect(fb, px + 2, py + 5, 3, 4, hair);
        put_px(fb, px + 7, py + 7, hair);
        fill_rect(fb, px + 3, py + 9, 6, 4, red);
        fill_rect(fb, px + 8, py + 10, 2, 2, skin);
    }

    int left_off  = (step_frame == 1) ? 1 : 0;
    int right_off = (step_frame == 2) ? 1 : 0;
    fill_rect(fb, px + 3, py + 13, 2, 2, blue);
    fill_rect(fb, px + 7, py + 13, 2, 2, blue);
    fill_rect(fb, px + 2, py + 14 + left_off, 3, 2, shoes);
    fill_rect(fb, px + 7, py + 14 + right_off, 3, 2, shoes);
}

static void draw_world_ui(u16* sub_fb, int day_of_week, u16 outer, u16 gold, u16 white) {
    u16 navy = RGB15(3, 6, 12) | BIT(15);
    fill_screen(sub_fb, navy);
    draw_border(sub_fb, outer, gold);
    draw_text_centered(sub_fb, (day_of_week == 5) ? "TOURNAMENT DAY" : "TOWN TEST", 28, 2, gold, outer);
    draw_text_centered(sub_fb, "DPAD TO WALK", 76, 1, white, outer);
    draw_text_centered(sub_fb, "A USE ACTION PIP", 98, 1, white, outer);
    draw_text_centered(sub_fb, "X NAP SKIP TIME", 118, 1, white, outer);
    draw_text_centered(sub_fb, "B BACK TO MENU", 148, 1, white, outer);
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

    int px = 122;
    int py = 96;
    int dir = 0;
    int step_tick = 0;
    int step_frame = 0;
    int day_of_week = 0;
    int time_of_day = 0;
    int actions_left = 3;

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
                // Only redraw top screen so bottom Trainer ID never flashes!
                draw_menu_top(fb, menu_idx, outer, gold, white);
            } else if (down & KEY_A) {
                if (menu_idx == 0) {
                    state = 3;
                    px = 122;
                    py = 96;
                    dir = 0;
                    step_tick = 0;
                    step_frame = 0;
                    draw_grass_field(fb, time_of_day, outer, gold);
                    draw_player(fb, px, py, dir, step_frame);
                    draw_p5_hud(fb, day_of_week, time_of_day, actions_left);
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
            if (down & KEY_B) {
                state = 1;
                draw_menu_top(fb, menu_idx, outer, gold, white);
                draw_trainer_id(sub_fb, day_of_week, time_of_day, outer, gold, white);
                continue;
            }

            if (down & KEY_A) {
                actions_left--;
                if (actions_left <= 0) {
                    advance_time(&day_of_week, &time_of_day, &actions_left);
                    draw_grass_field(fb, time_of_day, outer, gold);
                    draw_player(fb, px, py, dir, step_frame);
                    draw_world_ui(sub_fb, day_of_week, outer, gold, white);
                }
                draw_p5_hud(fb, day_of_week, time_of_day, actions_left);
            }

            if (down & KEY_X) {
                advance_time(&day_of_week, &time_of_day, &actions_left);
                draw_grass_field(fb, time_of_day, outer, gold);
                draw_player(fb, px, py, dir, step_frame);
                draw_p5_hud(fb, day_of_week, time_of_day, actions_left);
                draw_world_ui(sub_fb, day_of_week, outer, gold, white);
            }

            int old_x = px;
            int old_y = py;
            int dx = 0;
            int dy = 0;

            if (held & KEY_LEFT)  { dx = -2; dir = 2; }
            if (held & KEY_RIGHT) { dx =  2; dir = 3; }
            if (held & KEY_UP)    { dy = -2; dir = 1; }
            if (held & KEY_DOWN)  { dy =  2; dir = 0; }

            if (dx != 0 || dy != 0) {
                px += dx;
                py += dy;
                // Keep player inside the tree-lined clearing
                if (px < 26)  px = 26;
                if (px > 218) px = 218;
                if (py < 30)  py = 30;
                if (py > 146) py = 146;

                step_tick++;
                if (step_tick >= 8) {
                    step_tick = 0;
                    step_frame = (step_frame == 1) ? 2 : 1;
                }

                restore_grass_patch(fb, old_x - 2, old_y - 2, 16, 22, time_of_day);
                draw_player(fb, px, py, dir, step_frame);
                if (px < 106 && py < 46) {
                    draw_p5_hud(fb, day_of_week, time_of_day, actions_left);
                }
            } else if (step_frame != 0) {
                step_frame = 0;
                step_tick = 0;
                restore_grass_patch(fb, old_x - 2, old_y - 2, 16, 22, time_of_day);
                draw_player(fb, px, py, dir, step_frame);
                if (px < 106 && py < 46) {
                    draw_p5_hud(fb, day_of_week, time_of_day, actions_left);
                }
            }
        }
    }

    return 0;
}
