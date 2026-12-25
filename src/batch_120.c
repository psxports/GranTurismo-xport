#include "batch.h"

uint32 sub_800174E8(uint32 image)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 table, sector, archive, raw, offset, result;
    FUNCTION_MARKER(0x800174E8, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(8, 0x800174E8);
    table = sub_80030FF8(0x80053838, frame.address, 0, 0);
    w_u32(0x80081ED0, table);
    offset = r_u32(table + image * 12 + 16);
    sector = r_u32(frame.address);
    w_u32(0x80080C04, (offset >> 11) + sector);
    archive = sub_80030FF8(0, 0x80080C04, 0, 0);
    raw = r_u32(0x800A7AB4);
    offset = r_u32(raw + 28);
    w_u32(0x80080C00, archive);
    result = gtmenu_resource_names_index(0x80080C08, raw + offset);
    gtmenu_local_stack_pop(frame);
    return result;
}

uint32 sub_80018618(void)
{
    uint32 archive;
    FUNCTION_MARKER(0x80018618, "GTMENU.EXE");
    gtmenu_configuration_defaults_initialize();
    archive = sub_80030AEC(0x80053A44, 0, 0, 0);
    w_u32(0x800A7AB4, archive);
    gtmenu_page_resources_initialize();
    gtmenu_music_resources_initialize();
    sub_800174E8(r_u8(0x8009B85D));
    gtmenu_sound_bank_load(0x80053A54);
    gtmenu_sound_tick_register();
    gtmenu_resource_archives_clear();
    gtmenu_resource_archive_load();
    VSync(0);
    sub_80032418(0);
    gtmenu_system_textures_load();
    return gtmenu_model_logo_reset();
}

void sub_80032418(uint32 enabled)
{
    FUNCTION_MARKER(0x80032418, "GTMENU.EXE");
    w_u32(0x800A8550, enabled);
    SetDispMask(enabled != 0);
}
