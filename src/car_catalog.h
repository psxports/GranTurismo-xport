#ifndef GT_CAR_CATALOG_H
#define GT_CAR_CATALOG_H

#include "game_state.h"

uint32 runtime_environment_reset(void);
sint32 menu_car_lookup(const char *name);
const CAR_INFO *menu_car_archive_load(void);
const char *menu_car_archive_path_get(void);
sint32 menu_car_archive_size(void);
void menu_car_section_bind(PART_SECTION *section, const uint8 *data, uint32 bytes);

#endif
