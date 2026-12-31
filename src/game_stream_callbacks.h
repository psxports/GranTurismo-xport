#ifndef GT_GAME_STREAM_CALLBACKS_H
#define GT_GAME_STREAM_CALLBACKS_H

#include "game_local_stack.h"

void gt_stream_callbacks_install(uint32 completion_address,
    void (*sync)(uint8 status, uint8 *result), void (*ready)(uint8 status, uint8 *result));
void gt_stream_callback_guest(uint8 status, uint8 *result,
    void (*receive)(uint8 status, uint32 packet),
    GT_LOCAL_STACK_FRAME (*push)(uint32 bytes, uint32 owner),
    void (*pop)(GT_LOCAL_STACK_FRAME frame), uint32 owner);

/* native target dispatch remains a separate integration boundary */
uint32 gtmain_stream_ready_invoke(uint32 callback, uint8 event,
    uint32 packet, uint32 sector);
uint32 gtos_stream_ready_invoke(uint32 callback, uint8 event,
    uint32 packet, uint32 sector);

#endif
