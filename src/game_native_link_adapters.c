#include "batch.h"
#include "game_stream_callbacks.h"
#include "psx_spu.h"
#include <stdio.h>

/* temporary native boundaries do not grant original translation credit */
static __declspec(noreturn) void gt_link_unavailable(const char *symbol, uint32 target, uint32 argument0, uint32 argument1, uint32 argument2)
{
    char boundary[224];
    snprintf(boundary, sizeof(boundary), "temporary %s: args=%08X,%08X,%08X", symbol, argument0, argument1, argument2);
    gt_draft_failure(boundary, target);
}

uint32 gtmain_platform_exit(sint32 status)
{
    gt_link_unavailable("native exit and loader handoff", 0u, (uint32)status, 0u, 0u);
}

uint32 gt_bios_a0_06(sint32 status)
{
    gt_link_unavailable("BIOS A0:06 exit", 0xA0u, (uint32)status, 0u, 0u);
}

sint32 gt_native_pad_sio_rw(uint32 port, sint32 command)
{
    uint32 physical_port;
    if (command != -2)
    {
        gt_link_unavailable("PAD serial command", port, (uint32)command, 0u, 0u);
    }
    switch (port)
    {
        case 0x800B5D0Cu:
            physical_port = 0u;
            break;
        case 0x800B5DFCu:
            physical_port = 1u;
            break;
        case 0x800450ECu:
            physical_port = 0u;
            break;
        case 0x800451DCu:
            physical_port = 1u;
            break;
        case 0x8009B410u:
            physical_port = 0u;
            break;
        case 0x8009B500u:
            physical_port = 1u;
            break;
        case 0x80076A9Cu:
            physical_port = 0u;
            break;
        case 0x80076B8Cu:
            physical_port = 1u;
            break;
        case 0x80037DE0u:
            physical_port = 0u;
            break;
        case 0x80037ED0u:
            physical_port = 1u;
            break;
        default:
            gt_link_unavailable("PAD serial owner", port, (uint32)command, 0u, 0u);
    }
    return psx_pad_serial_transfer(port, command, physical_port, 0u, -20);
}

sint32 gtend_pad_stage_callback(uint32 token, uint32 port)
{
    if (token == 0x800198D0u)
    {
        return sub_800198D0(port);
    }
    gt_link_unavailable("gtend PAD stage", token, port, 0u, 0u);
}

sint32 gtmenu_pad_stage_callback(uint32 token, uint32 port)
{
    if (token == 0x80043FCCu)
    {
        return sub_80043FCC(port);
    }
    gt_link_unavailable("gtmenu PAD stage", token, port, 0u, 0u);
}

sint32 gtos_pad_stage_callback(uint32 token, uint32 port)
{
    if (token == 0x800401B0u)
    {
        return sub_800401B0(port);
    }
    gt_link_unavailable("gtos PAD stage", token, port, 0u, 0u);
}

sint32 scus_pad_stage_callback(uint32 token, uint32 port)
{
    if (token == 0x80015A40u)
    {
        return sub_80015A40(port);
    }
    gt_link_unavailable("scus PAD stage", token, port, 0u, 0u);
}

void gtmain_runtime_finalizer_invoke(uint32 callback)
{
    switch (callback)
    {
        case 0x80082A4Cu:
            (void)gtmain_runtime_finalize();
            return;
        case 0x80028A58u:
        case 0x8006F11Cu:
        case 0x80071964u:
        case 0x8007D33Cu:
            gtend_runtime_noop();
            return;
        default:
            gt_link_unavailable("gtmain finalizer", callback, 0u, 0u, 0u);
    }
}

void gtend_runtime_finalizer_invoke(uint32 callback)
{
    switch (callback)
    {
        case 0x8001D224u:
            (void)sub_8001D224();
            return;
        case 0x8001E784u:
            gtend_runtime_noop();
            return;
        default:
            gt_link_unavailable("gtend finalizer", callback, 0u, 0u, 0u);
    }
}

uint32 gtend_runtime_destructor_invoke(uint32 callback)
{
    if (callback == 0x8001D224u)
    {
        return sub_8001D224();
    }
    gt_link_unavailable("gtend destructor", callback, 0u, 0u, 0u);
}

