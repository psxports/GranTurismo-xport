#include <string.h>
#include <stdlib.h>

#include "psx_gpu.h"
#include "game_state.h"
#include "hd.h"
#include "game_services.h"
#include "game_runtime.h"
#include "psx_gte.h"
#include "xport_trace.h"

RACE_TUNING race_tuning;

static const RACE_PRESET standard_preset = {
    {100, 100, 100, 100},
    {100, 100, 100, 100},
    {100, 100, 100, 100},
    {100, 100, 100, 100},
    100,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    {0, 0, 0, 0, 0, 0, 0}
};
static const RACE_PRESET event_presets[] = {
    {{100, 100, 100, 95},  {100, 100, 100, 95},  {75, 75, 80, 80},     {85, 85, 85, 85},     95,  1, 0, 15, 20,  6,  15, 20,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {80, 83, 80, 80},     {90, 90, 90, 90},     90,  1, 0, 20, 30,  6,  20, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {75, 80, 75, 75},     {80, 85, 80, 80},     90,  1, 0, 20, 30,  6,  20, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 100, 90},    {98, 98, 100, 98},    96,  1, 0, 15, 30,  6,  20, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 100, 88},    {98, 98, 100, 98},    95,  1, 0, 15, 30,  7,  15, 30,  8,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 100, 85},    {98, 98, 100, 98},    95,  1, 0, 15, 30,  7,  15, 30,  8,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 95, 90},     {90, 90, 95, 90},     95,  1, 0, 10, 60,  10, 10, 60,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 95, 90, 90},     {90, 95, 90, 90},     95,  1, 0, 10, 60,  10, 10, 60,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 95},  {100, 100, 100, 95},  {90, 95, 90, 90},     {90, 95, 90, 90},     95,  1, 0, 10, 50,  10, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {90, 90, 90, 90},     95,  1, 2, 10, 50,  10, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 120, 100, 100}, {100, 120, 100, 100}, {95, 100, 100, 95},   {95, 100, 100, 95},   100, 1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 120, 100, 100}, {100, 120, 100, 100}, {95, 100, 100, 95},   {95, 100, 100, 95},   100, 1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 120, 100, 100}, {100, 120, 100, 100}, {90, 100, 95, 95},    {95, 100, 95, 95},    100, 1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 120, 100, 100}, {100, 120, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 120, 100, 100}, {100, 120, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 120, 100, 100}, {100, 120, 100, 100}, {95, 100, 100, 95},   {95, 100, 100, 95},   100, 1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {110, 100, 100, 110}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {110, 100, 100, 110}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {110, 100, 100, 110}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {110, 100, 100, 110}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {110, 100, 100, 110}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 130, 100, 100}, {100, 130, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 130, 100, 100}, {100, 130, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 120, 100}, {100, 100, 120, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 130, 100, 100}, {100, 130, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 120, 100, 100}, {100, 120, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 0,  0,   0,  0,  0,   0,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     98,  1, 0, 10, 20,  5,  15, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     95,  1, 0, 10, 20,  5,  15, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     98,  1, 0, 10, 30,  6,  20, 40,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 95, 100, 100},  {100, 100, 100, 100}, 100, 1, 0, 10, 30,  6,  15, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 95, 100, 100},  {100, 100, 100, 100}, 100, 1, 0, 10, 30,  6,  15, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 95, 100, 100},  {100, 100, 100, 100}, 95,  1, 0, 10, 30,  6,  15, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 100, 100},  {100, 100, 100, 100}, 95,  1, 0, 10, 20,  5,  15, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 100, 100},  {100, 100, 100, 100}, 95,  1, 0, 10, 20,  5,  15, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 100, 100},  {100, 100, 100, 100}, 95,  1, 0, 10, 30,  6,  15, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{110, 110, 110, 110}, {110, 110, 110, 110}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 10, 20,  5,  15, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{110, 110, 110, 110}, {110, 110, 110, 110}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 10, 20,  5,  15, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{108, 108, 108, 108}, {108, 108, 108, 108}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 10, 20,  5,  15, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 105, 100, 100}, {100, 105, 100, 100}, {95, 95, 90, 90},     {100, 100, 100, 100}, 95,  1, 0, 20, 30,  6,  20, 30,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 95, 95, 95},     {95, 95, 100, 95},    95,  1, 0, 20, 25,  6,  20, 25,  6,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 95, 90},     {90, 90, 100, 90},    95,  1, 0, 15, 20,  5,  20, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 95, 95, 90},     {95, 95, 100, 95},    95,  1, 0, 15, 20,  5,  20, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 95, 90},     {95, 95, 100, 95},    95,  1, 0, 15, 20,  5,  20, 20,  5,  {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 95, 95, 90},     {100, 100, 100, 100}, 100, 1, 0, 10, 100, 20, 10, 100, 20, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 95, 95, 95},     {100, 100, 100, 100}, 100, 1, 0, 10, 100, 20, 10, 100, 20, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 95, 95, 95},     {100, 100, 100, 100}, 100, 1, 0, 10, 100, 20, 10, 100, 20, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 95, 95},    {95, 100, 95, 95},    98,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {85, 95, 85, 85},     {100, 100, 100, 100}, 100, 1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 95, 95},    {95, 100, 95, 95},    99,  1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 95, 90, 90},     {95, 100, 95, 95},    95,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 95, 95},    {100, 100, 100, 100}, 100, 1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     100, 1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {100, 100, 100, 100}, 98,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 95, 95},    {95, 100, 95, 95},    98,  1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     98,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     95,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     95,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     97,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     98,  1, 0, 5,  70,  15, 10, 70,  15, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     98,  1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {95, 95, 95, 95},     100, 1, 0, 5,  50,  10, 10, 50,  10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 95, 95},    {95, 100, 95, 95},    100, 1, 0, 0,  0,   0,  0,  0,   0,  {200, 30, 15, 10, 10, 160, 20}},
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {95, 100, 95, 95},    {95, 100, 95, 95},    100, 1, 0, 0,  0,   0,  0,  0,   0,  {150, 30, 15, 10, 10, 120, 20}},
    {{100, 110, 100, 100}, {100, 100, 100, 100}, {95, 100, 95, 95},    {95, 130, 95, 95},    100, 1, 0, 0,  0,   0,  0,  0,   0,  {150, 30, 15, 10, 10, 120, 20}},
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 96,  1, 0, 30, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {40, 40, 40, 40},     98,  1, 0, 30, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {100, 100, 70, 100},  94,  1, 0, 30, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {50, 50, 20, 50},     95,  1, 0, 30, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 93,  1, 0, 25, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 95,  1, 0, 30, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {60, 60, 60, 60},     96,  1, 0, 30, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {100, 100, 100, 100}, 95,  1, 0, 30, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 95,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {50, 50, 50, 50},     100, 1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 95,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 95,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 96,  1, 0, 20, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 96,  1, 0, 20, 5,   10, 17, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {60, 60, 60, 60},     97,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {90, 90, 90, 90},     {100, 100, 100, 100}, 97,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 10, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {80, 80, 80, 80},     100, 1, 0, 15, 5,   10, 20, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 98,  1, 0, 20, 5,   10, 20, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 98,  1, 0, 15, 5,   10, 16, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 99,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 100, 1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 99,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
    {{100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, {100, 100, 100, 100}, 99,  1, 0, 15, 5,   10, 15, 5,   10, {0, 0, 0, 0, 0, 0, 0}         },
};

