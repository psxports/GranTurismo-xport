#include "batch.h"

sint32 sub_80011C54(void)
{
    FUNCTION_MARKER(0x80011C54, "GTMENU.EXE");
    gtmenu_lists_clear();
    return gtmenu_catalog_nodes_build();
}

uint32 sub_80011F54(void)
{
    FUNCTION_MARKER(0x80011F54, "GTMENU.EXE");
    gtmenu_sound_workspaces_clear();
    gtmenu_sequences_initialize();
    gtmenu_reverb_preset_set(4, 0, 0);
    gtmenu_reverb_enable(1);
    gtmenu_reverb_depth_set(5408, 5408);
    gtmenu_voice_rate_set(60);
    gtmenu_sequence_rate_set(60);
    w_u32(0x8007DA88, 0xFFFFFFFF);
    return gtmenu_sound_settings_apply();
}

void sub_80011FBC(void)
{
    FUNCTION_MARKER(0x80011FBC, "GTMENU.EXE");
    gtmenu_voices_shutdown();
}

uint32 sub_800124CC(void)
{
    FUNCTION_MARKER(0x800124CC, "GTMENU.EXE");
    sub_8004520C();
    gtmenu_menu_initialize();
    gtmenu_menu_frame_loop();
    return sub_80012860();
}

uint32 sub_80012504(sint32 track)
{
    FUNCTION_MARKER(0x80012504, "GTMENU.EXE");
    return gtmenu_music_select(track);
}

uint32 sub_80012860(void)
{
    FUNCTION_MARKER(0x80012860, "GTMENU.EXE");
    gtmenu_page_runtime_release();
    gtmenu_hitboxes_disable();
    gtmenu_navigation_nodes_clear();
    return gtmenu_music_stop();
}
