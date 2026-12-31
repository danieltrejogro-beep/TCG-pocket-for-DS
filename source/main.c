#include <nds.h>
#include <stdio.h>

PrintConsole topScreen;
PrintConsole bottomScreen;

int main(void) {
    // 1. Explicitly set video modes for BOTH screens
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    // 2. Map VRAM banks for both text consoles
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    // 3. Initialize both consoles cleanly
    consoleInit(&topScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    // Set dark blue background color so we know it rendered (not blank white)
    BG_PALETTE[0] = RGB15(2, 4, 10);
    BG_PALETTE_SUB[0] = RGB15(3, 6, 12);

    // Draw on TOP screen
    consoleSelect(&topScreen);
    iprintf("\x1b[2;2H==============================\n");
    iprintf("\x1b[3;2H  POKEMON TCG POCKET FOR DS   \n");
    iprintf("\x1b[4;2H==============================\n");
    iprintf("\x1b[7;2HBalance: $15\n");
    iprintf("\x1b[9;2HNext +$5 in: 5:00\n");

    // Draw on BOTTOM screen
    consoleSelect(&bottomScreen);
    iprintf("\x1b[3;4H[ TOP & BOTTOM OK! ]\n");
    iprintf("\x1b[7;2HTap screen or press A\n");
    iprintf("\x1b[9;2Hto add +$5 test!\n");
    iprintf("\x1b[12;2HPress START to exit.\n");

    int balance = 15;
    int frameCount = 0;

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCount++;

        // Every 60 frames (~1 second), update countdown
        if (frameCount % 60 == 0) {
            int secondsPassed = (frameCount / 60) % 300;
            int secondsLeft = 300 - secondsPassed;
            if (secondsPassed == 0 && frameCount > 0) {
                balance += 5;
            }

            consoleSelect(&topScreen);
            iprintf("\x1b[7;2HBalance: $%d   \n", balance);
            iprintf("\x1b[9;2HNext +$5 in: %d:%02d  \n", secondsLeft / 60, secondsLeft % 60);
        }

        // Quick manual test: press A or tap touch screen for +$5
        if ((keysDown() & KEY_A) || (keysDown() & KEY_TOUCH)) {
            balance += 5;
            consoleSelect(&topScreen);
            iprintf("\x1b[7;2HBalance: $%d   \n", balance);
        }

        if (keysDown() & KEY_START) break;
    }

    return 0;
}