void gtmenu_runtime_finalizer_invoke(uint32 callback)
{
    switch (callback)
    {
        case 0x80044AC0u:
            (void)sub_80044AC0();
            return;
        case 0x80010E54u:
        case 0x80035F54u:
        case 0x80035FB8u:
        case 0x80045D44u:
            gtend_runtime_noop();
            return;
        default:
            gt_link_unavailable("gtmenu finalizer", callback, 0u, 0u, 0u);
    }
}

uint32 gtmenu_runtime_destructor_invoke(uint32 callback)
{
    if (callback == 0x80044AC0u)
    {
        return sub_80044AC0();
    }
    gt_link_unavailable("gtmenu destructor", callback, 0u, 0u, 0u);
}

void gtos_runtime_finalizer_invoke(uint32 callback)
{
    switch (callback)
    {
        case 0x80040CA4u:
            (void)sub_80040CA4();
            return;
        case 0x8002A474u:
        case 0x8002F2D0u:
        case 0x8004221Cu:
            gtend_runtime_noop();
            return;
        default:
            gt_link_unavailable("gtos finalizer", callback, 0u, 0u, 0u);
    }
}

uint32 gtos_runtime_destructor_invoke(uint32 callback)
{
    if (callback == 0x80040CA4u)
    {
        return sub_80040CA4();
    }
    gt_link_unavailable("gtos destructor", callback, 0u, 0u, 0u);
}

void scus_runtime_finalizer_invoke(uint32 callback)
{
    switch (callback)
    {
        case 0x80011548u:
        case 0x800168F8u:
            gtend_runtime_noop();
            return;
        default:
            gt_link_unavailable("scus finalizer", callback, 0u, 0u, 0u);
    }
}

uint32 scus_runtime_destructor_invoke(uint32 callback)
{
    gt_link_unavailable("scus destructor", callback, 0u, 0u, 0u);
}

uint32 gtmenu_list_callback_invoke(uint32 callback, uint32 ordering, uint32 node)
{
    if (callback == 0x8001A0BCu)
    {
        return sub_8001A0BC(ordering, node);
    }
    gt_link_unavailable("GTMENU list callback", callback, ordering, node, 0u);
}

void gtend_pad_sdk_send_load_info(uint32 guest_context)
{
    gt_link_unavailable("PsyQ _padSendAtLoadInfo", guest_context, 0u, 0u, 0u);
}

uint32 gtend_pad_sdk_receive_load_info(uint32 guest_context)
{
    gt_link_unavailable("PsyQ _padRecvAtLoadInfo", guest_context, 0u, 0u, 0u);
}

void gtend_pad_sdk_send_load_act(uint32 guest_context)
{
    gt_link_unavailable("PsyQ sendAtLoadAct", guest_context, 0u, 0u, 0u);
}

uint32 gtend_pad_sdk_receive_load_act(uint32 guest_context)
{
    gt_link_unavailable("PsyQ recvAtLoadAct", guest_context, 0u, 0u, 0u);
}

void gtend_pad_sdk_send_align(uint32 guest_context)
{
    gt_link_unavailable("PsyQ sendAtActAlign", guest_context, 0u, 0u, 0u);
}

uint32 gtend_pad_sdk_receive_align(uint32 guest_context)
{
    gt_link_unavailable("PsyQ recvAtActAlign", guest_context, 0u, 0u, 0u);
}

void gtend_pad_sdk_send_main_mode(uint32 guest_context)
{
    gt_link_unavailable("PsyQ sendAtMainMode", guest_context, 0u, 0u, 0u);
}

uint32 gtend_pad_sdk_receive_main_mode(uint32 guest_context)
{
    gt_link_unavailable("PsyQ recvAtMainMode", guest_context, 0u, 0u, 0u);
}

uint32 gt_pad_response_invoke(uint32 callback, uint32 guest_context)
{
    switch (callback)
    {
        case 0x80018F50u:
        case 0x800815D8u:
        case 0x8004364Cu:
        case 0x8003F830u:
        case 0x800150C0u:
            return gtend_pad_sdk_receive_load_info(guest_context);
        case 0x80019250u:
        case 0x800818D8u:
        case 0x8004394Cu:
        case 0x8003FB30u:
        case 0x800153C0u:
            return gtend_pad_sdk_receive_load_act(guest_context);
        case 0x80019548u:
        case 0x80081BD0u:
        case 0x80043C44u:
        case 0x8003FE28u:
        case 0x800156B8u:
            return gtend_pad_sdk_receive_align(guest_context);
        case 0x800196FCu:
        case 0x80081D84u:
        case 0x80043DF8u:
        case 0x8003FFDCu:
        case 0x8001586Cu:
            return gtend_pad_sdk_receive_main_mode(guest_context);
        default:
            gt_link_unavailable("PAD response callback", callback, guest_context, 0u, 0u);
    }
}

