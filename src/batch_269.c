#include "batch.h"

uint32 sub_80088B54(void)
{
    uint32 head, tail, first_index, second_index, third_index;
    uint32 status_address, callback, first, second, previous_mask;
    FUNCTION_MARKER(0x80088B54, "GTMAIN.EXE");
    if ((gtend_gpu_queue_read_word(r_u32(0x800B2598u)) & 0x01000000u) != 0) {
        return 1;
    }
    previous_mask = psx_irq_native_mask_exchange(0);
    head = r_u32(0x800B25ACu);
    tail = r_u32(0x800B25B0u);
    w_u32(0x800B25B8u, previous_mask);
    if (head != tail && (gtend_gpu_queue_read_word(r_u32(0x800B2598u)) & 0x01000000u) == 0) {
        for (;;) {
            tail = r_u32(0x800B25B0u);
            head = r_u32(0x800B25ACu);
            if (((tail + 1u) & 3u) == head && r_u32(0x800B24C0u) == 0) {
                gtmain_gpu_dma_callback(2, 0);
            }
            status_address = r_u32(0x800B258Cu);
            while ((gtend_gpu_queue_read_word(status_address) & 0x04000000u) == 0) {
            }
            first_index = r_u32(0x800B25B0u);
            second_index = r_u32(0x800B25B0u);
            first = r_u32(0x800B6144u + second_index * 96u);
            third_index = r_u32(0x800B25B0u);
            second = r_u32(0x800B6148u + third_index * 96u);
            callback = r_u32(0x800B6140u + first_index * 96u);
            (void)gtmain_gpu_queue_callback(callback, first, second);
            tail = r_u32(0x800B25B0u);
            w_u32(0x800B25B0u, (tail + 1u) & 3u);
            head = r_u32(0x800B25ACu);
            tail = r_u32(0x800B25B0u);
            if (head == tail) {
                break;
            }
            if ((gtend_gpu_queue_read_word(r_u32(0x800B2598u)) & 0x01000000u) != 0) {
                break;
            }
        }
    }
    previous_mask = r_u32(0x800B25B8u);
    (void)psx_irq_native_mask_exchange((uint16)previous_mask);
    head = r_u32(0x800B25ACu);
    tail = r_u32(0x800B25B0u);
    if (head == tail && (gtend_gpu_queue_read_word(r_u32(0x800B2598u)) & 0x01000000u) == 0
        && r_u32(0x800B24BCu) != 0) {
        callback = r_u32(0x800B24C0u);
        if (callback != 0) {
            w_u32(0x800B24BCu, 0);
            gt_gpu_queue_completion_invoke(0x800B24B4u, callback);
        }
    }
    head = r_u32(0x800B25ACu);
    tail = r_u32(0x800B25B0u);
    return (head - tail) & 3u;
}

uint32 sub_8004CDFC(void)
{
    uint32 head, tail, first_index, second_index, third_index;
    uint32 status_address, callback, first, second, previous_mask;
    FUNCTION_MARKER(0x8004CDFC, "GTMENU.EXE");
    if ((gtend_gpu_queue_read_word(r_u32(0x8007BED8u)) & 0x01000000u) != 0) {
        return 1;
    }
    previous_mask = psx_irq_native_mask_exchange(0);
    head = r_u32(0x8007BEECu);
    tail = r_u32(0x8007BEF0u);
    w_u32(0x8007BEF8u, previous_mask);
    if (head != tail && (gtend_gpu_queue_read_word(r_u32(0x8007BED8u)) & 0x01000000u) == 0) {
        for (;;) {
            tail = r_u32(0x8007BEF0u);
            head = r_u32(0x8007BEECu);
            if (((tail + 1u) & 3u) == head && r_u32(0x8007BE00u) == 0) {
                gtmenu_gpu_dma_callback(2, 0);
            }
            status_address = r_u32(0x8007BECCu);
            while ((gtend_gpu_queue_read_word(status_address) & 0x04000000u) == 0) {
            }
            first_index = r_u32(0x8007BEF0u);
            second_index = r_u32(0x8007BEF0u);
            first = r_u32(0x800AC884u + second_index * 96u);
            third_index = r_u32(0x8007BEF0u);
            second = r_u32(0x800AC888u + third_index * 96u);
            callback = r_u32(0x800AC880u + first_index * 96u);
            (void)gtmenu_gpu_queue_callback(callback, first, second);
            tail = r_u32(0x8007BEF0u);
            w_u32(0x8007BEF0u, (tail + 1u) & 3u);
            head = r_u32(0x8007BEECu);
            tail = r_u32(0x8007BEF0u);
            if (head == tail) {
                break;
            }
            if ((gtend_gpu_queue_read_word(r_u32(0x8007BED8u)) & 0x01000000u) != 0) {
                break;
            }
        }
    }
    previous_mask = r_u32(0x8007BEF8u);
    (void)psx_irq_native_mask_exchange((uint16)previous_mask);
    head = r_u32(0x8007BEECu);
    tail = r_u32(0x8007BEF0u);
    if (head == tail && (gtend_gpu_queue_read_word(r_u32(0x8007BED8u)) & 0x01000000u) == 0
        && r_u32(0x8007BDFCu) != 0) {
        callback = r_u32(0x8007BE00u);
        if (callback != 0) {
            w_u32(0x8007BDFCu, 0);
            gt_gpu_queue_completion_invoke(0x8007BDF4u, callback);
        }
    }
    head = r_u32(0x8007BEECu);
    tail = r_u32(0x8007BEF0u);
    return (head - tail) & 3u;
}

