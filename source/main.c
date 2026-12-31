int main(void) {
    powerOn(POWER_ALL_2D);
    irqEnable(IRQ_VBLANK);
    REG_DISPSTAT |= DISP_VBLANK_IRQ;   // ← important for libnds 2.x

    lcdMainOnTop();

    // Top screen – framebuffer
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);
    u16* fb = VRAM_A;

    // Bottom screen – 16-bit bitmap
    videoSetModeSub(MODE_5_2D | DISPLAY_BG2_ACTIVE);
    vramSetBankC(VRAM_C_SUB_BG);
    REG_BG2CNT_SUB = BG_BMP16_256x256 | BG_BMP_BASE(0);
    REG_BG2PA_SUB = 1 << 8;
    REG_BG2PB_SUB = 0;
    REG_BG2PC_SUB = 0;
    REG_BG2PD_SUB = 1 << 8;
    REG_BG2X_SUB  = 0;
    REG_BG2Y_SUB  = 0;
    u16* sub_fb = BG_BMP_RAM_SUB(0);

    // colours …
    // state variables …

    // initial draw
    draw_title_top(fb, outer, gold);
    draw_text_centered(fb, "PRESS START", 146, 2, white, outer);
    draw_card_static(sub_fb, display_card, sub_bg_col);

    const u32 START_MASK = KEY_A | KEY_B | KEY_X | KEY_Y |
                           KEY_START | KEY_SELECT | KEY_L | KEY_R;

    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        u32 down = keysDown();

        // --- your existing state machine stays exactly the same ---
        if (state == STATE_TITLE) {
            // …
        } else if (state == STATE_MENU) {
            // …
        } else if (state == STATE_BINDER) {
            // …
        }
    }

    return 0;
}
