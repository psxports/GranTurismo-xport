#ifndef GT_ARCADE_CONTROLS_H
#define GT_ARCADE_CONTROLS_H

#include "game_state.h"

sint32 twist_action_expand(sint32 mode);
sint32 twist_action_fold(sint32 mode);
uint32 arcade_buttons_reset(RACE_CONTROLS *settings, sint32 kind);
uint32 digital_binding_replace(uint32 original, uint32 replacement, uint8 *mapping);
sint32 digital_binding_assign(sint32 button, sint32 action, uint8 *mapping);
sint32 analog_preset_change(sint32 kind, sint32 direction, RACE_CONTROLS *settings);
uint32 analog_binding_replace(uint32 original, uint32 replacement, RACE_CONTROLS *settings);
sint32 analog_binding_assign(sint32 button, sint32 action, RACE_CONTROLS *settings);
sint32 twist_steering_change(sint32 kind, sint32 direction, uint8 *mapping);
uint32 twist_binding_replace(sint32 original, sint32 replacement, uint8 *mapping);
sint32 twist_binding_assign(sint32 button, sint32 action, uint8 *mapping);
sint32 arcade_button_action(const PAD_STATE *input);
void arcade_settings_input(sint32 row, const PAD_STATE *input, uint32 player, RACE_CONTROLS *settings);
uint32 arcade_device_detect(const uint8 *device, uint32 player);
uint32 arcade_binding_marker_draw(sint32 mode, uint8 *ordering, uint32 x, uint32 base_y, uint32 row_y, sint32 intensity, sint32 variant, sint32 line_intensity, uint32 side);
uint32 arcade_binding_axis_draw(sint32 mode, uint8 *ordering, uint32 x, uint32 base_y, uint32 row_y, sint32 intensity, sint32 variant, uint32 side);
uint32 arcade_button_symbol_draw(sint32 action, uint8 *ordering, uint32 x, uint32 y, sint32 intensity, sint32 variant, sint32 preset, uint32 side);
uint32 arcade_buttons_draw(uint8 *ordering, uint32 x, uint32 base_y, sint32 intensity, const MENU_LAYOUT_ROWS *rows, RACE_CONTROLS *settings, uint32 player, sint32 selected, uint32 reserved, uint32 enabled);
sint32 arcade_binding_move_mode(sint32 selection, const PAD_STATE *input, uint32 reserved, RACE_CONTROLS *settings, sint32 mode);
sint32 arcade_binding_move(sint32 selection, const PAD_STATE *input, uint32 reserved, RACE_CONTROLS *settings);
sint32 arcade_binding_input(sint32 selection, const PAD_STATE *input, const PAD_STATE *alternate, uint32 player, RACE_CONTROLS *settings);
sint32 arcade_controls_initialize(RACE_CONTROLS *controls);

#endif
