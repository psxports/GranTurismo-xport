#include "batch.h"
#include "psx.h"

static uint32 gt_gpu_mask_exchange(uint32 pointer_slot, uint16 value)
{
    if (r_u32(pointer_slot) != 0x1F801074u) {
        gt_draft_failure("GPU interrupt mask register binding", pointer_slot);
    }
    return psx_irq_native_mask_exchange(value);
}

uint32 gtend_gpu_intr_mask(uint16 value)
{
    return gt_gpu_mask_exchange(0x800422B0u, value);
}

uint32 gtmenu_gpu_intr_mask(uint16 value)
{
    return gt_gpu_mask_exchange(0x8007D17Cu, value);
}

uint32 gtos_gpu_intr_mask(uint16 value)
{
    return gt_gpu_mask_exchange(0x8007560Cu, value);
}

uint32 scus_gpu_intr_mask(uint16 value)
{
    return gt_gpu_mask_exchange(0x80037C2Cu, value);
}