void race_tuning_reset(void)
{
    const DRIVING_PROFILE profile = {4096, 4096, 0, 4096, 1365, 2048, 41, 655360, 6553600};
    static const SURFACE_RESPONSE surfaces[8] = {
        {0,    4096, 409 },
        {0,    4096, 4096},
        {2048, 2730, 2730},
        {2048, 2730, 6144},
        {4096, 2730, 6144},
        {4096, 2730, 6144},
        {0,    2730, 2730},
        {0,    4096, 4096},
    };
    for (uint32 i = 0; i < 8; ++i)
    {
        race_tuning.surfaces[i] = surfaces[i];
    }
    race_tuning.aero_scale = 3277;
    race_tuning.aero_blend = 1024;
    race_tuning.throttle_base = 4096;
    race_tuning.throttle_gain = 2048;
    race_tuning.brake_limit[0] = race_tuning.brake_limit[1] = 3276;
    race_tuning.steering_gain = 409600;
    race_tuning.steering_damping = 20480;
    race_tuning.steering_return = 204800;
    race_tuning.settings = (RACE_SETTINGS){
        20,
        10,
        20,
        1,
        1,
        1,
        0,
        {
          {120, 100, 110, 130, 100, 0, 90, 10, 48},
          {120, 100, 110, 170, 50, 0, 90, 17, 45},
          {140, 100, 100, 120, 100, 0, 90, 17, 45},
          {150, 100, 100, 120, 50, 0, 90, 17, 45},
          },
        {
          {{1, 1, 1, 1, 1, 1}, 0, 1, 1},
          {{1, 1, 1, 1, 1, 1}, 0, 1, 1},
          }
    };
    race_tuning.preset = (RACE_PRESET){
        {100, 100, 100, 100},
        {100, 100, 100, 100},
        {100, 100, 100, 100},
        {100, 100, 100, 100},
        100, 0, 0, 10, 10, 5, 10, 50, 10, {0, 0, 100, 0, 0, 0, 0}
    };
    for (uint32 i = 0; i < 4; ++i)
    {
        race_tuning.profiles[i] = profile;
    }
    for (uint32 player = 0; player < 2; ++player)
    {
        for (uint32 control = 0; control < 6; ++control)
        {
            race_tuning.step[player][control] = control == 2 ? 1024 : 4096;
        }
    }
}

const DRIVING_PROFILE *race_driving_profile(uint8 transmission)
{
    static const uint8 profile_index[] = {0, 1, 1, 2, 3};
    if (transmission >= 5)
        game_failure("driving profile transmission", transmission);
    return &race_tuning.profiles[profile_index[transmission]];
}

static void scene_fail(const char *name, uint32 address)
{
    game_failure(name, address);
    abort();
}

static uint64 int64_shift_right(uint64 value, uint32 shift)
{
    return value >> shift | ((value >> 63) ? (~(uint64)0 << (64 - shift)) : 0);
}

SKY_MESH sky_mesh;
const uint8 sky_record_words[8] = {7, 8, 9, 11, 10, 12, 12, 15};

static uint8 *camera_texture_ids(const TEXTURE_ENTRY *const *ids, uint32 ids_count, uint8 *packets, sint32 count, uint32 vertices, uint32 page_offset, uint32 third_uv, uint32 fourth_uv)
{
    uint32 index;
    for (index = 0; (sint32)index < count; ++index)
    {
        uint32 slot = ((uint16 *)packets)[11], word, first, second;
        uint32 clut, page;
        uint32 x;
        uint32 y;
        if (!ids || slot >= ids_count || !ids[slot])
            scene_fail("Native camera texture ID array extent", 0x8001C170);
        clut = texture_clut(ids[slot]);
        page = race_texture_page(ids[slot]);
        x = race_texture_x(ids[slot]);
        y = race_texture_y(ids[slot]);
        word = *(uint32 *)(packets + page_offset);
        word &= 0xFFE0FFFF;
        ((uint16 *)packets)[11] = (uint16)clut;
        first = packets[third_uv];
        word |= (page & 31) << 16;
        second = packets[20];
        *(uint32 *)(packets + page_offset) = word;
        packets[third_uv] = (uint8)(first + x);
        packets[20] = (uint8)(second + x);
        second = packets[21];
        *(uint32 *)(packets + page_offset) = word & 0xFE7FFFFF | (page >> 7 & 3) << 23;
        first = packets[page_offset];
        packets[21] = (uint8)(second + y);
        second = packets[third_uv + 1];
        packets[page_offset] = (uint8)(first + x);
        packets[third_uv + 1] = (uint8)(second + y);
        second = packets[page_offset + 1];
        packets[page_offset + 1] = (uint8)(second + y);
        if (vertices == 4)
        {
            first = packets[fourth_uv];
            second = packets[fourth_uv + 1];
            packets[fourth_uv] = (uint8)(first + x);
            packets[fourth_uv + 1] = (uint8)(second + y);
        }
        packets += vertices == 3 ? 40 : 48u;
    }
    return packets;
}

/* GTMAIN.EXE 8001C170 */
uint8 *camera_flat_texture_ids(const TEXTURE_ENTRY *const *ids, uint32 ids_count, uint8 *packets, sint32 count, uint32 vertices)
{
    return camera_texture_ids(ids, ids_count, packets, count, vertices, 28, 36, 44);
}

/* GTMAIN.EXE 8001C304 */
uint8 *camera_gouraud_texture_ids(const TEXTURE_ENTRY *const *ids, uint32 ids_count, uint8 *packets, sint32 count, uint32 vertices)
{
    return camera_texture_ids(ids, ids_count, packets, count, vertices, 32, 44, 56);
}

/* GTMAIN.EXE 8001C498 */
uint32 camera_resource_relocate(const uint8 *resource, uint32 size, const TEXTURE_SET *textures)
{
    uint32 vertices, words = 0, prefix = 0, count;
    const TEXTURE_ENTRY *ids[256];
    if (size < 60)
        game_failure("sky header", size);
    memcpy(sky_mesh.materials, resource + 16, 8);
    memcpy(&vertices, resource + 36, 4);
    memcpy(sky_mesh.counts, resource + 40, 16);
    for (uint32 group = 0; group < 8; ++group)
    {
        words += sky_mesh.counts[group] * sky_record_words[group];
        if (group == 3)
            prefix = words;
    }
    if (vertices > 206 || words > 2079 || size < 60 + vertices * 8 + words * 8 || !gpu_register_packet_range(sky_mesh.packets, sizeof(sky_mesh.packets)))
        game_failure("sky mesh extent", size);
    memcpy(sky_mesh.vertices, resource + 56, vertices * 8);
    const uint8 *source = resource + 56 + vertices * 8;
    const uint8 *names = source + words * 8;
    memcpy(&count, names, 4);
    names += 4;
    if (count > 256 || count * 16 > size - (uint32)(names - resource))
        game_failure("sky texture names", count);
    for (uint32 i = 0; i < count; ++i)
    {
        char name[17];
        memcpy(name, names + 16 * i, 16);
        name[16] = 0;
        ids[i] = texture_name_find(textures, name);
    }
    for (uint32 side = 0; side < 2; ++side)
    {
        uint32 *record = sky_mesh.packets[side];
        memcpy(record, source + side * words * 4, words * 4);
        for (uint32 group = 0; group < 8; ++group)
        {
            for (uint32 i = 0; i < sky_mesh.counts[group]; ++i)
            {
                if ((record[0] & 4095) >= vertices || (record[0] >> 12 & 4095) >= vertices || (record[1] & 4095) >= vertices || group & 1 && (record[1] >> 12 & 4095) >= vertices || record[2] >> 24 != sky_record_words[group] - 3)
                    game_failure("sky polygon", group);
                record += sky_record_words[group];
            }
        }
        uint8 *packet = (uint8 *)(sky_mesh.packets[side] + prefix);
        packet = camera_flat_texture_ids(ids, count, packet, sky_mesh.counts[4], 3);
        packet = camera_flat_texture_ids(ids, count, packet, sky_mesh.counts[5], 4);
        packet = camera_gouraud_texture_ids(ids, count, packet, sky_mesh.counts[6], 3);
        camera_gouraud_texture_ids(ids, count, packet, sky_mesh.counts[7], 4);
    }
    return 0;
}

