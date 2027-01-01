#ifndef GT_GAME_RUNTIME_H
#define GT_GAME_RUNTIME_H

#include "xport.h"
#include "psx.h"

void *temp_acquire(uint32 bytes);
void temp_release(void *buffer);
void temp_require_empty(void);

uint32 critical_enter(void);
void critical_exit(void);

/* Project code has no asynchronous guest interrupt entry */
#define EnterCriticalSectionPSX critical_enter
#define ExitCriticalSection critical_exit
#define xport_bios_enter_critical critical_enter
#define xport_bios_exit_critical critical_exit

#endif
