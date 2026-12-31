#include <nds.h>
#include <stdio.h>

int main(void) {
    // 1. Both screens bright colors FIRST (proven working!)
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    BG_PALETTE[0] = RGB15(2, 8, 22);       // Top = Blue
    BG_PALETTE_SUB[0] = RGB15(2, 20, 8);   // Bottom = Green

    // 2. Now try consoleDemoInit()
    consoleDemoInit();

    // 3. Re-apply green AFTER consoleDemoInit()
    // If it stays black, consoleDemoInit() is the exact culprit!
    BG_PALETTE_SUB[0] = RGB15(2, 20, 8);

    // 4. Turn top screen RED if we make it past consoleDemoInit()
    BG_PALETTE[0] = RGB15(28, 4, 4);

    iprintf("\n   HELLO FROM DS!\n");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        if (keysDown() & KEY_START) break;
    }

    return 0;
}
