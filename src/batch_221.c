#include "batch.h"

uint32 sub_8001A7C8(uint32 ordering, uint32 node)
{
    uint32 callback;
    FUNCTION_MARKER(0x8001A7C8, "GTMENU.EXE");
    callback = r_u32(node + 12);
    if (callback) {
        return gtmenu_list_callback_invoke(callback, ordering, node);
    }
    return sub_8001A0BC(ordering, node);
}
