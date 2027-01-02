#ifndef WORLD_HEADER_H
#define WORLD_HEADER_H

#include <nds.h>

#define TILE_SIZE     16
#define WORLD_TILES_W 40
#define WORLD_TILES_H 30
#define WORLD_W       (WORLD_TILES_W * TILE_SIZE)
#define WORLD_H       (WORLD_TILES_H * TILE_SIZE)

#define SHOP_TILE_X   16
#define SHOP_TILE_Y   10

// Fine pixel offsets so the shop's doorway/mat lands dead-center on a 16x16 tile
#define SHOP_OFF_X    8
#define SHOP_OFF_Y    2

// Door tile coordinates (center of the welcome mat)
#define SHOP_DOOR_TX  (SHOP_TILE_X + 4)
#define SHOP_DOOR_TY  (SHOP_TILE_Y + 5)

void world_init(void);
int  world_is_blocked(int px, int py);
int  world_is_door(int px, int py);
void world_draw_ground(u16* fb, int cam_x, int cam_y, int frame_tick);
void world_draw_props(u16* fb, int cam_x, int cam_y, int door_open);

void world_draw_overhang(u16* fb, int cam_x, int cam_y);
int  world_is_ledge(int px, int py);
// Tall grass over the feet and trees in front of the player
void world_draw_front(u16* fb, int px, int py, int cam_x, int cam_y, int frame_tick);

#endif
