#include "batch.h"

uint32 sub_800397D0(uint32 model, uint32 context)
{
    uint32 source, result;
    FUNCTION_MARKER(0x800397D0, "GTMENU.EXE");
    source = r_u32(model + 8);
    result = source;
    w_u32(context + 992, source);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 0, gtmain_polygon_clip_draw);
    result = gt_clipped_model_quads(model, context, &source, &model, result, 0, gtmain_polygon_clip_draw);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 1, gtmain_polygon_clip_draw);
    result = gt_clipped_model_quads(model, context, &source, &model, result, 1, gtmain_polygon_clip_draw);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 2, gtmain_polygon_clip_draw);
    result = gt_clipped_model_quads(model, context, &source, &model, result, 2, gtmain_polygon_clip_draw);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 3, gtmain_polygon_clip_draw);
    return gt_clipped_model_quads(model, context, &source, &model, result, 3, gtmain_polygon_clip_draw);
}
