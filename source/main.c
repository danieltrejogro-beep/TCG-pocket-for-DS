#include <nds.h>
#include <string.h>
#include "movement.h"
#include "world.h"

static u16 backbuffer[256 * 192];

int main(void) {
    // Set main screen to Mode 5 (256x192 16-bit direct bitmap)
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16* vram_fb = bgGetGfxPtr(bg);

    world_init();

    // Start on the open dirt plaza in front of the shop (tile 10, 6)
    Player player;
    player_init(&player, 10 * TILE_SIZE, 6 * TILE_SIZE);

    int cam_x = 0;
    int cam_y = 0;
    int frame_tick = 0;

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        u32 held = keysHeld();

        player_update(&player, held, WORLD_W, WORLD_H);
        player_get_camera(&player, WORLD_W, WORLD_H, &cam_x, &cam_y);

        // Render world ground, trees/shop, and player to offscreen buffer
        world_draw_ground(backbuffer, cam_x, cam_y, frame_tick);
        world_draw_props(backbuffer, cam_x, cam_y);
        player_draw(backbuffer, &player, cam_x, cam_y);

        // Copy cleanly to VRAM to avoid tearing
        memcpy(vram_fb, backbuffer, sizeof(backbuffer));

        frame_tick++;
    }

    return 0;
}
