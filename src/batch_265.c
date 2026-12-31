#include "batch.h"
#include "game_stream_callbacks.h"

uint32 sub_8006FDA4(uint8 event, uint32 packet)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 flags, callback, status, consumed, result;
    FUNCTION_MARKER(0x8006FDA4, "GTMAIN.EXE");
    w_u8(0x800994BEu, event);
    flags = r_u32(packet);
    w_u32(0x800C00C0u, flags);
    if (event != 1) {
        return sub_8006FB2C(event, flags);
    }
    frame = gt_local_stack_push(8u, 0x8006FDA4u);
    (void)CdGetSector(psx_addr(frame.address, 4), 1);
    callback = r_u32(0x800994B0u);
    status = r_u8(0x800994C2u);
    if (callback != 0) {
        /* the installed callback ignores all three register arguments */
        
        consumed = gtmain_stream_ready_invoke(callback, event, packet, frame.address);
        if (consumed != 0) {
            w_u8(0x800994BFu, 2);
            result = 16;
            if (status == 16) {
                result = gtmain_stream_stop_request();
            }
            gt_local_stack_pop(frame);
            return result;
        }
    }
    result = 16;
    if ((r_u8(frame.address + 1u) & 128u) == 0 && status == 16) {
        result = gtmain_stream_position_update(psx_addr(frame.address, 4));
    }
    gt_local_stack_pop(frame);
    return result;
}

uint32 sub_80030CF4(uint8 event, uint32 packet)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 flags, callback, status, consumed, result;
    FUNCTION_MARKER(0x80030CF4, "GTOS.EXE");
    w_u8(0x8004F6A2u, event);
    flags = r_u32(packet);
    w_u32(0x80079EF8u, flags);
    if (event != 1) {
        return sub_80030A7C(event, flags);
    }
    frame = gtos_local_stack_push(8u, 0x80030CF4u);
    (void)CdGetSector(psx_addr(frame.address, 4), 1);
    callback = r_u32(0x800671ECu);
    status = r_u8(0x8004F6A6u);
    if (callback != 0) {
        /* the installed callback ignores all three register arguments */
        
        consumed = gtos_stream_ready_invoke(callback, event, packet, frame.address);
        if (consumed != 0) {
            w_u8(0x8004F6A3u, 2);
            result = 16;
            if (status == 16) {
                result = sub_80030978();
            }
            gtos_local_stack_pop(frame);
            return result;
        }
    }
    result = 16;
    if ((r_u8(frame.address + 1u) & 128u) == 0 && status == 16) {
        result = sub_800309D0(frame.address);
    }
    gtos_local_stack_pop(frame);
    return result;
}

