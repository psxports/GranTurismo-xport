#include "batch.h"

uint32 sub_80012018(void)
{
    FUNCTION_MARKER(0x80012018u, "GTMENU.EXE");
    return gtmenu_vsync_callback_exchange(0);
}

uint32 sub_80012A38(uint32 pointer, uint32 bytes)
{
    FUNCTION_MARKER(0x80012A38u, "GTMENU.EXE");
    return sub_80045488(pointer, bytes);
}

uint32 sub_80010A18_scus(void)
{
    FUNCTION_MARKER(0x80010A18, "SCUS_941.94");
    return VSync(0);
}
