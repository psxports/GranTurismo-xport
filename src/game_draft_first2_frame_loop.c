#include "game_temp.h"
#include "game_first2_registry.h"
#include "game_draft_registry.h"
#include "game_frame_run.h"
#include <string.h>

static void frame_tables_publish(uint32 *first, uint32 *second, uint32 count)
{
    uintptr_t base = (uintptr_t)DRAM, a = (uintptr_t)first, b = (uintptr_t)second;
    uint32 bytes;
    /* TODO Bind ordering arrays allocated outside actual DRAM */
    if (count > PSX_DRAM_SIZE / 4u || a < base || b < base)
        gt_draft_failure("GTMAIN native ordering buffer outside DRAM", 0x80078A90u);
    bytes = count * 4u;
    if (a - base > PSX_DRAM_SIZE - bytes || b - base > PSX_DRAM_SIZE - bytes)
        gt_draft_failure("GTMAIN native ordering buffer extent", 0x80078A90u);
    gtmain_audio_buffers_init(0x80000000u + (uint32)(a - base),
        0x80000000u + (uint32)(b - base), count);
}

uint8 *gtmain_frame_context_get(void)
{
    return (uint8 *)psx_addr(r_u32(0x800C0098u), 40u);
}

static uint32 frame_context_address(uint8 *context)
{
    uintptr base = (uintptr)DRAM, address = (uintptr)context;
    if (!context || address < base || address - base > PSX_DRAM_SIZE - 40) {
        gt_draft_failure("GTMAIN frame context outside DRAM", 0x800C0098);
    }
    return 0x80000000u + (uint32)(address - base);
}







static sint32 frame_callback(uint32 token, uint32 argument)
{
    if (!token || token == 0x8006F11Cu) return 0;
    if (token == 0x80028968u) return gtmain_race_loading_tick();
    if (token == 0x80028984u) return gtmain_race_loading_done();
    if (token == 0x800288F4u) { gtmain_race_loading_draw(); return 0; }
    if (token == 0x8002B5A4u) { gtmain_race_ordering_reset(); return 0; }
    if (token == 0x8002B5D8u) return (sint32)gtmain_race_frame_finish();
    if (token == 0x8002B328u) { gtmain_race_frame_tick(); return 0; }
    if (token == 0x8002B44Cu) return gtmain_race_frame_status();
    if (token == 0x8002BA60u) { gtmain_race_frame_draw(); return 0; }
    if (token == 0x80035810u) return (sint32)gtmain_menu_draw();
    if (token == 0x80035AF0u) return (sint32)gtmain_menu_tick();
    if (token == 0x80035978u) return (sint32)gtmain_menu_exit_requested();
    if (token == 0x80035D90u) return gtmain_menu_overlay_tick();
    if (token == 0x80038304u) return (sint32)gtmain_menu_end_panel_tick();
    if (token == 0x80036350u) return gtmain_menu_race_selection_tick();
    if (token == 0x800336D8u) return gtmain_menu_name_commit_tick();
    if (token == 0x80034470u) return gtmain_menu_reward_tick();
    if (token == 0x800325C4u) return gtmain_menu_result_list_tick();
    /* TODO Resolve remaining native callback identities and their typed arguments */
    gt_draft_failure("GTMAIN native frame callback", token);
}

static void frame_wait_missing(void)
{
    /* TODO Bind the unselected no-argument frame wait */
    gt_draft_failure("GTMAIN frame wait service", 0x8007A1FCu);
}

static sint32 frame_status_callback(uint32 token)
{
    if (token == 0x8006F11Cu) return (sint32)token;
    /* TODO Bind meaningful results of callbacks translated with a void ABI */
    if (!token || token == 0x800288F4u || token == 0x8002B5A4u ||
        token == 0x8002B328u || token == 0x8002BA60u)
        gt_draft_failure("GTMAIN native frame status result", token);
    return frame_callback(token, 0u);
}

/* GTMAIN.EXE 8006A21C */
/* Original: GTMAIN.EXE:sub_8006A21C. */ uint8 *gtmain_resource_read_retry(uint32 path, uint8 *buffer, uint32 capacity, uint32 decoded_bytes)
{
    for (;;) {
        uint8 *result = gtmain_cd_file_load_native(path, buffer, capacity, capacity, decoded_bytes);
        if (result || r_u32(0x800B1AB0u) == 12u) return result;
        gtmain_cd_file_retry_hook();
    }
}

