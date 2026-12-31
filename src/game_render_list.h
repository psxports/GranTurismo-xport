#ifndef GT_GAME_RENDER_LIST_H
#define GT_GAME_RENDER_LIST_H

#include "xport.h"

uint32 gt_ordering_node_insert(uint32 node, uint32 state, void (*partition)(void));
uint32 gt_draw_background(uint32 context, uint8 enabled, uint8 red, uint8 green, uint8 blue);

#endif
