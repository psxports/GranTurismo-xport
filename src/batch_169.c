#include "batch.h"

uint32 sub_800190C8(uint32 state)
{
    sint32 player, phase, error, bytes;
    uint32 slot, payload, garage, result;
    FUNCTION_MARKER(0x800190C8, "GTMENU.EXE");
    player = r_s16(state + 20);
    slot = state + (uint32)player * 2;
    phase = r_s16(slot + 28);
    error = r_s16(slot + 32);
    if (phase == 6) {
        w_u16(slot + 2, 0);
        w_u16(slot + 6, 0);
        w_u16(slot + 16, 0);
        phase = 7;
        error = 0;
    } else if (phase == 7) {
        payload = r_u32(0x80081F70) + 512;
        bytes = gt_native_load_payload(GT_NATIVE_SAVE_CAREER, psx_addr(payload, 27560), 27560);
        if (bytes == 27560) {
            phase = 8;
            error = 0;
        } else {
            phase = 1;
            error = bytes == 0 ? 4 : 6;
        }
    } else if (phase == 8) {
        payload = r_u32(0x80081F70) + 512;
        garage = payload + 12;
        if (gtmenu_save_payload_valid(payload)) {
            gtmenu_save_record_ids_decode(r_u32(0x80081F70) + 512);
            gtmenu_memory_copy(state + (uint32)player * 11080 + 36, garage, 11080);
            phase = 0;
            if (!r_s16(garage + 14)) {
                phase = 1;
                error = 7;
            }
        } else {
            phase = 1;
            error = 5;
        }
    }
    w_u16(slot + 28, phase);
    w_u16(slot + 32, error);
    result = 0;
    if (phase < 4) {
        result = (uint32)player ^ 1;
        if (phase >= 0) w_u16(state + 20, result);
    }
    return result;
}
