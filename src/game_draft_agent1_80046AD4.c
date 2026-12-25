#include "game_first2_registry.h"

/* GTMAIN.EXE 80046AD4 */
uint32 gtmain_menu_transition_exit(uint32 descriptor)
{
    /* original occurrences
     * GTMAIN.EXE:0x80046AD4
     * GTOS.EXE:0x8001F22C
     */
    w_u8(descriptor + 12u, 1u);
    w_u8(descriptor + 13u, 12u);
    return 12u;
}
