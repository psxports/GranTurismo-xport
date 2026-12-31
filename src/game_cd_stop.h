#ifndef GT_GAME_CD_STOP_H
#define GT_GAME_CD_STOP_H
#include "xport.h"
sint32 gt_cd_stop_request(uint32 request_address, sint32 (*query)(uint32 stop));
sint32 gt_cd_stop_wait(uint32 wait, sint32 (*request)(void), sint32 (*query)(uint32 stop));
#endif
