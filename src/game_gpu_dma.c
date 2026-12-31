#include "batch.h"
#include "psx.h"
#include "xport_trace.h"

static void gt_gpu_dma_register(uint32 channel, uint32 token, uint32 pump_token,
    uint32 pointer_slot, uint32 callback_slot, PsxInterruptCallback dispatch)
{
    if (channel != 2u || (token && token != pump_token)) {
        gt_draft_failure("GPU DMA callback domain", token);
    }
    if (r_u32(pointer_slot) != 0x1F8010F4u) {
        gt_draft_failure("GPU DMA interrupt register binding", pointer_slot);
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU DMA prior memory error", callback_slot);
    }
    (void)DMACallbackGuest(channel, callback_slot, token, dispatch);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU DMA interrupt register route", pointer_slot);
    }
}

static void gtend_gpu_dma_pump(void)
{
    (void)sub_8001C28C();
}

static void gtmain_gpu_dma_pump(void)
{
    (void)sub_80088B54();
}

static void gtmenu_gpu_dma_pump(void)
{
    (void)sub_8004CDFC();
}

static void gtos_gpu_dma_pump(void)
{
    (void)sub_800485EC();
}

static void scus_gpu_dma_pump(void)
{
    (void)sub_8001C4BC();
}

void gtend_gpu_dma_callback(uint32 channel, uint32 callback_token)
{
    gt_gpu_dma_register(channel, callback_token, 0x8001C28Cu,
        0x80042328u, 0x80042334u, gtend_gpu_dma_pump);
}

void gtmain_gpu_dma_callback(uint32 channel, uint32 callback_token)
{
    gt_gpu_dma_register(channel, callback_token, 0x80088B54u,
        0x800B38B4u, 0x800B38C0u, gtmain_gpu_dma_pump);
}

void gtmenu_gpu_dma_callback(uint32 channel, uint32 callback_token)
{
    gt_gpu_dma_register(channel, callback_token, 0x8004CDFCu,
        0x8007D1F4u, 0x8007D200u, gtmenu_gpu_dma_pump);
}

void gtos_gpu_dma_callback(uint32 channel, uint32 callback_token)
{
    gt_gpu_dma_register(channel, callback_token, 0x800485ECu,
        0x80075684u, 0x80075690u, gtos_gpu_dma_pump);
}

void scus_gpu_dma_callback(uint32 channel, uint32 callback_token)
{
    gt_gpu_dma_register(channel, callback_token, 0x8001C4BCu,
        0x80037CA4u, 0x80037CB0u, scus_gpu_dma_pump);
}
