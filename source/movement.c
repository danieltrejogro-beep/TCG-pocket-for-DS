#include "movement.h"
#include "player.h"

static inline void m_put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

void player_init(Player* p, int start_x, int start_y) {
    p->x = start_x;
    p->y = start_y;
    p->dir = 0;
    p->mode = MOVE_WALK;
    p->step_tick = 0;
    p->step_frame = 0;
    p->bike_equipped = 0;
}

void player_set_bike(Player* p, int equipped) {
    p->bike_equipped = equipped ? 1 : 0;
    p->mode = p->bike_equipped ? MOVE_BIKE : MOVE_WALK;
    p->step_tick = 0;
    p->step_frame = 0;
}

int player_update(Player* p, u32 held, int world_w, int world_h) {
    int speed = 2;
    int step_limit = 6; // Synced closer to 2px/frame ground speed
    MoveMode active = MOVE_WALK;

    if (p->bike_equipped) {
        active = MOVE_BIKE;
        speed = 5;
        step_limit = 5;
    } else if (held & KEY_B) {
        active = MOVE_RUN;
        speed = 4;
        step_limit = 4; // Snappier run cycle
    }

    int dx = 0;
    int dy = 0;

    if (held & KEY_LEFT)       { dx = -speed; p->dir = 2; }
    else if (held & KEY_RIGHT) { dx =  speed; p->dir = 3; }
    else if (held & KEY_UP)    { dy = -speed; p->dir = 1; }
    else if (held & KEY_DOWN)  { dy =  speed; p->dir = 0; }

    p->mode = active;

    if (dx != 0 || dy != 0) {
        p->x += dx;
        p->y += dy;

        // Open walkable map for testing: only clamp to outer world edges
        if (p->x < 0) p->x = 0;
        if (p->x > world_w - PLAYER_W) p->x = world_w - PLAYER_W;
        if (p->y < 0) p->y = 0;
        if (p->y > world_h - PLAYER_H) p->y = world_h - PLAYER_H;

        int anim_idx = (active == MOVE_BIKE) ? 3 : ((active == MOVE_RUN) ? 2 : 1);
        int count = PLAYER_ANIMS[anim_idx][p->dir].count;
        if (count <= 0) count = 1;

        p->step_tick++;
        if (p->step_tick >= step_limit) {
            p->step_tick = 0;
            p->step_frame = (p->step_frame + 1) % count;
        }
        return 1;
    }

    if (p->step_frame != 0 || p->step_tick != 0) {
        p->step_frame = 0;
        p->step_tick = 0;
        return 1;
    }

    return 0;
}

void player_get_camera(const Player* p, int world_w, int world_h, int* cam_x, int* cam_y) {
    int cx = p->x + (PLAYER_W / 2) - 128;
    int cy = p->y + (PLAYER_H / 2) - 96;
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    if (cx > world_w - 256) cx = world_w - 256;
    if (cy > world_h - 192) cy = world_h - 192;
    *cam_x = cx;
    *cam_y = cy;
}

void player_draw(u16* fb, const Player* p, int cam_x, int cam_y) {
    int dir = p->dir;
    if (dir < 0 || dir >= PLAYER_DIRS) dir = 0;

    int is_moving = (p->step_tick != 0 || p->step_frame != 0);
    int anim_idx = 0; // idle
    if (p->bike_equipped) {
        anim_idx = 3; // bike
    } else if (is_moving) {
        anim_idx = (p->mode == MOVE_RUN) ? 2 : 1; // run or walk
    }

    int count = PLAYER_ANIMS[anim_idx][dir].count;
    int frame = (count > 0) ? (p->step_frame % count) : 0;
    const u16* sprite = PLAYER_ANIMS[anim_idx][dir].frames[frame];
    if (!sprite) return;

    int sx = p->x - cam_x;
    int sy = p->y - cam_y;

    for (int y = 0; y < PLAYER_H; y++) {
        for (int x = 0; x < PLAYER_W; x++) {
            u16 color = sprite[y * PLAYER_W + x];
            if (color != 0) {
                m_put_px(fb, sx + x, sy + y, color);
            }
        }
    }
}