/* GTMAIN.EXE 8001C688 */
uint32 camera_resource_load(uint32 car_index)
{
    uint32 previous = race_resources.camera;
    if (previous == car_index)
        return previous;
    race_resources.camera = car_index;
    const char *path = camera_resource_path_get();
    uint8 directory[4096];
    ARCHIVE_TABLE table = archive_open(path, directory, sizeof(directory));
    TEXTURE_SET textures = texture_records_load(path, &table, car_index * 2);
    uint32 section = car_index * 2 + 1;
    uint8 *image = archive_read_section(path, &table, section);
    uint32 result = camera_resource_relocate(image, archive_section(&table, section).size, &textures);
    free(image);
    if (textures.entries)
        temp_release(textures.entries);
    return result;
}

/* GTMAIN.EXE 8001CB64 */
uint32 camera_interval_update(RACE_CAMERA *camera, const RACE_PAD *pad)
{
    RACE_VEHICLE *car = camera->car;
    const CAMERA_INTERVAL *record;
    uint32 progress, end, begin, length, denominator, kind, fraction;

    camera_car_select(camera, pad->buttons.pressed);
    record = course_interval_find(((sint16)car->dynamics.lap), car->dynamics.progress);
    if (!record)
        return camera_mode_update(camera, pad);
    progress = car->dynamics.progress;
    end = record->range.end;
    begin = record->range.begin;
    length = course_track.length;
    if ((sint32)end < (sint32)begin)
        end += length;
    if ((sint32)progress < (sint32)begin)
        progress += length;
    denominator = end - begin;
    fraction = denominator ? (uint32)int64_divide((sint64)(sint32)(progress - begin) * 4096, (sint32)denominator, 0x8001CC20) : 0;
    race_session.camera_phase = fraction;
    kind = record->range.kind;
    race_session.camera_interval = record;
    if (kind == 0)
        return camera_path_phase_update(camera);
    if (kind == 1)
        return camera_saved_pose_load(camera);
    if (kind == 2)
        return camera_config_pose_prepare(camera);
    if (kind == 3)
        return camera_path_distance_update(camera);
    return 3;
}

/* GTMAIN.EXE 8001CE98 */
void camera_spline_position(const CAMERA_PATH *path, uint32 output[3])
{
    uint32 count = path->count, total = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        total += path->splines[i].duration;
    }
    if (!total || count < 2)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            output[axis] = path->splines[0].position[axis];
        }
        return;
    }
    uint32 remaining = (uint32)int64_shift_right((sint64)(sint32)total * (sint32)race_session.camera_phase, 12);
    uint32 index = 0, duration = total;
    do
    {
        duration = path->splines[index].duration;
        if ((sint32)remaining < (sint32)duration)
            break;
        ++index;
        remaining -= duration;
    } while (index < count);
    sint32 fraction = duration ? (sint32)int64_divide((sint64)(sint32)remaining * 4096, (sint32)duration, 0x8001CFA4) : 0;
    if (fraction < 0)
        fraction = 0;
    if (fraction >= 4096)
        fraction = 4096;
    sint32 t = (uint32)fraction << 12;
    sint32 square = (uint32)int64_shift_right((sint64)t * t, 24);
    sint32 cube = (uint32)int64_shift_right((sint64)square * t, 24);
    if (index >= count)
        game_failure("camera spline index", index);
    const CAMERA_SPLINE *segment = &path->splines[index];
    uint32 increment;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        const uint32 *coefficients = segment->coefficients[axis];
        uint64 sum = int64_shift_right((sint64)cube * (sint32)coefficients[0], 24);
        sum += int64_shift_right((sint64)square * (sint32)coefficients[1], 24);
        sum += int64_shift_right((sint64)t * (sint32)coefficients[2], 24);
        increment = (uint32)int64_shift_right(sum * segment->scale, 24);
        output[axis] = segment->position[axis] + increment;
    }
}

/* GTMAIN.EXE 8001F698 */
uint32 car_start_delays(uint32 base_time)
{
    uint32 seed = race_roster.initial_seed, result = random_step(&seed);
    uint32 span = result % 500, eligible = 0, index = 0;
    if (race_roster.slot_count <= 0)
        return result;
    do
    {
        RACE_VEHICLE *car = &race_session.vehicles[index];
        if (!(car->flags & 1))
        {
            result = random_step(&seed);
            if (!span)
                scene_fail("GTMAIN car start delay BREAK7", 0x8001F774);
            uint32 delay = base_time + result % span;
            uint32 odd = eligible++ & 1u;
            race_session.standings[index].time = delay;
            if (!odd)
            {
                result = random_step(&seed);
                base_time += span;
                span = result % 1000 + 250;
            }
        }
        sint32 count = race_roster.slot_count;
        ++index;
        result = index << 1;
        if ((sint32)index >= count)
            break;
    } while (1);
    return result;
}

static void race_secondary_settings_apply(uint32 value)
{
    /* TODO Bind the unselected original secondary settings service */
    race_settings_triplet_set(value);
}

static void roster_single_player_complete(void)
{
    race_opponent_restore();
}

/* GTMAIN.EXE 8001F930 */
void race_settings_snapshot(void)
{
    race_tuning.settings = race_tuning.saved;
    race_tuning.preset = standard_preset;
    sint32 preset = race_preset_index();
    if (preset >= 0)
    {
        if ((uint32)preset >= sizeof(event_presets) / sizeof(event_presets[0]))
            game_failure("race preset", (uint32)preset);
        race_tuning.preset = event_presets[preset];
    }
    if (race_status.launch.run_mode == 2)
    {
        uint32 assist = race_status.records[0].config.assists.assist;
        race_tuning.settings.primary = race_status.records[0].config.assists.primary;
        race_assist_preset(assist);
        race_secondary_settings_apply(race_status.records[0].config.assists.secondary);
    }
    uint32 toggle = race_status.profile.options.camera_toggle + 1;
    if (toggle >= 2)
        toggle = 0;
    race_tuning.settings.drivers[0].response = (uint8)toggle;
    race_tuning.settings.drivers[1].response = (uint8)toggle;
}

/* GTMAIN.EXE 8001FBAC */
uint32 roster_initialize(void)
{
    memset(race_roster.cars, 0, sizeof(race_roster.cars));
    roster_opponents();
    if ((uint32)race_status.launch.run_mode == 1)
    {
        roster_set_player(0);
        roster_single_player_complete();
    }
    else if ((uint32)race_status.launch.run_mode == 2)
    {
        roster_set_player(0);
        roster_set_player(1);
    }
    else
    {
        roster_shift((sint8)race_session.players[0].grid_pos);
        roster_set_player(0);
    }
    const char *path = car_file_environment();
    return car_resources_bind(path, 0);
}

