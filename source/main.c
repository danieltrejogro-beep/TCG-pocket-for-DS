#include <nds.h>

int main(void) {
    // Direct LCD framebuffer mode on top screen (no bgInit, no consoleInit!)
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    // Bottom screen = proven working green
    videoSetModeSub(MODE_0_2D);
    BG_PALETTE_SUB[0] = RGB15(0, 31, 10);

    // Paint the entire top screen dark blue directly to VRAM_A
    u16* fb = VRAM_A;
    u16 blue = RGB15(2, 6, 20) | BIT(15);
    u16 gold = RGB15(31, 24, 4) | BIT(15);

    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = blue;
    }

    // Draw a solid gold loading bar rectangle right in the center
    for (int y = 85; y < 107; y++) {
        for (int x = 40; x < 216; x++) {
            fb[y * 256 + x] = gold;
        }
    }

    while (1) {
        swiWaitForVBlank();
    }

    return 0;
}
