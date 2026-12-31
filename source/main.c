#include <nds.h>
#include <stdio.h>

PrintConsole topScreen;
PrintConsole bottomScreen;

int main(void) {
    // 1. Exact working setup from the blue/green test
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    // 2. Initialize BOTH consoles with built-in default font
    consoleInit(&topScreen, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    // 3. Set bright blue & dark blue AFTER consoleInit so it isn't overwritten
    BG_PALETTE[0] = RGB15(2, 8, 22);
    BG_PALETTE_SUB[0] = RGB15(1, 5, 14);

    // Wait one frame for hardware to settle
    swiWaitForVBlank();

    int state = 0; // 0 = LOADING, 1 = TITLE, 2 = MENU
    int frameCount = 0;

    consoleSelect(&topScreen);
    iprintf("\x1b[7;10HLOADING...");
    consoleSelect(&bottomScreen);
    iprintf("\x1b[9;6HInitializing DS...");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCount++;

        int down = keysDown();

        if (state == 0) {
            int percent = (frameCount * 100) / 120;
            if (percent > 100) percent = 100;

            if (frameCount % 6 == 0) {
                int filled = percent / 10;
                consoleSelect(&topScreen);
                iprintf("\x1b[10;6H[");
                for (int i = 0; i < 10; i++) {
                    iprintf(i < filled ? "#" : "-");
                }
                iprintf("] %3d%%", percent);
            }

            if (frameCount >= 130) {
                state = 1;
                frameCount = 0;
                consoleSelect(&topScreen);
                consoleClear();
                iprintf("\x1b[4;2H============================");
                iprintf("\x1b[6;6HPOKEMON TCG POCKET");
                iprintf("\x1b[7;10HFOR DS");
                iprintf("\x1b[9;2H============================");
                iprintf("\x1b[13;8Hv0.1 Prototype");

                consoleSelect(&bottomScreen);
                consoleClear();
            }
        }
        else if (state == 1) {
            consoleSelect(&bottomScreen);
            if ((frameCount / 30) % 2 == 0) {
                iprintf("\x1b[10;10HPRESS START");
            } else {
                iprintf("\x1b[10;10H           ");
            }

            if ((down & KEY_START) || (down & KEY_A) || (down & KEY_TOUCH)) {
                state = 2;
                consoleSelect(&topScreen);
                consoleClear();
                iprintf("\x1b[2;2H=== MAIN HUB ===");
                iprintf("\x1b[5;2HBalance: $15");
                iprintf("\x1b[7;2HNext +$5 in: 5:00");

                consoleSelect(&bottomScreen);
                consoleClear();
                iprintf("\x1b[3;2H[ MENU COMING NEXT ]");
                iprintf("\x1b[7;2HPress SELECT to return");
                iprintf("\x1b[9;2Hto the Title Screen.");
            }
        }
        else if (state == 2) {
            if (down & KEY_SELECT) {
                state = 1;
                frameCount = 0;
                consoleSelect(&topScreen);
                consoleClear();
                iprintf("\x1b[4;2H============================");
                iprintf("\x1b[6;6HPOKEMON TCG POCKET");
                iprintf("\x1b[7;10HFOR DS");
                iprintf("\x1b[9;2H============================");
                iprintf("\x1b[13;8Hv0.1 Prototype");
                consoleSelect(&bottomScreen);
                consoleClear();
            }
        }
    }

    return 0;
}
