#include "batch.h"
#include "psx_gpu.h"
#include "xport_trace.h"

uint32 gtend_gpu_queue_read_word(uint32 address)
{
    uint32 port = address & 0x1FFFFFFF;
    uint32 value;

    if (port != 0x1F8010A8 && port != 0x1F801814) {
        gt_draft_failure("GPU queue register address", address);
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU queue prior memory error", address);
    }
    if (port == 0x1F801814u) {
        GpuRasterState raster;
        if (gpu_port_read(4u, &value) != 1) {
            gt_draft_failure("GPU status port service", address);
        }
        gpu_export_raster(&raster);
        value = (value & ~0x600u) | (raster.draw_flags & 0x600u);
    } else {
        value = r_u32(address);
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU queue register route", address);
    }
    return value;
}

void gtend_native_idle(void)
{
    (void)VSync(-1);
    if (psx_vblank_failed() ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND cooperative scene clock", 0x80010D0Cu);
    }
}
