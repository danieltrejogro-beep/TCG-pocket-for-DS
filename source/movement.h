#ifndef MOVEMENT_H
#define MOVEMENT_H

#include <nds.h>

typedef struct {
    int x;
    int y;
    int dir;        // 0=down(front), 1=up(back), 2=left, 3=right
    int step_tick;
    int step_frame;
    int moving;
} Player;

void player_init(Player* p, int start_x, int start_y);
int  player_update(Player* p, u32 held, int world_w, int world_h);
void player_get_camera(const Player* p, int world_w, int world_h, int* cam_x, int* cam_y);
void player_draw(u16* fb, const Player* p, int cam_x, int cam_y);

#endif
