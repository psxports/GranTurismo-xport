#include "batch.h"
#include "game_font_defaults.h"

static void gtend_font_default_command(uint32 flags)
{
    gtend_text_command(flags);
}

static const GT_FONT_DEFAULT_PROFILE gtend_font_default_profile = {
    0x80058B40, 0x800260FC,
    sub_8001425C, gtend_800132cc, gtend_font_default_command, gtend_800133b0
};

/* original GTEND.EXE:80012C84 */
uint32 sub_80012C84(uint32 font)
{
    FUNCTION_MARKER(0x80012C84, "GTEND.EXE");
    return gt_font_defaults(font, &gtend_font_default_profile);
}
