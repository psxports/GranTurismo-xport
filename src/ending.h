#ifndef ENDING_H
#define ENDING_H

#include "cd.h"
#include "sound_bank.h"
#include "psx.h"
#include "frame.h"

typedef struct
{
    uint32 display, upload, frame_count, last_frame;
    uint8 warmup, ready, enabled, delay;
} ENDING_MOVIE;

extern ENDING_MOVIE ending_movie;

typedef struct
{
    uint8 delay, interval;
    uint16 count;
} BUTTON_REPEAT;

typedef struct
{
    uint16 valid, held, pressed, released, repeated;
    BUTTON_REPEAT counters[16];
} PAD_STATE;

typedef struct
{
    const char *title, *left, *right;
    sint8 selected, step;
} MENU_CHOICE;

extern PAD_STATE arcade_pads[2], arcade_intro_pad;
uint32 pad_reset(PAD_STATE *state, uint8 delay, uint8 interval);
void pad_repeat(PAD_STATE *state, uint32 buttons, sint32 (*repeat)(BUTTON_REPEAT *, uint32));
sint32 pad_decode(PAD_STATE *state, const uint8 *packet, void (*clear)(PAD_STATE *), uint32 (*update)(PAD_STATE *, uint32), sint32 (*repeat)(BUTTON_REPEAT *, uint32));

__declspec(noreturn) void game_failure(const char *boundary, uint32 address);
void text_command(uint8 flags);
const char *ending_sound_path_get(void);
void ordering_initialize(void);
uint32 ending_ordering_reset(sint32 mode);
uint32 ending_ordering_clear(uint32 slot);
uint8 *font_draw_mode(uint8 *ordering);
void ending_ordering_partition(void);
void ending_ordering_submit(uint32 slot);
void display_current(void);
uint8 *ending_ordering_end(uint32 slot);
void display_buffer(uint32 alternate);
void ordering_submit_buffer(uint32 alternate);
uint32 text_begin(uint8 *ordering);
sint32 text_character(sint8 input_character);
void ending_text_position_set(sint16 x, sint16 y);
void display_enable(void);
uint32 frame_clear(sint32 mode);
void ending_frame_swap(sint32 mode);
uint32 primitive_buffer_select(uint32 alternate);
uint32 primitive_buffer_reset(uint32 slot);
void ending_display_mask_set(uint32 mode);

uint32 sound_play_gain(const SOUND_SAMPLE *entry, uint32 scale, uint32 pan, sint32 priority, uint32 gain);
void ending_sound_sample_upload(uint32 spu_address, const uint8 *source, uint32 size);

void file_retry_hook(void);
void runtime_noop(void);
uint32 credits_layout(void);
uint32 credits_reset(void);
sint32 font_string_width_measure(sint32 font, const char *text);
uint32 ending_font_select(sint32 font);
uint32 ending_text_color_set(uint32 color);
uint32 ending_string_draw(uint8 *ordering, sint32 x, sint32 y, const char *text);
uint32 ending_rectangle_draw(uint8 *ordering, const uint32 corners[2], uint32 color);
uint32 ending_glyph_string_draw(uint8 *ordering, sint32 x, sint32 y, const char *text);
uint32 ending_main(void);
uint32 return_to_menu(void);
void sound_resources_initialize(void);
uint32 ending_catalog_load(void);
sint32 ending_vblank_init(uint32 mode);
uint32 ending_cd_mix_enable(uint32 enabled);
sint32 ending_vblank_stop(void);
uint32 ending_text_draw(const ORDERING_LAYER *state);
uint32 ending_shapes_draw(const ORDERING_LAYER *state);
uint32 credits_remaining(void);
void ending_drawing_apply(uint32 mode);
uint32 ending_draw(void);
uint32 ending_input(void);
uint32 ending_complete(void);
uint32 ending_frames_wait_sixty(void);
uint32 ending_frame_wait_one(void);
uint32 ending_clear(void);
uint32 render_initialize(void);
sint32 ending_movie_display_poll(void);
uint32 render_enable(uint8 mode);
uint32 render_tick(void);
uint32 render_disable(void);
uint32 render_wait(void);
uint32 ending_textured_quad_draw(uint8 *ordering, uint32 position, uint32 size, sint16 u, uint32 uv_size, uint16 tpage, uint16 clut, uint32 color);
uint32 ending_sound_default_gain(const SOUND_SAMPLE *entry, uint32 scale, uint32 pan, sint32 priority);
uint32 ending_sound_play(const SOUND_SAMPLE *entry, uint32 alternate);
uint32 entry_apply(uint32 index);
uint32 frame_tick(void);
uint32 controller_initialize(void);
uint32 controller_poll(void);
uint32 controller_state_initialize(PAD_STATE *state);
uint32 controller_state_update(PAD_STATE *state, const uint8 *packet);
void controller_buttons_clear(PAD_STATE *state);
uint32 controller_buttons_update(PAD_STATE *state, uint32 buttons);
sint32 controller_repeat(BUTTON_REPEAT *state, uint32 pressed);

uint32 gpu_draw_mode(uint32 dither, uint32 display, uint16 texture_page);
uint32 gpu_draw_offset(sint16 x, sint16 y);
sint32 ending_path_separator(sint8 character);

uint32 ending_font_upload(uint32 page);
uint32 ending_tables_bind(void);
void ending_packets_bind(void);
uint32 ending_display_init(uint32 mode);
uint32 ending_font_defaults(uint32 font);
uint32 ending_scene_run(void);
const char *ending_setting_find(const char *name, uint32 length);
const char *ending_setting(const char *name);
uint32 ending_run(void);
void ending_voices_stop_if_enabled(uint32 enabled);
void ending_instrument_load(void);
const char *arcade_music_path_get(void);

#endif
