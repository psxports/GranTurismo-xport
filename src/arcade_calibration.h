#ifndef GT_ARCADE_CALIBRATION_H
#define GT_ARCADE_CALIBRATION_H

#include "game_state.h"

sint32 calibration_clamp(sint32 value, sint32 lower, sint32 upper);
sint32 calibration_min(sint32 first, sint32 second);
sint32 calibration_max(sint32 first, sint32 second);
sint32 steering_limits_apply(uint8 steering[3], sint32 lower, sint32 upper);
sint32 calibration_adjust(sint32 value, sint32 lower, sint32 upper, uint32 decrement, uint32 increment);
sint32 arcade_calibration_available(uint32 player, RACE_CONTROLS *settings);
sint32 arcade_calibration_ratio(sint32 value, sint32 divisor);
uint32 calibration_format(sint32 value, char *output);
sint32 arcade_calibration_number(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 number, sint32 intensity, uint32 pulse);
uint32 arcade_calibration_range_draw(uint8 *ordering, sint32 first, sint32 second, sint32 lower, sint32 upper, sint32 x, sint32 divisor, sint32 y, uint32 palette, sint32 intensity);
uint32 arcade_calibration_value_draw(sint32 value, sint32 lower, sint32 upper, uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 alternate);
uint32 arcade_calibration_center_draw(sint32 value, sint32 lower, sint32 upper, sint32 center, sint32 inner, sint32 outer, uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 selection, sint32 left_limit, sint32 right_limit);
uint32 arcade_pedal_draw(sint32 value, sint32 lower, sint32 upper, sint32 inner, sint32 outer, uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 selection, const char *label);
uint32 arcade_calibration_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, RACE_CONTROLS *settings, uint32 player, uint32 enabled);

#endif
