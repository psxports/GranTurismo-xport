#include "batch.h"
#include "xport_trace.h"

sint32 sub_80044B28(void)
{
    uint32 input;
    sint32 selected, result;
    FUNCTION_MARKER(0x80044B28, "GTMAIN.EXE");
    input = r_u32(0x800BDD08);
    gtmain_menu_stream_check();
    if (!r_s8(input)) return 0;
    if (r_s8(0x800B5376)) {
        gtmain_player_configuration_build();
        w_u8(0x800B5376, 0);
    }
    gtmain_menu_flags(1);
    selected = gtmain_menu_selector_input(0x80092C28, input + 2);
    switch (selected) {
    case -2:
    case 4:
        gtmain_menu_sound(4);
        return 1;
    case 0:
        gtmain_menu_sound(4);
        gtmain_menu_push(0x80092CB4);
        return 3;
    case 1:
        gtmain_menu_sound(4);
        gtmain_menu_push(0x80092CF8);
        return 3;
    case 2:
    case 3:
        if (selected == 3) w_u8(0x800B5376, 1);
        gtmain_menu_sound(4);
        result = gtmain_native_settings_action(selected == 2);
        gtmain_menu_sound(result > 0 ? 5 : 6);
        return 0;
    default:
        return 0;
    }
}
