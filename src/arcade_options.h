#ifndef GT_ARCADE_OPTIONS_H
#define GT_ARCADE_OPTIONS_H

#include "game_state.h"

uint32 arcade_gradient_draw(uint8 *ordering, sint32 x, sint32 y, sint32 width, sint32 height, sint32 intensity, uint8 r0, uint8 g0, uint8 b0, uint8 r1, uint8 g1, uint8 b1);
uint32 arcade_setup_store(SAVED_SETUP *entries, sint32 index, const char *name, const CAR_SETUP *setup);
uint32 arcade_setup_read(const SAVED_SETUP *entries, sint32 index, CAR_SETUP *target);
uint32 arcade_setups_checksum_update(SETTINGS_FILE *data);
sint32 arcade_setups_checksum_check(const SETTINGS_FILE *data);
sint32 arcade_name_edit(NAME_EDITOR *request, const PAD_STATE *controls);
uint32 arcade_name_field_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity);
uint32 arcade_name_slots_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity);
uint32 arcade_name_keyboard_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity);
sint32 arcade_option_clamp(sint32 value, sint32 minimum, sint32 maximum);
uint32 arcade_sound_race_input(const PAD_STATE *input);
uint32 arcade_camera_angle(uint32 value);
uint32 arcade_view_input(const PAD_STATE *input);
sint32 arcade_options_input(void);
uint32 arcade_option_value(uint8 *ordering, sint32 x, sint32 y, const char *const *strings, uint32 count, uint32 index, sint32 intensity);
uint32 arcade_volume_bar(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 value);
uint32 arcade_sound_race_draw(uint8 *ordering, sint32 x, sint32 intensity, const MENU_LAYOUT_ROWS *output);
uint32 arcade_view_draw(uint8 *ordering, sint32 x, sint32 intensity, const MENU_LAYOUT_ROWS *output);
uint32 arcade_option_title(sint32 index, uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 arcade_option_panel(sint32 index, uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity);
uint32 arcade_controls_open(void);
uint32 arcade_controls_background(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 arcade_controls_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color);

#endif
