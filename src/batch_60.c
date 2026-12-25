#include "batch.h"
#include <stdio.h>

sint32 sub_80012504_gtos(uint8 restore)
{
    FUNCTION_MARKER(0x80012504, "GTOS.EXE");
    w_u8(0x8004DA21, restore);
    sub_80017B70(0x8004DA58);
    sub_80017F54(0x80078590, 0x8004DD28);
    sub_800123D4();
    sub_80029D78();
    sub_8002BA84(1);
    gtos_native_autoload_begin(restore);
    if (restore) goto native_autoload_complete;
    sub_80018038();
    native_autoload_complete:
    sub_8002BA84(1);
    printf("language select : %d\n", r_s8(0x8004DA20));
    return r_s8(0x8004DA20);
}

sint32 sub_800125EC(void)
{
    FUNCTION_MARKER(0x800125EC, "GTOS.EXE");
    printf("stop midi.\n");
    if (r_s8(0x80076298)) sub_8003CFA0(0x80075FEC);
    w_u8(0x80076298, 0);
    return printf("stop midi.\n");
}

uint32 sub_80013398(void)
{
    FUNCTION_MARKER(0x80013398, "GTOS.EXE");
    printf("option menu.\n");
    sub_80017B70(0x8004E774);
    sub_80017F54(0x80078590, 0x8004DD28);
    sub_80013170(0);
    sub_80029D78();
    sub_8002BA84(1);
    sub_80018038();
    return sub_8002BA84(1);
}

uint32 sub_8001340C(void)
{
    FUNCTION_MARKER(0x8001340C, "GTOS.EXE");
    sub_80017B70(0x8004E7DC);
    sub_80017F54(0x80078590, 0x8004DD28);
    sub_80013170(1);
    sub_80029D78();
    sub_8002BA84(1);
    sub_80018038();
    sub_8002BA84(1);
    if (r_s8(0x800792B8) == 1) {
        printf("goto replay\n");
        sub_8001055C();
    }
    return 0;
}
