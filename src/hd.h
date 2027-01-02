#ifndef GT_HD_H
#define GT_HD_H

#include "game_state.h"

typedef struct
{
    uint64 cursor;
    uint32 fields, advance;
} HD_CLOCK;

uint32 hd_clock_steps(HD_CLOCK *clock, uint64 field, uint32 interval);
float hd_clock_phase(const HD_CLOCK *clock);

void hd_needle(const uint8 *packet, uint32 slot, sint32 x, sint32 y, float rpm, float maximum);
void hd_free(void);
void race_pause_release(void);
void hd_begin_step(sint32 active);
void hd_end_step(const FRAME_BUFFERS *buffers);
void hd_present(float phase);
sint32 hd_preview_capture(const CAR_GEOMETRY *model);
void hd_preview_invalidate(const CAR_GEOMETRY *model);
void hd_preview_light(void);
sint32 hd_preview_wheel(uint32 wheel, sint32 radius, sint32 scale);
extern const uint32 wheel_faces[][8];
void hd_car_visible(uint32 slot, uint32 reflection);
void race_palette_swap(const uint8 *packet, uint32 tile, sint32 restore);
void hd_smoke_spawn(uint32 group, uint32 bit);
void hd_replaced_packets(const uint8 *start);
void hd_background_tiles(const uint8 *start, const uint8 *end);
void hd_preview_platform(const uint8 *start);
void hd_hud_edge(const uint8 *start, sint32 edge);
void hd_race_view(sint32 index);
void hd_rear_view(const SCENE_VIEW *camera);
void hd_car_texture(const CAR_TEXTURE *image, uint32 page);
void hd_course_textures(const TEXTURE_SET *textures);
void hd_course_release(void);
sint32 hd_course_active(void);

#endif
