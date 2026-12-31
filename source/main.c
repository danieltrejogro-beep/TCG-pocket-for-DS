#include <nds.h>
#include "logo.h"

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    // Bottom screen backdrop
    videoSetModeSub(MODE_0_2D);
    BG_PALETTE_SUB[0] = RGB15(5, 8, 11);

    u16* fb = VRAM_A;

    // Sky-blue background on top screen
    u16 sky = RGB15(13, 24, 31) | BIT(15);
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = sky;
    }

    // Center the logo horizontally and near the top
    int startX = (256 - LOGO_W) / 2;
    int startY = 20;

    for (int y = 0; y < LOGO_H; y++) {
        for (int x = 0; x < LOGO_W; x++) {
            u16 color = logo_data[y * LOGO_W + x];
            if (color != 0) {
                int px = startX + x;
                int py = startY + y;
                if (px >= 0 && px < 256 && py >= 0 && py < 192) {
                    fb[py * 256 + px] = color;
                }
            }
        }
    }

    while (1) {
        while (REG_VCOUNT >= 192);
        while (REG_VCOUNT < 192);
    }

    return 0;
}
