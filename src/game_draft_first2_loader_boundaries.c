#include "batch.h"
#include "game_native_policy.h"

uint32 gtmain_loader_exec_image(uint32 executable)
{
    uint32 argument;
    FUNCTION_MARKER(0x8006A334u, "GTMAIN.EXE");
    (void)EnterCriticalSectionPSX();
    FlushCache();
    argument = r_u32(0x8009997Cu);
    return sub_8006A2B0(executable, argument);
}
