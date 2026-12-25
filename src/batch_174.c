#include "batch.h"

/* original GTOS.EXE:8001B338, full MIPS and pseudocode */
uint32 sub_8001B338(void)
{
    sint32 competitor;
    uint32 entry = 0x8004E1DC;
    FUNCTION_MARKER(0x8001B338, "GTOS.EXE");
    for (competitor = 4; competitor < 8; ++competitor) {
        if (sub_80023C00(competitor))
            w_u8(entry, r_u8(entry) & 63);
        else
            w_u8(entry, r_u8(entry) | 64);
        entry += 12;
    }
    gtos_arcade_track_preview_initialize();
    if (r_s8(0x800787D1) == 6) {
        gtmain_menu_parameter_selector_reset(0x8004E250);
        sub_80019758(44);
        gtos_arcade_track_preview_request(r_u8(0x8004E21C));
    } else {
        gtmain_menu_parameter_selector_reset(0x8004E20C);
        sub_80019758(36);
        gtos_arcade_track_preview_request(r_u8(0x8004E184));
    }
    return 0;
}
