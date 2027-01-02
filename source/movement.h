#ifndef MOVEMENT_H
#define MOVEMENT_H

#include <nds.h>

typedef struct {
    int x;
    int y;
    int dir;          // 0=down, 1=up, 2=left, 3=right
    int moving;       // 1 while completing a 16px tile step
    int running;      // 1 if holding B
    int step_px;      // 0..15 pixels traveled in the current tile step
    int step_parity;  // alternates 0/1 so left foot and right foot take turns
    int turn_delay;   // frames left in turn-in-place when turning from a standstill
    int queued_dir;   // buffered direction pressed mid-step (-1 = none)
    int jumping;      // 1 while hopping down a ledge
    int was_moving;   // 1 if we just finished a step last frame (enables 0-frame corner turns)
} Player;

void player_init(Player* p, int start_x, int start_y);
int  player_update(Player* p, u32 held, int world_w, int world_h);
void player_get_camera(const Player* p, int world_w, int world_h, int* cam_x, int* cam_y);
void player_draw(u16* fb, const Player* p, int cam_x, int cam_y);

#endif
