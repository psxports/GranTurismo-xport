#include "batch.h"

void sub_800163B8(sint32 event_handle)
{
    FUNCTION_MARKER(0x800163B8, "GTEND.EXE");
    EnterCriticalSectionPSX();
    DisableEvent(event_handle);
    CloseEvent(event_handle);
    ExitCriticalSection();
}