/* GTMAIN.EXE 8001FD1C */
sint32 car_grid_place(RACE_VEHICLE *car, uint32 grid_index, uint32 course_segment)
{
    MODEL_POSE *pose = &race_session.visibility[car->slot].pose;
    const uint32 *point = course_grid_position(grid_index);
    uint32 x = point[0], y = point[1], z = point[2];
    pose->position[0] = x;
    pose->position[1] = y;
    pose->position[2] = z;
    uint32 angle = course_start_angle();
    const CAR_GEOMETRY *model = race_session.models[car->slot];
    pose->angles[1] = (uint16)angle;
    pose->angles[0] = 0;
    pose->angles[2] = 0;
    if (model)
    {
        sint32 radius = model_extent(model);
        uint32 table_index = (uint16)pose->angles[1];
        sint64 dx = (sint64)radius * angle_sin(table_index);
        sint64 dz = (sint64)radius * angle_cos(table_index);
        pose->position[0] = pose->position[0] - (uint32)int64_shift_right(dx, 12);
        pose->position[2] = pose->position[2] - (uint32)int64_shift_right(dz, 12);
    }
    const uint32 grid[3] = {pose->position[0], pose->position[1], pose->position[2]};
    sint32 segment = course_segment_find(course_segment, grid);
    car->segment = segment;
    return segment;
}

/* GTMAIN.EXE 8001FE20 */
uint32 race_cars_initialize(void)
{
    uint32 race_mode = race_session.replay;
    race_split_header_clear();
    frame_tables_clear(2);
    if ((sint32)race_session.frame_interval == 1)
    {
        race_session.tick_rate = 60;
        race_session.tick_seconds_q16 = 1092;
    }
    else if ((sint32)race_session.frame_interval == 0 || (sint32)race_session.frame_interval == 2)
    {
        race_session.tick_rate = 30;
        race_session.tick_seconds_q16 = 2184;
    }
    const uint16 multiplier = 9;
    uint32 tick_rate = race_session.tick_rate;
    race_session.countdown_seconds = multiplier;
    race_session.countdown_ticks = (uint16)(multiplier * tick_rate);
    race_settings_snapshot();
    race_simulation_configure();
    uint32 game_mode = race_status.launch.run_mode;
    race_session.result_timer = 65535;
    race_session.phase = 0;
    if (game_mode == 4 && race_status.launch.event == 1 && race_status.launch.race == 6)
    {
        race_roster.active_count = 2;
        race_roster.cars[1].geometry = NULL;
    }
    if ((uint32)race_roster.active_count > ROSTER_CAPACITY || (uint32)race_roster.slot_count > ROSTER_CAPACITY)
        game_failure("race vehicle count", (uint32)race_roster.active_count);
    uint32 index = 0, course = course_start_segment();
    while ((sint32)index < race_roster.active_count)
    {
        RACE_VEHICLE *car = &race_session.vehicles[index];
        const RACE_CAR_ENTRY *entry = &race_roster.cars[index];
        MODEL_POSE *pose = &race_session.visibility[index].pose;
        *car = (RACE_VEHICLE){0};
        race_session.tachometers[index] = (TACHOMETER){0};
        race_session.visibility[index].pose = (MODEL_POSE){0};
        race_session.visibility[index].shadow = (MODEL_POSE){0};
        car_audio[index] = (CAR_AUDIO){0};
        race_session.recorders[index] = NULL;
        uint32 control = 1;
        car->slot = (uint16)index;
        race_session.standings[index] = (RACE_STANDING){.time = 0xFFFFFFFF, .model = entry->id};
        const CAR_GEOMETRY *model = entry->geometry;
        race_session.models[index] = model;
        car->clut = entry->clut;
        car->tpage = entry->tpage;
        model_marker(model, &race_roster.specs[index]);
        car_grid_place(car, entry->grid_pos, course);
        sint32 body = -2;
        uint32 variant = 0, transmission = 0, rpm = 0, type = 0, subtype = 0, physics_mode = 0;
        if (index == 0)
        {
            race_session.recorders[index] = &race_status.records[0].input;
            race_controls_initialize(race_session.recorders[index], race_mode);
            body = race_roster.setup[0].body;
            variant = race_roster.setup[0].variant;
            transmission = race_roster.setup[0].transmission;
            rpm = race_roster.setup[0].rpm;
            type = race_mode == 1 ? 5 : 2;
            subtype = 1;
        }
        else if (index == 1)
        {
            body = race_roster.setup[1].body;
            variant = race_roster.setup[1].variant;
            transmission = race_roster.setup[1].transmission;
            rpm = race_roster.setup[1].rpm;
            if ((uint32)race_status.launch.run_mode == 2)
            {
                race_session.recorders[index] = &race_status.records[1].input;
                race_controls_initialize(race_session.recorders[index], race_mode);
                type = race_mode == 1 ? 5 : 3;
                subtype = 2;
            }
            else if ((uint32)race_status.launch.run_mode == 1)
            {
                race_session.recorders[index] = &race_status.records[1].input;
                race_controls_initialize(race_session.recorders[index], 1);
                type = 6;
                subtype = 3;
                physics_mode = 1;
                if (race_session.replay == 1 || race_is_hifi())
                    control = 0;
            }
            else
            {
                if ((uint32)race_status.launch.run_mode == 4)
                {
                    control = 0;
                    body = -4;
                }
                else
                    body = -2;
                variant = transmission = rpm = 0;
            }
        }
        uint32 flags = car->flags;
        car->controller = (uint16)type;
        race_session.standings[index].player = (uint16)subtype;
        car->flags = flags | control;
        static const uint8 control_modes[4] = {0, 3, 1, 0};
        if (body >= 4)
            game_failure("vehicle control mode", (uint32)body);
        uint32 body_id = body < 0 ? 0u - body : control_modes[body];
        sint32 z = (sint32)pose->position[2] >> 4;
        sint32 x = (sint32)pose->position[0] >> 4;
        sint32 s = angle_sin((uint16)pose->angles[1]);
        sint32 c = angle_cos((uint16)pose->angles[1]);
        uint32 segment = car->segment;
        race_vehicle_initialize(&car->dynamics, &race_roster.specs[index], segment, x, z, s, c, body_id, (uint8)variant, (uint8)physics_mode, transmission);
        car->dynamics.wear = (uint32)int64_shift_right((sint64)rpm * 600000, 12);
        if (model)
        {
            for (uint32 wheel = 0; wheel < 4; ++wheel)
            {
                sint32 denominator = (sint16)car->dynamics.parameters.gearbox.radius[wheel / 2];
                uint32 numerator = (sint16)car->dynamics.parameters.gearbox.rim[wheel / 2];
                sint32 offset = (sint16)car->dynamics.parameters.half_track[wheel / 2];
                if (!(wheel & 1))
                    offset = -offset;
                sint32 scaled = numerator << 12;
                if (!denominator)
                    scene_fail("GTMAIN car wheel ratio BREAK7", 0x80020304);
                if (denominator == -1 && (uint32)scaled == 0x80000000)
                    scene_fail("GTMAIN car wheel ratio BREAK6", 0x8002031C);
                sint32 quotient = scaled / denominator;
                DISPLAY_WHEEL *base = &car->wheels[wheel];
                uint16 height = model->wheel[wheel][2];
                base->offset[0] = (uint16)offset;
                base->offset[1] = 0;
                base->radius = (uint16)denominator;
                base->offset[2] = height;
                base->scale = (uint16)quotient;
            }
        }
        car_collision_positions(car);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            race_session.visibility[index].velocity[axis] = 0;
        }
        car_audio[index].effect21 = -1;
        car_audio[index].effect24 = -1;
        race_meters_prepare(&race_session.tachometers[index], race_roster.specs[index].redline, race_roster.specs[index].cutoff);
        ++index;
    }
    race_vehicle_initialization_finish();
    race_points_apply();
    sint32 remaining_count = race_roster.slot_count;
    while ((sint32)index < remaining_count)
    {
        RACE_VEHICLE *car = &race_session.vehicles[index];
        *car = (RACE_VEHICLE){0};
        race_session.tachometers[index] = (TACHOMETER){0};
        race_session.visibility[index].pose = (MODEL_POSE){0};
        race_session.visibility[index].shadow = (MODEL_POSE){0};
        car_audio[index] = (CAR_AUDIO){0};
        race_session.recorders[index] = NULL;
        car->slot = (uint16)index;
        race_session.models[index] = NULL;
        race_session.standings[index] = (RACE_STANDING){.model = race_roster.cars[index].id};
        remaining_count = race_roster.slot_count;
        ++index;
    }
    return race_rank_list_sort();
}

