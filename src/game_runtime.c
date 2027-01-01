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
    /* keep the PsyQ event API */
    #undef OpenEvent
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

uint32 critical_enter(void)
{
    /* Dummy entry reports available serialization without changing IRQ state */
    return 1;
}

void critical_exit(void)
{
    /* User-authorized no-op without pending callback dispatch */
}

/* GTMAIN.EXE 8008AF08 */
uint32 bios_critical_enter(void)
{
    return (uint32)EnterCriticalSectionPSX();
}

/* GTMAIN.EXE 8008AF28 */
uint32 bios_critical_exit_result(void)
{
    /* Native dummy exit uses a neutral result, not a BIOS result claim */
    critical_exit();
    return 0;
}

void bios_cd_remove(void)
{
    /* The native fixed-disc path has no BIOS CD handler to remove */
}

void bios_exception_return(void)
{
    /* Native callbacks finish through the ordinary C calling convention */
}

void bios_exception_reset(void)
{
    psx_bios_reset_entry_interrupt();
}

void card_absent_init(uint32 mode)
{
    MemCardInit(mode);
    if (!psx_memcard_mount(0, NULL, 0) || !psx_memcard_mount(16, NULL, 0))
        game_failure("Native empty memory card sockets", 0x80082698);
}

/* GTMAIN.EXE 80082698 */
void bios_card_init(uint32 mode)
{
    /* User-authorized native configuration has two empty card sockets */
    card_absent_init(mode);
    xport_bios_init_card(mode);
}

/* GTMAIN.EXE 80082878 */
void bios_card_start(void)
{
    MemCardStart();
    xport_bios_start_card();
}

/* GTMAIN.EXE 80082888 */
void bios_card_stop(void)
{
    MemCardStop();
}

/* GTMAIN.EXE 8007A694 */
void frame_events_disable(void)
{
    uint32 index;
    EnterCriticalSectionPSX();
    for (index = 0; index < 8; ++index)
    {
        DisableEvent(race_frame.card_handles[index]);
    }
    ExitCriticalSection();
}

/* GTMAIN.EXE 8007B6E4 */
void frame_callback_remove(VBLANK_NODE *node)
{
    EnterCriticalSectionPSX();
    vblank_remove(&race_frame, node);
    ExitCriticalSection();
}

/* GTMAIN.EXE 8007B734 */
sint32 race_frame_event_open(uint32 event_class, uint32 specification, uint32 mode, PsxEventCallback callback)
{
    FUNCTION_MARKER(0x8007B734, "GTMAIN.EXE");
    return frame_event_open(event_class, specification, mode, callback);
}

/* GTMAIN.EXE 8007A7B8 */
sint32 frame_shutdown(void)
{
    if (!race_frame.registered)
        return -1;
    race_frame.registered = 0;
    VSyncCallback(NULL);
    return 0;
}

sint32 frame_event_open(uint32 event_class, uint32 specification, uint32 mode, PsxEventCallback callback)
{
    sint32 result;
    EnterCriticalSectionPSX();
    result = OpenEvent(event_class, specification, mode, callback);
    if (result != -1)
        EnableEvent(result);
    ExitCriticalSection();
    return result;
}

/* GTMAIN.EXE 8007A754 */
void input_stop_when_ready(void)
{
    uint32 port;
    do
    {
        VSync(0);
        for (port = 0; port < 8; ++port)
        {
            if (!input_connected(port))
                break;
        }
    } while (port != 8);
    PadStopCom();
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
    SpuSetTransferCallback(NULL);
    DMACallback(4, NULL);
    /* keep sample RAM for the next program */
}
