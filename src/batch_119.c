#include "batch.h"

uint32 sub_8001BD48(uint32 page)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 list, cursor, tag, node, visible, result;
    FUNCTION_MARKER(0x8001BD48, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(4112, 0x8001BD48);
    list = r_u32(0x800A79D0);
    result = gtmenu_frames_flush();
    if (!page) {
        gtmenu_local_stack_pop(frame);
        return result;
    }
    gtmenu_page_style_reset();
    gtmenu_background_mode_set(1);
    gtmenu_navigation_nodes_clear();
    if (r_u32(0x800A7A18)) gtmenu_hitboxes_disable();
    if (r_u16(0x800A77C4) != 7) {
        gtmenu_lists_clear();
        gtmenu_car_category_open(r_u16(0x800A77C4));
    }
    gtmenu_layout_initialize();
    gtmenu_navigation_owners_release();
    if (list) gtmenu_layout_release();
    else {
        list = gtmenu_list_create();
        w_u32(list + 4, 0);
        w_u32(list, 0);
        w_u32(0x800A79D0, list);
    }
    gtmenu_page_command_clear();
    cursor = gtmenu_page_resource_load(page) + 16;
    while ((tag = r_u8(cursor)) != 0) {
        switch (tag & 0x7F) {
        case 1: cursor = gtmenu_page_link_parse(list, cursor); break;
        case 5: cursor = gtmenu_page_action_parse(cursor); break;
        case 9: cursor = gtmenu_page_number_skip(cursor); break;
        case 13: cursor = gtmenu_page_body_parse(list, cursor); break;
        case 14: cursor = gtmenu_page_break_parse(list, cursor); break;
        case 15: cursor = gtmenu_page_preformatted_parse(cursor); break;
        case 23: cursor = gtmenu_page_optional_skip(cursor); break;
        case 24: cursor = gtmenu_page_flag_skip(cursor); break;
        case 27: cursor = gtmenu_page_attribute_number_skip(cursor); break;
        case 28: cursor = gtmenu_page_object_skip(cursor); break;
        case 30: cursor = gtmenu_page_table_counts_skip(cursor); break;
        case 39: cursor = gtmenu_page_rule_parse(list, cursor); break;
        case 41: cursor = gtmenu_page_image_parse(list, cursor); break;
        case 47: cursor = gtmenu_page_action_text_parse(cursor); break;
        case 51: cursor = gtmenu_page_byte_skip(cursor); break;
        case 52: cursor = gtmenu_page_pair_skip(cursor); break;
        case 53: cursor = gtmenu_page_block_mode_parse(list, cursor); break;
        case 58: cursor = gtmenu_page_metadata_skip(cursor); break;
        case 64: cursor = gtmenu_page_table_parse(list, cursor); break;
        case 65: cursor = gtmenu_page_cell_parse(cursor); break;
        case 66:
            cursor = gtmenu_stream_string_read(cursor + 1, frame.address, frame.address + 4096);
            gtmenu_page_text_append(list, frame.address, r_u16(frame.address + 4096));
            break;
        case 68: cursor = gtmenu_page_header_cell_parse(cursor); break;
        case 70: cursor = gtmenu_page_row_parse(cursor); break;
        case 73: cursor = gtmenu_page_byte_skip(cursor); break;
        default:
            ++cursor;
            gtmenu_page_tag_append(list, tag);
            break;
        }
    }
    node = r_u32(0x800A7A38);
    if (node) gtmenu_page_list_append(list, node);
    visible = r_u8(0x800A7B8A);
    w_u32(0x800A79D0, list);
    w_u8(0x800A7B88, 0);
    if (visible) {
        gtmenu_pointer_visibility_set(0, 0);
        gtmenu_pointer_delay_reset();
    }
    if (r_u16(0x800A77C4) == 655) w_u16(0x800A77B2, 0);
    gtmenu_page_widgets_initialize();
    result = gtmenu_input_delay_reset();
    gtmenu_local_stack_pop(frame);
    return result;
}

uint32 sub_80023520(uint32 state)
{
    uint32 next, page, previous;
    sint32 track;
    FUNCTION_MARKER(0x80023520, "GTMENU.EXE");
    track = 3;
    switch (state) {
    case 3: next = 3; page = 0x80054D4C; track = 0; break;
    case 4: next = 1; page = 0x80054D3C; track = 1; break;
    case 5: next = 12; page = 0x80054D44; break;
    case 7: next = 13; page = 0x80054CD4; break;
    case 8: next = 9; page = 0x80054CA4; break;
    case 9: next = 10; page = 0x80054CB4; break;
    case 10: next = 11; page = 0x80054CC4; break;
    case 12: next = 44; page = 0x80054CE0; break;
    case 13: next = 18; page = 0x80054CEC; break;
    case 14: next = 33; page = 0x80054D2C; break;
    case 16: next = 40; page = 0x80054D20; break;
    case 17: next = 19; page = 0x80054CFC; break;
    case 18: next = 39; page = 0x80054D10; break;
    default: next = 655; page = 0x80054D5C; track = -1; break;
    }
    previous = r_u16(0x800A77C4);
    w_u16(0x800A77C4, next);
    w_u16(0x800A77C0, previous);
    if (track >= 0) sub_80012504(track);
    if (state == 12) gtmenu_days_add(1);
    if (state == 17) {
        gtmenu_hifi_filter_set(1);
        if (gtmenu_progress_byte(3) == 1) gtmenu_hifi_filter_set(0);
    }
    return sub_8001BD48(page);
}
