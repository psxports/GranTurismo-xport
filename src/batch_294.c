#include "batch.h"

sint32 sub_80042248(uint32 destination, uint32 format, uint32 arguments)
{
    sint32 result;
    FUNCTION_MARKER(0x80042248, "GTOS.EXE");
    w_u32(0x80076CDCu, destination);
    result = sub_800418A8(sub_80042224, format, arguments);
    w_u8(destination + (uint32)result, 0u);
    return result;
}

sint32 sub_80040DF0(uint32 destination, uint32 format,
    const uint32 *arguments, uint32 argument_count)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 index;
    sint32 result;
    FUNCTION_MARKER(0x80040DF0, "GTOS.EXE");
    if (argument_count > 0x3FFFFFFFu || (!arguments && argument_count)) {
        gt_draft_failure("GTOS formatter native arguments", 0x80040DF0u);
    }
    frame = gtos_local_stack_push(argument_count ? argument_count * 4u : 4u, 0x80040DF0u);
    for (index = 0; index < argument_count; ++index) {
        w_u32(frame.address + index * 4u, arguments[index]);
    }
    result = sub_80042248(destination, format, frame.address);
    gtos_local_stack_pop(frame);
    return result;
}

static sint32 gtos_progress_span(uint32 value, uint32 total)
{
    return (sint32)(value * 288u) / (sint32)total;
}

static void gtos_progress_corners(uint32 corners, uint32 x0, uint32 y0,
    uint32 x1, uint32 y1)
{
    w_u16(corners, x0);
    w_u16(corners + 2u, y0);
    w_u16(corners + 4u, x1);
    w_u16(corners + 6u, y1);
}

uint32 sub_80020DB8(uint32 ordering, sint32 x, sint32 y, sint32 intensity,
    sint32 selection, uint32 show_pending)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 state;
    uint32 current;
    uint32 total;
    uint32 arguments[3];
    uint32 color;
    uint32 text;
    uint32 corners;
    uint32 result;
    uint32 x_bits = (uint32)x;
    uint32 y_bits = (uint32)y;
    sint32 full_span;
    sint32 count;
    sint32 width;
    FUNCTION_MARKER(0x80020DB8, "GTOS.EXE");
    state = r_u32(0x800792C4u);
    current = r_u16(state + 2u);
    total = r_u16(state + 4u);
    if (!total) {
        gt_draft_failure("GTOS original progress division break7", 0x80020E10u);
    }
    full_span = gtos_progress_span(current, total);
    count = r_u8(state);
    frame = gtos_local_stack_push(0x120u, 0x80020DB8u);
    corners = frame.address + 24u;
    text = frame.address + 32u;
    sub_8002B530(0u);
    color = sub_80013CBC(6u, (intensity >> 1) - (intensity >> 3));
    sub_8002B544(color);
    sub_8002B460(1);
    if (show_pending) {
        arguments[0] = (uint32)r_s16(0x80076320u);
        sub_80040DF0(text, 0x80078267u, arguments, 1u);
        width = sub_8002B5D0(1, text);
        sub_8002B6E0(ordering, x_bits - ((uint32)width - 136u), y_bits, text);
    }
    arguments[0] = (uint32)count;
    arguments[1] = total - current;
    arguments[2] = total;
    sub_80040DF0(text, 0x80078281u, arguments, 3u);
    width = sub_8002B5D0(1, text);
    sub_8002B6E0(ordering, x_bits - (uint32)(width >> 1), y_bits + 9u, text);
    if (show_pending) {
        uint32 delta = current;
        uint32 pending;
        if (selection < count) {
            delta -= r_u16(state + 52u * (uint32)selection + 42u);
        }
        pending = delta + (uint32)r_s16(0x80076320u);
        if ((sint32)total >= (sint32)pending) {
            sint32 start = gtos_progress_span(delta, total);
            sint32 end = gtos_progress_span(pending, total);
            if (count >= selection) {
                gtos_progress_corners(corners,
                    x_bits + (uint32)start - 144u, y_bits + 19u,
                    x_bits + (uint32)end - 145u, y_bits + 20u);
                color = (((uint32)intensity << 7u) & 0xFF00u)
                    | (((uint32)intensity & 255u) << 16u) | 0x02000000u;
                sub_8002A050(ordering, corners, color);
            }
        }
    }
    sub_8002A00C(ordering, 0x220u);
    if (selection < count) {
        sint32 end = gtos_progress_span(current, total);
        uint32 delta = current - r_u16(state + 52u * (uint32)selection + 42u);
        sint32 start = gtos_progress_span(delta, total);
        if (count >= selection) {
            gtos_progress_corners(corners,
                x_bits + (uint32)start - 144u, y_bits + 19u,
                x_bits + (uint32)end - 145u, y_bits + 20u);
            sub_8002A050(ordering, corners, 0x02000000u);
            sub_8002A00C(ordering, 0x200u);
        }
    }
    if (full_span > 0) {
        gtos_progress_corners(corners, x_bits - 144u, y_bits + 19u,
            x_bits + (uint32)full_span - 145u, y_bits + 20u);
        color = sub_80013CBC(4u, intensity);
        sub_8002A050(ordering, corners, color);
    }
    gtos_progress_corners(corners, x_bits - 145u, y_bits + 18u,
        x_bits + 144u, y_bits + 21u);
    color = gtmain_menu_gray((uint8)(intensity >> 2));
    sub_8002CB00(ordering, corners, color);
    color = gtmain_menu_gray(1u);
    sub_8002A050(ordering, corners, color);
    result = sub_8002A00C(ordering, 0x220u);
    gtos_local_stack_pop(frame);
    return result;
}