/* GTMAIN.EXE 8001DF30 */
uint32 camera_projection_set(RACE_CAMERA *camera, sint32 distance)
{
    uint32 result;
    camera->pose.distance = (sint16)distance;
    view_projection_prepare(&camera->pose);
    gte_ctc2((uint32)camera->pose.center_x << 16, 24);
    gte_ctc2((uint32)camera->pose.center_y << 16, 25);
    result = (uint16)camera->pose.distance;
    gte_ctc2(result, 26);
    return result;
}

/* GTMAIN.EXE 8001DEB4 */
uint32 camera_mode_update(RACE_CAMERA *camera, const RACE_PAD *pad)
{
    sint32 mode = camera->sequence;
    if (mode == 0)
        return camera_follow_controls(camera, pad);
    if (mode == 1)
        return camera_countdown_mode(camera);
    if (mode == 2)
        return camera_orbit_update(camera);
    return mode < 2 ? 1 : 2;
}

static uint32 car_scene_distance(uint32 x, uint32 y, uint32 z)
{
    uint32 swap;
    if ((sint32)x < 0)
        x = 0 - x;
    if ((sint32)y < 0)
        y = 0 - y;
    if ((sint32)z < 0)
        z = 0 - z;
    if ((sint32)x < (sint32)y)
    {
        swap = x;
        x = y;
        y = swap;
    }
    if ((sint32)x < (sint32)z)
    {
        swap = x;
        x = z;
        z = swap;
    }
    if ((sint32)y < (sint32)z)
    {
        swap = y;
        y = z;
        z = swap;
    }
    return x + ((sint32)y >> 1) + ((sint32)z >> 2);
}

/* GTMAIN.EXE 80021154 */
uint32 race_rank_list_sort(void)
{
    sint32 count = race_roster.slot_count;
    if (count > ROSTER_CAPACITY)
        game_failure("race standings slots", (uint32)count);
    RACE_STANDING *entries = race_session.standings;
    race_session.time_leader = NULL;
    for (sint32 i = 0; i < count; ++i)
    {
        RACE_STANDING *entry = &entries[i];
        RACE_STANDING **link = &race_session.time_leader;
        sint32 rank = (sint8)race_session.vehicles[i].dynamics.rank;
        while (*link)
        {
            uint32 other = (uint32)(*link - entries);
            if (entry->time < (*link)->time || entry->time == 0xFFFFFFFF && (*link)->time == entry->time && rank < (sint8)race_session.vehicles[other].dynamics.rank)
                break;
            link = &(*link)->next_time;
        }
        entry->next_time = *link;
        *link = entry;
    }
    uint32 result = race_session.replay;
    if (!result)
    {
        uint16 place = 0;
        for (RACE_STANDING *entry = race_session.time_leader; entry; entry = entry->next_time)
        {
            result = (uint32)(entry - entries);
            race_roster.ranks[result] = (uint8)place;
            entry->place = place++;
        }
    }
    return result;
}

/* GTMAIN.EXE 80021290 */
void race_player_positions(void)
{
    uint32 index = 0;
    for (const RACE_STANDING *entry = race_session.time_leader; entry; entry = entry->next_time)
    {
        if (entry->player == 1 || entry->player == 2)
            race_session.players[entry->player - 1].position = index;
        ++index;
    }
}

/* GTMAIN.EXE 80021300 */
void race_player_positions_latch(void)
{
    if (!race_session.replay)
    {
        race_session.players[0].finish = race_session.players[0].position;
        race_session.players[1].finish = race_session.players[1].position;
    }
}

/* GTMAIN.EXE 8002180C */
uint32 car_distance_insert(uint32 slot)
{
    if (slot >= ROSTER_CAPACITY)
        game_failure("visibility slot", slot);
    CAR_VISIBILITY *view = &race_session.visibility[slot];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        view->delta[axis] = view->pose.position[axis] - race_session.view_camera->pose.position[axis];
    }
    view->distance = car_scene_distance(view->delta[0], view->delta[1], view->delta[2]);
    sint32 mode = race_session.standings[slot].player;
    uint32 small = !race_session.replay && (mode >= 3 || mode <= 0);
    CAR_VISIBILITY **link = &race_session.nearest;
    while (*link && view->distance >= (*link)->distance)
    {
        link = &(*link)->next;
    }
    view->next = *link;
    *link = view;
    uint32 gain = (small ? 0x18000 : 0x80000u) / ((view->distance >> 16) + 1);
    if (gain > 0x4000)
        gain = 0x4000;
    view->gain = small && gain < 0x400 ? 0 : gain;
    return gain < 0x400;
}

/* GTMAIN.EXE 80021988 */
uint32 car_render_defaults(void)
{
    geometry_workspace.reflection_shift = (sint16)6;
    geometry_workspace.reflection_texture = 0x267FD3;
    geometry_workspace.reflection_x = (sint16)64;
    geometry_workspace.reflection_y = (sint16)64;
    return 64;
}

