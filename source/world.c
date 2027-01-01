#include "world.h"
#include "tree.h"
#include "shop.h"
#include "player.h"
#include <string.h>

// Tile IDs:
// 0 = Grass
// 1 = Dirt path / town plaza
// 2 = Water (animated shimmer, blocked)
// 3 = Sand / shoreline
// 4 = Tree (spaced apart so canopies don't overlap, blocked)
// 5 = Flower patch / terrain detail
// 6 = Tall grass
// 7 = Classic Pokemon ledge / slight hill (blocks walking through)

static u8 TOWN_MAP[WORLD_TILES_H][WORLD_TILES_W] = {
    {4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
    {4,0,0,0,5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,6,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,0},
    {4,0,0,6,0,0,5,0,0,0,1,1,1,1,1,1,0,0,5,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,3,2,2,4},
    {4,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,3,2,2,2,0},
    {0,0,0,5,1,1,1,0,0,0,1,1,1,1,0,0,1,1,3,3,2,2,2,4},
    {4,0,0,0,1,1,7,7,7,0,1,1,1,7,7,7,1,1,0,3,2,2,0,0},
    {0,0,3,3,1,1,0,0,0,0,1,1,0,0,6,6,1,1,0,0,3,0,4,0},
    {4,3,2,2,3,1,1,0,0,1,1,1,0,0,6,6,1,0,0,5,0,0,0,0},
    {0,2,2,2,2,3,1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,0,4,0},
    {4,2,2,2,2,2,3,1,1,1,0,0,5,0,0,0,1,1,0,0,6,0,0,0},
    {0,0,2,2,2,3,3,0,1,1,0,0,0,0,0,0,0,1,1,0,6,0,4,0},
    {4,0,0,3,3,0,0,0,1,1,7,7,7,7,0,5,0,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,5,0,1,1,1,0,0,0,0,0,0,0,1,0,0,0,4,0},
    {4,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0,4,0},
};

static inline void w_put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

static u16 tile_cache[2][8][TILE_SIZE * TILE_SIZE]; // [wave][tile]

static void draw_tile(u16* out, u8 tile, int wave) {
    u16 grass_base   = RGB15(9, 20, 9)   | BIT(15);
    u16 grass_light  = RGB15(12, 23, 10) | BIT(15);
    u16 path_base    = RGB15(24, 21, 14) | BIT(15);
    u16 path_edge    = RGB15(21, 18, 12) | BIT(15);
    u16 sand_base    = RGB15(27, 24, 16) | BIT(15);
    u16 water_deep   = RGB15(6, 13, 25)  | BIT(15);
    u16 water_shine  = RGB15(14, 22, 30) | BIT(15);
    u16 flower_red   = RGB15(29, 9, 9)   | BIT(15);
    u16 flower_yel   = RGB15(30, 27, 8)  | BIT(15);
    u16 tall_dark    = RGB15(6, 15, 6)   | BIT(15);

    // Classic Pokemon hill/ledge colors
    u16 ledge_top    = RGB15(14, 25, 11) | BIT(15);
    u16 ledge_face   = RGB15(16, 11, 7)  | BIT(15);
    u16 ledge_dark   = RGB15(11, 7, 4)   | BIT(15);
    u16 ledge_shadow = RGB15(6, 13, 6)   | BIT(15);

    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            u16 c = grass_base;

            if (tile == 0 || tile == 4) {
                if ((x + y * 3) % 11 == 0) c = grass_light;
            } else if (tile == 1) {
                c = path_base;
                if (x == 0 || y == 0 || x == 15 || y == 15) {
                    if ((x + y) % 3 == 0) c = path_edge;
                }
            } else if (tile == 2) {
                c = water_deep;
                if (((y == 4 + wave * 2) && (x >= 2 && x <= 7)) ||
                    ((y == 11 - wave * 2) && (x >= 9 && x <= 13))) {
                    c = water_shine;
                }
            } else if (tile == 3) {
                c = sand_base;
                if ((x * 5 + y * 7) % 13 == 0) c = path_edge;
            } else if (tile == 5) {
                if ((x == 4 && y == 5) || (x == 11 && y == 10)) c = flower_red;
                else if ((x == 5 && y == 5) || (x == 12 && y == 10)) c = flower_yel;
            } else if (tile == 6) {
                if ((y % 4 == 1 && (x == 3 || x == 8 || x == 13)) ||
                    (y % 4 == 2 && (x == 2 || x == 4 || x == 7 || x == 9 || x == 12 || x == 14))) {
                    c = tall_dark;
                }
            } else if (tile == 7) {
                // Raised cliff / hill ledge
                if (y < 4) {
                    c = ledge_top;
                } else if (y == 4 || y == 5) {
                    c = ledge_dark;
                } else if (y < 12) {
                    c = ((x + y) % 5 == 0) ? ledge_dark : ledge_face;
                } else if (y == 12 || y == 13) {
                    c = ledge_shadow;
                } else {
                    c = grass_base;
                }
            }

            out[y * TILE_SIZE + x] = c;
        }
    }
}

