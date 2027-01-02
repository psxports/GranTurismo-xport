#ifndef GT_STREAM_H
#define GT_STREAM_H

#include "cd.h"

sint32 music_output_scale(uint32 volume, uint32 shift, uint32 owner);
sint32 stream_entry_prepare(uint32 entry, uint32 parameter);
sint32 stream_begin_if_loaded(void);
sint32 stream_pause_if_loaded(void);

#endif
