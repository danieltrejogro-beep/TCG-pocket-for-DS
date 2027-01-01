#ifndef MOVEMENT_H
#define MOVEMENT_H

#include <nds.h>

typedef enum {
    MOVE_WALK = 0,
    MOVE_RUN  = 1,
    MOVE_BIKE = 2
} MoveMode;

typedef struct {
    int x;
    int y;
    int dir;        // 0=down, 1=up, 2=left, 3=right
    MoveMode mode;
    int step_tick;
    int step_frame; // 0=idle, 1-2=walk, 3-5=run (bike uses 3-5 until bike sprites are added)
    int bike_equipped;
} Player;

void player_init(Player* p, int start_x, int start_y);
void player_set_bike(Player* p, int equipped);
int  player_update(Player* p, u32 held, int world_w, int world_h);
void player_get_camera(const Player* p, int world_w, int world_h, int* cam_x, int* cam_y);
void player_draw(u16* fb, const Player* p, int cam_x, int cam_y);

#endif
