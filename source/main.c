#include <nds.h>
#include <stdio.h>

int main(void) {
    // Top screen = bright blue
    videoSetMode(MODE_0_2D);
    BG_PALETTE[0] = RGB15(2, 8, 22);

    // Bottom screen = official console
    consoleDemoInit();
    BG_PALETTE_SUB[0] = RGB15(2, 12, 6); // dark green background

    // IMPORTANT: '\n' flushes text to the DS screen!
    iprintf("\x1b[4;4HHELLO FROM DS!\n");
    iprintf("\x1b[7;4HIf you see this,\n");
    iprintf("\x1b[8;4Htext works!\n");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        if (keysDown() & KEY_START) break;
    }

    return 0;
}
