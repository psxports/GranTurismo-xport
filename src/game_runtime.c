#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "boot.h"
#include "game_runtime.h"
#include "game_state.h"
#include "frame.h"
#include "game_services.h"
#include "psx_spu.h"
#include "stream.h"

#if defined(AP_WIN)
    #include <windows.h>
#endif

typedef struct
{
    uint32 previous, end, size, guard;
} GT_TEMP_HEADER;

/* largest live set: font input and pixels with two allocation headers */
#define GT_TEMP_CAPACITY (65536u + 2u * sizeof(GT_TEMP_HEADER))

static union
{
    uint64 alignment;
    uint8 bytes[GT_TEMP_CAPACITY];
} gt_temp_pool;

static uint32 gt_temp_used, gt_temp_peak, gt_temp_depth;

void *temp_acquire(uint32 bytes)
{
    GT_TEMP_HEADER header;
    uint32 extent;
    if (!bytes || bytes > GT_TEMP_CAPACITY - sizeof(header))
        game_failure("temporary pool extent", bytes);
    extent = (bytes + sizeof(header) + 15u) & ~15u;
    if (extent > GT_TEMP_CAPACITY - gt_temp_used)
        game_failure("temporary pool exhausted", bytes);
    header.previous = gt_temp_used;
    header.end = gt_temp_used + extent;
    header.size = bytes;
    header.guard = 0x47545450;
    memcpy(gt_temp_pool.bytes + gt_temp_used, &header, sizeof(header));
    gt_temp_used = header.end;
    ++gt_temp_depth;
    if (gt_temp_peak < gt_temp_used)
        gt_temp_peak = gt_temp_used;
    return gt_temp_pool.bytes + header.previous + sizeof(header);
}

void temp_release(void *buffer)
{
    GT_TEMP_HEADER header;
    uintptr base = (uintptr)gt_temp_pool.bytes, address = (uintptr)buffer;
    uint32 offset;
    if (address < base + sizeof(header) || address >= base + GT_TEMP_CAPACITY)
        game_failure("temporary pool pointer", 0);
    offset = (uint32)(address - base - sizeof(header));
    memcpy(&header, gt_temp_pool.bytes + offset, sizeof(header));
    if (!gt_temp_depth || header.guard != 0x47545450 || header.previous != offset || header.end != gt_temp_used)
        game_failure("temporary pool release order", offset);
    memset(gt_temp_pool.bytes + offset, 0xDD, gt_temp_used - offset);
    gt_temp_used = offset;
    --gt_temp_depth;
}

void temp_require_empty(void)
{
    if (gt_temp_used || gt_temp_depth)
        game_failure("temporary pool overlay lifetime", gt_temp_used);
}

/* GTMAIN.EXE 8007A7B8 */
sint32 frame_shutdown(void)
{
    frame_clock_stop(&race_frame);
    return 0;
}

__declspec(noreturn) void game_failure(const char *boundary, uint32 address)
{
    char message[512];
    FILE *log = NULL;
    snprintf(message, sizeof(message), "Gran Turismo stopped: %s (0x%08X). See native_failure.txt.", boundary, address);
#if defined(AP_WIN)
    OutputDebugStringA(message);
#endif
    log = xport_fopen("native_failure.txt", "w");
    if (log)
    {
        fprintf(log, "%s\n", message);
        fclose(log);
    }
#if defined(AP_WIN)
    MessageBoxA(NULL, message, "Gran Turismo native startup error", MB_OK | MB_ICONERROR);
    ExitProcess(2u);
#else
    fprintf(stderr, "%s\n", message);
    abort();
#endif
}

__declspec(noreturn) void arithmetic_failure(uint32 code)
{
    game_failure("arithmetic exception", code);
}

void boot_snapshot_seed(void);

void spu_init(void)
{
    static uint32 boot_seeded;
    SpuInit();
    if (!boot_seeded)
    {
        boot_snapshot_seed();
        boot_seeded = 1;
    }
}

/* temporary native boundaries do not grant original translation credit */

void spu_shutdown(void)
{
    if (SpuIsTransferCompleted(1) != 1)
        game_failure("SPU shutdown transfer", 0x80049B60);
    /* keep sample RAM for the next program */
}
