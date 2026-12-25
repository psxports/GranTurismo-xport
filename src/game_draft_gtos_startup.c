#include "batch.h"
#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "psx_spu.h"
#include "game_startup.h"
#include "game_local_stack.h"

void gtos_input_reset(void)
{
    uint32 i;
    memset(psx_addr(0x800756E0u, 8u), 0, 8u);
    w_u16(0x800756E8u, 0u);
    for (i = 0u; i < 16u; ++i)
        w_u32(0x800756EAu + 4u * i, r_u32(0x8007370Cu));
}

static uint32 gtos_input_poll_at(uint32 state, uint32 port)
{
    uint32 native;
    /* Process host button events even while movie frames remain queued */
    xport_poll();
    native = PadRead(port);
    uint32 current = ((native & 255u) << 8u) | ((native >> 8u) & 255u);
    uint32 previous = r_u16(state + 2u), valid = r_u16(state), repeat = 0u, i;
    w_u16(state, 65535u);
    w_u16(state + 2u, current);
    w_u16(state + 4u, valid & (previous ^ current) & current);
    w_u16(state + 6u, valid & (previous ^ current) & previous);
    /* Preserve the original per-button delay and repeat counters */
    for (i = 0u; i < 16u; ++i) {
        uint32 row = state + 10u + 4u * i, bit = 1u << i;
        uint32 count = 0u, delay = r_u8(row);
        if (current & bit) {
            count = r_u16(row + 2u) + 1u;
            if (count == delay) repeat |= bit;
            else if (count == delay + r_u8(row + 1u)) { count = delay; repeat |= bit; }
        }
        w_u16(row + 2u, count);
    }
    w_u16(state + 8u, repeat);
    return r_u16(state + 4u);
}

uint32 gtos_input_poll(void)
{
    return gtos_input_poll_at(0x800756E0u, 0u);
}

uint32 sub_800111C4(void)
{
    uint32 base, index, entry, offset, mode, stored;
    PSX_RECT rect;
    FUNCTION_MARKER(0x800111C4, "GTOS.EXE");
    base = sub_80029DD4(0x8004B390, 0x800CCF7C, 0, 0);
    for (index = 0; index < 12; ++index) {
        rect.x = 240 * (index & 3);
        rect.y = 160 * ((index >> 2) & 3);
        rect.w = 160;
        rect.h = 160;
        offset = r_u32(base + 12 * index + 16);
        sub_800110D4(base + offset, &rect);
    }
    for (index = 0; index < 4; ++index) {
        stored = 0x8004D9F0 + 8 * index;
        rect.x = r_u16(stored);
        rect.y = r_u16(stored + 2);
        rect.w = 224;
        rect.h = 40;
        mode = r_u8(0x8007ABDD);
        entry = r_u8(0x8004D9C6 + 12 * index + mode);
        offset = r_u32(base + 12 * entry + 16);
        sub_800110D4(base + offset, &rect);
        StoreImage((PSX_RECT *)psx_addr(stored, 8),
            (uint32 *)psx_addr(0x8008CF7C + 27840 * (index + 4), 27840));
        DrawSync(0);
        mode = r_u8(0x8007ABDD);
        entry = r_u8(0x8004D9C0 + 12 * index + mode);
        offset = r_u32(base + 12 * entry + 16);
        sub_800110D4(base + offset, &rect);
        StoreImage((PSX_RECT *)psx_addr(stored, 8),
            (uint32 *)psx_addr(0x8008CF7C + 27840 * index, 27840));
        DrawSync(0);
    }
    return 0;
}

static void gtos_title_variants(uint32 mask)
{
    uint32 i;
    for (i = 0u; i < 4u; ++i) {
        PSX_RECT *rect = (PSX_RECT *)psx_addr(0x8004D9F0u + 8u * i, 8u);
        uint32 pixels = 0x8008CF7Cu + 27840u * (4u * (mask & 1u) + i);
        LoadImagePSX(rect, (uint32 *)psx_addr(pixels, 27840u));
        DrawSync(0);
        mask = (uint32)((sint32)mask >> 1);
    }
}

static void gtos_title_sound(uint32 index)
{
    sub_80011010(index, 0x4000, 64, 0);
}

uint32 sub_800114DC(void)
{
    uint32 blink, state, pressed, direction, selection, remaining;
    FUNCTION_MARKER(0x800114DC, "GTOS.EXE");
    sub_8003AD4C();
    blink = r_u32(0x8004DA10) + 1;
    w_u32(0x8004DA10, blink);
    if ((sint32)blink >= 12) w_u32(0x8004DA10, 0);
    state = sub_800105D0();
    pressed = r_u16(state + 4);
    if (pressed) w_u32(0x8004DA18, 1800);
    direction = pressed & 0xF0;
    if (direction == 16 || direction == 64) {
        sub_80010FD8(0);
        selection = r_u32(0x8004DA14);
        w_u32(0x8004DA14, selection ^ 2);
    } else if (direction == 32 || direction == 128) {
        sub_80010FD8(0);
        selection = r_u32(0x8004DA14);
        w_u32(0x8004DA14, selection ^ 1);
    } else if (!direction && (pressed & 0x6008)) {
        w_u32(0x8004DA1C, 1);
        sub_80010FD8(4);
        selection = r_u32(0x8004DA14);
        sub_800113F8(1u << (selection & 31));
    }
    remaining = r_u32(0x8004DA18) - 1;
    w_u32(0x8004DA18, remaining);
    if (!remaining) {
        sub_800113F8(0);
        w_u32(0x8004DA1C, 1);
        return 1;
    }
    return remaining;
}

static void gtos_menu_video_init(uint32 mode)
{
    uint32 i, buffers[2] = { 0x8015EF7Cu, 0x80163F7Cu };
    uint32 table = 0x800526C8u + (mode & 7u) * 20u;
    w_u8(0x8007370Cu, 30u);
    w_u8(0x8007370Du, 10u);
    w_u32(0x8007A150u, 0u);
    w_u32(0x8007A154u, buffers[0]);
    w_u32(0x8007A158u, buffers[1]);
    w_u32(0x8007A15Cu, 0u);
    w_u32(0x8007A160u, 5120u);
    for (i = 0u; i < 2u; ++i) {
        ClearOTagR((uint32 *)psx_addr(buffers[i], 20480u), 5120);
        w_u32(0x80074344u, 0x04074330u);
        w_u32(buffers[i], 0x00074344u);
    }
    w_u32(0x8007A030u, 0x80168F7Cu);
    w_u32(0x8007A034u, 0x80178F7Cu);
    w_u32(0x8007A020u, 65536u);
    w_u32(0x8007A040u, mode & 7u);
    w_u32(0x8007A044u, r_u16(table));
    w_u16(0x8007A048u, 0u);
    w_u16(0x8007A04Au, 0u);
    for (i = 0u; i < 4u; ++i)
        w_u16(0x8007A04Cu + i * 2u, r_u16(table + 2u + i * 2u));
    w_u16(0x8007A054u, r_u16(table + 2u));
    w_u16(0x8007A056u, r_u16(table + 4u));
    for (i = 0u; i < 2u; ++i) {
        uint32 rect = 0x8007A048u + 8u * i;
        sint32 x = (sint16)r_u16(rect), y = (sint16)r_u16(rect + 2u);
        sint32 width = (sint16)r_u16(rect + 4u), height = (sint16)r_u16(rect + 6u);
        uint32 env = 0x8007A058u + 20u * i;
        SetDefDispEnv((DISPENV *)psx_addr(env, 20u), x, y, width, height);
        SetDefDrawEnv((DRAWENV *)psx_addr(0x8007A080u + 92u * i, 92u), x, y, width, height);
        if (mode & 16u) w_u8(env + 17u, 1u);
    }
    w_u32(0x8007A138u, 0u);
    w_u32(0x8007A13Cu, 1u);
    w_u32(0x8007A144u, 1u);
}

