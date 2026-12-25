#include "batch.h"

uint32 sub_80019D38(uint32 ordering, uint32 x, uint32 y, uint32 width, uint32 height)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x80019D38, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(8, 0x80019D38);
    w_u16(frame.address, x);
    w_u16(frame.address + 4, x + width);
    w_u16(frame.address + 2, y + height);
    w_u16(frame.address + 6, y + height);
    result = gtmenu_line_packet(ordering, frame.address, 0x606060);
    gtmenu_local_stack_pop(frame);
    return result;
}

uint32 sub_80019D8C(uint32 ordering, sint32 x, uint32 y, uint32 width, uint32 node)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 group, record, key, table, first, second, price, result;
    sint32 mode;
    FUNCTION_MARKER(0x80019D8C, "GTMENU.EXE");
    group = gtmenu_resource_group(13);
    record = r_u32(node + 12);
    key = r_u32(record + 392);
    table = r_u32(group + 16);
    first = gtmenu_packed_text_entry(r_u32(table + (key >> 16) * 4 + 4), key & 0xFFFF) + 1;
    record = r_u32(node + 12);
    key = r_u32(record + 396);
    table = r_u32(group + 16);
    second = gtmenu_packed_text_entry(r_u32(table + (key >> 16) * 4 + 4), key & 0xFFFF) + 1;
    mode = r_s8(0x80058448);
    if (mode == 1) {
        price = r_u32(node + 16);
        if (!price) price = r_u32(r_u32(node + 12) + 388);
    } else if (mode == 2) {
        record = gtmenu_catalog_record_address(r_u16(node + 10));
        price = gtmenu_installed_parts_value(record);
        price += gtmenu_catalog_price(r_u16(node + 10));
    } else price = 0;
    result = y < 481;
    if (x >= 641 || !result) return result;
    frame = gtmenu_local_stack_push(256, 0x80019D8C);
    gtmenu_string_copy(frame.address, first);
    if (r_s8(second) != '-') {
        gtmenu_string_append(frame.address, 0x80053D4C);
        gtmenu_string_append(frame.address, second);
    }
    gtmenu_text_color_set(0x808080);
    gtmenu_text_font_set(0);
    gtmenu_text_draw(ordering, (uint32)x + 8, y + 6, frame.address);
    if (r_s8(0x80058448))
        gtmenu_price_draw(ordering, (uint32)x + (uint32)(sint32)(sint16)width - 8, y + 6, 1, (sint32)price);
    result = sub_80019D38(ordering, x, y, (sint32)(sint16)width, 30);
    gtmenu_local_stack_pop(frame);
    return result;
}

uint32 sub_80019FA8(uint32 ordering, sint32 x, uint32 y, uint32 width, uint32 node)
{
    uint32 caption, price;
    FUNCTION_MARKER(0x80019FA8, "GTMENU.EXE");
    if (x >= 641 || y >= 481) return 0;
    gtmenu_text_color_set(0x808080);
    gtmenu_text_font_set(0);
    caption = gtmenu_part_caption(node, 0);
    gtmenu_text_draw(ordering, (uint32)x + 8, y + 6, caption);
    if (r_s8(0x80058448)) {
        price = gtmenu_part_adjustment_value(node);
        gtmenu_price_draw(ordering, (uint32)x + (uint32)(sint32)(sint16)width - 8, y + 6, 1, price);
    }
    return sub_80019D38(ordering, x, y, (sint32)(sint16)width, 30);
}

uint32 sub_8001A0BC(uint32 ordering, uint32 owner)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 position, size, node, kind, row, index, offset, result;
    sint32 x, selected_bottom, top, bottom, text_width, center_x, center_y;
    FUNCTION_MARKER(0x8001A0BC, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(8, 0x8001A0BC);
    position = r_u32(owner + 4);
    size = r_u32(owner + 8);
    selected_bottom = r_s16(owner + 22) + 30 * r_s16(owner + 20);
    x = (sint16)position;
    w_u16(frame.address, r_u16(owner + 4));
    w_u16(frame.address + 2, r_u16(owner + 6));
    w_u16(frame.address + 4, r_u16(owner + 4) + r_u16(owner + 8) - 1);
    w_u16(frame.address + 6, r_u16(owner + 6) + 1);
    gtmenu_rectangle_draw(ordering, frame.address, 0x8080);
    w_u16(frame.address, r_u16(owner + 4));
    w_u16(frame.address + 2, r_u16(owner + 6));
    w_u16(frame.address + 4, r_u16(owner + 4) + 1);
    w_u16(frame.address + 6, r_u16(owner + 6) + r_u16(owner + 10) - 1);
    gtmenu_rectangle_draw(ordering, frame.address, 0x8080);
    w_u16(frame.address, r_u16(owner + 4) + r_u16(owner + 8));
    w_u16(frame.address + 2, r_u16(owner + 6));
    w_u16(frame.address + 4, r_u16(owner + 4) + r_u16(owner + 8) + 1);
    w_u16(frame.address + 6, r_u16(owner + 6) + r_u16(owner + 10) + 1);
    gtmenu_rectangle_draw(ordering, frame.address, 0x8080);
    selected_bottom += 30;
    w_u16(frame.address, r_u16(owner + 4));
    w_u16(frame.address + 2, r_u16(owner + 6) + r_u16(owner + 10));
    w_u16(frame.address + 4, r_u16(owner + 4) + r_u16(owner + 8) - 1);
    w_u16(frame.address + 6, r_u16(owner + 6) + r_u16(owner + 10) + 1);
    gtmenu_rectangle_draw(ordering, frame.address, 0x8080);
    w_u32(frame.address, 0);
    w_u16(frame.address + 4, 639);
    w_u16(frame.address + 6, 479);
    gtmenu_clip_rectangle(ordering, frame.address);
    top = (sint16)(position >> 16);
    bottom = top + (sint16)(size >> 16);
    if (bottom < selected_bottom) {
        offset = r_u16(owner + 22);
        w_u16(owner + 22, offset - (uint32)(selected_bottom - bottom));
    } else if (selected_bottom - 30 < top) {
        offset = r_u16(owner + 22);
        w_u16(owner + 22, offset + (uint32)(top - (selected_bottom - 30)));
    }
    node = r_u32(r_u32(owner + 16));
    row = r_s16(owner + 22);
    index = 0;
    if (node) {
        do {
            kind = r_u8(node + 8);
            if (!kind) sub_80019D8C(ordering, x, row, size, node);
            else if (kind == 1) sub_80019FA8(ordering, x, row, size, node);
            if (r_s8(0x80058449) && index == (uint32)r_s16(owner + 20)) {
                result = sub_80024440();
                sub_80024930(ordering, x + 2, row + 1, size, result);
            }
            row += 30;
            node = r_u32(node + 4);
            x = (sint16)position;
            ++index;
        } while (node);
    } else {
        text_width = gtmenu_text_width(1, 0x800A70FD);
        x = r_s16(owner + 4);
        center_x = (sint32)((uint32)r_s16(owner + 8) - (uint32)text_width) / 2;
        center_x += x;
        center_y = r_s16(owner + 6) + r_s16(owner + 10) / 2 - 20;
        gtmenu_text_color_set(0x808080);
        gtmenu_text_font_set(1);
        gtmenu_text_draw(ordering, center_x, center_y, 0x800A70FD);
    }
    result = gtmenu_clip_rectangle(ordering, owner + 4);
    gtmenu_local_stack_pop(frame);
    return result;
}
