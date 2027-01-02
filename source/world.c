#include "world.h"
#include "shop.h"
#include "player.h"
#include "terrain.h"

// Indices matching TERRAIN_NAMES order in convert.py:
// 0 = grass_1, 1 = grass_2, 2 = flower_1
// 3..11 = sand_1..sand_9
// 12..17 = water_1..water_6
enum {
    T_GRASS1 = 0,
    T_GRASS2 = 1,
    T_FLOWER = 2,
    T_SAND1  = 3,
    T_WATER1 = 12
};

static u8 TOWN_MAP[WORLD_TILES_H][WORLD_TILES_W];

static inline void w_put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

void world_init(void) {
    // 1. Fill whole 40x30 map with natural grass variation + occasional flowers
    for (int ty = 0; ty < WORLD_TILES_H; ty++) {
        for (int tx = 0; tx < WORLD_TILES_W; tx++) {
            int hash = (tx * 37 + ty * 17) ^ (tx * ty);
            if ((hash & 31) == 0) {
                TOWN_MAP[ty][tx] = T_FLOWER;
            } else if ((hash & 3) == 0) {
                TOWN_MAP[ty][tx] = T_GRASS2;
            } else {
                TOWN_MAP[ty][tx] = T_GRASS1;
            }
        }
    }

    // 2. Clean sand plaza using sand_1..sand_9 right below the shop doorway
    int sx0 = SHOP_DOOR_TX - 2;
    int sy0 = SHOP_DOOR_TY + 1;
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 5; c++) {
            int tx = sx0 + c;
            int ty = sy0 + r;
            if (tx < 0 || tx >= WORLD_TILES_W || ty < 0 || ty >= WORLD_TILES_H) continue;

            int sr = (r == 0) ? 0 : (r == 2 ? 2 : 1);
            int sc = (c == 0) ? 0 : (c == 4 ? 2 : 1);
            TOWN_MAP[ty][tx] = T_SAND1 + (sr * 3 + sc);
        }
    }

    // 3. Water pond off to the right side of the shop
    for (int ty = 13; ty <= 18; ty++) {
        for (int tx = 26; tx <= 33; tx++) {
            TOWN_MAP[ty][tx] = T_WATER1 + ((tx + ty) % 6);
        }
    }
}

int world_is_door(int px, int py) {
    int foot_x = px + (PLAYER_W / 2);
    int foot_y = py + PLAYER_H - 6;
    int tx = foot_x / TILE_SIZE;
    int ty = foot_y / TILE_SIZE;
    return (tx == SHOP_DOOR_TX && ty == SHOP_DOOR_TY);
}

int world_is_blocked(int px, int py) {
    int foot_x = px + (PLAYER_W / 2);
    int foot_y = py + PLAYER_H - 6;

    if (foot_x < 0 || foot_x >= WORLD_W || foot_y < 0 || foot_y >= WORLD_H) {
        return 1;
    }

    // Never block the doorway tile itself
    if (world_is_door(px, py)) {
        return 0;
    }

    // Block walking into water
    int tx = foot_x / TILE_SIZE;
    int ty = foot_y / TILE_SIZE;
    if (TOWN_MAP[ty][tx] >= T_WATER1) {
        return 1;
    }

    // Shop building collision footprint (matched to aligned sprite)
    int shop_px = SHOP_TILE_X * TILE_SIZE + SHOP_OFF_X;
    int shop_py = SHOP_TILE_Y * TILE_SIZE + SHOP_OFF_Y;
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

static void draw_terrain_tile(u16* fb, int sx, int sy, u8 tile_id, int frame_tick) {
    // Draw grass_1 underneath transparent pixels (e.g., flowers/edges)
    const u16* base = TERRAIN_TILES[T_GRASS1];
    const u16* src  = TERRAIN_TILES[tile_id];

    // Gentle animation cycle for water tiles
    if (tile_id >= T_WATER1) {
        int anim = ((tile_id - T_WATER1) + (frame_tick / 14)) % 6;
        src = TERRAIN_TILES[T_WATER1 + anim];
    }

    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            u16 c = src[y * TILE_SIZE + x];
            if (c == 0) c = base[y * TILE_SIZE + x];
            w_put_px(fb, sx + x, sy + y, c);
        }
    }
}

void world_draw_ground(u16* fb, int cam_x, int cam_y, int frame_tick) {
    int start_tx = cam_x / TILE_SIZE;
    int start_ty = cam_y / TILE_SIZE;
    int end_tx   = start_tx + (256 / TILE_SIZE) + 1;
    int end_ty   = start_ty + (192 / TILE_SIZE) + 1;

    if (start_tx < 0) start_tx = 0;
    if (start_ty < 0) start_ty = 0;
    if (end_tx >= WORLD_TILES_W) end_tx = WORLD_TILES_W - 1;
    if (end_ty >= WORLD_TILES_H) end_ty = WORLD_TILES_H - 1;

    for (int ty = start_ty; ty <= end_ty; ty++) {
        for (int tx = start_tx; tx <= end_tx; tx++) {
            int sx = tx * TILE_SIZE - cam_x;
            int sy = ty * TILE_SIZE - cam_y;
            draw_terrain_tile(fb, sx, sy, TOWN_MAP[ty][tx], frame_tick);
        }
    }
}

static void draw_sprite_trans(u16* fb, const u16* data, int w, int h, int sx, int sy) {
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            u16 c = data[y * w + x];
            if (c != 0) w_put_px(fb, sx + x, sy + y, c);
        }
    }
}

void world_draw_props(u16* fb, int cam_x, int cam_y, int door_open) {
    int shop_sx = SHOP_TILE_X * TILE_SIZE + SHOP_OFF_X - cam_x;
    int shop_sy = SHOP_TILE_Y * TILE_SIZE + SHOP_OFF_Y - cam_y;
    draw_sprite_trans(fb, shop_data, SHOP_W, SHOP_H, shop_sx, shop_sy);

    if (door_open > 0) {
        int door_cx  = SHOP_DOOR_TX * TILE_SIZE + (TILE_SIZE / 2) - cam_x;
        int door_top = shop_sy + SHOP_H - 28;
        int door_h   = 18;
        int half_w   = door_open;

        u16 dark_in = RGB15(2, 2, 4) | BIT(15);
        u16 glass   = RGB15(14, 22, 28) | BIT(15);
        u16 frame   = RGB15(8, 12, 18) | BIT(15);

        for (int y = 0; y < door_h; y++) {
            for (int x = -half_w; x < half_w; x++) {
                w_put_px(fb, door_cx + x, door_top + y, dark_in);
            }
        }
        for (int y = 0; y < door_h; y++) {
            u16 edge_c = (y == 0 || y == door_h - 1) ? frame : glass;
            w_put_px(fb, door_cx - half_w - 1, door_top + y, edge_c);
            w_put_px(fb, door_cx + half_w,     door_top + y, edge_c);
        }
    }
}

void world_draw_overhang(u16* fb, int cam_x, int cam_y) {
    (void)fb;
    (void)cam_x;
    (void)cam_y;
}
