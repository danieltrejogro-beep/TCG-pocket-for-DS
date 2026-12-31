#include <nds.h>
#include "logo.h"

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    videoSetModeSub(MODE_0_2D);
    BG_PALETTE_SUB[0] = RGB15(5, 8, 11);

    u16* fb = VRAM_A;
    for (int i = 0; i < 256 * 192; i++) {
        fb[i] = _1798685324743[i] | BIT(15);
    }

    while (1) {
        while (REG_VCOUNT >= 192);
        while (REG_VCOUNT < 192);
    }

    return 0;
}
