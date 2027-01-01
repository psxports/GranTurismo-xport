#ifndef GT_MENU_MODELS_H
#define GT_MENU_MODELS_H

#include "game_state.h"

const char *menu_car_file(void);
ARCHIVE_TABLE menu_model_directory_load(const char *path, uint8 *buffer, uint32 capacity);
uint32 menu_projection_horizontal(SCENE_VIEW *context);
uint32 menu_projection_vertical(SCENE_VIEW *context);
uint32 menu_projection_prepare(SCENE_VIEW *view);
uint32 menu_projection_scale(SCENE_VIEW *context);
void menu_model_section_load(const char *path, const ARCHIVE_TABLE *table, uint32 section, uint8 *output, uint32 capacity);
uint32 menu_mesh_clipped_draw(const CAR_MESH *model);
uint32 menu_vector_normalize(sint16 output[2], const sint16 input[2]);

#endif
