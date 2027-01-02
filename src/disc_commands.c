#include "game_state.h"
#include "game_services.h"
#include "psx_spu.h"
#include "stream.h"

static MUSIC_STREAM *playing;

void gt_xa_close(void)
{
    if (playing)
    {
        playing->paused = 0;
        playing = NULL;
        xport_xa_stream_close();
    }
}

sint32 gt_xa_stop(MUSIC_STREAM *stream)
{
    if (playing == stream)
        gt_xa_close();
    return 0;
}

void gt_xa_pause(MUSIC_STREAM *stream)
{
    if (playing == stream && !stream->paused)
    {
        if (xport_xa_stream_play(0))
            game_failure("XA pause", stream->offset);
        stream->paused = 1;
    }
}

void gt_xa_play(MUSIC_STREAM *stream)
{
    if (!stream->file || !stream->length)
        return;
    if (playing != stream)
    {
        gt_xa_close();
        const char *path = stream->file->path;
        // derive the packet origin from the extracted XA header once
        if (!stream->sectors && xport_xa_stream_open_file(path, &stream->first, &stream->sectors))
            game_failure("XA header", stream->offset);
        if (stream->offset >= stream->sectors || stream->length > stream->sectors - stream->offset)
            game_failure("XA track extent", stream->offset);
        if (xport_xa_stream_open(path, stream->first, stream->sectors, stream->first + stream->offset))
            game_failure("XA track open", stream->offset);
        xport_xa_stream_mode(75, 1, 1);
        xport_xa_stream_filter(1, stream->channel);
        playing = stream;
    }
    music_output_scale(stream->volume, 0, stream->offset);
    if (xport_xa_stream_play(1))
        game_failure("XA playback", stream->offset);
    stream->paused = 0;
    stream->complete = 0;
}

sint32 gt_xa_active(MUSIC_STREAM *stream)
{
    return playing == stream && !stream->paused;
}

void gt_xa_poll(void)
{
    MUSIC_STREAM *stream = playing;
    if (!stream || stream->paused)
        return;
    sint32 status = xport_xa_stream_status();
    uint32 position;
    if (status <= 0 || xport_xa_stream_position(NULL, &position))
        game_failure("XA stream read", stream->offset);
    // catalogue lengths cover all four interleaved channels
    if (status == 2 || position - stream->first >= stream->offset + stream->length)
    {
        gt_xa_close();
        stream->complete = 1;
        if (stream->repeat)
            gt_xa_play(stream);
    }
}