/* GTMAIN.EXE 800219AC */
sint32 car_model_draw(RACE_VEHICLE *car, uint32 mode)
{
    sint32 fraction = (sint32)int64_divide((sint64)(sint32)car->dynamics.wear * 4096, 600000, 0x800219FC);
    uint32 tile, classification, distance, detail, wheel;
    if (fraction >= 4096)
        fraction = 4096;
    geometry_workspace.attenuation = (sint16)fraction;
    uint32 slot = car->slot;
    if (slot >= ROSTER_CAPACITY)
        game_failure("car palette slot", slot);
    geometry_workspace.object = race_session.visibility[slot].pose;
    const CAR_GEOMETRY *model = race_session.models[slot];
    tile = race_roster.cars[slot].clut;
    if (!car->dynamics.wheels[0].surface)
        tile += 512;
    else if ((uint32)car->dynamics.wheels[0].surface == 2)
        tile += 256;
    geometry_workspace.palette_bias = tile << 16;
    classification = model_transform_draw(model, mode);
    if (hd_course_active())
        hd_car_visible(slot, (sint32)classification >= 0 ? geometry_workspace.reflection_color[0] : 0);
    if ((sint32)classification < 0)
        return classification;
    if (car->dynamics.brake)
    {
        packet_three_tiles(render_layers.race_viewport.current, tile, 0x1FF0120);
        packet_three_tiles(render_layers.race_tiles.current, tile, 0x1FF0120);
    }
    distance = car_scene_distance(geometry_workspace.object.position[0] - geometry_workspace.view.position[0], geometry_workspace.object.position[1] - geometry_workspace.view.position[1], geometry_workspace.object.position[2] - geometry_workspace.view.position[2]);
    fraction = (sint32)int64_divide(((sint32)(12 * distance)), ((sint32)geometry_workspace.view.scale), 0x80021BE4);
    if (fraction <= 0x3FFFFF)
    {
        if (fraction > 0x200000)
            detail = 4;
        else if (fraction > 0x100000)
            detail = 3;
        else if (fraction > 0x80000)
            detail = 2;
        else
            detail = fraction > 0x40000;
        geometry_workspace.wheel_clut = (uint16)tile;
        geometry_workspace.wheel_page = car->tpage;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            sint32 angle = 0, rotation, contact;
            DISPLAY_WHEEL *record = &car->wheels[wheel];
            uint32 b;
            if (wheel & 2)
                rotation = (sint16)car->dynamics.parameters.camber[1];
            else
            {
                angle = -(sint16)car->dynamics.steering;
                rotation = (sint16)car->dynamics.parameters.camber[0];
            }
            contact = (sint16)car->dynamics.wheels[wheel].rotation;
            if (wheel & 1)
            {
                angle -= 1024;
                contact = -contact;
            }
            else
                angle += 1024;
            model_rotation(&geometry_workspace.wheel_rotation, (sint16)angle, (sint16)rotation, (sint16)contact);
            model_wheel_matrix((sint16)record->scale);
            model_position(((sint16)record->offset[0]), ((sint16)record->offset[1]), ((sint16)record->offset[2]));
            b = geometry_workspace.wheel_position[1];
            record->position[2] = geometry_workspace.wheel_position[2];
            record->position[0] = geometry_workspace.wheel_position[0];
            record->position[1] = b;
            if (!hd_course_active())
                model_wheel_draw((uint32)(sint16)record->radius << 4, detail);
        }
    }
    if (classification < 2 && !hd_course_active())
    {
        geometry_workspace.object = race_session.visibility[slot].shadow;
        model_shadow_draw(&model->shadow);
    }
    return classification;
}

/* GTMAIN.EXE 80021DA8 */
uint32 race_cars_draw(void)
{
    sint32 index = 0, count;
    RACE_VEHICLE *car = race_session.vehicles;
    uint32 result = 0x10000000;
    uint8 *links;
    race_session.nearest = NULL;
    car_render_defaults();
    links = render_layers.race_course.current;
    count = race_roster.active_count;
    if (count > ROSTER_CAPACITY)
        game_failure("visible car count", (uint32)count);
    geometry_workspace.winding = (sint16)0;
    geometry_workspace.reflection_mask = result;
    geometry_workspace.draw_ordering = links;
    while (index < count)
    {
        uint32 draw = car->flags & 1;
        if (draw && race_session.standings[index].player == 3)
        {
            if (race_session.countdown_seconds)
                draw = 0;
            else
            {
                uint32 alternate = race_session.ghost_frame;
                race_session.ghost_frame = (uint16)(alternate + 1);
                if (!(alternate & 1) || race_status.profile.options.hud)
                    draw = 0;
            }
        }
        if (draw)
        {
            car_distance_insert(index);
            race_session.visibility[index].assist = (uint16)driver_assist(car);
            if (!driver_hidden(car))
                car_model_draw(car, !!driver_is_primary(car));
        }
        ++index;
        count = race_roster.active_count;
        result = index < count;
        ++car;
    }
    return result;
}

/* GTMAIN.EXE 80021EE4 */
sint32 race_cars_secondary_draw(uint8 *links)
{
    uint32 index = 0;
    sint32 result = -1;
    geometry_workspace.draw_ordering = links + 16;
    geometry_workspace.winding = -1;
    geometry_workspace.reflection_mask = 0;
    for (const CAR_VISIBILITY *view = race_session.nearest; view; view = view->next)
    {
        if (index)
        {
            uint32 slot = (uint32)(view - race_session.visibility);
            if (view->distance > 0x95FFFF)
            {
                if (!hd_course_active() || view->distance >= 2u * 0x960000u)
                    return 1;
                hd_car_visible(slot, 0);
                continue;
            }
            result = car_model_draw(&race_session.vehicles[slot], 2);
        }
        ++index;
    }
    return result;
}

/* GTMAIN.EXE 80021F80 */
RACE_VEHICLE *race_car_by_rank(sint32 rank)
{
    sint32 count = race_roster.active_count, index;
    if (rank <= 0)
        rank = count;
    else if (count < rank)
        rank = 1;
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &race_session.vehicles[index];
        if (race_session.standings[index].player != 3 && rank == (sint8)car->dynamics.rank)
            return car;
    }
    return 0;
}

/* GTMAIN.EXE 8003D274 */
uint32 menu_pose_model_draw(const MENU_MODEL_POSE *pose, uint8 *ordering, sint32 x, sint32 y, uint32 offset_y, const CAR_GEOMETRY *model, uint32 unused, uint32 palette, uint32 command, uint32 page, uint32 projection, uint32 scale_x, uint32 scale_y)
{
    FUNCTION_MARKER(0x8003D274, "GTMAIN.EXE");
    /* Three literal zeros are explicit original call arguments */
    return menu_scene_model_draw(ordering, x, y, 0, 0, 0, pose->angle_y, pose->angle_x, pose->angle_z, pose->x, pose->y, pose->z, offset_y, model, unused, (uint16)palette, command, (uint16)page, projection, scale_x, scale_y);
}

/* GTMAIN.EXE 8001E324 */
sint32 driver_mode_set(RACE_CAMERA *driver, sint32 mode)
{
    if (mode == 1)
    {
        driver->mode = 1;
        driver->sequence = 0;
        return 1;
    }
    if (!mode)
    {
        driver->mode = 0;
        return 2;
    }
    if (mode == 2)
    {
        sint32 result = (sint16)race_session.countdown_seconds < 2;
        driver->mode = 2;
        driver->sequence = result ? 0 : 1;
        return 1;
    }
    if (mode == 3)
    {
        driver->mode = 2;
        driver->sequence = 2;
    }
    return 2;
}

/* GTMAIN.EXE 8001E2D4 */
RACE_CAMERA *driver_leader(void)
{
    RACE_CAMERA *first = &race_session.cameras[0], *second = &race_session.cameras[1];
    if (race_status.launch.run_mode == 2)
    {
        if (((sint8)first->car->dynamics.rank) >= ((sint8)second->car->dynamics.rank))
            return second;
    }
    return first;
}

