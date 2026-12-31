#include <nds.h>
#include <stdio.h>

int main(void) {
    // Top screen = bright blue (proven working!)
    videoSetMode(MODE_0_2D);
    BG_PALETTE[0] = RGB15(2, 8, 22);

    // Bottom screen = official libnds one-liner console
    consoleDemoInit();

    iprintf("\x1b[4;4HHELLO FROM DS!");
    iprintf("\x1b[7;4HIf you see this,");
    iprintf("\x1b[8;4Htext works!");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        if (keysDown() & KEY_START) break;
    }

    return 0;
}
