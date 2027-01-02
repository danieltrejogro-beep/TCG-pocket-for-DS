#include "movement.h"
#include "player.h"
#include "world.h"

static inline void m_put_px(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 256 && y >= 0 && y < 192) {
        fb[y * 256 + x] = c;
    }
}

static int read_dpad_dir(u32 held) {
    if (held & KEY_LEFT)  return 2;
    if (held & KEY_RIGHT) return 3;
    if (held & KEY_UP)    return 1;
    if (held & KEY_DOWN)  return 0;
    return -1;
}

static void draw_player_shadow(u16* fb, int cx, int cy, int rx, int ry) {
    u16 shadow_col = RGB15(4, 7, 5) | BIT(15);
    for (int dy = -ry; dy <= ry; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            if ((dx * dx) * (ry * ry) + (dy * dy) * (rx * rx) <= (rx * rx) * (ry * ry)) {
                m_put_px(fb, cx + dx, cy + dy, shadow_col);
            }
        }
    }
}

void player_init(Player* p, int start_x, int start_y) {
    p->x = (start_x / 16) * 16;
    p->y = (start_y / 16) * 16;
    p->dir = 0;
    p->moving = 0;
    p->running = 0;
    p->step_px = 0;
    p->step_parity = 0;
    p->turn_delay = 0;
    p->queued_dir = -1;
    p->was_moving = 0;
    p->jumping = 0;
}

int player_update(Player* p, u32 held, int world_w, int world_h) {
    int want_run = (held & KEY_B) ? 1 : 0;
    int held_dir = read_dpad_dir(held);

    // If currently mid-step, buffer only a *different* direction pressed
    if (p->moving && held_dir != -1) {
        p->queued_dir = (held_dir != p->dir) ? held_dir : -1;
    }

    if (!p->moving) {
        // Use the buffered corner direction first, otherwise live D-Pad
        int want_dir = (p->queued_dir != -1) ? p->queued_dir : held_dir;
        p->queued_dir = -1;

        if (want_dir == -1) {
            p->running = 0;
            p->turn_delay = 0;
            p->was_moving = 0;
            return 0;
        }

        if (p->dir != want_dir) {
            p->dir = want_dir;

            if (p->was_moving) {
                // Continuous movement (0-frame turn delay, just like Emerald!)
                p->turn_delay = 0;
            } else {
                // Turning from a complete standstill: classic 8-frame turn-in-place
                p->turn_delay = 8;
                p->running = want_run;
                return 1;
            }
        }

        if (p->turn_delay > 0) {
            p->turn_delay--;
            return 0;
        }

        int nx = p->x;
        int ny = p->y;
        if (p->dir == 2) nx -= 16;
        if (p->dir == 3) nx += 16;
        if (p->dir == 1) ny -= 16;
        if (p->dir == 0) ny += 16;

        // Facing down into a ledge with free ground behind it: hop over
        int jump = (p->dir == 0 && world_is_ledge(nx, ny) &&
                    !world_is_blocked(nx, ny + 16));

        if (nx < 0 || nx > world_w - 16 || ny < 0 || ny > world_h - 16 ||
            (!jump && world_is_blocked(nx, ny))) {
            p->running = 0;
            p->was_moving = 0;
            return 1;
        }

        p->moving = 1;
        p->was_moving = 1;
        p->running = want_run;
        p->step_px = 0;
        p->jumping = jump;
        if (jump) p->running = 0;
    } else {
        // Allow toggling B-run immediately even mid-step
        p->running = want_run;
    }

    // Classic GBA Emerald speeds at 60 FPS:
    // Walk = 1 px/frame (16 frames/tile)
    // Run  = 2 px/frame (8 frames/tile -> 32 frames per 2x2 circle)
    int length = p->jumping ? 32 : 16;
    if (p->jumping) p->running = 0;
    int step = p->running ? 2 : 1;
    if (p->step_px + step > length) step = length - p->step_px;

    if (p->dir == 2) p->x -= step;
    if (p->dir == 3) p->x += step;
    if (p->dir == 1) p->y -= step;
    if (p->dir == 0) p->y += step;

    p->step_px += step;

    if (p->step_px >= length) {
        p->jumping = 0;
        p->step_px = 0;
        p->moving = 0;
        p->step_parity ^= 1;
        // Keep was_moving = 1 so the very next frame pivots with 0 extra frames
    }

    return 1;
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

    int anim_idx = 0; // 0=idle, 1=walk, 2=run
    int frame = 0;
    int bob_y = 0;

    if (p->moving) {
        if (p->running) {
            anim_idx = 2;
            int count = PLAYER_ANIMS[2][dir].count;
            // Spread the 4 run frames smoothly across 2 tiles (1 pose per 8px)
            int run_phase = (p->step_parity * 2) + (p->step_px >= 8 ? 1 : 0);
            frame = run_phase % (count > 0 ? count : 1);
            bob_y = (p->step_px < 8) ? 1 : 0;
        } else {
            // Walk: crisp alternating left/right stride across the 16px tile
            anim_idx = 1;
            int count = PLAYER_ANIMS[1][dir].count;
            if (p->step_px < 12) {
                frame = (p->step_parity == 0) ? 0 : ((count > 2) ? 2 : ((count > 1) ? 1 : 0));
                bob_y = 1;
            } else {
                anim_idx = 0;
                frame = 0;
                bob_y = 0;
            }
        }
    }

    // Arc of the ledge hop (the shadow stays on the ground)
    if (p->jumping) bob_y = -(p->step_px * (32 - p->step_px)) / 22;

    int count = PLAYER_ANIMS[anim_idx][dir].count;
    if (count > 0) frame %= count;
    const u16* sprite = PLAYER_ANIMS[anim_idx][dir].frames[frame];
    if (!sprite) return;

        int sx = p->x - cam_x + (16 - PLAYER_W) / 2;
        int sy = p->y - cam_y + (16 - PLAYER_H) - 2;

    draw_player_shadow(fb, sx + (PLAYER_W / 2), sy + PLAYER_H - 2, 6, 2);

    for (int y = 0; y < PLAYER_H; y++) {
        for (int x = 0; x < PLAYER_W; x++) {
            u16 color = sprite[y * PLAYER_W + x];
            if (color != 0) {
                m_put_px(fb, sx + x, sy + y + bob_y, color);
            }
        }
    }
}
