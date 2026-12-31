#include <nds.h>
#include <stdio.h>

PrintConsole topScreen;
PrintConsole bottomScreen;

typedef enum {
    STATE_LOADING,
    STATE_TITLE,
    STATE_MENU
} GameState;

void drawLoadingBar(int percent) {
    int filled = percent / 10; // 10 blocks total
    consoleSelect(&topScreen);
    iprintf("\x1b[10;6H[");
    for (int i = 0; i < 10; i++) {
        if (i < filled) iprintf("#");
        else iprintf("-");
    }
    iprintf("] %3d%%", percent);
}

void setupTitleScreen(void) {
    consoleSelect(&topScreen);
    consoleClear();
    BG_PALETTE[0] = RGB15(2, 6, 18); // Classic deep blue

    iprintf("\x1b[4;2H============================");
    iprintf("\x1b[6;6HPOKEM\xE9N TCG POCKET");
    iprintf("\x1b[7;10HFOR DS");
    iprintf("\x1b[9;2H============================");
    iprintf("\x1b[13;8Hv0.1 Prototype");

    consoleSelect(&bottomScreen);
    consoleClear();
    BG_PALETTE_SUB[0] = RGB15(1, 4, 12); // Darker matching blue
}

void setupMenuScreen(void) {
    consoleSelect(&topScreen);
    consoleClear();
    BG_PALETTE[0] = RGB15(2, 8, 16);

    iprintf("\x1b[2;2H=== MAIN HUB ===");
    iprintf("\x1b[5;2HBalance: $15");
    iprintf("\x1b[7;2HNext +$5 in: 5:00");

    consoleSelect(&bottomScreen);
    consoleClear();
    BG_PALETTE_SUB[0] = RGB15(2, 10, 8);

    iprintf("\x1b[3;2H[ MENU COMING NEXT ]");
    iprintf("\x1b[7;2HPress SELECT to return");
    iprintf("\x1b[9;2Hto the Title Screen.");
}

int main(void) {
    // 1. Display modes & VRAM (proven working in melonDS)
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    // 2. Initialize text consoles on both screens
    consoleInit(&topScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    GameState state = STATE_LOADING;
    int frameCount = 0;

    // Initial loading screen look
    BG_PALETTE[0] = RGB15(1, 1, 3);
    BG_PALETTE_SUB[0] = RGB15(1, 1, 3);

    consoleSelect(&topScreen);
    iprintf("\x1b[7;11HLOADING...");
    consoleSelect(&bottomScreen);
    iprintf("\x1b[9;6HInitializing DS...");

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        frameCount++;

        int down = keysDown();

        if (state == STATE_LOADING) {
            // Animate from 0% to 100% over ~120 frames (2 seconds)
            int percent = (frameCount * 100) / 120;
            if (percent > 100) percent = 100;

            if (frameCount % 6 == 0) {
                drawLoadingBar(percent);
            }

            if (frameCount >= 130) {
                state = STATE_TITLE;
                frameCount = 0;
                setupTitleScreen();
            }
        }
        else if (state == STATE_TITLE) {
            // Blink "PRESS START" every 30 frames (half second)
            consoleSelect(&bottomScreen);
            if ((frameCount / 30) % 2 == 0) {
                iprintf("\x1b[10;10HPRESS START");
            } else {
                iprintf("\x1b[10;10H           ");
            }

            // Advance with START, A, or Touch
            if ((down & KEY_START) || (down & KEY_A) || (down & KEY_TOUCH)) {
                state = STATE_MENU;
                setupMenuScreen();
            }
        }
        else if (state == STATE_MENU) {
            if (down & KEY_SELECT) {
                state = STATE_TITLE;
                frameCount = 0;
                setupTitleScreen();
            }
        }
    }

    return 0;
}
