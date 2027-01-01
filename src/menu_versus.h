#ifndef GT_MENU_VERSUS_H
#define GT_MENU_VERSUS_H

#include "game_state.h"

typedef struct
{
    sint16 choice, first, transmission, selected, phase, error;
    PROFILE_FILE profile;
} VERSUS_PLAYER;

typedef struct
{
    sint16 countdown, course, player;
    uint16 pulse;
    uint8 active;
    VERSUS_PLAYER players[2];
} VERSUS_MENU;

extern VERSUS_MENU versus_menu;

void versus_confirm_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering);
void versus_transmission_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering, uint32 steady);
void versus_cars_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering, MENU_BOX rectangle);
uint32 versus_highlight_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering, MENU_BOX rectangle, sint32 phase);
void versus_column_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering);
uint32 versus_panels_draw(VERSUS_MENU *state, uint8 *ordering);
void menu_column_adjust(VERSUS_MENU *state, const MENU_EVENT *event, uint32 column);
void versus_update(VERSUS_MENU *state);
uint32 versus_close(void);
uint32 menu_column_draw(VERSUS_MENU *state, const MENU_EVENT *event);
void menu_column_input(VERSUS_MENU *state, const MENU_EVENT *event);
void versus_select_track(void);
void menu_choice_event(const MENU_EVENT *event);
uint32 versus_choose_track(void);
uint32 versus_launch(void);
uint32 versus_cancel(void);
sint32 menu_compare_folded(const char *first, const char *second);
void menu_column_event(const MENU_EVENT *event);
uint32 versus_load(VERSUS_MENU *state);
uint32 versus_open(void);
uint32 versus_enter(void);

#endif