uint32 sub_80011644(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 context, result;
    FUNCTION_MARKER(0x80011644, "GTOS.EXE");
    frame = gtos_local_stack_push(0x40, 0x80011644);
    context = frame.address + 0x10;
    for (;;) {
        w_u8(0x8007370C, 30);
        w_u8(0x8007370D, 10);
        sub_8002A0F0(0x8015EF7C, 0x80163F7C, 0x1400);
        sub_8002A118(0x80168F7C, 0x80178F7C, 0x10000);
        sub_8002A138(22);
        sub_8007BD58(context, 0, 40);
        w_u32(context + 16, 0x80011494);
        w_u32(context + 8, 0x800114DC);
        w_u32(context + 12, 0x80011634);
        sub_8002A350(1);
        w_u32(0x80075FC8, 0);
        w_u32(0x80075FCC, 32);
        sub_8002A3AC(0x80075FC0);
        VSync(0);
        sub_8002A704(0);
        sub_800111C4();
        sub_800105A8();
        w_u32(0x8004DA14, 0);
        w_u32(0x8004DA10, 0);
        w_u32(0x8004DA18, 1800);
        w_u32(0x8004DA1C, 0);
        w_u8(0x8007ABDF, 0);
        sub_8002A4CC(context);
        result = r_u32(0x8004DA18);
        if (result) break;
        sub_800104C0();
        sub_800109A0();
    }
    gtos_local_stack_pop(frame);
    return result;
}

static void gtos_menu_layout(uint32 state, uint32 descriptor)
{
    uint32 callback = r_u32(descriptor + 16u);
    if (callback == 0x80017CCCu) {
        w_u8(0x800762A4u, 24u);
        w_u8(0x800762A5u, 0u);
    } else {
        /* TODO Translate other original menu layout callbacks */
        gt_draft_unresolved_call(callback, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    }
    w_u8(state + 274u, 1u);
    w_u16(state + 266u, 320u);
    w_u16(state + 268u, 240u);
    w_u16(state + 270u, 27u);
    w_u8(state + 256u, 0u);
    w_u32(state + 192u, descriptor);
    w_u16(state + 272u, 12u);
}

sint32 sub_80013C00(uint32 descriptor)
{
    uint32 context;
    sint32 previous;
    FUNCTION_MARKER(0x80013C00, "GTOS.EXE");
    context = r_u32(0x80078588);
    previous = r_s8(context + 256);
    if (previous >= 15) return -1;
    return gtmain_menu_push_tail(descriptor, context, previous);
}


sint32 sub_80019BA8(void)
{
    uint32 state, page;
    sint32 selected;
    FUNCTION_MARKER(0x80019BA8, "GTOS.EXE");
    state = r_u32(0x80078588);
    sub_80019AB4();
    if (!r_s8(state)) return 0;
    selected = sub_80022AE4(0x8004E0EC, state + 2);
    if (selected == -1) return 0;
    if (selected == -2) {
        sub_80019A80();
        sub_8001409C(2);
        return 1;
    }
    if (selected >= 0 && selected < 4) {
        switch (selected) {
        case 0: page = 0x8004E358; break;
        case 1: page = 0x8004E374; break;
        case 2: page = 0x8004E3C8; break;
        default: page = 0x8004EB00; break;
        }
        sub_8001409C(4);
        w_u8(0x800787D1, selected == 3 ? 6 : selected);
        sub_80013C00(page);
        if (selected < 3) sub_8001994C(selected);
        w_u8(0x800762E0, selected);
        return 3;
    }
    if (selected == 4 || selected == 5) {
        if (selected == 5) w_u8(0x800762E4, 1);
        sub_8001409C(4);
        if (selected == 4) w_u8(0x800762E4, 0);
        if (gtos_native_profile_action(selected == 4) <= 0) sub_8001409C(6);
        return 4;
    }
    sub_8001409C(6);
    return 0;
}

uint32 sub_8003D040(uint32 sequence)
{
    uint32 current, previous = 0u;
    FUNCTION_MARKER(0x8003D040, "GTOS.EXE");
    current = r_u32(0x8007672Cu);
    while (current) {
        if (current == sequence) {
            uint32 next = r_u32(current);
            w_u32(previous ? previous : 0x8007672Cu, next);
            return previous;
        }
        previous = current;
        current = r_u32(current);
    }
    return previous;
}

uint32 sub_8003CFA0(uint32 sequence)
{
    uint32 i;
    FUNCTION_MARKER(0x8003CFA0, "GTOS.EXE");
    sub_8003D040(sequence);
    if (r_u32(0x80076744u) == sequence) w_u32(0x80076744u, 0u);
    for (i = 0u; i < 24u; ++i) {
        uint32 owner = 0x80076760u + 28u * i;
        if (r_u32(owner) == sequence) w_u32(owner, 0u);
    }
    return 0x80076A00u;
}

uint32 sub_8003D09C(uint32 sequence, uint32 data, uint32 bank)
{
    uint32 volume, master, rate, step, index, value;
    FUNCTION_MARKER(0x8003D09C, "GTOS.EXE");
    sub_8003D040(sequence);
    w_u32(sequence, 0u);
    volume = r_u16(data);
    w_u16(sequence + 4u, volume);
    master = r_u16(0x80076732u);
    volume = r_u16(data);
    w_u16(sequence + 6u, (uint32)((sint32)(master * volume) >> 14u));
    w_u32(sequence + 24u, bank);
    rate = r_u16(0x80076730u);
    if (!rate) gt_draft_exception(7u);
    step = 480000000u / rate;
    w_u32(sequence + 16u, step);
    w_u32(sequence + 12u, step);
    w_u32(sequence + 8u, r_u32(data + 4u));
    for (index = 0u; index < 16u; ++index) {
        uint32 row = sequence + 40u + 40u * index;
        uint32 cursor = r_u32(data + 8u + 4u * index);
        w_u32(row, cursor);
        cursor = r_u32(row);
        value = r_u8(cursor);
        w_u32(row, cursor + 1u);
        w_u32(row + 4u, value);
        if (value & 128u) {
            w_u32(row + 4u, value & 127u);
            do {
                uint32 remaining;
                cursor = r_u32(row);
                remaining = r_u32(row + 4u);
                value = r_u8(cursor);
                remaining = (remaining << 7u) + (value & 127u);
                w_u32(row, cursor + 1u);
                w_u32(row + 4u, remaining);
            } while (value & 128u);
        }
        w_u16(row + 8u, 0x4000u);
        volume = r_u16(sequence + 6u);
        w_u16(row + 12u, 0u);
        w_u8(row + 16u, 0u);
        w_u8(row + 17u, 0u);
        w_u8(row + 18u, 255u);
        w_u16(row + 10u, volume);
    }
    return value;
}

sint32 sub_80012654(sint32 index)
{
    uint32 data, bank;
    FUNCTION_MARKER(0x80012654, "GTOS.EXE");
    printf("start midi %d.\n", index);
    if (r_s8(0x80076298)) sub_8003CFA0(0x80075FEC);
    data = r_u32(0x80076294) + 72 * (uint32)index + 12;
    bank = r_u32(0x80075FE4);
    sub_8003D09C(0x80075FEC, data, bank);
    sub_8003D2A8(0x80075FEC);
    w_u8(0x80076298, 1);
    return printf("start midi %d.\n", index);
}


sint32 sub_8001A084(uint32 state)
{
    sint32 selected;
    FUNCTION_MARKER(0x8001A084, "GTOS.EXE");
    if (!r_s8(state)) return 0;
    selected = sub_80022AE4(0x8004E14C, state + 2);
    if (selected == -2) {
        sub_800125EC();
        sub_8001409C(2);
        return 1;
    }
    if (selected == -1) return 0;
    sub_8001409C(4);
    w_u8(0x800787D3, selected);
    sub_80013C00(0x8004E390);
    w_u8(0x8004E414, r_u8(0x8004DF20 + (uint32)selected));
    return 3;
}

sint32 sub_8001A290(void)
{
    uint32 completed;
    FUNCTION_MARKER(0x8001A290, "GTOS.EXE");
    sub_80019A80();
    if (!r_u8(0x8007ABDD)) w_u8(0x8004E104, 8);
    completed = sub_80023C54();
    w_u8(0x8004E14C, completed + 6);
    sub_80012654(1);
    gtmain_menu_selector_reset(0x8004E14C);
    return 0;
}

uint32 sub_80019924(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80019924, "GTOS.EXE");
    result = sub_800189F8();
    w_u8(0x8004E330, 0);
    return result;
}

