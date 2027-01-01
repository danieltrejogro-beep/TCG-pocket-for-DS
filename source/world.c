#include "world.h"
#include "shop.h"
#include "player.h"

static inline void w_put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

void world_init(void) {
    // Nothing needed for the clean tile-floor test world
}

int world_is_door(int px, int py) {
    int foot_x = px + (TILE_SIZE / 2);
    int foot_y = py + (TILE_SIZE / 2);
    int tx = foot_x / TILE_SIZE;
    int ty = foot_y / TILE_SIZE;
    return (tx == SHOP_DOOR_TX && ty == SHOP_DOOR_TY);
}

int world_is_blocked(int px, int py) {
    int foot_x = px + (TILE_SIZE / 2);
    int foot_y = py + (TILE_SIZE / 2);

    if (foot_x < 0 || foot_x >= WORLD_W || foot_y < 0 || foot_y >= WORLD_H) {
        return 1;
    }

    // Never block the doorway tile itself so the player can step in
    if (world_is_door(px, py)) {
        return 0;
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

static void draw_grid_tile(u16* fb, int sx, int sy, int tx, int ty) {
    u16 tile_a = RGB15(24, 24, 22) | BIT(15);
    u16 tile_b = RGB15(21, 21, 19) | BIT(15);
    u16 line   = RGB15(16, 16, 14) | BIT(15);

    u16 fill = ((tx + ty) & 1) ? tile_b : tile_a;

    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            u16 c = (x == 0 || y == 0) ? line : fill;
            w_put_px(fb, sx + x, sy + y, c);
        }
    }
}

void world_draw_ground(u16* fb, int cam_x, int cam_y, int frame_tick) {
    (void)frame_tick;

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
            draw_grid_tile(fb, sx, sy, tx, ty);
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

// Redraws the awning and TCG sign on top of the player, so the head goes under them
void world_draw_overhang(u16* fb, int cam_x, int cam_y) {
    int shop_sx = SHOP_TILE_X * TILE_SIZE + SHOP_OFF_X - cam_x;
    int shop_sy = SHOP_TILE_Y * TILE_SIZE + SHOP_OFF_Y - cam_y;

    // Everything above the door frame
    draw_sprite_trans(fb, shop_data, SHOP_W, SHOP_H - 24, shop_sx, shop_sy);

    // The TCG sign hangs a little lower than the door frame
    for (int y = SHOP_H - 24; y < SHOP_H - 18; y++) {
        for (int x = 70; x < 82; x++) {
            u16 c = shop_data[y * SHOP_W + x];
            if (c != 0) w_put_px(fb, shop_sx + x, shop_sy + y, c);
        }
    }
}

void world_draw_props(u16* fb, int cam_x, int cam_y, int door_open) {
    int shop_sx = SHOP_TILE_X * TILE_SIZE + SHOP_OFF_X - cam_x;
    int shop_sy = SHOP_TILE_Y * TILE_SIZE + SHOP_OFF_Y - cam_y;
    draw_sprite_trans(fb, shop_data, SHOP_W, SHOP_H, shop_sx, shop_sy);

    // Draw sliding open doorway animation (door_open: 0 = closed, 8 = fully open)
    if (door_open > 0) {
        int door_cx = SHOP_DOOR_TX * TILE_SIZE + (TILE_SIZE / 2) - cam_x;
        int door_top = shop_sy + SHOP_H - 24;
        int door_h   = 18;
        int half_w   = door_open; // slides outward 0..8 px on each side

        u16 dark_in = RGB15(2, 2, 4) | BIT(15);
        u16 glass   = RGB15(14, 22, 28) | BIT(15);
        u16 frame   = RGB15(8, 12, 18) | BIT(15);

        // Dark interior gap behind the doors
        for (int y = 0; y < door_h; y++) {
            for (int x = -half_w; x < half_w; x++) {
                w_put_px(fb, door_cx + x, door_top + y, dark_in);
            }
        }
        // Thin sliding glass door panels on the left & right edges of the opening
        for (int y = 0; y < door_h; y++) {
            u16 edge_c = (y == 0 || y == door_h - 1) ? frame : glass;
            w_put_px(fb, door_cx - half_w - 1, door_top + y, edge_c);
            w_put_px(fb, door_cx + half_w,     door_top + y, edge_c);
        }
    }
}
