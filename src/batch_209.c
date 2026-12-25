#include "batch.h"

static void gtend_gpu_queue_operation(uint32 callback, uint32 first, uint32 second)
{
    switch (callback) {
    case 0x8001B7DCu:
        gtend_gpu_sdk_clr(first, second);
        return;
    case 0x8001BA0Cu:
        gtend_gpu_sdk_dws(first, second);
        return;
    case 0x8001BC48u:
        gtend_gpu_sdk_drs(first, second);
        return;
    case 0x8001BF00u:
        gtend_gpu_sdk_cwb(first, second);
        return;
    case 0x8001BF40u:
        gtend_gpu_sdk_cwc(first);
        return;
    default:
        gt_draft_failure("GTEND GPU queue operation", callback);
    }
}

uint32 sub_8001C28C(void)
{
    uint32 head, tail, first_index, second_index, third_index;
    uint32 status_address, callback, first, second, previous_mask;
    FUNCTION_MARKER(0x8001C28C, "GTEND.EXE");
    if ((gtend_gpu_queue_read_word(r_u32(0x80040A00u)) & 0x01000000u) != 0) {
        return 1;
    }
    previous_mask = psx_irq_native_mask_exchange(0);
    head = r_u32(0x80040A14u);
    tail = r_u32(0x80040A18u);
    w_u32(0x80040A20u, previous_mask);
    if (head != tail && (gtend_gpu_queue_read_word(r_u32(0x80040A00u)) & 0x01000000u) == 0) {
        for (;;) {
            tail = r_u32(0x80040A18u);
            head = r_u32(0x80040A14u);
            if (((tail + 1u) & 3u) == head && r_u32(0x80040928u) == 0) {
                (void)DMACallback(2, 0);
            }
            status_address = r_u32(0x800409F4u);
            while ((gtend_gpu_queue_read_word(status_address) & 0x04000000u) == 0) {
            }
            first_index = r_u32(0x80040A18u);
            second_index = r_u32(0x80040A18u);
            first = r_u32(0x800596B4u + second_index * 96u);
            third_index = r_u32(0x80040A18u);
            second = r_u32(0x800596B8u + third_index * 96u);
            callback = r_u32(0x800596B0u + first_index * 96u);
            gtend_gpu_queue_operation(callback, first, second);
            tail = r_u32(0x80040A18u);
            w_u32(0x80040A18u, (tail + 1u) & 3u);
            head = r_u32(0x80040A14u);
            tail = r_u32(0x80040A18u);
            if (head == tail) {
                break;
            }
            if ((gtend_gpu_queue_read_word(r_u32(0x80040A00u)) & 0x01000000u) != 0) {
                break;
            }
        }
    }
    previous_mask = r_u32(0x80040A20u);
    (void)psx_irq_native_mask_exchange((uint16)previous_mask);
    head = r_u32(0x80040A14u);
    tail = r_u32(0x80040A18u);
    if (head == tail && (gtend_gpu_queue_read_word(r_u32(0x80040A00u)) & 0x01000000u) == 0
        && r_u32(0x80040924u) != 0) {
        callback = r_u32(0x80040928u);
        if (callback != 0) {
            w_u32(0x80040924u, 0);
            if (callback != 0x80010C10u) {
                gt_draft_failure("GTEND GPU queue completion callback", callback);
            }
            gtend_ending_noop();
        }
    }
    head = r_u32(0x80040A14u);
    tail = r_u32(0x80040A18u);
    return (head - tail) & 3u;
}
