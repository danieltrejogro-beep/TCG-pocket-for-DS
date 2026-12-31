#include <nds.h>

int main(void) {
    // Turn on 2D display modes
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    // Force solid colors directly to the screen palette (no fonts/console needed)
    // Top screen = bright blue, Bottom screen = bright green
    BG_PALETTE[0] = RGB15(0, 10, 31);
    BG_PALETTE_SUB[0] = RGB15(0, 31, 10);

    // Keep the DS running
    while (1) {
        swiWaitForVBlank();
    }

    return 0;
}
