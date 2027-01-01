#ifndef GT_ARCADE_DISPLAY_H
#define GT_ARCADE_DISPLAY_H

#include "game_state.h"

uint32 arcade_assets_load(void);
uint32 arcade_wheel_draw(sint32 radius, uint32 kind);
uint32 arcade_vector_normalize(sint16 output[2], const sint16 input[2]);
uint32 arcade_fixed_sqrt(uint32 value, uint32 fractional_bits);
sint32 arcade_model_transform(const CAR_GEOMETRY *bundle, uint32 mode);
uint32 arcade_wheels_draw(const CAR_GEOMETRY *model, sint32 roll, sint32 steering, sint32 yaw);
uint32 arcade_fill_rect(uint8 *ordering, const sint16 corners[4], uint32 color);
uint32 arcade_track_draw(uint8 *tag, sint32 x, sint32 y, uint32 intensity);
uint32 menu_page_draw(sint32 x, sint32 y, uint32 previous);
void arcade_font_init(void);
uint32 arcade_palette_color_get(uint32 index, sint32 intensity);
uint32 arcade_pulse_color_calculate(sint32 intensity);
uint32 arcade_car_logo_load(sint32 category, sint32 selected, uint32 player);
uint32 arcade_track_logo_load(uint32 index);
uint32 arcade_power_format(char *destination, sint32 value, const char *suffix);
uint32 arcade_cells_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 cell_width, sint32 font);
uint32 arcade_sprite_draw(const MENU_SPRITE *image, uint8 *ordering, sint32 x, sint32 y, uint32 intensity);
uint32 arcade_induction_draw(uint32 kind, uint8 *ordering, sint32 x, sint32 y, uint32 intensity);
uint32 arcade_rating_bar(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 value, sint32 limit);
uint32 arcade_ratings_draw(uint8 *ordering, ARCADE_RATING *rows, sint32 x, sint32 y, sint32 intensity, sint32 selected);
uint32 arcade_class_draw(uint8 *ordering, sint32 category, sint32 selected, sint32 number_x, sint32 number_y, sint32 class_x, sint32 class_y, sint32 intensity, uint32 small);
uint32 arcade_car_info_draw(uint8 *ordering, const LIST_TRANSITION *output, ARCADE_RATING *rows, uint32 player, uint32 badges, sint32 badge_x, sint32 badge_y, sint32 number_x, sint32 number_y, uint32 small, sint32 class_x, sint32 class_y, sint32 stats_x, sint32 stats_y);
uint32 arcade_scaled_sprite(const MENU_SPRITE *descriptor, uint8 *ordering, sint16 x, sint16 y, uint8 intensity, sint32 scale);
uint32 arcade_choice_draw(uint8 *ordering, MENU_CHOICE *descriptor, sint32 x, sint32 y, sint32 intensity, uint32 color_flag, uint32 reverse, uint32 lower_title);
sint32 arcade_selector_draw(uint8 *ordering, VERTICAL_MENU *selector, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity, MENU_LAYOUT_ROWS *output);
sint32 arcade_race_choices_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
sint32 arcade_mode_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
sint32 arcade_makers_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
uint32 arcade_item_center_draw(uint8 *ordering, const MENU_LIST_ITEM *descriptor, sint32 x, sint32 y, sint32 intensity);
uint32 arcade_list_draw(LIST_TRANSITION *output, uint8 *ordering, const MENU_LIST *selector, sint32 x, sint32 y, sint32 intensity, uint32 flags);
uint32 arcade_time_draw(uint8 *ordering, sint32 x, sint32 y, uint32 intensity, const ARCADE_TIME *record, uint32 color);
uint32 arcade_track_record_draw(uint8 *ordering, sint32 x, sint32 y, uint32 intensity, sint32 selected, uint32 preview, sint32 vertical, uint32 parity_offset);
uint32 arcade_single_car_draw(uint8 *tag, sint32 x, sint32 y, sint32 intensity);
uint32 arcade_model_draw(uint8 *tag, sint32 x, sint32 y, sint32 rotation, const CAR_GEOMETRY *model, uint32 page, uint32 palette, uint32 texture, uint32 color, sint32 distance, uint32 flags);
uint32 arcade_car_model(uint8 *tag, sint32 x, sint32 y, uint32 player, sint32 selected, sint32 rotation, sint32 distance, uint32 flags);

#endif