uint32 sub_800197E4(uint32 player)
{
    sint32 category;
    FUNCTION_MARKER(0x800197E4, "GTOS.EXE");
    category = r_s8(0x800787D3 + player);
    w_u8(0x800762E2 + player, 1);
    return sub_8001872C(category, player);
}

uint32 sub_8001AA34(uint32 unlocked)
{
    sint32 category, count, selected;
    FUNCTION_MARKER(0x8001AA34, "GTOS.EXE");
    if (!unlocked) {
        w_u8(0x8004DF54, 12);
        w_u8(0x8004DF68, 12);
    }
    category = r_s8(0x800787D3);
    w_u8(0x800792B0, 1);
    count = sub_800125CC(category, 0);
    w_u8(0x80079278, count);
    selected = sub_80019720((sint8)count, 0, 0);
    w_u8(0x80079270, selected);
    w_u16(0x80079274, 3584);
    gtmain_menu_parameter_selector_reset(0x8004E414);
    category = r_s8(0x800787D3);
    sub_80018DF0(0x800792A0, category);
    category = r_s8(0x800787D3);
    selected = r_s8(0x8004E415);
    w_u8(0x80079290, 0);
    sub_80018D08(category, selected, 0);
    selected = r_s8(0x8004E415);
    sub_80018DBC(0x8004E3E4, 0x800792A0, selected, 0);
    sub_80019924();
    sub_800197E4(0);
    sub_80018240(0, 0);
    return 0;
}

sint32 sub_8001F24C(uint32 list, uint32 input)
{
    uint32 pressed, directions;
    sint32 result = -1;
    FUNCTION_MARKER(0x8001F24C, "GTOS.EXE");
    if ((sint8)r_u8(list + 13u) > 0) return -1;
    pressed = r_u16(input + 4u);
    directions = pressed | r_u16(input + 8u);
    if (directions & 128u) { sub_80011010(0u, 0x4000, 64, 0); w_u8(list + 12u, 0u); }
    if (directions & 32u) { sub_80011010(0u, 0x4000, 64, 0); w_u8(list + 12u, 1u); }
    pressed = r_u16(input + 4u);
    if (pressed & 0x6000u) result = r_s8(list + 12u);
    if (pressed & 0x9000u) result = -2;
    return result;
}

sint32 sub_80023D98(uint32 list, uint32 input)
{
    uint32 selected, layout, entries, pressed, directions, back, forward;
    sint32 active;
    FUNCTION_MARKER(0x80023D98, "GTOS.EXE");
    layout = r_u8(list + 12u) & 31u;
    selected = r_u8(list + 1u);
    active = r_s8(list + 14u);
    entries = r_u32(list + 8u);
    if (active) {
        uint8 tick = (uint8)(r_u8(list + 15u) + 1u);
        w_u8(list + 15u, tick);
        if ((sint8)tick >= 12) { w_u8(list + 14u, 0u); w_u8(list + 15u, 0u); }
        return -1;
    }
    w_u8(list + 13u, (uint8)selected);
    pressed = r_u16(input + 4u);
    if (pressed & 0x6000u) return (sint8)selected;
    if (pressed & 0x9000u) return -2;
    directions = pressed | r_u16(input + 8u);
    back = directions & (layout == 1u ? 16u : 128u);
    forward = directions & (layout == 1u ? 64u : 32u);
    if (back && forward) return -1;
    if (back) {
        sub_80011010(1u, 0x4000, 64, 0);
        if (layout < 2u) w_u8(list + 14u, layout == 1u ? 3u : 1u);
        do {
            --selected;
            if ((sint8)selected < 0) selected = r_u8(list) - 1;
        } while (r_u8(entries + 12u * (uint32)(sint32)(sint8)selected) & 64u);
    } else if (forward) {
        sub_80011010(1u, 0x4000, 64, 0);
        if (layout < 2u) { w_u8(list + 14u, layout == 1u ? 4u : 2u); w_u8(list + 15u, 0u); }
        do {
            ++selected;
            if ((sint8)selected >= (sint8)r_u8(list)) selected = 0;
        } while (r_u8(entries + 12u * (uint32)(sint32)(sint8)selected) & 64u);
    }
    {
        sint32 previous = r_s8(list + 13u);
        w_u8(list + 1u, selected);
        return previous == (sint8)selected ? -1 : -3;
    }
}

