#ifndef GT_ARCADE_MODELS_H
#define GT_ARCADE_MODELS_H

#include "game_state.h"

uint32 arcade_scene_model_draw(uint8 *ordering, sint32 x, sint32 y, uint32 camera_yaw, uint32 camera_pitch, uint32 camera_roll, uint32 object_yaw, uint32 object_pitch, uint32 object_roll, uint32 translation_x, uint32 translation_y, uint32 translation_z, uint32 offset_y, const CAR_GEOMETRY *mesh, uint32 page_first, uint32 clut_first, uint32 page_second, uint32 clut_second, uint32 projection, uint32 width, uint32 height);
sint32 arcade_projection_horizontal(SCENE_VIEW *context);
sint32 arcade_projection_vertical(SCENE_VIEW *context);
uint32 arcade_projection_scale(SCENE_VIEW *context);
uint32 arcade_projection_prepare(SCENE_VIEW *context);
sint32 arcade_wheel_matrix_scale(sint32 scale);
uint32 arcade_wheel_position_set(sint32 x, sint32 y, sint32 z);
void arcade_shadow_draw(const CAR_SHADOW *shadow);

#endif
