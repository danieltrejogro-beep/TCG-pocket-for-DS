#include "world.h"
#include "shop.h"
#include "tree.h"
#include "terrain.h"

// Same order as TERRAIN_NAMES in convert.py
enum {
    T_GRASS, T_TALL, T_FLOWER,
    T_SAND,  /* 9 tiles: 3x3 */
    T_WATER = T_SAND + 9,
    T_SHORE_T, T_SHORE_B, T_SHORE_L, T_SHORE_R,
    T_ROCKY, T_BOULDER, T_CLIFF_TOP, T_CLIFF_FACE,
    T_LEDGE_L, T_LEDGE_M, T_LEDGE_R,
    T_FENCE_H, T_FENCE_V, T_FENCE_POST
};

static u8 TOWN_MAP[WORLD_TILES_H][WORLD_TILES_W];

// Trees: the tile their trunk stands on
static const u8 TREES[][2] = {
    {4, 6}, {7, 5}, {9, 7}, {36, 12}, {38, 14}, {37, 17},
    {3, 23}, {4, 27}, {36, 26}, {24, 27}, {13, 8}
};
#define NUM_TREES ((int)(sizeof(TREES) / sizeof(TREES[0])))

static inline void w_put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

// ---------------- Building the map ----------------
static void fill(int x0, int y0, int x1, int y1, u8 tile) {
    for (int ty = y0; ty <= y1; ty++)
        for (int tx = x0; tx <= x1; tx++)
            if (tx >= 0 && tx < WORLD_TILES_W && ty >= 0 && ty < WORLD_TILES_H)
                TOWN_MAP[ty][tx] = tile;
}

static int is_sand(int tx, int ty) {
    if (tx < 0 || tx >= WORLD_TILES_W || ty < 0 || ty >= WORLD_TILES_H) return 1;
    return TOWN_MAP[ty][tx] >= T_SAND && TOWN_MAP[ty][tx] < T_SAND + 9;
}

// Give every sand square the right edge piece for its neighbours
static void shape_sand(void) {
    static u8 shaped[WORLD_TILES_H][WORLD_TILES_W];
    for (int ty = 0; ty < WORLD_TILES_H; ty++) {
        for (int tx = 0; tx < WORLD_TILES_W; tx++) {
            shaped[ty][tx] = TOWN_MAP[ty][tx];
            if (!is_sand(tx, ty)) continue;
            int col = !is_sand(tx - 1, ty) ? 0 : (!is_sand(tx + 1, ty) ? 2 : 1);
            int row = !is_sand(tx, ty - 1) ? 0 : (!is_sand(tx, ty + 1) ? 2 : 1);
            shaped[ty][tx] = T_SAND + row * 3 + col;
        }
    }
    for (int ty = 0; ty < WORLD_TILES_H; ty++)
        for (int tx = 0; tx < WORLD_TILES_W; tx++)
            TOWN_MAP[ty][tx] = shaped[ty][tx];
}

static void ledge(int x0, int x1, int y) {
    fill(x0, y, x1, y, T_LEDGE_M);
    TOWN_MAP[y][x0] = T_LEDGE_L;
    TOWN_MAP[y][x1] = T_LEDGE_R;
}