sint32 sub_800185E8(sint32 index, uint32 destination)
{
    sint32 state = r_s8(0x800762C8);
    if (state == 1) {
        FILE *file = NULL;
        uint32 entry, offset, bytes;
        size_t received = 0u;
        uint32 error = 0u;
        file = xport_fopen("DATA/CARCADE.DAT", "rb");
        if (!file) return -1;
        entry = r_u32(0x800762A8u) + 12u * (uint32)index;
        offset = r_u32(entry + 16u) & 0xFFFFF800u;
        bytes = (r_u32(entry + 20u) + 3u) & 0xFFFFFFFCu;
        if (offset > LONG_MAX || fseek(file, offset, SEEK_SET)) error = 1u;
        else {
            received = xport_fread(psx_addr(destination, bytes), 1u, bytes, file);
            if (received != bytes) error = 1u;
        }
        fclose(file);
        /* Native file completion replaces guest CD command execution */
        w_u8(0x8004F6A5u, error);
        w_u8(0x8004F6A6u, 0u);
        w_u8(0x800762C8u, 2u);
        return 2;
    }
    if (state == 2) {
        if (r_u8(0x8004F6A6u)) return 3;
        w_u8(0x800762C8u, 3u);
        if (r_u8(0x8004F6A5u)) { w_u8(0x800762C8u, 1u); return 1; }
        return 3;
    }
    return 2;
}

uint32 sub_8001881C(sint32 category, uint32 player)
{
    sint32 state, part, pair;
    uint32 row, index;
    FUNCTION_MARKER(0x8001881C, "GTOS.EXE");
    state = r_s8(0x800762C8);
    if (state < 3) {
        if (state < 0) return 0;
        if (!state) w_u8(0x800762C8, 1);
        part = r_s8(0x800762D1);
        if (!part) {
            pair = r_s8(0x800762D0);
            index = r_s8(0x8004E2FC + (uint32)category);
            row = 0x800787F0 + 80 * player + 20 * (uint32)pair;
            sub_800185E8((sint32)(2 * (uint32)pair + index), r_u32(row));
        } else if (part == 1) {
            pair = r_s8(0x800762D0);
            index = r_s8(0x8004E2FC + (uint32)category);
            row = 0x800787F8 + 80 * player + 20 * (uint32)pair;
            sub_800185E8((sint32)(2 * (uint32)pair + index + 1), r_u32(row));
        }
        return 0;
    }
    if (state != 3) return 0;
    part = r_s8(0x800762D1);
    w_u8(0x800762C8, 0);
    if (!part) {
        w_u8(0x800762D1, 1);
    } else if (part == 1) {
        pair = r_s8(0x800762D0);
        w_u8(0x80078800 + 20 * (uint32)pair + 80 * player, 1);
        index = r_u8(0x800762D0);
        w_u8(0x800762D1, 0);
        w_u8(0x800762D0, index + 1);
    }
    if (r_s8(0x800762D0) < 4) return 0;
    w_u8(0x8004E2D0, 0);
    return 1;
}

uint32 sub_80019824(uint32 player)
{
    sint32 owner;
    FUNCTION_MARKER(0x80019824, "GTOS.EXE");
    if (r_s8(0x800762E2 + player) != 1) return 0;
    owner = r_s8(0x8004E330);
    if ((uint32)owner == player + 1) {
        if (sub_8001881C(r_s8(0x800787D3 + player), player) == 1) {
            w_u8(0x8004E330, 0);
            w_u8(0x800762E2 + player, 2);
            return 1;
        }
    } else if (!owner) {
        w_u8(0x8004E330, player + 1);
        sub_800186E8();
    }
    return 0;
}

uint32 sub_80018274(sint32 category, sint32 choice, uint32 player)
{
    sint32 group, stage, count, index;
    uint32 row, image, page, palette, source, bytes;
    FUNCTION_MARKER(0x80018274, "GTOS.EXE");
    group = r_s8(0x8004E2D4 + 4u * (uint32)category + (uint32)choice);
    row = 0x800787F0 + 20u * (uint32)group + 80u * player;
    if (!r_s8(row + 16)) {
        w_u8(0x800762D4 + player, 0);
        return 0;
    }
    stage = r_s8(0x800762D6 + player);
    switch (stage) {
    case 0:
        w_u8(0x800762D6 + player, 1);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        w_u8(0x800762D6 + player, r_u8(0x800762D6 + player) + 1);
        break;
    case 5:
        if ((r_u8(0x8004DC78) & 1) != (player != 0)) break;
        image = player ? 0x80152F7C : 0x80146F7C;
        source = r_u32(row);
        bytes = r_u32(row + 4);
        gtos_data_unpack(image, source, bytes);
        w_u8(0x800762D6 + player, 6);
        break;
    case 6:
        if ((r_u8(0x8004DC78) & 1) != (player != 0)) break;
        image = player ? 0x80152F7C : 0x80146F7C;
        page = player ? 23 : 21;
        palette = player ? 32 : 24;
        sub_8002BC3C(image, page);
        count = r_s16(image + 14);
        for (index = 0; index < count; ++index)
            sub_8002BCA0(image, palette | ((256u + 4u * (uint32)index) << 6), index);
        w_u8(0x800762D6 + player, 7);
        break;
    case 7:
        if ((r_u8(0x8004DC78) & 1) != (player != 0)) break;
        image = player ? 0x80140F7C : 0x8013AF7C;
        page = player ? 23 : 21;
        source = r_u32(row + 8);
        bytes = r_u32(row + 12);
        gtos_data_unpack(image, source, bytes);
        w_u8(0x800762D6 + player, 8);
        sub_8001C320(image, page);
        break;
    }
    w_u8(0x800762D4 + player, 1);
    return 1;
}

sint32 sub_8001A2F8(void)
{
    uint32 state, pressed, phase, car;
    sint32 mode, selected, category, choice, count;
    FUNCTION_MARKER(0x8001A2F8, "GTOS.EXE");
    state = r_u32(0x80078588);
    sub_80012718();
    sub_80019824(0);
    category = r_s8(0x800787D3);
    choice = r_s8(0x8004E415);
    sub_80018274(category, choice, 0);
    if (!r_s8(state)) return 0;
    mode = r_s8(0x800792B0);
    if (mode == 1) {
        selected = sub_80023D98(0x8004E414, state + 2);
        if (selected == -2) {
            sub_8001409C(2);
            sub_80019924();
            sub_800198CC(0);
            return 1;
        }
        if (selected == -1) {
            pressed = r_u16(state + 6);
            choice = r_s8(0x80079270);
            if (pressed & 16) {
                --choice;
                if (choice < 0) choice = r_s8(0x80079278) - 1;
            }
            if (pressed & 64) {
                count = r_s8(0x80079278);
                ++choice;
                if (choice >= count) choice = 0;
            }
            if (choice != r_s8(0x80079270)) sub_8001409C(0);
            w_u8(0x80079270, choice);
            return 0;
        }
        if (selected == -3) {
            choice = r_s8(0x8004E415);
            category = r_s8(0x800787D3);
            phase = r_u8(0x80079290) ^ 1;
            w_u8(0x80079290, phase);
            sub_80018D08(category, choice, (uint32)(sint32)(sint8)phase);
            phase = r_s8(0x80079290);
            sub_80018DBC(0x8004E3E4, 0x800792A0, choice, phase);
            sub_80018240(choice, 0);
            category = r_s8(0x800787D3);
            count = sub_800125CC(category, choice);
            w_u8(0x80079278, count);
            selected = sub_80019720((sint8)count, choice, 0);
            w_u8(0x80079270, selected);
            w_u16(0x80079274, 3584);
            return 0;
        }
        sub_8001409C(5);
        car = r_u8(0x80079270);
        w_u8(0x800787D5, selected);
        w_u8(0x800787D6, selected);
        w_u8(0x800792B0, 2);
        w_u8(0x800787D7, car);
        gtmain_menu_transition_enter(0x8004E464);
        return 0;
    }
    if (mode == 2) {
        selected = sub_8001F24C(0x8004E464, state + 2);
        if (selected == -2) {
            sub_8001409C(3);
            w_u8(0x800792B0, 1);
        } else if (selected != -1) {
            sub_8001409C(5);
            w_u8(0x800787D9, selected);
            w_u8(0x800787DA, selected);
            w_u8(0x800792B0, 24);
            gtmain_menu_transition_enter(0x8004E474);
        }
        return 0;
    }
    if (mode == 24) {
        selected = sub_8001F24C(0x8004E474, state + 2);
        if (selected == -2) {
            sub_8001409C(3);
            w_u8(0x800792B0, 2);
            sub_8001F240(0x8004E464);
        } else if (selected != -1) {
            sub_8001409C(4);
            sub_80019924();
            sub_800197E4(0);
            choice = r_s8(0x8004E415);
            sub_80018240(choice, 0);
            w_u8(0x800787DB, selected);
            w_u8(0x800787DC, selected);
            sub_80013C00(0x8004E3AC);
            return 3;
        }
    }
    return 0;
}