/* GTMAIN.EXE 80078914 */
/* Original: GTMAIN.EXE:sub_80078914. */ void gtmain_font_texture_upload(uint32 destination, sint32 page, const uint8 *data)
{
    uint32 *pixels = gt_temp_acquire(32768), value;
    uint32 bits = (uint32)page, x = (bits & 15u) << 6, y = (bits >> 4) << 8;
    PSX_RECT rectangle = {(sint16)x, (sint16)y, 64, 256};
    uint8 *decoded;
    DrawSync(0);
    decoded = gtmain_lz_decode((uint8 *)pixels, 32768u, data, 32768u, 32768);
    LoadImagePSX(&rectangle, (uint32 *)decoded);
    memset(psx_addr(destination, 32u), 0, 32u);
    w_u16(destination + 8u, (uint16)((x >> 4) | (y << 6)));
    value = r_u32(destination + 8u);
    w_u8(destination + 15u, 100u);
    value = (value & 0xFFE0FFFFu) | ((bits & 31u) << 16);
    value = ((value & 0xFF9FFFFFu) | 0x200000u) & 0xFE7FFFFFu;
    w_u32(destination + 8u, value);
    w_u8(destination + 12u, 128u);
    w_u8(destination + 13u, 128u);
    w_u8(destination + 14u, 128u);
    DrawSync(0);
    gt_temp_release(pixels);
}

/* GTMAIN.EXE 8006F078 */
/* Original: GTMAIN.EXE:sub_8006F078. */ uint32 gtmain_frame_tables_bind(uint32 *first, uint32 *second, uint32 count)
{
    frame_tables_publish(first, second, count);
    gtmain_frame_tables_clear(2);
    return 0;
}

/* GTMAIN.EXE 80070240 */
/* Original: GTMAIN.EXE:sub_80070240. */ uint32 gtmain_ordering_clear(uint32 index)
{
    return gt_ordering_clear_guest(index, 0x800C00E4, 0x800C00F0,
        0x800C00E0, 0x800B2574, 0x800B2560, 0x80070240);
}

uint32 gt_ordering_clear_guest(uint32 index, uint32 table_slots,
    uint32 count_slot, uint32 head_slot, uint32 header_address,
    uint32 header_target, uint32 owner)
{
    uint32 table = r_u32(table_slots + 4u * index);
    uint32 count = r_u32(count_slot), node;
    uint32 result = table;
    if (count > 0x80000u) gt_draft_failure("Native ordering table extent", owner);
    ClearOTagRNativePSX((uint32 *)psx_addr(table, count ? count * 4u : 4u),
        (sint32)count, header_address, header_target);
    node = r_u32(head_slot);
    while (node) {
        w_u32(node + 24u, r_u32(node + 16u + 4u * index));
        node = r_u32(node + 4u);
        result = index << 2u;
    }
    return result;
}

/* GTMAIN.EXE 8006C410 */
/* Original: GTMAIN.EXE:sub_8006C410. */ uint32 gtmain_frame_tables_clear(sint32 selection)
{
    if (selection == 0) return gtmain_ordering_clear(r_u32(0x800BFF68u));
    else if (selection == 1) return gtmain_ordering_clear(r_u32(0x800BFF6Cu));
    else if (selection == 2) { gtmain_ordering_clear(0u); gtmain_ordering_clear(1u); }
    return selection == 2 ? 0u : selection < 2 ? 1u : 2u;
}

/* GTMAIN.EXE 800702F8 */
/* Original: GTMAIN.EXE:sub_800702F8. */ void gtmain_ordering_submit(uint32 index)
{
    uint32 link = gtmain_audio_buffer_end(index);
    DrawOTag((uint32 *)psx_addr(link, 4u));
}

/* GTMAIN.EXE 80078B60 */
/* Original: GTMAIN.EXE:sub_80078B60. */ void gtmain_frame_submit(uint32 alternate)
{
    gtmain_ordering_submit(r_u32(alternate ? 0x800BFF6Cu : 0x800BFF68u));
}

/* GTMAIN.EXE 80078BF0 */
/* Original: GTMAIN.EXE:sub_80078BF0. */ uint32 gtmain_frame_links_reset(uint32 alternate)
{
    return gtmain_packet_buffer_select(r_u32(alternate ? 0x800BFF6Cu : 0x800BFF68u));
}

/* GTMAIN.EXE 8006F900 */
/* Original: GTMAIN.EXE:sub_8006F900. */ uint32 gtmain_frame_prepare(uint32 alternate)
{
    gtmain_frame_tables_clear((sint32)alternate);
    return gtmain_frame_links_reset(alternate);
}

