#ifndef WORLD_H
#define WORLD_H

#include <nds.h>

#define WORLD_TILES_W 24
#define WORLD_TILES_H 18
#define TILE_SIZE     16
#define WORLD_W       (WORLD_TILES_W * TILE_SIZE)
#define WORLD_H       (WORLD_TILES_H * TILE_SIZE)

// Shop top-left tile position
#define SHOP_TILE_X   12
#define SHOP_TILE_Y   3

void world_init(void);
int  world_is_blocked(int px, int py);
void world_draw_ground(u16* fb, int cam_x, int cam_y, int frame_tick);
void world_draw_props(u16* fb, int cam_x, int cam_y);

#endif
