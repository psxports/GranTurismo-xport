#ifndef GT_GAME_FRAME_BIND_H
#define GT_GAME_FRAME_BIND_H
#include "xport.h"
uint32 gt_frame_draw_apply(uint32 alternate, uint32 current_slot, uint32 alternate_slot, uint32 environments);
uint32 gt_packet_buffers_publish(uint32 first, uint32 second, uint32 bytes, uint32 slots);
sint32 gt_display_mode_init(uint32 flags, uint32 mode_table, uint32 context);
#endif
