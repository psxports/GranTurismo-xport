#ifndef GT_POLYGON_CLIPPING_H
#define GT_POLYGON_CLIPPING_H

#include "game_state.h"

uint32 arcade_mesh_clipped_draw(const CAR_MESH *model);
uint32 clipped_model_triangles(const CAR_MESH *model, uint32 result, uint32 material);
uint32 clipped_model_quads(const CAR_MESH *model, uint32 result, uint32 material);

#endif
