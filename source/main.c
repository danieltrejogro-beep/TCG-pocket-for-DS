#include <nds.h>
#include "bg.h"
#include "logo.h"
#include "cards.h"

static void fill_screen(u16* buf, u16 color) {
    for (int i = 0; i < 256 * 192; i++) {
        buf[i] = color;
    }
}

int main(void) {
    irqEnable(IRQ_VBLANK);
    powerOn(POWER_ALL_2D);
    lcdMainOnTop();

    // --- TOP SCREEN ---
    videoSetMode(MODE_5_2D | DISPLAY_BG2_ACTIVE);
    vramSetBankA(VRAM_A_MAIN_BG);
    REG_BG2CNT = BG_BMP16_256x256 | BG_BMP_BASE(0);
    REG_BG2PA = 1 << 8;
    REG_BG2PB = 0;
    REG_BG2PC = 0;
    REG_BG2PD = 1 << 8;
    REG_BG2X = 0;
    REG_BG2Y = 0;
    u16* fb = BG_BMP_RAM(0);

    // --- BOTTOM SCREEN ---
    videoSetModeSub(MODE_5_2D | DISPLAY_BG2_ACTIVE);
    vramSetBankC(VRAM_C_SUB_BG);
    REG_BG2CNT_SUB = BG_BMP16_256x256 | BG_BMP_BASE(0);
    REG_BG2PA_SUB = 1 << 8;
    REG_BG2PB_SUB = 0;
    REG_BG2PC_SUB = 0;
    REG_BG2PD_SUB = 1 << 8;
    REG_BG2X_SUB = 0;
    REG_BG2Y_SUB = 0;
    u16* sub_fb = BG_BMP_RAM_SUB(0);

    u16 gold  = RGB15(31, 25, 6)  | BIT(15);
    u16 white = RGB15(31, 31, 31) | BIT(15);
    u16 red   = RGB15(31, 0, 0)   | BIT(15);
    u16 green = RGB15(0, 31, 0)   | BIT(15);

    fill_screen(fb, gold);
    fill_screen(sub_fb, white);

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        u32 down = keysDown();
        if (down & KEY_A) {
            fill_screen(fb, red);
            fill_screen(sub_fb, green);
        } else if (down & KEY_B) {
            fill_screen(fb, gold);
            fill_screen(sub_fb, white);
        }
    }

    return 0;
}