/* GTMAIN.EXE 8001E39C */
sint32 driver_assist(RACE_VEHICLE *car)
{
    uint32 car_slot = car->slot;
    if (car_slot >= ROSTER_CAPACITY)
        game_failure("player car slot", car_slot);
    sint32 mode = race_session.standings[car_slot].player;
    const RACE_CAMERA *driver = race_session.view_camera;
    if (mode >= 3 || mode <= 0 || car != driver->car && !race_session.split_screen)
        return 0;
    if (driver->cockpit)
        return 2;
    return driver->mode == 2;
}

/* GTMAIN.EXE 8001E438 */
sint32 driver_demo_active(void)
{
    const RACE_CAMERA *driver = race_session.view_camera;
    if (!driver->cockpit)
        return 0;
    return driver->rear == 0;
}

/* GTMAIN.EXE 8001E468 */
sint32 driver_is_primary(RACE_VEHICLE *car)
{
    const RACE_CAMERA *driver = race_session.view_camera;
    if (driver->sequence < 0 || driver->sequence >= 2)
        return 0;
    return driver->car == car;
}

/* GTMAIN.EXE 8001E868 */
void car_configuration_export(void)
{
    if (race_status.launch.exec_mode != 2 || (uint32)race_status.launch.run_mode == 2 || (uint32)race_status.launch.run_mode == 4)
        return;
    if ((uint32)race_status.profile.career.selected >= 100)
        game_failure("garage export", race_status.profile.career.selected);
    race_status.profile.career.cars[race_status.profile.career.selected] = race_roster.setup[0];
}

/* GTMAIN.EXE 8001EFD8 */
sint32 name_group_find(const char *const *const *groups, const char *name)
{
    for (uint32 group = 0; groups[group]; ++group)
    {
        for (uint32 i = 0; groups[group][i]; ++i)
        {
            if (!strcmp(name, groups[group][i]))
                return group;
        }
    }
    return -1;
}

/* GTMAIN.EXE 8001F808 */
sint32 race_preset_index(void)
{
    if ((uint32)race_status.launch.exec_mode == 1)
    {
        if (race_status.launch.run_mode)
            return -1;
        return race_session.event_index + 8 * race_status.launch.race + 64;
    }
    if ((uint32)race_status.launch.exec_mode == 2 && race_status.launch.run_mode == 3)
    {
        static const uint8 event_base[] = {0, 3, 6, 10, 16, 21, 26, 29, 32, 35};
        static const uint8 series_base[] = {43, 46, 51, 56, 61, 62, 63};
        uint32 index = race_status.launch.event;
        if (index < 10)
            return event_base[index] + race_status.launch.race;
        if (index < 15)
            return index + 28;
        if (index < 22)
            return series_base[index - 15] + race_status.launch.race;
    }
    return -1;
}

/* GTMAIN.EXE 8001FA18 */
sint32 roster_shift(sint32 position)
{
    uint32 index;
    for (index = 1; index < 6; ++index)
    {
        RACE_CAR_ENTRY *car = &race_roster.cars[index];
        if (car->grid_pos >= position)
            ++car->grid_pos;
    }
    return 0;
}

/* GTMAIN.EXE 8001FA78 */
void roster_set_player(uint32 index)
{
    RACE_CAR_ENTRY *entry = &race_roster.cars[index];
    uint32 equipment = race_roster.setup[index].equipment[0];
    uint32 position = race_session.players[index].grid_pos;
    entry->id = race_session.players[index].car_id;
    entry->variant = (uint8)(equipment >> 12);
    entry->grid_pos = (uint8)position;
}

/* GTMAIN.EXE 8001FB40 */
sint32 roster_opponents(void)
{
    uint32 index;
    for (index = 1; index < 6; ++index)
    {
        uint16 selector = race_roster.selections[index - 1];
        RACE_CAR_ENTRY *entry = &race_roster.cars[index];
        entry->id = selector & 0x1FF;
        entry->grid_pos = (uint8)(index - 1);
        entry->variant = (uint8)(selector >> 9);
    }
    return 0;
}

/* GTMAIN.EXE 8001FC6C */
sint32 model_extent(const CAR_GEOMETRY *model)
{
    const CAR_MESH *geometry = &model->levels[0];
    sint32 shift = geometry->exponent - 12;
    sint32 value = (sint16)geometry->upper.z;
    if (shift < 0)
        return value >> ((0u - shift) & 31);
    return (sint32)((uint32)value << (shift & 31u));
}

/* GTMAIN.EXE 8001FCA0 */
void model_marker(const CAR_GEOMETRY *model, CAR_SPECIFICATION *spec)
{
    if (model)
    {
        const CAR_MESH *geometry = &model->levels[0];
        sint32 shift = geometry->exponent - 16;
        uint32 x = ((sint16)geometry->lower.z);
        uint32 z = ((sint16)geometry->upper.z);
        if (shift < 0)
        {
            uint32 amount = -shift & 31;
            x = (sint32)x >> amount;
            z = (sint32)z >> amount;
        }
        else
        {
            x <<= shift & 31;
            z <<= shift & 31;
        }
        x = ((0 - x) * 125) >> 9;
        z = (z * 125) >> 9;
        spec->marker_z = (sint16)z;
        spec->marker_x = (sint16)x;
    }
}

/* GTMAIN.EXE 80022170 */
void race_course_car_filter(void)
{
    course_car_filter(course_entry(race_session.course)->camera_flags >> 7);
}

/* GTMAIN.EXE 800221A4 */
uint32 race_saved_flag(void)
{
    uint32 result = 1;
    if (race_status.launch.run_mode == 1)
    {
        result = race_session.replay;
        if (result == 1)
        {
            result = race_roster.configured_count;
            race_roster.active_count = (sint16)result;
        }
    }
    return result;
}

/* GTMAIN.EXE 80020D58 */
sint32 collision_layout(MODEL_POSE *out, const VEHICLE_POSE *source)
{
    uint32 second = source->position[2];
    uint32 third = source->position[1];
    sint32 result;
    out->position[0] = source->position[0] << 4;
    out->position[1] = second << 4;
    out->position[2] = third << 4;
    second = source->lateral[2];
    third = source->lateral[1];
    out->rotation.v[0] = source->lateral[0];
    out->rotation.v[3] = (sint16)second;
    out->rotation.v[6] = (sint16)third;
    second = source->up[2];
    third = source->up[1];
    out->rotation.v[1] = source->up[0];
    out->rotation.v[4] = (sint16)second;
    out->rotation.v[7] = (sint16)third;
    result = (sint16)source->forward[0];
    second = source->forward[2];
    third = source->forward[1];
    out->rotation.v[2] = (sint16)result;
    out->rotation.v[5] = (sint16)second;
    out->rotation.v[8] = (sint16)third;
    return result;
}

/* GTMAIN.EXE 8006D14C */
void packet_three_tiles(uint8 *link, uint32 tile, uint32 xy)
{
    uint32 coordinate = tile + 194;
    uint32 low = (coordinate & 63) << 4;
    uint32 high = (coordinate >> 6) << 16;
    uint32 left = (uint16)low | high;
    uint32 right = low + 16 | high;
    uint8 *packet = race_frame.cursor;
    race_palette_swap(packet, tile, link == render_layers.race_tiles.current);
    ((uint32 *)packet)[6] = right;
    ((uint32 *)packet)[11] = right;
    ((uint32 *)packet)[1] = 0x80000000;
    ((uint32 *)packet)[5] = 0x80000000;
    ((uint32 *)packet)[9] = 0x80000000;
    packet[3] = (uint8)12;
    ((uint32 *)packet)[2] = left;
    ((uint32 *)packet)[3] = xy;
    ((uint32 *)packet)[7] = left;
    ((uint32 *)packet)[10] = xy;
    ((uint32 *)packet)[4] = 0x10010;
    ((uint32 *)packet)[8] = 0x10010;
    ((uint32 *)packet)[12] = 0x10010;
    AddPrim(link, packet);
    race_frame.cursor = packet + 52;
}

