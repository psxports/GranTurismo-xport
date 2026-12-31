#include "batch.h"

/* original GTOS.EXE:80013BA0; descriptor callbacks have no semantic arguments */
uint32 sub_80013BA0(uint32 callback)
{
    FUNCTION_MARKER(0x80013BA0, "GTOS.EXE");

    switch (callback) {
    case 0x80012190: return sub_80012190();
    case 0x800123B4: return sub_800123B4();
    case 0x800146AC: return gtmain_menu_default_callback();
    case 0x80017C5C: return sub_80017C5C();
    case 0x80017CCC: return sub_80017CCC();
    case 0x80017CE8: return sub_80017CE8();
    case 0x80017D08: return sub_80017D08();
    case 0x80017D3C: return sub_80017D3C();
    case 0x80019BA8: return sub_80019BA8();
    case 0x80019E70: return sub_80019E70();
    case 0x80019EA0: return sub_80019EA0();
    case 0x80019EE0: return sub_80019EE0();
    case 0x8001A014: return sub_8001A014();
    case 0x8001A050: return sub_8001A050();
    case 0x8001A07C: return sub_8001A084(r_u32(0x80078588));
    case 0x8001A290: return sub_8001A290();
    case 0x8001A2F8: return sub_8001A2F8();
    case 0x8001AA2C: return sub_8001AA2C();
    case 0x8001AB3C: return sub_8001AB3C();
    case 0x8001AB74: return sub_8001AB7C(r_s8(0x800787D1));
    case 0x8001B338: return sub_8001B338();
    case 0x8001BA1C: return sub_8001BA1C();
    case 0x8001C1FC: return sub_8001C1FC();
    case 0x8001C2C0: return sub_8001C2C0();
    case 0x8001CC94: return sub_8001CC94();
    case 0x8001DD9C: return sub_8001DD9C();
    case 0x8001DE18: return gtos_native_replay_menu_tick();
    case 0x8001E0DC: return gtos_native_replay_menu_initialize();
    case 0x800229B8: return sub_800229B8();
    case 0x800229EC: return sub_800229EC();
    case 0x800235E8: return sub_800235E8();
    case 0x80023B5C: return sub_80023B5C();
    case 0x80023BE0: return sub_80023BE0();
    case 0x80028088: return sub_80028088();
    case 0x80028324: return sub_80028324();
    default:
        /* foreign or retired tokens are outside the reviewed descriptor domain */
        return gt_draft_unresolved_call(callback, 0, 0, 0, 0, 0, 0, 0, 0);
    }
}
