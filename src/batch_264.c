#include "batch.h"

uint32 sub_80078C94(void)
{
    FUNCTION_MARKER(0x80078C94, "GTMAIN.EXE");
    w_u8(0x800994C1u, 4);
    w_u8(0x800994C8u, 0);
    w_u8(0x800994C3u, 1);
    w_u8(0x800994C4u, 0);
    return gtmain_cd_directory_reset();
}

uint32 sub_8003E8BC(void)
{
    FUNCTION_MARKER(0x8003E8BC, "GTMENU.EXE");
    w_u8(0x80073E29u, 4);
    w_u8(0x80073E30u, 0);
    w_u8(0x80073E2Bu, 1);
    w_u8(0x80073E2Cu, 0);
    return sub_80030680();
}

uint32 sub_8002FB98(void)
{
    FUNCTION_MARKER(0x8002FB98, "GTOS.EXE");
    w_u8(0x8004F6A5u, 4);
    w_u8(0x8004F6ACu, 0);
    w_u8(0x8004F6A7u, 1);
    w_u8(0x8004F6A8u, 0);
    return sub_8003121C();
}

uint32 sub_80012C14(void)
{
    FUNCTION_MARKER(0x80012C14, "SCUS_941.94");
    w_u8(0x80036239u, 4);
    w_u8(0x80036240u, 0);
    w_u8(0x8003623Bu, 1);
    w_u8(0x8003623Cu, 0);
    return sub_8001230C();
}

uint32 sub_8006FB2C(uint8 event, uint32 flags)
{
    FUNCTION_MARKER(0x8006FB2C, "GTMAIN.EXE");
    if (event != 5) {
        return 5;
    }
    if ((flags & 16u) != 0) {
        (void)sub_80078C94();
        return gtmain_stream_callbacks_restore();
    }
    if ((flags & 1u) == 0) {
        return 15;
    }
    if (r_u8(0x800994C2u) == 15) {
        w_u8(0x800994C2u, 16);
        return 16;
    }
    return gtmain_stream_stop_request();
}

uint32 sub_80030A7C(uint8 status, uint32 response)
{
    FUNCTION_MARKER(0x80030A7C, "GTOS.EXE");
    if (status != 5) {
        return 5;
    }
    if ((response & 16u) != 0) {
        (void)sub_8002FB98();
        return sub_800308BC();
    }
    if ((response & 1u) == 0) {
        return 15;
    }
    if (r_u8(0x8004F6A6u) == 15) {
        w_u8(0x8004F6A6u, 16);
        return 16;
    }
    return sub_80030978();
}

