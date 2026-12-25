#include "batch.h"

uint32 sub_8004172C(uint32 state, uint32 port, uint32 slot)
{
    uint32 present = 1u << (slot & 31);
    uint32 entry = state + 16 + slot * 8;
    uint32 sdk_state, actuators, request;
    FUNCTION_MARKER(0x8004172C, "GTMENU.EXE");
    sdk_state = (uint8)PadGetState((sint32)port);
    w_u8(entry, sdk_state);
    actuators = r_u8(entry + 1);
    if (sdk_state == 2) actuators = 1;
    else if (!sdk_state) { present = 0; actuators = 0; }
    else if (sdk_state == 6) actuators = PadInfoAct((sint32)port, -1, 0);
    request = r_u8(entry + 2);
    w_u8(entry + 1, actuators);
    if (!request) return present;
    {
        uint32 small = r_u8(entry + 3), large = r_u8(entry + 4);
        if (actuators == 1) {
            if (!small) small = large >= 97;
            large = small;
            small = 64;
        }
        w_u8(entry + 5, small);
        w_u8(entry + 6, large);
        PadSetAct((sint32)port, psx_addr(entry + 5, 2), 2);
    }
    if (sdk_state == 0 || sdk_state == 2)
        w_u8(entry + 2, 0);
    else if (sdk_state == 6 && PadSetActAlign((sint32)port, psx_addr(0x8007B558, 6)))
        w_u8(entry + 2, 0);
    return present;
}
