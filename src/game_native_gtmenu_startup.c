#include "batch.h"
#include "game_native_assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void gtmenu_native_run(uint32 argc, uint32 argv, uint32 stack)
{
    const uint32 bytes = 448512;
    FILE *file = xport_fopen("DATA/GTMENU.payload.bin", "rb");
    uint8 *payload, trailing;
    size_t received;
    sint32 failed, extra;
    uint32 cursor, result;

    if (!file)
        gt_draft_failure("GTMENU image open", 0x80010000);
    payload = malloc(bytes);
    if (!payload)
    {
        fclose(file);
        gt_draft_failure("GTMENU image allocation", bytes);
    }
    received = xport_fread(payload, 1, bytes, file);
    extra = xport_fread(&trailing, 1, 1, file) != 0;
    failed = ferror(file);
    fclose(file);
    if (received != bytes || extra || failed)
    {
        free(payload);
        gt_draft_failure("GTMENU image extent", (uint32)received);
    }
    memcpy(psx_addr(0x80010000, bytes), payload, bytes);
    free(payload);
    gt_native_disc_mount();
    /* publish actual Exec arguments and the original startup data extents */
    w_u32(0x800566AC, stack);
    w_u32(0x800566D8, 0x8004F850 - 0x80010000);
    w_u32(0x800566E0, 0x8007D234 - 0x800566B0);
    w_u32(0x800566E8, 0x800ACA00 - 0x8007D234);
    w_u32(0x800566EC, argc);
    w_u32(0x800566F0, argv);
    cursor = 0x800ACA00;
    do
    {
        cursor -= 4;
        w_u32(cursor, 0);
    } while (cursor >= 0x8007D234);
    /* reuse the shared GPU/DMA register service for the menu queue */
    psx_native_bus_bind();
    /* resume host callbacks stopped by the outgoing overlay */
    ResetCallbackPSX();
    sub_8004515C();
    result = sub_800103AC();
    sub_8004499C((sint32)result);
}
