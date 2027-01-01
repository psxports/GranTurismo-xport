#ifndef GT_RENDER_H
#define GT_RENDER_H

#include "xport.h"

typedef struct ORDERING_LAYER
{
    struct ORDERING_LAYER *previous, *next;
    sint32 priority;
    uint32 count;
    uint8 *base[2], *current;
} ORDERING_LAYER;

typedef struct
{
    ORDERING_LAYER *head;
    uint8 *base[2];
    uint32 used, capacity;
} ORDERING_TABLE;

typedef struct
{
    ORDERING_LAYER boot_logo;
    ORDERING_LAYER ending_credits;
    ORDERING_LAYER menu_primary;
    ORDERING_LAYER menu_secondary;
    ORDERING_LAYER menu_tertiary;
    ORDERING_LAYER arcade_intro;
    ORDERING_LAYER arcade_title;
    ORDERING_LAYER arcade_panel;
    ORDERING_LAYER race_menu;
    ORDERING_LAYER race_tiles;
    ORDERING_LAYER race_hud;
    ORDERING_LAYER race_secondary;
    ORDERING_LAYER race_course;
    ORDERING_LAYER race_viewport;
} RENDER_LAYERS;

extern RENDER_LAYERS render_layers;

void ordering_init(ORDERING_TABLE *table, uint32 *storage, uint32 count);
void ordering_partition(ORDERING_TABLE *table);
uint8 *ordering_end(const ORDERING_TABLE *table, uint32 index);
uint32 ordering_select(ORDERING_TABLE *table, uint32 index, uint32 empty_result);
uint32 ordering_node_insert(ORDERING_LAYER *layer, ORDERING_TABLE *table);

void display_mask_set(uint32 enabled, uint32 *visible);

uint32 gpu_display_status_get(void);
void ending_idle(void);

#endif
