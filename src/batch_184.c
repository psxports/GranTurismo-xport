#include "batch.h"

uint32 sub_800103AC(void)
{
    sint32 credits;
    uint32 flags;
    FUNCTION_MARKER(0x800103AC, "GTMENU.EXE");
    sub_80044AC0();
    sub_80010204();
    if (gtmenu_days_get()) {
        gtmenu_record_counters_decrement();
        credits = gtmenu_credits_get();
        if (credits > 2000000000)
            gtmenu_credits_set(2000000000);
    } else {
        gtmenu_player_state_initialize();
    }
    sub_800124CC();
    flags = r_u32(0x800A2408);
    w_u32(0x800A2408, flags | 0x10C40037);
    gtmenu_record_counters_increment();
    return sub_80010314();
}

uint32 sub_80010450_gtmenu(void)
{
    uint32 flags;
    FUNCTION_MARKER(0x80010450, "GTMENU.EXE");
    sub_80012860();
    flags = r_u32(0x800A2408);
    w_u32(0x800A2408, flags | 0x10C40037);
    sub_80030B80(0x8009B820);
    sub_800102CC();
    return sub_80030FA8(0x8009B820);
}