void world_init(void) {
    const int sand = T_SAND + 4;
    fill(0, 0, WORLD_TILES_W - 1, WORLD_TILES_H - 1, T_GRASS);

    // Northern cliff wall
    fill(0, 0, WORLD_TILES_W - 1, 0, T_CLIFF_TOP);
    fill(0, 1, WORLD_TILES_W - 1, 1, T_CLIFF_FACE);

    // Rocky corner with boulders
    fill(30, 2, 39, 7, T_ROCKY);
    static const u8 rocks[][2] = { {31,3}, {34,2}, {38,3}, {36,5}, {32,6}, {39,6}, {39,7}, {19,3}, {2,10} };
    for (int i = 0; i < (int)(sizeof(rocks) / sizeof(rocks[0])); i++)
        TOWN_MAP[rocks[i][1]][rocks[i][0]] = T_BOULDER;

    // Paths
    fill(SHOP_DOOR_TX - 2, SHOP_DOOR_TY + 1, SHOP_DOOR_TX + 2, SHOP_DOOR_TY + 3, sand);
    fill(4, SHOP_DOOR_TY + 2, 34, SHOP_DOOR_TY + 3, sand);
    fill(SHOP_DOOR_TX - 1, SHOP_DOOR_TY + 4, SHOP_DOOR_TX + 1, 26, sand);
    fill(8, 10, 9, 24, sand);
    fill(8, 23, SHOP_DOOR_TX - 1, 24, sand);
    shape_sand();

    // Pond
    fill(27, 10, 34, 14, T_WATER);
    fill(29, 9, 32, 9, T_WATER);

    // Tall grass
    fill(11, 11, 14, 14, T_TALL);
    fill(11, 4, 15, 6, T_TALL);
    fill(23, 4, 27, 6, T_TALL);
    fill(11, 19, 15, 21, T_TALL);
    fill(27, 24, 33, 26, T_TALL);

    // Fenced flower garden (gate at the bottom)
    fill(2, 12, 6, 12, T_FENCE_H);
    fill(2, 16, 6, 16, T_FENCE_H);
    fill(2, 13, 2, 15, T_FENCE_V);
    fill(6, 13, 6, 15, T_FENCE_V);
    fill(3, 13, 5, 15, T_FLOWER);
    TOWN_MAP[12][2] = TOWN_MAP[12][6] = T_FENCE_POST;
    TOWN_MAP[16][2] = TOWN_MAP[16][6] = T_FENCE_POST;
    TOWN_MAP[16][4] = T_GRASS;
    fill(11, 27, 17, 27, T_FENCE_H);

    // Flowers here and there
    static const u8 flowers[][2] = { {25,9}, {26,8}, {35,9}, {15,9}, {12,16}, {25,23}, {26,23}, {17,25}, {22,25}, {6,20}, {34,23}, {17,3} };
    for (int i = 0; i < (int)(sizeof(flowers) / sizeof(flowers[0])); i++)
        TOWN_MAP[flowers[i][1]][flowers[i][0]] = T_FLOWER;

    // Little hills: hop down from above
    ledge(23, 26, 21);
    ledge(29, 35, 21);
    ledge(2, 6, 19);
    ledge(11, 16, 16);
}

// ---------------- Collision ----------------
// (px, py) is the player's position; the square they stand on is its centre
static int tile_at(int px, int py) {
    int tx = (px + TILE_SIZE / 2) / TILE_SIZE;
    int ty = (py + TILE_SIZE / 2) / TILE_SIZE;
    if (tx < 0 || tx >= WORLD_TILES_W || ty < 0 || ty >= WORLD_TILES_H) return -1;
    return TOWN_MAP[ty][tx];
}

int world_is_door(int px, int py) {
    return (px + TILE_SIZE / 2) / TILE_SIZE == SHOP_DOOR_TX &&
           (py + TILE_SIZE / 2) / TILE_SIZE == SHOP_DOOR_TY;
}

int world_is_ledge(int px, int py) {
    int t = tile_at(px, py);
    return t >= T_LEDGE_L && t <= T_LEDGE_R;
}

