#ifndef GT_RACE_PROGRAM_H
#define GT_RACE_PROGRAM_H

#include "xport.h"

void race_run(void);
uint32 race_program_start(void);
void race_main(void);
void race_audio_tick(void);
uint32 playlist_shuffle(uint8 *output, sint32 count);

#endif
