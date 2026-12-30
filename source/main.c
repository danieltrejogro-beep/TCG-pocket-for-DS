#include <nds.h>
#include <stdio.h>

int main(void) {
    // Initialize the top screen as a text console
    consoleDemoInit();

    iprintf("\x1b[2;2H==============================\n");
    iprintf("\x1b[3;2H  POKEMON TCG POCKET FOR DS   \n");
    iprintf("\x1b[4;2H==============================\n");
    iprintf("\x1b[7;2HCloud build worked!\n");
    iprintf("\x1b[9;2HBalance: $15\n");
    iprintf("\x1b[11;2HPress START to exit.\n");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        if (keysDown() & KEY_START) break;
    }

    return 0;
}