uint32 gtmain_stream_ready_invoke(uint32 callback, uint8 event, uint32 packet, uint32 sector)
{
    gt_link_unavailable("gtmain stream ready callback", callback, event, packet, sector);
}

uint32 gtos_stream_ready_invoke(uint32 callback, uint8 event, uint32 packet, uint32 sector)
{
    gt_link_unavailable("gtos stream ready callback", callback, event, packet, sector);
}

uint32 gtend_80021830(uint32 destination, uint32 size)
{
    gt_link_unavailable("gtend_80021830", 0u, destination, size, 0u);
}

uint32 gtend_80021940(uint32 source, uint32 size)
{
    gt_link_unavailable("gtend_80021940", 0u, source, size, 0u);
}

uint32 gtmenu_spu_read(uint32 guest_destination, uint32 bytes)
{
    uint32 units = r_u32(0x8007BD1C);
    if (bytes > 0x7EFF0)
        bytes = 0x7EFF0;
    if (!bytes || (bytes & 63) || units > 0xFFFF)
        gt_draft_failure("GTMENU native SPU read extent", bytes);
    if (spu_read_blocks(psx_addr(guest_destination, bytes), (uint16)units, (uint16)(bytes >> 6)) != 1)
        gt_draft_failure("GTMENU native SPU read", guest_destination);
    if (!r_u32(0x8007BD3C))
        w_u32(0x8007BD38, 0);
    return bytes;
}

uint32 gtmenu_spu_write(uint32 source, uint32 bytes)
{
    uint32 units = r_u32(0x8007BD1C);
    uint32 mode = r_u32(0x8007BD20);
    if (bytes > 0x7EFF0)
        bytes = 0x7EFF0;
    if (units > 0xFFFF || mode > 1)
        gt_draft_failure("GTMENU native SPU write binding", units);
    SpuSetTransferMode((sint32)mode);
    if (SpuSetTransferStartAddr(units << 3) != (units << 3) ||
        SpuWrite(psx_addr(source, bytes), bytes) != bytes)
        gt_draft_failure("GTMENU native SPU write", source);
    if (!r_u32(0x8007BD3C))
        w_u32(0x8007BD38, 0);
    return bytes;
}

uint32 gtos_spu_read(uint32 guest_destination, uint32 bytes)
{
    gt_link_unavailable("gtos_spu_read", 0u, guest_destination, bytes, 0u);
}

uint32 gtend_80022660(void)
{
    gt_link_unavailable("gtend_80022660: retain SPU RAM", 0u, 0u, 0u, 0u);
}

void gtmenu_spu_shutdown(void)
{
    uint32 event = r_u32(0x8007BC8C);
    if (SpuIsTransferCompleted(1) != 1)
        gt_draft_failure("GTMENU SPU shutdown transfer", 0x80049B60);
    w_u32(0x8007BCF4, 0);
    w_u32(0x8007BD3C, 0);
    w_u32(0x8007BD40, 0);
    SpuSetTransferCallback(NULL);
    DMACallback(4, NULL);
    /* the shared native owner keeps sample RAM across Exec */
    if (event)
    {
        if (event & 0xFFFF0000u)
        {
            CloseEventPSX(event);
            DisableEventPSX(event);
        }
        else
        {
            CloseEvent((sint32)event);
            DisableEvent((sint32)event);
        }
    }
}

void gtos_spu_shutdown(void)
{
    uint32 event;
    if (r_u32(0x800741E4) != 1)
    {
        return;
    }
    w_u32(0x800741E4, 0);
    w_u32(0x8007414C, 0);
    w_u32(0x80074150, 0);
    /* undo the native registration made by gtos_sound_init */
    DMACallback(4, NULL);
    event = r_u32(0x8007417C);
    if (event)
    {
        CloseEvent((sint32)event);
        DisableEvent((sint32)event);
    }
}

void scus_spu_shutdown(void)
{
    gt_link_unavailable("scus_spu_shutdown: retain SPU RAM", 0u, 0u, 0u, 0u);
}

uint32 sub_8001004C(uint32 result)
{
    gt_link_unavailable("GTMENU loader continuation", 0x8001004Cu, result, r_u32(0x800566B0u), r_u32(0x800566ACu));
}
