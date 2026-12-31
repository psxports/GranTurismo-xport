#ifndef GT_GAME_CD_COMMAND_H
#define GT_GAME_CD_COMMAND_H

#include "xport.h"

sint32 gt_cd_command_publish(uint8 command, uint32 parameter, uint32 command_slot,
    sint32 (*dispatch)(uint8 command, uint32 parameter));

#endif