sint32 sub_8001AB7C(uint32 mode)
{
    uint32 state = r_u32(0x80078588u), list = 0x8004E20Cu;
    uint32 tracks = 0x8004E184u, label = 36u;
    sint32 selected;
    FUNCTION_MARKER(0x8001AB7C, "GTOS.EXE");
    if (mode == 6) {
        list = 0x8004E250u; tracks = 0x8004E21Cu; label = 44u;
    }
    gtos_arcade_track_preview_tick();
    if (!(sint8)r_u8(state)) return 0;
    selected = sub_80023D98(list, state + 2u);
    if (selected == -2) {
        gtos_arcade_track_preview_stop();
        sub_8001409C(2);
        return 1;
    }
    if (selected == -1) return 0;
    if (selected == -3) {
        sint32 index = (sint8)r_u8(list + 1u);
        sub_80019758(label + (uint32)index);
        gtos_arcade_track_preview_stop();
        gtos_arcade_track_preview_request(r_u8(tracks + (uint32)index));
        return 0;
    }
    gtos_arcade_track_preview_stop();
    sub_8001409C(4);
    w_u8(0x800787DDu, (uint8)selected);
    w_u8(0x800787D0u, 1u);
    sub_80013C00(0x8004DD44u);
    sub_800125EC();
    return 3;
}

static sint32 gtos_arcade_track_init(void)
{
    uint32 track, entry = 0x8004E1DCu, list, label, selected;
    for (track = 4u; track < 8u; ++track, entry += 12u) {
        uint32 progress = 0x800816C8u + 4u * track;
        uint32 unlocked = r_u8(progress) && r_u8(progress + 1u) && r_u8(progress + 2u);
        w_u8(entry, unlocked ? r_u8(entry) & 0x3Fu : r_u8(entry) | 0x40u);
    }
    gtos_arcade_track_preview_initialize();
    if ((sint8)r_u8(0x800787D1u) == 6) {
        list = 0x8004E250u; label = 44u; selected = 0x8004E21Cu;
    } else {
        list = 0x8004E20Cu; label = 36u; selected = 0x8004E184u;
    }
    w_u8(list + 1u, 0u); w_u8(list + 13u, 0u); w_u8(list + 14u, 0u);
    sub_80019758(label);
    gtos_arcade_track_preview_request(r_u8(selected));
    return 0;
}