int world_is_blocked(int px, int py) {
    int t = tile_at(px, py);
    if (t < 0) return 1;
    if (world_is_door(px, py)) return 0;

    if (t == T_WATER || t == T_BOULDER || t == T_CLIFF_TOP || t == T_CLIFF_FACE ||
        t >= T_LEDGE_L) {   // ledges and fences
        return 1;
    }

    int cx = px + TILE_SIZE / 2;
    int cy = py + TILE_SIZE / 2;
    for (int i = 0; i < NUM_TREES; i++) {
        if (cx / TILE_SIZE == TREES[i][0] && cy / TILE_SIZE == TREES[i][1]) return 1;
    }

    // The whole card shop, roof included
    int shop_px = SHOP_TILE_X * TILE_SIZE + SHOP_OFF_X;
    int shop_py = SHOP_TILE_Y * TILE_SIZE + SHOP_OFF_Y;
    return cx >= shop_px + 4 && cx <= shop_px + SHOP_W - 4 &&
           cy >= shop_py && cy <= shop_py + SHOP_H - 10;
}

// ---------------- Drawing ----------------
// Draw a tile, skipping see-through pixels. Rows above y0 are left out.
static void stamp(u16* fb, int sx, int sy, int tile, int y0, int shift) {
    const u16* src = TERRAIN_TILES[tile];
    for (int y = y0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            u16 c = src[y * TILE_SIZE + x];
            if (c != 0) w_put_px(fb, sx + x + shift, sy + y, c);
        }
    }
}

static int is_fence(int tx, int ty) {
    if (tx < 0 || tx >= WORLD_TILES_W || ty < 0 || ty >= WORLD_TILES_H) return 0;
    return TOWN_MAP[ty][tx] >= T_FENCE_H;
}

static void stamp_part(u16* fb, int sx, int sy, int tile, int x0, int x1, int y0, int y1) {
    const u16* src = TERRAIN_TILES[tile];
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            u16 c = src[y * TILE_SIZE + x];
            if (c != 0) w_put_px(fb, sx + x, sy + y, c);
        }
    }
}

// Rails reach toward whichever neighbours are also fence, so corners join up
static void draw_fence(u16* fb, int sx, int sy, int tx, int ty) {
    if (is_fence(tx, ty - 1)) stamp_part(fb, sx, sy, T_FENCE_V, 0, 16, 0, 8);
    if (is_fence(tx - 1, ty)) stamp_part(fb, sx, sy, T_FENCE_H, 0, 8, 0, 16);
    if (is_fence(tx + 1, ty)) stamp_part(fb, sx, sy, T_FENCE_H, 8, 16, 0, 16);
    if (is_fence(tx, ty + 1)) stamp_part(fb, sx, sy, T_FENCE_V, 0, 16, 8, 16);
    stamp(fb, sx, sy, T_FENCE_POST, 0, 0);
}

// Ripples drift sideways and bob, made from the one water tile
static void draw_water(u16* fb, int sx, int sy, int frame_tick) {
    static const int WAVE[16] = { 0,0,1,1,2,2,1,1,0,0,-1,-1,-2,-2,-1,-1 };
    const u16* src = TERRAIN_TILES[T_WATER];
    int drift = (frame_tick / 8) & 15;
    for (int y = 0; y < TILE_SIZE; y++) {
        int off = drift + WAVE[(y + frame_tick / 8) & 15];
        for (int x = 0; x < TILE_SIZE; x++) {
            w_put_px(fb, sx + x, sy + y, src[y * TILE_SIZE + ((x + off) & 15)]);
        }
    }
}

