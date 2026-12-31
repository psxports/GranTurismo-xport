#include "batch.h"

sint32 gtmenu_native_save_action(uint32 writing)
{
    uint32 allocation, payload;
    sint32 result, count, current;
    /* retain the original 2816C temporary allocation extent */
    allocation = sub_800452F8(40960);
    if (!allocation)
        return -1;
    payload = allocation + 512;
    if (writing)
    {
        count = r_s16(0x8009B87A);
        current = r_s16(0x8009B878);
        if (count < 0 || count > 100 || current < -1 || current >= count)
            result = -1;
        else
        {
            gtmenu_save_payload_export(payload);
            result = gt_native_save_payload(GT_NATIVE_SAVE_CAREER, psx_addr(payload, 27560), 27560);
        }
    }
    else
    {
        result = gt_native_load_payload(GT_NATIVE_SAVE_CAREER, psx_addr(payload, 27560), 27560);
        if (result > 0)
        {
            if (result != 27560 || !gtmenu_save_payload_valid(payload))
                result = -1;
            else
            {
                count = r_s16(payload + 26);
                current = r_s16(payload + 24);
                uint32 fresh_game = !count && !current && !r_u32(payload + 8);
                if (count < 0 || count > 100 || current < -1 ||
                    (current >= count && !fresh_game))
                    result = -1;
                else
                {
                    gtmenu_loaded_payload_apply(payload);
                    result = 1;
                }
            }
        }
    }
    sub_8004526C(allocation);
    return result;
}

uint32 sub_80018920(uint32 state, uint32 column, uint32 ordering, uint32 rectangle)
{
    uint32 slot;
    if (column >= 2)
        gt_draft_failure("Versus native save player", column);
    slot = state + 2 * column;
    /* cancel the omitted card retry prompt through the existing game exit state */
    if (r_s16(slot + 28) == 1)
    {
        w_u16(slot + 2, 1);
        w_u16(slot + 28, 4);
    }
    return 0;
}