void world_init(void) {
    // Draw every tile once (both water frames) so frames only copy rows
    for (int w = 0; w < 2; w++)
        for (int t = 0; t < 8; t++)
            draw_tile(tile_cache[w][t], t, w);
}

int world_is_blocked(int px, int py) {
    int foot_x = px + (PLAYER_W / 2);
    int foot_y = py + PLAYER_H - 6;

    int tx = foot_x / TILE_SIZE;
    int ty = foot_y / TILE_SIZE;

    if (tx < 0 || tx >= WORLD_TILES_W || ty < 0 || ty >= WORLD_TILES_H) {
        return 1;
    }

    // 1. Water, trees, and ledge hills block movement
    u8 tile = TOWN_MAP[ty][tx];
    if (tile == 2 || tile == 4 || tile == 7) {
        return 1;
    }

    // 2. Shop footprint collision
    int shop_px = SHOP_TILE_X * TILE_SIZE;
    int shop_py = SHOP_TILE_Y * TILE_SIZE;
    int shop_left   = shop_px + 8;
    int shop_right  = shop_px + SHOP_W - 8;
    int shop_top    = shop_py + 12;
    int shop_bottom = shop_py + SHOP_H - 10;

    if (foot_x >= shop_left && foot_x <= shop_right &&
        foot_y >= shop_top  && foot_y <= shop_bottom) {
        return 1;
    }

    return 0;
}

void world_draw_ground(u16* fb, int cam_x, int cam_y, int frame_tick) {
    int wave = (frame_tick / 16) & 1;

    for (int ty = cam_y / TILE_SIZE; ty < WORLD_TILES_H; ty++) {
        int sy = ty * TILE_SIZE - cam_y;
        if (sy >= 192) break;
        int y0 = sy < 0 ? -sy : 0;
        int y1 = sy + TILE_SIZE > 192 ? 192 - sy : TILE_SIZE;

        for (int tx = cam_x / TILE_SIZE; tx < WORLD_TILES_W; tx++) {
            int sx = tx * TILE_SIZE - cam_x;
            if (sx >= 256) break;
            int x0 = sx < 0 ? -sx : 0;
            int x1 = sx + TILE_SIZE > 256 ? 256 - sx : TILE_SIZE;

            const u16* src = tile_cache[wave][TOWN_MAP[ty][tx]];
            for (int y = y0; y < y1; y++) {
                memcpy(&fb[(sy + y) * 256 + sx + x0],
                       &src[y * TILE_SIZE + x0],
                       (x1 - x0) * sizeof(u16));
            }
        }
    }
}

static void draw_sprite_trans(u16* fb, const u16* data, int w, int h, int sx, int sy) {
    // Clip once, so off-screen pixels are never visited
    int x0 = sx < 0 ? -sx : 0;
    int y0 = sy < 0 ? -sy : 0;
    int x1 = sx + w > 256 ? 256 - sx : w;
    int y1 = sy + h > 192 ? 192 - sy : h;

    for (int y = y0; y < y1; y++) {
        const u16* src = data + y * w;
        u16* dst = fb + (sy + y) * 256;
        for (int x = x0; x < x1; x++) {
            u16 c = src[x];
            if (c != 0) dst[sx + x] = c;
        }
    }
}

void world_draw_props(u16* fb, int cam_x, int cam_y) {
    // Draw bigger shop
    int shop_sx = SHOP_TILE_X * TILE_SIZE - cam_x;
    int shop_sy = SHOP_TILE_Y * TILE_SIZE - cam_y;
    draw_sprite_trans(fb, shop_data, SHOP_W, SHOP_H, shop_sx, shop_sy);

    // Draw trees anchored to bottom-center of each tree tile
    for (int ty = 0; ty < WORLD_TILES_H; ty++) {
        for (int tx = 0; tx < WORLD_TILES_W; tx++) {
            if (TOWN_MAP[ty][tx] == 4) {
                int sx = tx * TILE_SIZE - cam_x + (TILE_SIZE / 2) - (TREE_W / 2);
                int sy = ty * TILE_SIZE - cam_y + TILE_SIZE - TREE_H;
                if (sx + TREE_W >= 0 && sx < 256 && sy + TREE_H >= 0 && sy < 192) {
                    draw_sprite_trans(fb, tree_data, TREE_W, TREE_H, sx, sy);
                }
            }
        }
    }
}