static sint32 gtos_menu_callback(uint32 callback)
{
    if (callback == 0x80017D08u) {
        uint32 remaining = r_u8(0x800762A4u) - 1u;
        w_u8(0x800762A4u, remaining);
        return (sint32)(remaining << 24u) < 1 ? 7 : 0;
    }
    if (callback == 0x80017D3Cu) {
        w_u8(0x800762A4u, 24u);
        return 0;
    }
    if (callback == 0x80019BA8u) return sub_80019BA8();
    if (callback == 0x8001DE18) return gtos_native_replay_menu_tick();
    if (callback == 0x8001E0DC) return gtos_native_replay_menu_initialize();
    if (callback == 0x800229B8) return sub_800229B8();
    if (callback == 0x800229E4) return gtmain_menu_default_callback();
    if (callback == 0x800229EC) return sub_800229EC();
    if (callback == 0x80028088) return sub_80028088();
    if (callback == 0x80028324) return sub_80028324();
    if (callback == 0x800146ACu) return 0;
    if (callback == 0x8001AA2Cu) return sub_8001AA2C();
    if (callback == 0x8001C1FCu) return sub_8001C1FC();
    if (callback == 0x8001A2F8u) return sub_8001A2F8();
    if (callback == 0x8001BA1Cu) return sub_8001BA1C();
    if (callback == 0x8001A07Cu) return sub_8001A084(r_u32(0x80078588));
    if (callback == 0x8001A290u) return sub_8001A290();
    if (callback == 0x8001B338u) return gtos_arcade_track_init();
    if (callback == 0x8001AB74u) return sub_8001AB7C(r_s8(0x800787D1));
    if (callback == 0x8001A014u) return sub_8001A014();
    if (callback == 0x80019EE0u) return sub_80019EE0();
    if (callback == 0x8001A050u) return sub_8001A050();
    if (callback == 0x80019EA0u) return sub_80019EA0();
    if (callback == 0x80019E70u) return sub_80019E70();
    if (callback == 0x80017C5Cu) {
        if (r_u8(0x800762A5u)) {
            uint8 remaining = (uint8)(r_u8(0x800762A4u) - 1u);
            w_u8(0x800762A4u, remaining);
            return (sint8)remaining <= 0 ? 7 : 0;
        } else {
            sub_80013C00(r_u32(0x800762A0u));
            return 3;
        }
    }
    if (callback == 0x80017CCCu || callback == 0x80017CE8u) {
        w_u8(0x800762A4u, 24u);
        w_u8(0x800762A5u, callback == 0x80017CE8u);
        return 0;
    }
    /* TODO Translate the remaining menu descriptor callbacks */
    return (sint32)gt_draft_unresolved_call(callback, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
}

static uint32 gtos_menu_descriptor(uint32 state)
{
    return r_u32(state + 192u + 4u * (uint32)(sint32)(sint8)r_u8(state + 256u));
}

static sint32 gtos_menu_pop(uint32 state)
{
    sint32 depth = (sint8)r_u8(state + 256u);
    if (depth <= 0) return -1;
    w_u8(state + 256u, (uint8)(depth - 1));
    return 0;
}

static void gtos_menu_motion(uint32 state, uint32 next)
{
    sint32 old = (sint8)r_u8(state + 259u);
    if (old == 0 || (old == 1 && next == 1u) || (old == 2 && next == 2u))
        w_u16(state + 262u, r_u16(state + 266u));
    else if ((old == 1 && next == 2u) || (old == 2 && next == 1u))
        w_u16(state + 262u, 320u - r_u16(state + 262u));
    if (next == 3u || next == 4u) w_u16(state + 264u, r_u16(state + 268u));
    w_u8(state + 259u, next);
}

static void gtos_arcade_update(void)
{
    uint32 state = r_u32(0x80078588u), descriptor, active, motion, offset, value;
    sint32 result;
    w_u8(0x8004DC71u, 0u);
    w_u8(state + 258u, 4u);
    value = r_u8(0x8004DC70u);
    w_u8(0x8004DC70u, (sint8)value < 16 ? value + 1u : 0u);
    value = r_u8(0x8004DC78u);
    w_u8(0x8004DC78u, (sint8)value < 32 ? value + 1u : 0u);
    w_u8(0x8004DC79u, (r_u32(0x8004DC74u) >> (r_u8(0x8004DC78u) & 31u)) & 1u);
    motion = r_u8(state + 259u);
    if ((sint8)motion > 0 && (sint8)motion < 5) {
        offset = motion < 3u ? 262u : 264u;
        value = (uint16)(r_u16(state + offset) - r_u16(state + offset + 8u));
        w_u16(state + offset, value);
        if ((sint16)value < 0) w_u8(state + 259u, 0u);
    }
    gtos_input_poll_at(state + 2u, 0u);
    gtos_input_poll_at(state + 76u, 1u);
    w_u32(state + 152u, 0x8007AA90u);
    w_u32(state + 156u, 0x8007AAD0u);
    active = (uint32)(r_u8(state + 259u) - 3u) >= 2u;
    w_u8(state, active); w_u8(state + 1u, active);
    descriptor = gtos_menu_descriptor(state);
    result = gtos_menu_callback(r_u32(descriptor + 8u));
    if (!active) return;
    switch (result) {
    case 0:
        if (r_u8(descriptor) == 1u && (r_u16(state + 6u) & 8u)) w_u8(state + 257u, 1u);
        return;
    case 2:
        if (gtos_menu_pop(state) < 0) w_u8(state + 257u, 1u);
        /* The original case two pops twice */
    case 1:
        if (gtos_menu_pop(state) < 0) w_u8(state + 257u, 1u);
        else gtos_menu_callback(r_u32(gtos_menu_descriptor(state) + 20u));
        motion = 3u;
        break;
    case 3:
        w_u32(state + 188u, descriptor);
        gtos_menu_callback(r_u32(gtos_menu_descriptor(state) + 16u));
        gtos_menu_motion(state, 4u);
        return;
    case 5: motion = 1u; break;
    case 6: motion = 2u; break;
    case 7:
        w_u8(state + 257u, 1u);
        printf("menu escape com.\n");
        return;
    default: return;
    }
    w_u32(state + 188u, descriptor);
    gtos_menu_motion(state, motion);
}

static void gtos_arcade_draw(void)
{
    uint32 state = r_u32(0x80078588u);
    sint32 horizontal = (sint16)r_u16(state + 262u), vertical = (sint16)r_u16(state + 264u);
    sint32 width = (sint16)r_u16(state + 266u), height = (sint16)r_u16(state + 268u);
    if (r_u8(0x8004DC71u))
        gt_draft_unresolved_call(0x800146E4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    switch ((sint8)r_u8(state + 259u)) {
    case 0: gtos_menu_page_draw(state, 0, 0, 0u); break;
    case 1:
        gtos_menu_page_draw(state, -horizontal, 0, 0u);
        gtos_menu_page_draw(r_u32(0x80078588u), width - horizontal, 0, 1u); break;
    case 2:
        gtos_menu_page_draw(state, horizontal - width, 0, 1u);
        gtos_menu_page_draw(r_u32(0x80078588u), horizontal, 0, 0u); break;
    case 3:
        gtos_menu_page_draw(state, 0, -vertical, 0u);
        gtos_menu_page_draw(r_u32(0x80078588u), 0, height - vertical, 1u); break;
    case 4:
        gtos_menu_page_draw(state, 0, vertical - height, 1u);
        gtos_menu_page_draw(r_u32(0x80078588u), 0, vertical, 0u); break;
    default: break;
    }
}

static uint32 gtos_arcade_loop_prepare(void)
{
    uint32 i;
    w_u8(0x800762A6u, 0u);
    gtos_menu_video_init(1u);
    w_u8(0x8007370Cu, 30u);
    w_u8(0x8007370Du, 10u);
    w_u32(0x8007A144u, 1u);
    for (i = 0u; i < 2u; ++i) w_u32(0x8007A098u + 92u * i, 1u);
    gtos_arcade_font_init();
    {
        uint32 state = 0x80078590u, input, j;
        w_u32(state + 168u, 0u);
        w_u32(state + 172u, 4097u);
        if (!sub_8002A3AC(state + 160u))
            return gt_draft_unresolved_call(0x8002A3ACu, state + 160u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        for (input = 0u; input < 2u; ++input) {
            uint32 buffer = state + 2u + 74u * input;
            memset(psx_addr(buffer, 8u), 0, 8u);
            w_u16(buffer + 8u, 0u);
            for (j = 0u; j < 16u; ++j) w_u32(buffer + 10u + 4u * j, r_u32(0x8007370Cu));
        }
        w_u8(state + 257u, 0u);
        w_u8(state + 259u, 0u);
        w_u32(0x80078588u, state);
    }
    DrawSync(0);
    PutDispEnv((DISPENV *)psx_addr(0x8007A058u + 20u * r_u32(0x8007A138u), 20u));
    PutDrawEnv((DRAWENV *)psx_addr(0x8007A080u + 92u * r_u32(0x8007A13Cu), 92u));
    for (;;) {
        uint32 buffer = r_u32(0x8007A138u), node = r_u32(0x8007A150u);
        uint32 ot = r_u32(0x8007A154u + 4u * buffer), pool = r_u32(0x8007A030u + 4u * buffer);
        ClearOTagR((uint32 *)psx_addr(ot, 20480u), 5120);
        w_u32(0x80074344u, 0x04074330u);
        w_u32(ot, 0x00074344u);
        while (node) {
            w_u32(node + 24u, r_u32(node + 16u + 4u * buffer));
            node = r_u32(node + 4u);
        }
        w_u32(0x8007A038u, buffer);
        w_u32(0x8007A024u, pool);
        w_u32(0x8007A028u, pool + r_u32(0x8007A020u));
        gtos_arcade_update();
        if (r_u8(r_u32(0x80078588u) + 257u)) break;
        gtos_arcade_draw();
        DrawSync(0);
        VSync(0);
        w_u32(0x8007A138u, r_u32(0x8007A13Cu));
        w_u32(0x8007A13Cu, buffer);
        PutDispEnv((DISPENV *)psx_addr(0x8007A058u + 20u * r_u32(0x8007A138u), 20u));
        PutDrawEnv((DRAWENV *)psx_addr(0x8007A080u + 92u * buffer, 92u));
        if (!r_u32(0x8007A140u)) { w_u32(0x8007A140u, 1u); SetDispMask(1); }
        if (r_u8(0x8004DC71u))
            gt_draft_unresolved_call(0x8002BD18u, 0x801A9B7Cu, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        DrawOTag((uint32 *)psx_addr(r_u32(0x8007A154u + 4u * buffer) + 20476u, 4u));
    }
    DrawSync(0);
    return 0xFFFFFFFFu;
}

uint32 sub_80013058(void)
{
    sint32 command;
    FUNCTION_MARKER(0x80013058, "GTOS.EXE");
    printf("arc main loop\n");
    w_u8(0x800787D0, 0);
    sub_80017B70(0x8004E33C);
    sub_80017F54(0x80078590, 0x8004DD28);
    sub_8001276C();
    sub_800127A8();
    sub_80029D78();
    sub_8002BA84(1);
    sub_80018038();
    sub_8002BA84(1);
    printf("stoped music\n");
    command = r_s8(0x800787D0);
    if (command == 1) {
        sub_80012EEC();
        printf("com : race\n");
        return 0;
    }
    if (command == 2) {
        printf("com :ending\n");
        return 1;
    }
    if (!command) printf("com : exit\n");
    return 0xFFFFFFFF;
}

uint32 sub_80011918(uint32 archive, uint32 name, uint32 destination)
{
    uint32 directory, count, entry, cursor, size, expected;
    uint32 source, offset, words[4], index, address, lane, upper_lane, high, low;
    uint32 unaligned;
    const char *native_name;
    sint32 ordinal = 0, sector;
    FUNCTION_MARKER(0x80011918, "GTOS.EXE");
    directory = archive + 512;
    count = r_u8(directory);
    native_name = (const char *)psx_addr(name, 32);
    for (entry = 0; entry < count; ++entry) {
        if (!gtmain_string_compare(directory + 8 + 52 * entry, name)) break;
    }
    if (entry == count) {
        printf("file <%s> not found.\n", native_name);
        return 0;
    }
    printf("found %d:<%s>\n", (sint32)entry, native_name);
    printf("sector : ");
    cursor = destination;
    for (;;) {
        sector = sub_80013A40(archive, entry, ordinal);
        printf("%d ", sector);
        if (sector < 0) break;
        source = directory + 5504 + ((uint32)sector << 7);
        unaligned = (source | cursor) & 3;
        for (offset = 0; offset < 128; offset += 16) {
            if (unaligned) {
                for (index = 0; index < 4; ++index) {
                    address = source + offset + 4 * index;
                    high = r_u32((address + 3) & ~3);
                    low = r_u32(address & ~3);
                    lane = address & 3;
                    words[index] = lane ? (low >> (8 * lane)) | (high << (8 * (4 - lane))) : low;
                }
                for (index = 0; index < 4; ++index) {
                    address = cursor + offset + 4 * index;
                    lane = address & 3;
                    upper_lane = (address + 3) & 3;
                    w_masked_u32((address + 3) & ~3, words[index] >> (8 * (3 - upper_lane)),
                        (1 << (upper_lane + 1)) - 1);
                    w_masked_u32(address & ~3, words[index] << (8 * lane), (15 << lane) & 15);
                }
            } else {
                for (index = 0; index < 4; ++index) words[index] = r_u32(source + offset + 4 * index);
                for (index = 0; index < 4; ++index) w_u32(cursor + offset + 4 * index, words[index]);
            }
        }
        cursor += 128;
        ordinal = (sint32)((uint32)ordinal + 1);
    }
    printf("\n");
    size = r_u16(directory + 52 * entry + 42);
    expected = r_u32(directory + 52 * entry + 56);
    size <<= 7;
    if (gtend_data_checksum(destination, size) != expected) {
        printf("    edc error.\n");
        return 0;
    }
    printf("   edc <%d> ok.\n", (sint32)expected);
    sub_80010E78(destination);
    return 1;
}

sint32 sub_80013A40(uint32 archive, uint32 entry, sint32 ordinal)
{
    uint32 directory = archive + 512;
    sint32 sector, index = 0;
    FUNCTION_MARKER(0x80013A40, "GTOS.EXE");
    sector = r_u16(directory + 52 * entry + 40);
    if (ordinal <= 0) return sector;
    do {
        sector = r_s16(directory + 3336 + (uint32)sector * 2);
        ++index;
        if (sector == -1) return -1;
    } while (index < ordinal);
    return sector;
}

uint32 sub_800104C0(void)
{
    uint32 archive, demo, loaded, result;
    GT_LOCAL_STACK_FRAME name_frame;
    FUNCTION_MARKER(0x800104C0, "GTOS.EXE");
    name_frame = gtos_local_stack_push(0x40, 0x800104C0);
    archive = sub_80029DD4(0x8004B37C, 0x8008CF7C, 0, 0);
    demo = r_u8(0x8007ABDE) + 1;
    w_u8(0x8007ABDE, demo);
    snprintf((char *)psx_addr(name_frame.address + 0x10, 32), 32, "Demo %d", (sint32)(demo & 255));
    loaded = sub_80011918(archive, name_frame.address + 0x10, archive + 0x20000);
    if (loaded) {
        w_u8(0x80081794, 4);
        result = sub_80010450(2);
    } else {
        w_u8(0x8007ABDE, 0);
        result = 4;
    }
    gtos_local_stack_pop(name_frame);
    return result;
}
void sub_800117A8(void)
{
    uint32 selection, resume, result;
    FUNCTION_MARKER(0x800117A8, "GTOS.EXE");
    if (r_u8(0x8007ABDD) == 6) {
        sub_8002A138(1);
        VSync(0);
        sub_8002A704(0);
        sub_8002B224();
        w_u8(0x8007ABDD, 0);
        sub_80012504_gtos(1);
    }
    resume = r_u8(0x8007ABDF);
    for (;;) {
        if (resume == 1) selection = 0;
        else if (resume == 2) selection = 1;
        else {
            sub_80011644();
            selection = r_u32(0x8004DA14);
        }
        resume = 0;
        if (selection == 0) {
            sub_80011780();
            w_u8(0x8007ABDF, 1);
            w_u8(0x80081794, 1);
            result = sub_80013058();
            if (!result) sub_80010450(0);
            else if (result == 1) sub_80010450(3);
        } else if (selection == 1) {
            sub_80011780();
            w_u8(0x8007ABDF, 2);
            sub_8001340C();
        } else if (selection == 2) {
            sub_80010450(1);
        } else if (selection == 3) {
            sub_80011780();
            sub_80013398();
        }
    }
}

static uint32 gtos_native_main(void)
{
    uint32 count, cursor;
    if (!r_u32(0x80076CCCu)) {
        w_u32(0x80076CCCu, 1u);
        count = r_u32(0x801B16B0u);
        cursor = 0x801B16B0u;
        if (count == 0xFFFFFFFFu) {
            count = 0u;
            if (r_u32(cursor + 4u)) {
                cursor += 4u;
                do { cursor += 4u; ++count; } while (r_u32(cursor));
            }
        }
        cursor = 0x801B16B0u + count * 4u;
        while (count) {
            uint32 callback = r_u32(cursor);
            cursor -= 4u;
            --count;
            /* TODO Dispatch any nonempty GTOS constructor list */
            gt_draft_unresolved_call(callback, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        }
    }
    {
        uint32 start = r_u32(0x80073ABCu), size = r_u32(0x80073AB8u);
        printf("GTOS heap: area = %08X, size = %08X, end = %08X\n", start, size, start + size);
    }
    /* Resume native callbacks disabled by GTMAIN shutdown */
    ResetCallbackPSX();
    if (!CdInit())
        return gt_draft_unresolved_call(0x80042B90u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    gtos_sound_init();
    /* Guest BIOS card driver setup is skipped for the native build */
    sub_8003A6AC();
    /* TODO Adapt SDK port state processing when GTOS begins polling controls */
    gtos_graph_reset(3u);
    gtos_mdec_reset(0u);
    InitGeom();
    sub_8003A6F0(1u);
    sub_8003A874();
    gtos_saved_data_init(0x8007ABA0u);
    w_u32(0x800756D8u, 0x80010154u);
    w_u32(0x800756DCu, 0xFFFFFFFFu);
    sub_8003A8F8(0x800756D0u);
    gtos_sequence_init();
    w_u16(0x80076360u, 60u);
    w_u16(0x80076362u, 256u);
    w_u16(0x80076730u, 60u);
    gtos_reverb_init();
    w_u16(0x1F801DAAu, (r_u16(0x1F801DAAu) & 0xFF7Fu) | 0x80u);
    sub_8001017C();
    gtos_resources_init();
    gtos_sound_bank_load();
    gtos_music_location_init();
    w_u16(0x1F801DAAu, r_u16(0x1F801DAAu) | 1u);
    if (!r_u8(0x8007ABDCu)) {
        w_u8(0x8007ABDCu, 1u);
        sub_800106A0();
        sub_800109A0();
    }
    w_u16(0x1F801D84u, 10922u);
    w_u16(0x1F801D86u, 10922u);
    sub_800117A8();
    return 0;
}

uint32 gtos_saved_data_store(uint32 state)
{
    sint32 elapsed = (sint32)r_u32(0x8007AA24u);
    sint64 product = (sint64)-2004318071 * elapsed;
    uint32 combined = (uint32)(product >> 32) + (uint32)elapsed;
    sint32 increment = ((sint32)combined >> 5) - (elapsed >> 31);
    uint32 channel, registers;
    w_u32(state, 0x47546F73u);
    w_u32(state + 64u, r_u32(state + 64u) + (uint32)increment);
    w_u32(state + 0xB398u, gtend_data_checksum(state, 0xB398u));
    for (channel = 0u; channel < 24u; ++channel) {
        w_u16(0x1F801C02u + channel * 16u, 0u);
        w_u16(0x1F801C00u + channel * 16u, 0u);
    }
    w_u32(0x8007412Cu, 0x400u);
    w_u32(0x80074184u, 0u);
    w_u32(0x80074130u, 0u);
    registers = r_u32(0x80074114u);
    w_u16(registers + 422u, 0x400u);
    w_u32(0x80074164u, 0u);
    w_u16(registers + 426u, (r_u16(registers + 426u) & 0xFFCFu) | 0x20u);
    w_u32(0x80074168u, state);
    w_u32(0x8007416Cu, 0x2CFu);
    /* The native upload completes synchronously before the SDK wait returns */
    if (!spu_upload(0x2000u, psx_addr(state, 0xB3C0u), 0xB3C0u))
        return gt_draft_unresolved_call(0x80045440u, state, 0xB3C0u, 0u, 0u, 0u, 0u, 0u, 0u);
    w_u16(registers + 426u, r_u16(registers + 426u) & 0xFFCFu);
    /* TODO Dispatch a nonzero original SPU transfer callback */
    if (r_u32(0x8007414Cu))
        return gt_draft_unresolved_call(r_u32(0x8007414Cu), 0xF0000000u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    w_u32(0x80074148u, 1u);
    return 1u;
}

sint32 sub_80010408(void)
{
    FUNCTION_MARKER(0x80010408, "GTOS.EXE");
    sub_8003A9A4();
    gtmain_bios_card_stop();
    sub_8003AA64();
    sub_8003CF40();
    sub_8003AAC8();
    return StopCallback();
}

uint32 sub_80010450(uint32 mode)
{
    uint32 path, executable;
    FUNCTION_MARKER(0x80010450, "GTOS.EXE");
    sub_80040D90();
    path = r_u32(0x8004D96C + mode * 4);
    executable = sub_80029DD4(path, 0x8008CF7C, 0, 0);
    w_u32(0x8007AA24, 0);
    gtos_saved_data_store(0x8007ABA0);
    sub_80010408();
    return sub_80029FB8(executable);
}

uint32 gtos_native_transition(uint32 executable)
{
    uint32 bound = r_u32(0x8008F1D8u);
    uint32 cursor;
    uint8 *payload, trailing;
    FILE *file = NULL;
    size_t received;
    int extra, failed;
    /* Select the translated image from the actual loaded PS-X EXE */
    if (memcmp(psx_addr(executable, 8u), "PS-X EXE", 8u) ||
        r_u32(executable + 16u) != 0x80045E80u || r_u32(executable + 24u) != 0x80010000u)
        return gt_draft_unresolved_call(0x8006A334u, executable, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    file = xport_fopen("DATA/GTOS.payload.bin", "rb");
    if (!file) goto failed;
    payload = (uint8 *)malloc(415744u);
    if (!payload) { fclose(file); goto failed; }
    received = xport_fread(payload, 1u, 415744u, file);
    extra = xport_fread(&trailing, 1u, 1u, file) != 0;
    failed = ferror(file);
    fclose(file);
    if (received != 415744u || extra || failed) { free(payload); goto failed; }
    memcpy(psx_addr(0x80010000u, 415744u), payload, 415744u);
    free(payload);
    /* The native entry loads decoded data without executing the PSLZ or BIOS loader */
    w_u32(0x8004D924u, bound);
    w_u32(0x8004D950u, 0x8004B2E0u - 0x80010000u);
    w_u32(0x8004D958u, 0x800756C4u - 0x8004D930u);
    w_u32(0x8004D960u, 0x801B56C4u - 0x800756C4u);
    w_u32(0x8004D964u, 1u);
    w_u32(0x8004D968u, 0u);
    cursor = 0x801B56C4u;
    do { cursor -= 4u; w_u32(cursor, 0u); } while (cursor >= 0x800756C4u);
    sub_80040D90();
    w_u8(0x801B16C0u, 0u);
    w_u32(0x80073B60u, 1u);
    return gtos_native_main();
failed:
    return gt_draft_unresolved_call(0x8006A334u, executable, bound, 0u, 0u, 0u, 0u, 0u, 0u);
}
