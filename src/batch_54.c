#include "batch.h"

void sub_80011908(void)
{
    FUNCTION_MARKER(0x80011908, "GTMENU.EXE");
    gtmenu_lists_clear();
}

uint32 sub_80017298(sint8 make, sint8 kind)
{
    /* original occurrences
     * GTMENU.EXE:0x80017298
     * GTMENU.EXE:0x800173AC
     */
    return gtmenu_car_list_rebuild(make, kind);
}