uint32 sub_800485EC(void)
{
    uint32 head, tail, first_index, second_index, third_index;
    uint32 status_address, callback, first, second, previous_mask;
    FUNCTION_MARKER(0x800485EC, "GTOS.EXE");
    if ((gtend_gpu_queue_read_word(r_u32(0x80074368u)) & 0x01000000u) != 0) {
        return 1;
    }
    previous_mask = psx_irq_native_mask_exchange(0);
    head = r_u32(0x8007437Cu);
    tail = r_u32(0x80074380u);
    w_u32(0x80074388u, previous_mask);
    if (head != tail && (gtend_gpu_queue_read_word(r_u32(0x80074368u)) & 0x01000000u) == 0) {
        for (;;) {
            tail = r_u32(0x80074380u);
            head = r_u32(0x8007437Cu);
            if (((tail + 1u) & 3u) == head && r_u32(0x80074290u) == 0) {
                gtos_gpu_dma_callback(2, 0);
            }
            status_address = r_u32(0x8007435Cu);
            while ((gtend_gpu_queue_read_word(status_address) & 0x04000000u) == 0) {
            }
            first_index = r_u32(0x80074380u);
            second_index = r_u32(0x80074380u);
            first = r_u32(0x800783C4u + second_index * 96u);
            third_index = r_u32(0x80074380u);
            second = r_u32(0x800783C8u + third_index * 96u);
            callback = r_u32(0x800783C0u + first_index * 96u);
            (void)gtos_gpu_queue_callback(callback, first, second);
            tail = r_u32(0x80074380u);
            w_u32(0x80074380u, (tail + 1u) & 3u);
            head = r_u32(0x8007437Cu);
            tail = r_u32(0x80074380u);
            if (head == tail) {
                break;
            }
            if ((gtend_gpu_queue_read_word(r_u32(0x80074368u)) & 0x01000000u) != 0) {
                break;
            }
        }
    }
    previous_mask = r_u32(0x80074388u);
    (void)psx_irq_native_mask_exchange((uint16)previous_mask);
    head = r_u32(0x8007437Cu);
    tail = r_u32(0x80074380u);
    if (head == tail && (gtend_gpu_queue_read_word(r_u32(0x80074368u)) & 0x01000000u) == 0
        && r_u32(0x8007428Cu) != 0) {
        callback = r_u32(0x80074290u);
        if (callback != 0) {
            w_u32(0x8007428Cu, 0);
            gt_gpu_queue_completion_invoke(0x80074284u, callback);
        }
    }
    head = r_u32(0x8007437Cu);
    tail = r_u32(0x80074380u);
    return (head - tail) & 3u;
}

uint32 sub_8001C4BC(void)
{
    uint32 head, tail, first_index, second_index, third_index;
    uint32 status_address, callback, first, second, previous_mask;
    FUNCTION_MARKER(0x8001C4BC, "SCUS_941.94");
    if ((gtend_gpu_queue_read_word(r_u32(0x80036AF8u)) & 0x01000000u) != 0) {
        return 1;
    }
    previous_mask = psx_irq_native_mask_exchange(0);
    head = r_u32(0x80036B0Cu);
    tail = r_u32(0x80036B10u);
    w_u32(0x80036B18u, previous_mask);
    if (head != tail && (gtend_gpu_queue_read_word(r_u32(0x80036AF8u)) & 0x01000000u) == 0) {
        for (;;) {
            tail = r_u32(0x80036B10u);
            head = r_u32(0x80036B0Cu);
            if (((tail + 1u) & 3u) == head && r_u32(0x80036A20u) == 0) {
                scus_gpu_dma_callback(2, 0);
            }
            status_address = r_u32(0x80036AECu);
            while ((gtend_gpu_queue_read_word(status_address) & 0x04000000u) == 0) {
            }
            first_index = r_u32(0x80036B10u);
            second_index = r_u32(0x80036B10u);
            first = r_u32(0x800A8324u + second_index * 96u);
            third_index = r_u32(0x80036B10u);
            second = r_u32(0x800A8328u + third_index * 96u);
            callback = r_u32(0x800A8320u + first_index * 96u);
            (void)scus_gpu_queue_callback(callback, first, second);
            tail = r_u32(0x80036B10u);
            w_u32(0x80036B10u, (tail + 1u) & 3u);
            head = r_u32(0x80036B0Cu);
            tail = r_u32(0x80036B10u);
            if (head == tail) {
                break;
            }
            if ((gtend_gpu_queue_read_word(r_u32(0x80036AF8u)) & 0x01000000u) != 0) {
                break;
            }
        }
    }
    previous_mask = r_u32(0x80036B18u);
    (void)psx_irq_native_mask_exchange((uint16)previous_mask);
    head = r_u32(0x80036B0Cu);
    tail = r_u32(0x80036B10u);
    if (head == tail && (gtend_gpu_queue_read_word(r_u32(0x80036AF8u)) & 0x01000000u) == 0
        && r_u32(0x80036A1Cu) != 0) {
        callback = r_u32(0x80036A20u);
        if (callback != 0) {
            w_u32(0x80036A1Cu, 0);
            gt_gpu_queue_completion_invoke(0x80036A14u, callback);
        }
    }
    head = r_u32(0x80036B0Cu);
    tail = r_u32(0x80036B10u);
    return (head - tail) & 3u;
}
