#include "batch.h"

uint32 sub_8003A758(uint32 bit)
{
    uint32 result;
    FUNCTION_MARKER(0x8003A758, "GTOS.EXE");
    result = r_u16(0x800736A8) | bit;
    w_u16(0x800736A8, result);
    return result;
}

sint32 sub_8003A774(void)
{
    FUNCTION_MARKER(0x8003A774, "GTOS.EXE");
    return sub_8003A758(1);
}

sint32 sub_8003A794(void)
{
    FUNCTION_MARKER(0x8003A794, "GTOS.EXE");
    return sub_8003A758(2);
}

sint32 sub_8003A7B4(void)
{
    FUNCTION_MARKER(0x8003A7B4, "GTOS.EXE");
    return sub_8003A758(4);
}

sint32 sub_8003A7D4(void)
{
    FUNCTION_MARKER(0x8003A7D4, "GTOS.EXE");
    return sub_8003A758(8);
}

sint32 sub_8003A7F4(void)
{
    FUNCTION_MARKER(0x8003A7F4, "GTOS.EXE");
    return sub_8003A758(16);
}

sint32 sub_8003A814(void)
{
    FUNCTION_MARKER(0x8003A814, "GTOS.EXE");
    return sub_8003A758(32);
}

sint32 sub_8003A834(void)
{
    FUNCTION_MARKER(0x8003A834, "GTOS.EXE");
    return sub_8003A758(64);
}

sint32 sub_8003A854(void)
{
    FUNCTION_MARKER(0x8003A854, "GTOS.EXE");
    return sub_8003A758(128);
}

uint32 sub_8003BA00(uint32 event_class, uint32 specification, uint32 mode, PsxEventCallback callback)
{
    sint32 event;
    FUNCTION_MARKER(0x8003BA00, "GTOS.EXE");
    gt_native_critical_enter();
    event = OpenEvent(event_class, specification, mode, callback);
    if (event != -1) EnableEvent(event);
    gt_native_critical_exit();
    return event;
}
