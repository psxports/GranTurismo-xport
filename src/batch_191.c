#include "batch.h"

void sub_80014808(uint32 event)
{
    FUNCTION_MARKER(0x80014808, "GTMENU.EXE");
    if (r_s16(0x80080560)) {
        return;
    }
    switch (r_s16(0x80080564)) {
    case 3:
        gtmenu_catalog_input(event);
        break;
    case 4:
        gtmenu_input_dispatch(event, gtmenu_catalog_selection_move,
            gtmenu_catalog_purchase_accept, gtmenu_catalog_purchase_cancel);
        break;
    case 5:
    case 6:
        gtmenu_input_dispatch(event, gtmenu_catalog_selection_move,
            gtmenu_catalog_return_accept, gtmenu_menu_back);
        break;
    case 7:
        gtmenu_catalog_message_input(event);
        break;
    default:
        break;
    }
}

uint32 sub_80014920(uint32 state)
{
    uint32 entry;
    uint32 rectangle;
    uint32 first;
    uint32 second;
    uint32 page;

    FUNCTION_MARKER(0x80014920, "GTMENU.EXE");
    w_u16(0x80080564, state);
    entry = 0x80056C7C + (state << 3);
    rectangle = r_u32(entry + 4);
    first = r_u32(rectangle);
    second = r_u32(rectangle + 4);
    w_u32(0x8008056C, first);
    w_u32(0x80080570, second);
    rectangle = r_u32(entry + 4);
    first = r_u32(rectangle + 8);
    second = r_u32(rectangle + 12);
    w_u32(0x80080574, first);
    w_u32(0x80080578, second);
    w_u16(0x80080562, 0);
    w_u16(0x80080560, 4);
    page = r_u32(entry);
    return sub_8001BD48(page);
}

uint32 sub_8001499C(uint32 event)
{
    FUNCTION_MARKER(0x8001499C, "GTMENU.EXE");
    sub_80014808(event);
    return gtmenu_catalog_draw_event(event);
}
