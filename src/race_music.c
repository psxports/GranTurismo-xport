#include <string.h>

#include "game_state.h"
#include "game_services.h"
#include "psx_spu.h"
#include "stream.h"

/* GTMAIN.EXE 8002AD3C */
void race_stream_resume(void)
{
    race_stream_start(((sint8)race_session.stream_entry), ((sint8)race_session.stream_parameter));
    race_sound_callbacks_active();
}

void race_music_init(void)
{
    spu_control_bit(1);
    if (music_track_count_get())
    {
        race_stream.file = data_lookup(music_file(), &race_file_error);
        if (!race_stream.file)
            game_failure("race music file", race_file_error);
    }
}

/* GTMAIN.EXE 8002AD7C */
sint32 race_audio_stop_wait(void)
{
    race_sound_callbacks_stopped();
    return gt_xa_stop(&race_stream);
}

/* GTMAIN.EXE 80070E9C */
const char *race_sound_path_get(void)
{
    return environment_value_get("sound");
}

/* GTMAIN.EXE 8007DE18 */
void sound_voice_tick_if_enabled(void)
{
    if (menu_mixer.enabled)
        voices_commit();
}

/* GTMAIN.EXE 80070CB4 */
uint32 vector_normalize_xy(sint16 vector[2])
{
    uint32 x = vector[0];
    uint32 y = vector[1];
    uint32 length = 0;
    if (x || y)
    {
        uint32 abs_x = (sint32)x < 0 ? 0 - x : x;
        uint32 abs_y = (sint32)y < 0 ? 0 - y : y;
        uint32 extent = abs_x < abs_y ? abs_y : abs_x;
        sint32 numerator, divisor;
        while (extent < 4096)
        {
            extent <<= 1;
            x <<= 1;
            y <<= 1;
        }
        length = fixed_sqrt(x * x + y * y, 0);
        divisor = length;
        numerator = x << 12;
        if (!divisor)
            arithmetic_failure(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000)
            arithmetic_failure(6);
        x = numerator / divisor;
        numerator = y << 12;
        if (!divisor)
            arithmetic_failure(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000)
            arithmetic_failure(6);
        y = numerator / divisor;
    }
    vector[0] = (sint16)x;
    vector[1] = (sint16)y;
    return length;
}
