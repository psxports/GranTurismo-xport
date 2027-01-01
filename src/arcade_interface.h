#ifndef GT_ARCADE_INTERFACE_H
#define GT_ARCADE_INTERFACE_H

#include "disc_files.h"

sint32 arcade_fixed_text_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 font);
uint32 arcade_spaced_string_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, uint32 spacing);
sint32 arcade_music_index(uint32 index);
uint32 arcade_font_select(sint32 font);
void arcade_text_flags_set(uint32 flags);
uint32 arcade_text_color_set(uint32 color);
uint32 arcade_text_width_measure(sint32 font, const char *text);
uint32 arcade_spaced_width_measure(sint32 font, const char *text, uint32 spacing);
uint32 arcade_caption_width_measure(const char *text);
uint32 arcade_caption_style(sint32 intensity);
uint32 arcade_fixed_width_measure(sint32 font, const char *text);
uint8 *arcade_text_page(uint8 *ordering);
uint32 arcade_glyph_string_draw(uint8 *ordering, uint32 x, uint32 y, const char *text);
uint32 arcade_text_draw(uint8 *ordering, uint32 x, uint32 y, const char *text);
uint8 *arcade_texture_page(uint8 *ordering, uint32 mode);
uint32 arcade_sprite_emit(uint8 *ordering, uint32 position, uint32 texture, uint32 size, uint32 color);
uint32 arcade_background_draw(uint8 *ordering, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue);
uint32 arcade_overlay_tick(void);
uint32 arcade_caption_prepare(void);
uint32 arcade_menu_exit_requested(void);
uint32 arcade_menu_draw(void);
uint32 arcade_caption_render(uint8 *ordering, sint32 x, sint32 y, const char *text, uint32 spacing);
uint32 arcade_caption_plain_draw(uint8 *ordering, sint32 x, sint32 y, const char *text);
sint32 arcade_stream_volume_apply(uint32 shift);
uint32 arcade_text_character(uint8 character);
void arcade_text_position_set(sint16 x, sint16 y);
uint32 arcade_text_begin(uint8 *ordering);
uint32 arcade_section_decode(const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity);
uint32 arcade_color_count_get(uint32 index);
const char *arcade_model_title(uint32 index);
sint32 arcade_course_count_get(void);
const char *arcade_course_code(uint32 index);
sint32 arcade_course_find(const char *name);
sint32 arcade_music_find(const char *name);
uint32 arcade_outline_draw(uint8 *ordering, const sint16 bounds[4], uint32 color);
uint32 arcade_draw_area_set(uint8 *ordering, uint32 offset, uint32 top_left, uint32 bottom_right);
const char *arcade_course_title(uint32 index);
uint32 arcade_line_draw(uint8 *ordering, const sint16 endpoints[4], uint32 color);
const char *arcade_course_caption(const char *name);
sint32 arcade_pulse_component(sint32 channel, sint32 intensity);
sint32 arcade_selection_move(uint16 buttons, sint32 selection, sint32 count, uint32 decrement_mask, uint32 increment_mask, sint32 sound, uint32 wrap);
uint32 arcade_power_digits(char *destination, sint32 value, const char *suffix, sint32 thousands);
uint32 arcade_time_digits(uint8 *ordering, sint32 x, sint32 y, const char *text);
uint32 arcade_time_wave(uint8 *ordering, sint32 x, sint32 y, const char *text);
uint32 packet_insert_previous(uint8 *ordering, uint8 *packet);
uint32 arcade_triangle_draw(uint8 *ordering, const uint32 coordinates[3], uint32 color);
uint32 arcade_triangle_up(uint8 *ordering, sint32 x, sint32 y, uint32 color);
uint32 arcade_triangle_down(uint8 *ordering, sint32 x, sint32 y, uint32 color);
uint32 arcade_triangle_right(uint8 *ordering, sint32 x, sint32 y, uint32 color);
uint32 arcade_triangle_left(uint8 *ordering, sint32 x, sint32 y, uint32 color);
uint32 arcade_gouraud_quad(uint8 *ordering, const uint32 coordinates[4], const uint32 colors[4]);
uint32 arcade_caption_mixed_draw(uint8 *ordering, sint32 x, sint32 y, const char *text);
uint32 arcade_caption_center(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 intensity);
uint32 arcade_caption_pair(uint8 *ordering, sint32 x, sint32 y, const char *first_text, const char *second_text, sint32 intensity);

#endif
