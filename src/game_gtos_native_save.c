#include "batch.h"
#include "game_temp.h"
#include "xport_trace.h"

uint32 sub_80011ED4(void)
{
    w_u8(0x80075FE0, 0);
    w_u8(0x80075FE2, 0);
    sub_80014C44();
    w_u32(0x8007AA2C, 0);
    return 0;
}

sint32 gtos_native_profile_load(void)
{
    uint8 *payload = gt_temp_acquire(27560);
    sint32 size, copied;
    uint32 destination = 0x8018917C;

    size = gt_native_load_payload(GT_NATIVE_SAVE_CAREER, payload, 27560);
    if (size != 27560) {
        gt_temp_release(payload);
        return size ? -1 : 0;
    }
    sub_80014C44();
    copied = xport_guest_copy(xport_guest_ref(destination), xport_host_ref(payload), 27560);
    gt_temp_release(payload);
    if (!copied ||
        !sub_80010CCC(destination)) return -1;
    sub_8001017C();
    return 1;
}

sint32 gtos_native_profile_action(uint32 loading)
{
    uint32 payload = 0x8018917C;
    if (loading) return gtos_native_profile_load();
    sub_80014C44();
    sub_80010D1C(payload);
    return gt_native_save_payload(GT_NATIVE_SAVE_CAREER, psx_addr(payload, 27560), 27560);
}

uint32 sub_80011BB0(void)
{
    sint32 loaded;
    uint32 result;
    if (r_u8(0x80075FE2) == 3) return 4;
    loaded = gtos_native_profile_load();
    result = loaded > 0 ? 3 : loaded == 0 ? 4 : 5;
    w_u8(0x80075FE2, 3);
    w_u8(0x80075FE1, result);
    /* the omitted card status screen does not need its presentation delay */
    w_u8(0x80075FE0, 0);
    return result;
}

void gtos_native_autoload_begin(uint8 restore)
{
    sub_80011ED4();
    sub_80011BB0();
    if (!restore) {
        uint8 language = r_u8(0x8007ABDD);
        w_u8(0x8004DA20, language ? language : 1);
    }
}
