#include "batch.h"

/* retain the original partial-word OT links even for overlapping addresses */
static void gtmenu_tim_link_packet(uint32 ordering, uint32 packet, uint32 seed)
{
    uint32 link_address = ordering + 2u;
    uint32 aligned = link_address & ~3u;
    uint32 shift = (3u - (link_address & 3u)) * 8u;
    uint32 word = r_u32(aligned);
    uint32 previous = shift ? (seed & ((1u << shift) - 1u)) | (word << shift) : word;
    uint32 preserve = shift ? 0xFFFFFFFFu << (32u - shift) : 0;

    w_u32(aligned, (word & preserve) | ((packet << 8) >> shift));
    link_address = packet + 2u;
    aligned = link_address & ~3u;
    shift = (3u - (link_address & 3u)) * 8u;
    if (shift) {
        preserve = 0xFFFFFFFFu << (32u - shift);
        w_u32(aligned, (r_u32(aligned) & preserve) | (previous >> shift));
    } else {
        w_u32(aligned, previous);
    }
}

/* original tall-image edge has an explicit all-build guard; see bugfix registry */
uint32 sub_8002BB4C(uint32 output, uint32 ordering, uint32 widget)
{
    sint32 available_width, left, height_limit;
    uint32 palette_high, pixel_high;
    uint32 palette_position, pixel_position, image, flags, block, shift;
    uint32 width, height, difference, right, word, page, packet, texture_y, texture_u;
    uint32 x, returned_x, returned_y, y, sprite_width, sprite_height, result;
    uint32 draw_mode, next_x, next_y, layout_flags, widget_flags;

    FUNCTION_MARKER(0x8002BB4C, "GTMENU.EXE");
    available_width = r_s16(0x800A7A26);
    palette_position = r_u16(0x800A75F4);
    pixel_position = r_u16(0x800A75F0);
    left = r_s16(0x800A7A24);
    palette_high = r_u16(0x800A75F6);
    available_width -= left;
    palette_position |= palette_high << 16;
    pixel_high = r_u16(0x800A75F2);
    height_limit = r_s32(0x800A75F8);
    pixel_position |= pixel_high << 16;
    image = sub_80017590(widget + 12u);
    if (!image) {
        w_u32(output, 0);
        return output;
    }

    flags = image + 4u;
    block = image + 8u;
    if (r_u32(flags) & 8u) {
        palette_position = gtmenu_tim_block_upload(block, palette_position, 0xFFFFFFFFu);
        block += r_u32(image + 8u);
    }
    shift = (2u - (r_u32(flags) & 7u)) & 31u;
    width = (uint16)((uint32)r_u16(block + 8u) << shift);
    w_u16(widget + 8u, width);
    height = r_u16(block + 10u);
    w_u16(widget + 10u, height);

    if (r_u32(0x800A79DC) & 1u) {
        if ((sint32)width < available_width) {
            difference = (uint32)available_width - width;
            w_u16(0x800A79D4, (sint32)(difference + (difference >> 31)) >> 1);
        } else {
            w_u16(0x800A79D4, r_u16(0x800A7A24));
        }
    }
    if (r_u32(widget + 4u) & 0x40u) {
        right = r_u16(0x800A7A26);
        right -= r_u16(widget + 8u);
        w_u16(0x800A7A26, right);
        w_u16(0x800A79D4, right);
    }
    if ((sint32)height >= height_limit) {
        gt_draft_failure("Original tall TIM path uses uninitialized layout state", 0x8002BB4C);
    }

    pixel_position = gtmenu_tim_block_upload(block, pixel_position, 0xFFFFFFFFu);
    w_u16(0x800A7A62, 0);
    w_u16(0x800A7A60, 0);
    word = r_u32(0x800A7A60);
    word = (word & 0xFFFFFFC0u) | (palette_position & 0x3Fu);
    word = (word & 0xFFFF803Fu) | (((sint32)palette_position >> 10) & 0x7FC0u);
    word = (word & 0xFFF0FFFFu) | (((pixel_position >> 6) & 15u) << 16);
    word = (word & 0xFFEFFFFFu) | ((((sint32)pixel_position >> 24) & 1u) << 20);
    word = (word & 0xFF9FFFFFu) | 0x200000u;
    page = word & 0xFE7FFFFFu;
    packet = r_u32(0x800A8434);
    texture_y = ((sint32)pixel_position >> 16) & 0xFFu;
    w_u32(0x800A7A60, word);
    page |= (r_u32(flags) & 3u) << 23;
    w_u32(0x800A8434, packet + 20u);
    w_u32(0x800A7A60, page);
    shift = (2u - (r_u32(flags) & 7u)) & 31u;
    w_u16(0x800A7A66, texture_y);
    texture_u = (pixel_position & 0x3Fu) << shift;
    w_u16(0x800A7A64, texture_u);
    gtmenu_tim_link_packet(ordering, packet, texture_u);
    w_u8(packet + 3u, 4);
    w_u32(packet + 4u, 0x64808080);

    x = r_u16(0x800A79D4);
    returned_x = r_u16(0x800A79D4);
    w_u16(packet + 8u, x);
    returned_y = r_u16(0x800A79D6);
    y = r_u16(0x800A79D6);
    w_u16(packet + 10u, y);
    sprite_width = r_u16(widget + 8u);
    w_u16(packet + 16u, sprite_width);
    sprite_height = r_u16(widget + 10u);
    w_u16(packet + 18u, sprite_height);
    texture_u = r_u8(0x800A7A64);
    w_u8(packet + 12u, texture_u);
    texture_y = r_u8(0x800A7A66);
    w_u8(packet + 13u, texture_y);
    word = r_u16(0x800A7A60);
    draw_mode = r_u32(0x800A8434);
    result = returned_x | (returned_y << 16);
    w_u16(packet + 14u, word);
    w_u32(0x800A8434, draw_mode + 8u);
    gtmenu_tim_link_packet(ordering, draw_mode, texture_u);
    w_u8(draw_mode + 3u, 1);
    word = r_u16(0x800A7A62);
    w_u32(draw_mode + 4u, word | 0xE1000200u);

    if (r_u32(0x800A79DC) & 0x100u) {
        gtmenu_layout_link_region_add(x | (y << 16),
            sprite_width | (sprite_height << 16), r_u32(0x800A7A38));
    }
    next_x = r_u16(0x800A79D4);
    layout_flags = r_u32(0x800A79DC);
    next_x += sprite_width;
    next_y = y + sprite_height;
    widget_flags = r_u16(widget + 4u);
    w_u16(0x800A79D4, next_x);
    w_u16(0x800A7A44, next_x);
    w_u16(0x800A7A46, next_y);
    w_u32(0x800A79DC, widget_flags | layout_flags);
    sub_8004526C(image);
    w_u32(output, result);
    return output;
}
