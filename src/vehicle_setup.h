#ifndef GT_VEHICLE_SETUP_H
#define GT_VEHICLE_SETUP_H

#include "game_state.h"

uint32 setup_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, sint32 disabled, uint32 highlight, uint32 alternate);
uint32 race_setup_list_build(uint32 owner);
uint32 race_setup_save_list_build(uint32 owner);
uint32 settings_roster_build(uint32 owner, SETTINGS_MENU *menu, VERTICAL_MENU *selector, const CAR_SETUP *current, const CAREER *career);
uint32 arcade_settings_list_build(uint32 owner, const CAR_SETUP *current, const CAREER *career);
uint32 settings_save_roster_build(uint32 owner, SETTINGS_MENU *menu, VERTICAL_MENU *selector);
uint32 arcade_setup_save_list_build(uint32 owner);
sint32 settings_saved_entry_input(uint32 owner, const PAD_STATE *input, SETTINGS_MENU *menu, VERTICAL_MENU *selector, uint32 (*sound)(sint32), sint32 (*select_input)(VERTICAL_MENU *, const PAD_STATE *), uint32 (*rebuild)(uint32));
sint32 arcade_saved_entry_input(uint32 owner, const PAD_STATE *input);

#endif
