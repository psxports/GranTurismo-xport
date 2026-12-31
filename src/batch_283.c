#include "batch.h"

sint32 sub_8004131C(uint32 state, uint32 packet)
{
    uint32 buttons = 0u;
    uint32 repeated = 0u;
    uint32 button;
    uint32 readable;

    FUNCTION_MARKER(0x8004131C, "GTMENU.EXE");
    readable = packet && !r_u8(packet);
    if (readable)
    {
        uint32 family;

        buttons = (uint16)~r_u16(packet + 2u);
        family = r_u8(packet + 1u) & 0xF0u;
        readable = family != 0x10u && family != 0x30u && family != 0x60u;
        if (family == 0x20u)
        {
            uint32 first = r_u8(packet + 5u);
            uint32 second = r_u8(packet + 6u);
            uint32 third = r_u8(packet + 7u);

            if (first >= 104u)
            {
                buttons |= 0x4000u;
            }
            if (second >= 104u)
            {
                buttons |= 0x8000u;
            }
            if (third >= 104u)
            {
                buttons |= 0x0400u;
            }
        }
    }
    if (readable)
    {
        (void)gtend_controller_buttons_update(state, buttons);
    }
    else
    {
        buttons = 0u;
        gtmenu_input_prefix_clear(state);
    }
    for (button = 0u; button < 16u; ++button)
    {
        uint32 bit = 1u << button;
        sint32 repeat = gtend_controller_repeat(state + 10u + 4u * button, buttons & bit);

        repeated |= bit & (uint32)repeat;
    }
    w_u16(state + 8u, (uint16)repeated);
    return 0;
}
