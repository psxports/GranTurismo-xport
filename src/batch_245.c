#include "batch.h"
#include "game_frame_events.h"

sint32 sub_800162E8(uint32 event_class, uint32 specification, uint32 mode, uint32 callback_token)
{
    FUNCTION_MARKER(0x800162E8, "GTEND.EXE");
    return gt_frame_event_open_guest(event_class, specification, mode, callback_token);
}