static int is_land(int tx, int ty) {
    if (tx < 0 || tx >= WORLD_TILES_W || ty < 0 || ty >= WORLD_TILES_H) return 0;
    return TOWN_MAP[ty][tx] != T_WATER;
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
            int t  = TOWN_MAP[ty][tx];

            if (t == T_WATER) {
                draw_water(fb, sx, sy, frame_tick);
                if (is_land(tx, ty - 1)) stamp(fb, sx, sy, T_SHORE_T, 0, 0);
                if (is_land(tx, ty + 1)) stamp(fb, sx, sy, T_SHORE_B, 0, 0);
                if (is_land(tx - 1, ty)) stamp(fb, sx, sy, T_SHORE_L, 0, 0);
                if (is_land(tx + 1, ty)) stamp(fb, sx, sy, T_SHORE_R, 0, 0);
                continue;
            }

            // Boulders inside the rocky corner sit on rock, not grass
            int rocky = (t == T_BOULDER && tx >= 30 && ty <= 7);
            stamp(fb, sx, sy, rocky ? T_ROCKY : T_GRASS, 0, 0);
            if (t >= T_FENCE_H) {
                draw_fence(fb, sx, sy, tx, ty);
            } else if (t == T_FLOWER) {
                // Sway one pixel, not all at the same time
                stamp(fb, sx, sy, t, 0, ((frame_tick / 32 + tx + ty) & 1));
            } else if (t != T_GRASS) {
                stamp(fb, sx, sy, t, 0, 0);
            }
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

static void draw_tree(u16* fb, int i, int cam_x, int cam_y) {
    int sx = TREES[i][0] * TILE_SIZE + TILE_SIZE / 2 - TREE_W / 2 - cam_x;
    int sy = (TREES[i][1] + 1) * TILE_SIZE - TREE_H - cam_y;
    draw_sprite_trans(fb, tree_data, TREE_W, TREE_H, sx, sy);
}

void world_draw_props(u16* fb, int cam_x, int cam_y, int door_open) {
    for (int i = 0; i < NUM_TREES; i++) draw_tree(fb, i, cam_x, cam_y);

    int shop_sx = SHOP_TILE_X * TILE_SIZE + SHOP_OFF_X - cam_x;
    int shop_sy = SHOP_TILE_Y * TILE_SIZE + SHOP_OFF_Y - cam_y;
    draw_sprite_trans(fb, shop_data, SHOP_W, SHOP_H, shop_sx, shop_sy);

    if (door_open > 0) {
        int door_cx  = SHOP_DOOR_TX * TILE_SIZE + (TILE_SIZE / 2) - cam_x;
        int door_top = shop_sy + SHOP_H - 24;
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

// Redraws the awning and TCG sign on top of the player, so the head goes under them
void world_draw_overhang(u16* fb, int cam_x, int cam_y) {
    int shop_sx = SHOP_TILE_X * TILE_SIZE + SHOP_OFF_X - cam_x;
    int shop_sy = SHOP_TILE_Y * TILE_SIZE + SHOP_OFF_Y - cam_y;

    draw_sprite_trans(fb, shop_data, SHOP_W, SHOP_H - 24, shop_sx, shop_sy);

    for (int y = SHOP_H - 24; y < SHOP_H - 18; y++) {
        for (int x = 70; x < 82; x++) {
            u16 c = shop_data[y * SHOP_W + x];
            if (c != 0) w_put_px(fb, shop_sx + x, shop_sy + y, c);
        }
    }
}

void world_draw_front(u16* fb, int px, int py, int cam_x, int cam_y, int frame_tick) {
    // Tall grass covers the feet, and rustles while walking through it
    if (tile_at(px, py) == T_TALL) {
        int tx = (px + TILE_SIZE / 2) / TILE_SIZE;
        int ty = (py + TILE_SIZE / 2) / TILE_SIZE;
        int moving = (px % TILE_SIZE) || (py % TILE_SIZE);
        int shake = moving ? (((frame_tick / 4) & 1) ? 1 : -1) : 0;
        stamp(fb, tx * TILE_SIZE - cam_x, ty * TILE_SIZE - cam_y, T_TALL, 8, shake);
    }

    // Trees standing lower than the player are in front of them
    for (int i = 0; i < NUM_TREES; i++) {
        int base  = (TREES[i][1] + 1) * TILE_SIZE;
        int treex = TREES[i][0] * TILE_SIZE;
        if (base > py + TILE_SIZE && base - TREE_H < py + TILE_SIZE &&
            treex > px - 32 && treex < px + 32) {
            draw_tree(fb, i, cam_x, cam_y);
        }
    }
}
