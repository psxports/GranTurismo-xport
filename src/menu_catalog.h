#ifndef GT_MENU_CATALOG_H
#define GT_MENU_CATALOG_H

#include "game_state.h"

uint32 menu_category_cars_rebuild(sint8 make, sint8 kind);
sint32 menu_secondary_enabled(void);
uint32 menu_selection_highlight(uint8 *ordering, sint32 x, uint32 y, uint32 width, uint32 slow);
uint32 menu_row_separator_draw(uint8 *ordering, uint32 x, uint32 y, uint32 width, uint32 height);
uint32 menu_car_row_draw(uint8 *ordering, sint32 x, uint32 y, uint32 width, const MENU_ITEM *node);
uint32 menu_part_row_draw(uint8 *ordering, sint32 x, uint32 y, uint32 width, const MENU_ITEM *node);
uint32 menu_list_draw(uint8 *ordering, MENU_WIDGET *owner);
void menu_selection_restore(void);
void menu_selection_event(const MENU_EVENT *event);
void menu_selection_set_active(uint8 active);
uint32 menu_confirmation_activate(void);
uint32 menu_widget_draw(uint8 *ordering, MENU_WIDGET *node);
void menu_catalog_widget_draw(uint8 *ordering, const MENU_CONTROL *owner);
void menu_catalog_control_draw(uint8 *ordering, const MENU_CONTROL *owner);
sint32 menu_route_category(const char *page);
void menu_widget_release(MENU_WIDGET *widget);
void menu_catalog_dispatch(const MENU_EVENT *event);
uint32 menu_trade_page(uint32 state);
void menu_catalog_event(const MENU_EVENT *event);

#endif
