#include "batch.h"
#include "game_cd_command.h"

static sint32 gt_cd_control_f_guest(uint8 command, uint32 parameter)
{
    return gtmain_cd_command_native(command, parameter ? psx_addr(parameter, 1u) : NULL);
}

sint32 sub_800141DC(uint8 command, uint32 parameter)
{
    FUNCTION_MARKER(0x800141DC, "GTEND.EXE");
    return gt_cd_command_publish(command, parameter, 0x80058A34, gt_cd_control_f_guest);
}

sint32 sub_800404F8(uint8 command, uint32 parameter)
{
    FUNCTION_MARKER(0x800404F8, "GTMENU.EXE");
    return gt_cd_command_publish(command, parameter, 0x800A856C, gt_cd_control_f_guest);
}

sint32 sub_8002FC7C(uint8 command, uint32 parameter)
{
    FUNCTION_MARKER(0x8002FC7C, "GTOS.EXE");
    return gt_cd_command_publish(command, parameter, 0x80079EF4, gt_cd_control_f_guest);
}

sint32 sub_80012CF8(uint8 command, uint32 parameter)
{
    FUNCTION_MARKER(0x80012CF8, "SCUS_941.94");
    return gt_cd_command_publish(command, parameter, 0x800A369C, gt_cd_control_f_guest);
}
