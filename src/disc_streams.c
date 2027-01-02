#include "game_state.h"
#include "game_services.h"
#include "stream.h"

MUSIC_STREAM race_stream = {.volume = 32767};
MUSIC_STREAM arcade_stream = {.volume = 32767};

void gt_xa_select(MUSIC_STREAM *stream, uint32 entry, uint32 repeat)
{
    const STREAM_EXTENT *extent = &catalog_music(entry)->extent;
    gt_xa_stop(stream);
    stream->offset = extent->sector;
    stream->length = extent->sectors;
    stream->channel = (uint8)(entry & 3);
    stream->repeat = repeat != 0;
    stream->complete = 0;
}

sint32 stream_entry_prepare(uint32 entry, uint32 parameter)
{
    gt_xa_select(&race_stream, entry, parameter);
    return 1;
}

sint32 stream_begin_if_loaded(void)
{
    gt_xa_play(&race_stream);
    return 0;
}

sint32 stream_pause_if_loaded(void)
{
    if (!race_stream.complete && !gt_xa_active(&race_stream))
        gt_xa_play(&race_stream);
    return 0;
}
