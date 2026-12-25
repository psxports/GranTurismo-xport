#include "batch.h"

sint32 gtmain_native_settings_action(uint32 loading)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 data, checksum, current;
    sint32 result;

    /* retain the reviewed restore helper's workspace-relative data offset */
    frame = gt_local_stack_push(632, 0x80044B28);
    data = frame.address + 530;
    if (loading) {
        result = gt_native_load_payload(GT_NATIVE_SAVE_SETTINGS, psx_addr(data, 100), 100);
        if (result > 0) {
            if (result != 100) result = -1;
            else {
                checksum = gtmain_data_checksum(data, 96);
                if (r_u32(data + 96) != checksum) result = -1;
                else result = gtmain_saved_setting_restore(frame.address, 0) ? 1 : -1;
            }
        }
    } else {
        current = r_u32(0x800BEA64);
        if (!xport_guest_copy(xport_guest_ref(data), xport_guest_ref(current), 96)) result = -1;
        else {
            checksum = gtmain_data_checksum(data, 96);
            w_u32(data + 96, checksum);
            result = gt_native_save_payload(GT_NATIVE_SAVE_SETTINGS, psx_addr(data, 100), 100);
        }
    }
    gt_local_stack_pop(frame);
    return result;
}
