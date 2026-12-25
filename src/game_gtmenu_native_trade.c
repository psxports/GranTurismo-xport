#include "batch.h"

uint32 gtmenu_trade_open(void)
{
    uint32 allocation;
    uint32 payload;
    uint32 callback;
    uint16 previous_mode;
    sint32 size;
    sint32 count;

    allocation = gtmenu_heap_alloc(40960);
    if (!allocation) {
        gtmenu_sound_effect(6);
        return 0;
    }
    payload = allocation + 512;
    size = gt_native_load_payload(GT_NATIVE_SAVE_CAREER, psx_addr(payload, 27560), 27560);
    count = size == 27560 ? r_s16(payload + 26) : 0;
    if (size != 27560 || !gtmenu_save_payload_valid(payload) ||
        !r_u32(payload + 8) || count <= 0 || count > 100) {
        gtmain_heap_free(allocation);
        gtmenu_sound_effect(6);
        return 0;
    }
    callback = r_u32(0x800A77B4);
    gtmenu_memory_fill(0x80080560, 0, 112);
    w_u32(0x800805D0, allocation);
    w_u32(0x800805E0, callback);
    previous_mode = r_u16(0x800A77C4);
    w_u16(0x800A77C4, 7);
    w_u16(0x800A77C0, previous_mode);
    gtmenu_text_surface_reset();
    sub_8001A8B8(1);
    gtmenu_save_record_ids_decode(payload);
    sub_80011C54();
    sub_80014920(3);
    w_u32(0x800A77B4, 0x8001499C);
    return allocation;
}

uint32 gtmenu_menu_back(void)
{
    uint16 previous_mode;
    uint32 callback;

    sub_8001A8B8(0);
    gtmain_heap_free(r_u32(0x800805D0));
    callback = r_u32(0x800805E0);
    previous_mode = r_u16(0x800A77C4);
    w_u16(0x800A77C4, 2);
    w_u32(0x800A77B4, callback);
    w_u16(0x800A77C0, previous_mode);
    return sub_8001BD48(0x8004FDE8);
}