/* GTMAIN.EXE 8006E9CC */
sint32 vector_dot_fixed(const uint32 vector[3], const sint16 coefficients[3])
{
    return (sint32)(((sint64)coefficients[0] * (sint32)vector[0] + (uint64)((sint64)coefficients[1] * (sint32)vector[1]) + (sint64)coefficients[2] * (sint32)vector[2]) >> 12);
}

/* GTMAIN.EXE 8006EABC */
const char *course_resource_name_get(uint32 index)
{
    return catalog_course(index)->title;
}

/* GTMAIN.EXE 8006E850 */
ARCHIVE_TABLE car_archive_open(uint8 *buffer, uint32 capacity)
{
    return archive_open(race_resources.car_path, buffer, capacity);
}

RACE_ROSTER race_roster;

void roster_save_selections(void)
{
    for (uint32 index = 0; index < OPPONENT_COUNT; ++index)
    {
        race_status.records[0].config.selections[index] = race_roster.selections[index];
    }
}

/* GTMAIN.EXE 8001EFAC */
void roster_reset(void)
{
    for (uint32 i = 0; i < ROSTER_CAPACITY; ++i)
    {
        race_roster.selections[i] = 0;
    }
}

/* GTMAIN.EXE 8001F080 */
uint32 roster_pool_count_get(const char *const *list)
{
    uint32 count = 0;
    while (list[count])
    {
        ++count;
    }
    return count;
}

/* GTMAIN.EXE 8001F0B8 */
sint32 roster_variant_class(sint32 character)
{
    static const sint8 classes[] = {-125, -1, 0, 0, 0, 0, 2, 0, 0, 0, 1, 0, 0, 0, -5, -1, 0, 0, 0, 0, 0, -128, -2, -1, 0, -128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -128, 1, 0, 0, -128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 9, 9, 9, 9, 9, 9, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6};
    uint32 code = character;
    if (character >= 97)
        code -= 32;
    if (code >= sizeof(classes))
        game_failure("color class", code);
    return classes[code];
}

/* GTMAIN.EXE 8001F0DC */
static void roster_select(uint32 *selected, const char *const *pool, sint32 count, uint32 *seed, uint32 excluded)
{
    sint8 kinds[5];
    uint16 choices[5];
    sint32 limit = count < 6 ? count : 5, i = 0;
    sint32 excluded_kind = (sint8)race_car_name_get(excluded)[0];
    uint32 pool_count = roster_pool_count_get(pool);
    while (i < limit)
    {
        uint32 chosen, candidate;
        sint32 kind, attempts = 0;
        random_step(seed);
        for (;;)
        {
            uint32 value = random_step(seed);
            const char *entry;
            sint32 found, previous;
            if (!pool_count)
                arithmetic_failure(7);
            chosen = value % pool_count;
            entry = pool[chosen];
            kind = (sint8)entry[0];
            found = car_find(entry);
            candidate = found < 0 ? 0 : (uint32)found;
            if (found >= 0 && kind != excluded_kind && candidate != excluded)
            {
                previous = 0;
                while (previous < i)
                {
                    if (kinds[previous] == kind)
                        break;
                    if (selected[previous] == candidate)
                        break;
                    ++previous;
                }
                if (previous == i)
                    break;
            }
            if (++attempts >= 256)
                break;
        }
        choices[i] = (uint16)chosen;
        kinds[i] = (sint8)kind;
        selected[i] = candidate;
        ++i;
    }
    while (i < count)
    {
        uint32 chosen = random_step(seed) % 5;
        selected[i++] = selected[chosen];
    }
    for (i = 0; i < limit; ++i)
    {
        sint32 key = (sint16)choices[i], j;
        uint32 value = selected[i];
        for (j = i; j < limit; ++j)
        {
            sint32 next = (sint16)choices[j];
            if (next < key)
            {
                uint32 saved;
                choices[j] = (uint16)key;
                saved = selected[j];
                key = next;
                selected[j] = value;
                value = saved;
            }
        }
        choices[i] = (uint16)key;
        selected[i] = value;
    }
}

/* GTMAIN.EXE 8001F3D0 */
static void roster_variants(uint32 *variants, const uint32 *selected, sint32 count, uint32 *seed, uint32 excluded_class)
{
    sint8 classes[ROSTER_CAPACITY];
    sint32 i;
    if (count <= 0)
        return;
    for (i = 0; i < count; ++i)
    {
        uint32 car = selected[i], chosen;
        uint32 choices = resource_pairs_count_get(car);
        const MODEL_COLORS *pairs = resource_pairs(car);
        sint32 attempts = 0, kind;
        for (;;)
        {
            uint32 value = random_step(seed);
            sint32 character, previous;
            if (!choices)
                arithmetic_failure(7);
            chosen = value % choices;
            character = resource_pair_value(chosen, pairs);
            kind = roster_variant_class(character);
            if ((sint32)choices < 2)
                break;
            if (character != 45 && (uint32)kind != excluded_class)
            {
                previous = 0;
                while (previous < i && classes[previous] != kind)
                {
                    ++previous;
                }
                if (previous == i)
                    break;
            }
            if (++attempts >= 256)
                break;
        }
        classes[i] = (sint8)kind;
        variants[i] = chosen;
    }
}

/* GTMAIN.EXE 8001F564 */
static void roster_commit(const uint32 *selected, const uint32 *variants, sint32 count, uint32 seed)
{
    sint32 i;
    for (i = 0; i < count; ++i)
    {
        uint16 packed = (uint16)(selected[i] & 511 | (variants[i] & 127) << 9);
        race_roster.selections[i] = packed;
    }
    race_roster.initial_seed = seed;
}

/* GTMAIN.EXE 8001F5C8 */
void roster_generate(const char *const *list, uint32 count, uint32 excluded, uint32 excluded_class)
{
    uint32 selected[ROSTER_CAPACITY], variants[ROSTER_CAPACITY];
    uint32 initial, seed;

    roster_reset();
    if (count > ROSTER_CAPACITY)
        game_failure("roster capacity", count);
    initial = race_roster.initial_seed;
    if (!race_session.replay)
        initial = frame_random_next();
    seed = initial;
    roster_select(selected, list, count, &seed, excluded);
    roster_variants(variants, selected, count, &seed, excluded_class);
    roster_commit(selected, variants, count, initial);
}

/* GTMAIN.EXE 80025B68 */
void race_arcade_roster(void)
{
    uint32 player, count, mode;
    sint32 index;
    roster_reset();
    player = race_status.launch.choices.arcade[0].car_id;
    count = race_roster.configured_count;
    index = name_group_find(arcade_opponents, race_car_name_get(player));
    if (index < 0)
        index = 0;
    race_session.result_column = (uint8)index;
    mode = race_session.event_index;
    if (mode >= 8)
        game_failure("arcade track", mode);
    roster_generate(arcade_opponents[index], count, race_status.launch.choices.arcade[0].car_id, race_status.launch.choices.arcade[0].model_variant);
}