/* GTMAIN.EXE 80078AB0 */
/* Original: GTMAIN.EXE:sub_80078AB0. */ uint32 gtmain_frame_display_begin(void)
{
    ResetGraph(1);
    return gtmain_frame_environments_apply();
}

/* GTMAIN.EXE 80078AD8 */
/* Original: GTMAIN.EXE:sub_80078AD8. */ void gtmain_frame_swap(uint32 wait_mode)
{
    uint32 second = r_u32(0x800BFF6Cu), first = r_u32(0x800BFF68u);
    w_u32(0x800BFF68u, second);
    w_u32(0x800BFF6Cu, first);
    if (wait_mode == 1u || wait_mode == 2u) {
        if (wait_mode == 2u) DrawSync(0);
        frame_wait_missing();
    }
    gtmain_frame_environments_apply();
    if (!r_u32(0x800BFF70u)) gtmain_display_mask(1u);
}

static void main_frame_begin(void)
{
    (void)gtmain_frame_display_begin();
}

static void main_frame_prepare(void)
{
    (void)gtmain_frame_prepare(0);
}

static void main_frame_swap(void)
{
    gtmain_frame_swap(0);
}

static void main_frame_submit(void)
{
    gtmain_frame_submit(1);
}

static void main_frame_dispatch(uint32 callback)
{
    (void)frame_callback(callback, 0);
}

static const GT_FRAME_RUN_PROFILE main_frame_profile = {
    0x800C0098, 0x800C0094, 0x800C0090, 0x800C009C, 0x800BFF74,
    0x8006F11C, 0x8006F124, 0x8006F174,
    gt_local_stack_push, gt_local_stack_pop,
    gtmain_frame_callback_insert, gtmain_frame_callback_remove,
    main_frame_begin, main_frame_prepare, main_frame_swap, main_frame_submit,
    main_frame_dispatch, frame_status_callback
};

sint32 gt_frame_run_with(uint32 descriptor, const GT_FRAME_RUN_PROFILE *profile)
{
    GT_LOCAL_STACK_FRAME frame = profile->push(0x38, profile->owner);
    uint32 node = frame.address + 0x10;
    uint32 callback = r_u32(descriptor);
    sint32 result;
    w_u32(profile->descriptor_slot, descriptor);
    w_u32(profile->frame_slot, 0);
    w_u32(profile->callback_slot, callback ? callback : profile->fallback);
    w_u32(profile->tick_slot, 0);
    w_u32(node + 8, profile->vblank);
    w_u32(node + 12, 0);
    profile->insert(node);
    VSync(0);
    profile->begin();
    for (;;) {
        callback = r_u32(descriptor + 4);
        if (callback) {
            profile->dispatch(callback);
        }
        if (!r_u8(descriptor + 38)) {
            profile->prepare();
        }
        callback = r_u32(descriptor + 8);
        if (callback) {
            profile->dispatch(callback);
        }
        callback = r_u32(descriptor + 12);
        if (callback) {
            result = profile->status(callback);
            if (result) {
                break;
            }
        }
        callback = r_u32(descriptor + 16);
        if (callback) {
            profile->dispatch(callback);
        }
        if (!r_u8(descriptor + 36)) {
            DrawSync(0);
        }
        callback = r_u32(descriptor + 20);
        if (callback) {
            profile->dispatch(callback);
        }
        {
            sint32 required = r_s32(profile->minimum_slot);
            while (r_s32(profile->tick_slot) < required) {
                VSync(-1);
            }
        }
        if (r_u8(descriptor + 37)) {
            w_u32(profile->tick_slot, 0);
            while (!r_u32(profile->tick_slot)) {
                callback = r_u32(descriptor + 24);
                if (callback) {
                    profile->dispatch(callback);
                }
                VSync(-1);
            }
        }
        w_u32(profile->tick_slot, 0);
        if (r_u8(descriptor + 36)) {
            ResetGraph(1);
        }
        callback = r_u32(descriptor + 28);
        if (callback) {
            profile->dispatch(callback);
        }
        profile->swap();
        callback = r_u32(descriptor + 32);
        if (callback) {
            profile->dispatch(callback);
        }
        if (!r_u8(descriptor + 38)) {
            profile->submit();
        }
    }
    DrawSync(0);
    profile->remove(node);
    profile->pop(frame);
    return result;
}

/* GTMAIN.EXE 8006F174 */
/* Original: GTMAIN.EXE:sub_8006F174. */ sint32 gtmain_frame_run(uint8 *context)
{
    FUNCTION_MARKER(0x8006F174, "GTMAIN.EXE");
    return gt_frame_run_with(frame_context_address(context), &main_frame_profile);
}
