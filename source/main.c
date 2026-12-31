#include <nds.h>
#include "logo.h"

static inline u16 rgb565_to_ds(u16 c) {
    u16 r = (c >> 11) & 0x1F;
    u16 g = (c >> 6)  & 0x1F; // drop 1 green bit (6-bit -> 5-bit)
    u16 b = c & 0x1F;
    return RGB15(r, g, b) | BIT(15);
}

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    videoSetModeSub(MODE_0_2D);
    BG_PALETTE_SUB[0] = RGB15(5, 8, 11);

    u16* fb = VRAM_A;
    int total = 256 * 192;
    int len = sizeof(_1798685324743) / sizeof(_1798685324743[0]);
    if (len < total) total = len; // prevents reading static past the array!

    for (int i = 0; i < total; i++) {
        fb[i] = rgb565_to_ds(_1798685324743[i]);
    }

    while (1) {
        while (REG_VCOUNT >= 192);
        while (REG_VCOUNT < 192);
    }

    return 0;
}
