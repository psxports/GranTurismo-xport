#include <string.h>
#include <stddef.h>

#include "stream.h"
#include "game_state.h"
#include "game_services.h"
#include "psx_spu.h"
#include "race_program.h"

/* GTMAIN.EXE 8007B6C4 */
uint32 spu_control_bit(uint32 enabled)
{
    uint32 previous, value;
    if (!spu_mmio_read(NULL, 0x1F801DAA, 2, &previous))
        game_failure("Native SPU halfword control read", 0x8007B6C4);
    value = enabled ? previous | 1 : previous & 0xFFFE;
    if (!spu_mmio_write(NULL, 0x1F801DAA, 2, value, 3))
        game_failure("Native SPU halfword control write", 0x8007B6C4);
    return previous;
}

/* GTMAIN.EXE 80078A34 */
sint32 music_track_count_get(void)
{
    return system_catalog.music_count;
}

/* GTMAIN.EXE 80078A44 */
const char *music_file(void)
{
    return environment_value_get("music.file");
}

/* GTMAIN.EXE 80078A68 */
uint8 *race_ordering_end(uint32 index)
{
    return ordering_end(&race_frame.ordering, index);
}

/* GTMAIN.EXE 80078A90 */
void race_ordering_init(uint32 *storage, uint32 words)
{
    ordering_init(&race_frame.ordering, storage, words);
}

/* GTMAIN.EXE 80078BA0 */
void race_ordering_partition(void)
{
    ordering_partition(&race_frame.ordering);
}

/* GTMAIN.EXE 80078C74 */
sint32 audio_output_scale(uint32 shift)
{
    FUNCTION_MARKER(0x80078C74, "GTMAIN.EXE");
    return cd_audio_output_scale(race_stream.volume, shift, 0x80078C74);
}

sint32 cd_audio_output_scale(uint32 volume, uint32 shift, uint32 owner)
{
    sint32 value = (sint16)volume;
    value >>= shift & 31;
    if (!spu_mmio_write(NULL, 0x1F801DB0, 2, (uint16)value, 3))
        game_failure("Native SPU CD left volume write", owner);
    if (!spu_mmio_write(NULL, 0x1F801DB2, 2, (uint16)value, 3))
        game_failure("Native SPU CD right volume write", owner);
    return value;
}

static sint32 race_mul(sint32 a, sint32 b)
{
    return a * (uint32)b;
}

/* GTMAIN.EXE 800311E4 */
void race_sound_voice(sint8 *owner, sint32 instrument_index, sint32 volume, sint32 pan, sint32 priority, sint32 pitch_scale)
{
    uint32 level = race_status.profile.options.reverb;
    if (!level)
        return;
    if (!volume)
    {
        if (*owner >= 0)
        {
            voice_stop(owner);
            voice_detach(owner);
        }
        return;
    }
    const SOUND_SAMPLE *instrument = race_sample(instrument_index);
    sint32 value = race_mul(volume, level + 1) / 256;
    if (value >= 0x4000)
        value = 0x3FFF;
    value = race_mul(value, instrument->gain) / 0x4000;
    MENU_VOICE_PARAMS params = {0};
    voice_pan(&params, value, pan);
    value = (uint16)voice_pitch((uint32)instrument->low << 8, instrument->reference);
    params.pitch = (uint16)(race_mul(value, pitch_scale) / 4096);
    if (*owner < 0)
    {
        params.duration = instrument->duration;
        params.adsr1 = instrument->adsr1;
        params.adsr2 = instrument->adsr2;
        params.start = instrument->start;
        params.priority = priority < 0 ? instrument->priority : (uint8)priority;
        params.flags = instrument->flags;
        voice_start(owner, &params);
    }
    else
    {
        voice_pitch_set(owner, params.pitch);
        voice_volume_set(owner, &params);
    }
}

/* GTMAIN.EXE 8003173C */
void race_sound_car(const CAR_VISIBILITY *view, uint32 priority_base)
{
    sint32 global_volume = race_effect_volume;
    sint32 volume = race_mul(view->gain, global_volume) / 0x4000;
    uint32 slot = (uint32)(view - race_session.visibility);
    if (slot >= 6)
        game_failure("car audio slot", slot);
    RACE_VEHICLE *car = &race_session.vehicles[slot];
    sint32 car_type = race_session.standings[slot].player;
    CAR_AUDIO *audio = &car_audio[slot];
    ENGINE_CHANNEL *channel1 = &audio->engine, *channel2 = &audio->exhaust;
    MENU_VOICE_PARAMS params = {0};
    uint32 mode = race_session.replay;
    uint32 special = (uint32)(car_type - 1) < 2;
    sint32 pitch_scale, pan = 64, first_volume, second_volume, effect_volume;
    sint16 sound_id;
    if (!volume)
        return;
    if (!special || mode == 1)
    {
        const RACE_LISTENER *listener = &race_session.view_camera->listener;
        sint16 direction[3], motion[3];
        sint32 shift, length, distance, dot, velocity, denominator, numerator, baseline;
        shift = vector_narrow(direction, view->delta);
        length = vector_normalize_xyz(direction);
        distance = (shift < 0 ? length >> (shift & 31u) : (sint32)((uint32)length << (shift & 31u))) >> 4;
        shift = vector_narrow(motion, view->velocity);
        length = vector_normalize_xyz(motion);
        dot = light_pair_transform(direction, motion);
        length = (shift < 0 ? length >> (shift & 31u) : (sint32)((uint32)length << (shift & 31u))) >> 4;
        velocity = race_mul(length, dot) >> 12;
        length = listener->speed;
        dot = light_pair_transform(direction, listener->direction);
        baseline = race_session.frame_interval == 2 ? 46420 : 23210;
        numerator = (baseline + (uint32)(race_mul(length, dot) >> 12)) << 12;
        denominator = baseline + (uint32)velocity;
        if (!denominator)
        {
            arithmetic_failure(7);
            return;
        }
        if (denominator == -1 && numerator == -2147483647 - 1)
        {
            arithmetic_failure(6);
            return;
        }
        pitch_scale = numerator / denominator;
        rotate_direction(direction, listener->rotation);
        sint16 horizontal[2] = {direction[0], direction[2]};
        vector_normalize_xy(horizontal);
        pan = horizontal[0];
        if (distance <= 0x7FFF)
            pan = (race_mul(pan, distance >> 3) >> 12) >> 5;
        else
            pan >>= 5;
        pan += 64;
        if (pan < 0)
            pan = 0;
        if (pan >= 128)
            pan = 127;
    }
    else
    {
        pitch_scale = 4096;
        volume = global_volume;
    }
    channel1->pitch_scale = (sint16)pitch_scale;
    channel2->pitch_scale = (sint16)pitch_scale;
    switch (view->assist)
    {
        case 0:
            first_volume = race_mul(volume, 1228) >> 12;
            second_volume = race_mul(volume, 2457) >> 12;
            effect_volume = race_mul(volume, 737) >> 12;
            break;
        case 1:
            first_volume = race_mul(global_volume, 1720) >> 12;
            second_volume = race_mul(global_volume, 2211) >> 12;
            effect_volume = first_volume;
            break;
        case 2:
            first_volume = race_mul(global_volume, 2457) >> 12;
            second_volume = race_mul(global_volume, 1228) >> 12;
            effect_volume = first_volume;
            break;
        default:
            first_volume = second_volume = effect_volume = volume;
            break;
    }
    sound_id = car->dynamics.rpm;
    if (special)
    {
        sint32 scaled;
        channel1->speed = first_volume ? (uint16)sound_id : 0;
        voice_pan(&params, first_volume, pan);
        channel1->left = params.left;
        channel1->right = params.right;
        sound_engine_channel_priority(channel1, (uint8)(priority_base + 1));
        sound_engine_channel_update(channel1);
        scaled = (sint32)(((sint64)((uint32)car->dynamics.boost_rpm << 12) * 715827883) >> 32) >> 10;
        scaled = race_mul(scaled, pitch_scale) >> 12;
        if (!scaled)
            effect_volume = 0;
        else if (scaled < 4096)
            effect_volume = race_mul(effect_volume, scaled) >> 12;
        race_sound_voice(&audio->effect24, 24, effect_volume, pan, priority_base + 2, scaled);
    }
    channel2->speed = second_volume ? (uint16)sound_id : 0;
    voice_pan(&params, second_volume, pan);
    channel2->left = params.left;
    channel2->right = params.right;
    sound_engine_channel_priority(channel2, (uint8)priority_base);
    sound_engine_channel_update(channel2);
    if (special || mode == 1)
    {
        sint32 scaled = (sint32)((volume * 3u) << 10) >> 12;
        scaled = race_mul(view->contact, scaled) / 0x4000;
        race_sound_voice(&audio->effect21, 21, scaled, pan, priority_base + 4, pitch_scale);
    }
    if (!mode)
    {
        if (((sint16)car->dynamics.impact_ticks) == ((sint32)race_session.tick_rate))
        {
            sint32 scaled = (sint16)car->dynamics.impact * 8;
            if (scaled >= 4096)
                scaled = 4096;
            race_sound_effect(13, race_mul(volume, scaled) >> 12, pan, priority_base + 3);
        }
    }
}

/* GTMAIN.EXE 80031CD8 */
void race_sound_update(void)
{
    uint32 priority = 8;
    for (const CAR_VISIBILITY *view = race_session.nearest; view; view = view->next)
    {
        race_sound_car(view, priority);
        priority += 5;
    }
}

/* GTMAIN.EXE 80031D48 */
uint32 race_sound_volume_apply(void)
{
    uint32 value;
    race_effect_volume = ((uint32)race_status.profile.options.reverb << 14) / 255;
    race_stream.volume = (uint16)(race_status.profile.options.music * 32767 / 255);
    if (!spu_mmio_read(NULL, 0x1F801DAA, 2, &value))
        game_failure("Native SPU control read", 0x80031D48);
    value = value & 0xFFFB | 1;
    if (!spu_mmio_write(NULL, 0x1F801DAA, 2, value, 3))
        game_failure("Native SPU control write", 0x80031D48);
    return value;
}

/* GTMAIN.EXE 8006B530 */
sint32 vector_normalize_xyz(sint16 vector[3])
{
    sint32 x = vector[0];
    sint32 y = vector[1];
    sint32 z = vector[2];
    sint32 length = 0;
    if (x | y | z)
    {
        sint32 numerator;
        length = fixed_sqrt(x * (uint32)x + y * (uint32)y + z * (uint32)z, 0);
        numerator = (uint32)x << 12;
        if (!length)
            arithmetic_failure(7);
        if (length == -1 && numerator == -2147483647 - 1)
        {
            arithmetic_failure(6);
        }
        x = numerator / length;
        numerator = (uint32)y << 12;
        if (!length)
            arithmetic_failure(7);
        if (length == -1 && numerator == -2147483647 - 1)
        {
            arithmetic_failure(6);
        }
        y = numerator / length;
        numerator = (uint32)z << 12;
        if (!length)
            arithmetic_failure(7);
        if (length == -1 && numerator == -2147483647 - 1)
        {
            arithmetic_failure(6);
        }
        z = numerator / length;
    }
    vector[0] = (sint16)x;
    vector[1] = (sint16)y;
    vector[2] = (sint16)z;
    return length;
}

static sint32 effect_mul(sint32 first, sint32 second)
{
    return first * (uint32)second;
}

/* GTMAIN.EXE 80070B5C */
sint32 race_sound_instrument(const SOUND_SAMPLE *instrument, sint32 volume, sint32 pan, sint32 priority)
{
    sint32 global_volume = race_effect_volume;
    if (!global_volume)
        return 0;
    volume = effect_mul(volume, global_volume) / 0x4000;
    volume = effect_mul(volume, instrument->gain) / 0x4000;
    MENU_VOICE_PARAMS params = {0};
    voice_pan(&params, volume, pan);
    params.pitch = (uint16)voice_pitch((uint32)instrument->low << 8, instrument->reference);
    params.duration = instrument->duration;
    params.adsr1 = instrument->adsr1;
    params.adsr2 = instrument->adsr2;
    params.start = instrument->start;
    params.priority = priority < 0 ? instrument->priority : (uint8)priority;
    params.flags = instrument->flags;
    return voice_start(NULL, &params);
}

/* GTMAIN.EXE 80070C2C */
sint32 race_sound_instrument_pair(const SOUND_SAMPLE *instrument, uint32 stereo)
{
    sint32 pan = 64;
    if (stereo)
    {
        race_sound_instrument(instrument, 0x4000, 0, 0);
        ++instrument;
        pan = 127;
    }
    return race_sound_instrument(instrument, 0x4000, pan, 0);
}

/* GTMAIN.EXE 80031370 */
sint32 race_sound_effect(sint32 instrument_index, sint32 volume, sint32 pan, sint32 priority)
{
    const SOUND_SAMPLE *instrument = race_sample(instrument_index);
    return race_sound_instrument(instrument, volume, pan, priority);
}

/* GTMAIN.EXE 800313A4 */
sint32 race_sound_effect_default(sint32 instrument_index)
{
    uint32 stereo = instrument_index == 8 || instrument_index == 10;
    const SOUND_SAMPLE *instrument = race_sample(instrument_index);
    return race_sound_instrument_pair(instrument, stereo);
}

/* GTMAIN.EXE 800314EC */
void race_sound_channel_reverb(ENGINE_CHANNEL *channel)
{
    sound_voice_reverb(&channel->voices[0].handle, 1);
    sound_voice_reverb(&channel->voices[1].handle, 1);
}

/* GTMAIN.EXE 80031524 */
void race_sound_car_channels_prepare(CAR_AUDIO *audio, uint32 engine_index)
{
    ENGINE_CHANNEL *first = &audio->engine, *second = &audio->exhaust;
    sound_engine_channel_init(first, &race_resources.engine_banks[engine_index], 0);
    race_sound_channel_reverb(first);
    sound_engine_channel_init(second, &race_resources.engine_banks[engine_index + 1], 0);
    race_sound_channel_reverb(second);
}

/* GTMAIN.EXE 800315E8 */
void race_sound_car_init(CAR_AUDIO *audio)
{
    ENGINE_CHANNEL *first = &audio->engine, *second = &audio->exhaust;
    sound_engine_channel_init(first, &race_resources.engine_banks[0], 0);
    race_sound_channel_reverb(first);
    sound_engine_channel_stop(first);
    sound_engine_channel_init(second, &race_resources.engine_banks[2], 0);
    race_sound_channel_reverb(second);
}

/* GTMAIN.EXE 8003169C */
void race_sound_car_stop(CAR_AUDIO *audio)
{
    sound_engine_channel_stop(&audio->engine);
    sound_engine_channel_stop(&audio->exhaust);
    race_sound_voice(&audio->effect21, 21, 0, 64, 0, 4096);
    race_sound_voice(&audio->effect24, 24, 0, 64, 0, 4096);
}

/* GTMAIN.EXE 8002E494 */
void race_effect_state_clear(void)
{
    memset(race_session.wheel_effect_mask, 0, sizeof(race_session.wheel_effect_mask));
}

CAR_AUDIO car_audio[6];

/* GTMAIN.EXE 8007F0C8 */
void sound_voice_reverb(sint8 *handle, uint8 reverb)
{
    sint32 index = *handle;
    if (index < 0)
        return;
    if (index >= 24)
        game_failure("engine voice handle", index);
    MENU_VOICE *voice = &menu_mixer.voices[index];
    uint8 state = voice->state;
    voice->state = 1;
    if (voice->owner == handle)
    {
        voice->reverb = reverb;
        menu_mixer.update_reverb = 1;
    }
    voice->state = state;
}

/* GTMAIN.EXE 8007F268 */
void sound_voice_priority(sint8 *handle, uint8 priority)
{
    sint32 index = *handle;
    if (index < 0)
        return;
    if (index >= 24)
        game_failure("engine voice handle", index);
    MENU_VOICE *voice = &menu_mixer.voices[index];
    uint8 state = voice->state;
    voice->state = 1;
    if (voice->owner == handle)
    {
        voice->priority = priority;
    }
    voice->state = state;
}

/* GTMAIN.EXE 8007DD4C */
uint32 sound_engine_relocate(ENGINE_BANK *bank, const uint8 *image, uint32 size, uint32 spu_base)
{
    _Static_assert(sizeof(ENGINE_SAMPLE) == 16, "engine sample layout");
    uint32 header[10];
    if (size < 48)
        game_failure("short engine bank", size);
    memcpy(header, image, sizeof(header));
    uint32 count = header[6], offset = header[5], bytes = header[4];
    if (header[0] != 0x4E474E45 || header[1] || header[2] != offset || header[3] || !count || count > 9 || header[7] != 48 || header[8] || header[9] || offset < 48 + count * 16 || offset > size || bytes != size - offset || spu_base > 0x80000 || bytes > 0x80000 - spu_base)
        game_failure("engine bank layout", size);
    bank->count = count;
    memcpy(bank->samples, image + 48, count * sizeof(ENGINE_SAMPLE));
    for (uint32 i = 0; i < count; ++i)
    {
        ENGINE_SAMPLE *sample = &bank->samples[i];
        if (!sample->reference || sample->address >= bytes)
            game_failure("engine sample range", i);
        sample->address += spu_base;
    }
    return bytes;
}

/* GTMAIN.EXE 8007DC0C */
void sound_engine_channel_init(ENGINE_CHANNEL *channel, const ENGINE_BANK *bank, uint8 priority)
{
    channel->bank = bank;
    channel->priority = priority;
    channel->pitch_scale = 4096;
    channel->left = channel->right = 0x3FFF;
    for (uint32 i = 0; i < 2; ++i)
    {
        ENGINE_VOICE *voice = &channel->voices[i];
        voice->handle = voice->entry = voice->previous = -1;
    }
}

/* GTMAIN.EXE 8007DC74 */
void sound_engine_channel_stop(ENGINE_CHANNEL *channel)
{
    for (uint32 i = 0; i < 2; ++i)
    {
        sint8 *handle = &channel->voices[i].handle;
        if (*handle < 0)
            continue;
        voice_stop(handle);
        voice_detach(handle);
    }
}

/* GTMAIN.EXE 8007DCE0 */
void sound_engine_channel_priority(ENGINE_CHANNEL *channel, uint8 priority)
{
    channel->priority = priority;
    for (uint32 i = 0; i < 2; ++i)
    {
        sint8 *handle = &channel->voices[i].handle;
        if (*handle < 0)
            continue;
        sound_voice_priority(handle, priority);
    }
}

/* GTMAIN.EXE 8007ED98 */
void sound_shutdown(void)
{
    if (!menu_mixer.enabled)
        return;
    menu_mixer.enabled = 0;
    voices_stop_all();
    if (menu_mixer.reverb)
    {
        reverb_preset_set(0, 0, 0);
        reverb_enable(0);
    }
    spu_shutdown();
}

/* GTMAIN.EXE 8007F128 */
void race_sound_sample_upload(uint32 spu_address, const uint8 *source, uint32 size)
{
    if (!size)
        return;
    uint32 count = size > 0x7EFF0 ? 0x7EFF0 : size;
    if (SpuSetTransferStartAddr(spu_address) != spu_address || SpuSetTransferMode(0) != 0 || SpuWrite(source, count) != count || SpuIsTransferCompleted(1) != 1)
        game_failure("race sample transfer", size);
}

/* GTMAIN.EXE 8007D708 */
void sound_engine_pitch(ENGINE_CHANNEL *channel, uint32 slot, uint32 speed, uint32 smooth)
{
    ENGINE_VOICE *voice = &channel->voices[slot];
    const ENGINE_SAMPLE *record = &channel->bank->samples[voice->entry];
    uint32 value;
    if (!(uint32)record->reference)
    {
        arithmetic_failure(7);
        return;
    }
    value = record->pitch * speed / (uint32)record->reference;
    value = (value * channel->pitch_scale) >> 12;
    if (!value)
        value = 1;
    if (smooth)
    {
        if (2u * voice->pitch < value)
            value = 2 * voice->pitch;
        else if (value < (uint32)voice->pitch >> 1)
            value = (uint32)voice->pitch >> 1;
    }
    voice->pitch = (uint16)value;
}

static sint32 sound_engine_divide(sint32 numerator, sint32 denominator)
{
    if (!denominator)
    {
        arithmetic_failure(7);
        return 0;
    }
    if (numerator == -2147483647 - 1 && denominator == -1)
    {
        arithmetic_failure(6);
        return 0;
    }
    return numerator / denominator;
}

/* GTMAIN.EXE 8007D7BC */
void sound_engine_volume(ENGINE_CHANNEL *channel, uint32 slot, sint32 speed, uint32 smooth)
{
    ENGINE_VOICE *voice = &channel->voices[slot];
    const ENGINE_SAMPLE *record = &channel->bank->samples[voice->entry];
    sint32 other = channel->voices[slot ^ 1].entry;
    uint32 mix = 0x4000;
    uint32 value, left, right;
    if (other >= 0)
    {
        const ENGINE_SAMPLE *other_record = &channel->bank->samples[other];
        sint32 begin = record->begin;
        if (speed < begin)
        {
            sint32 end = other_record->end;
            mix = sound_engine_divide((speed - (uint32)end) << 14, begin - end);
        }
        else
        {
            sint32 end = record->end;
            if (end < speed)
            {
                sint32 next = other_record->begin;
                mix = sound_engine_divide((next - (uint32)speed) << 14, next - end);
            }
        }
    }
    value = angle_sin((mix << 10) >> 14 & 0xFFF);
    value = (sint32)((value << 14) - value) >> 12;
    value = (value * record->gain) >> 14;
    left = (value * channel->left) >> 14;
    right = (value * channel->right) >> 14;
    if (smooth)
    {
        if ((sint32)left > voice->left + 4096)
            left = voice->left + 4096;
        else if ((sint32)left < voice->left - 4096)
            left = voice->left - 4096;
        if ((sint32)right > voice->right + 4096)
            right = voice->right + 4096;
        else if ((sint32)right < voice->right - 4096)
            right = voice->right - 4096;
    }
    voice->left = (sint16)left;
    voice->right = (sint16)right;
}

/* GTMAIN.EXE 8007D998 */
void sound_engine_channel_update(ENGINE_CHANNEL *channel)
{
    uint32 speed = channel->speed;
    const ENGINE_BANK *bank = channel->bank;
    ENGINE_VOICE *voices = channel->voices;
    if (speed < 200)
        speed = 200;
    for (uint32 i = 0; i < bank->count; ++i)
    {
        const ENGINE_SAMPLE *record = &bank->samples[i];
        if ((sint32)speed >= record->begin && record->end >= (sint32)speed)
        {
            voices[0].entry = (sint8)i;
            voices[1].entry = -1;
            break;
        }
        if (i && bank->samples[i - 1].end < (sint32)speed && (sint32)speed < record->begin)
        {
            voices[0].entry = (sint8)(i - 1);
            voices[1].entry = (sint8)i;
            break;
        }
    }
    if (voices[0].entry == voices[1].previous || voices[1].entry == voices[0].previous)
    {
        sint8 entry = voices[0].entry;
        voices[0].entry = voices[1].entry;
        voices[1].entry = entry;
    }
    for (uint32 i = 0; i < 2; ++i)
    {
        ENGINE_VOICE *voice = &voices[i];
        uint32 smooth = voice->entry == voice->previous && voice->handle >= 0;
        if (!smooth && voice->handle >= 0)
        {
            voice_stop(&voice->handle);
            voice_detach(&voice->handle);
        }
        if (voice->entry >= 0)
        {
            sound_engine_pitch(channel, i, speed, smooth);
            sound_engine_volume(channel, i, speed, smooth);
            MENU_VOICE_PARAMS params = {.left = voice->left, .right = voice->right};
            if (smooth)
            {
                voice_pitch_set(&voice->handle, voice->pitch);
                voice_volume_set(&voice->handle, &params);
            }
            else
            {
                params.pitch = voice->pitch;
                params.start = (uint16)(bank->samples[voice->entry].address >> 3);
                params.adsr1 = 15;
                params.adsr2 = 3;
                params.priority = channel->priority;
                params.flags = 1;
                voice_start(&voice->handle, &params);
            }
        }
        voice->previous = voice->entry;
    }
}

void race_mixer_reset(void)
{
    ResetCallback();
    spu_init();
    reverb_depth_set(0, 0);
    SpuSetReverbVoice(SPU_OFF, 0xFFFFFF);
    SpuVoiceAttr attr = {0};
    attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
    attr.pitch = 0x3FFF;
    attr.addr = 0x1000;
    for (uint32 i = 0; i < 24; ++i)
    {
        attr.voice = 1u << i;
        SpuSetVoiceAttr(&attr);
    }
    SpuSetKey(SPU_ON, 0xFFFFFF);
    SpuSetKey(SPU_OFF, 0xFFFFFF);
    spu_native_set_mute(0);
    if (!spu_mmio_write(NULL, 0x1F801DAA, 2, 0xC000, 3) || !spu_mmio_write(NULL, 0x1F801DA2, 2, 0xFFFE, 3))
        game_failure("SPU mixer reset", 0x1F801DAA);
}

/* GTMAIN.EXE 8007EA58 */
void race_sound_init(void)
{
    if (menu_mixer.enabled)
        return;
    race_mixer_reset();
    SpuCommonAttr master = {.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR};
    master.mvol.left = master.mvol.right = 0x3FFF;
    SpuSetCommonAttr(&master);
    SpuSetTransferMode(0);
    menu_mixer = (MENU_MIXER){.last = 23};
    voice_rate_set(60);
    menu_mixer.enabled = 1;
}

/* GTMAIN.EXE 8007AAD4 */
/* GTEND.EXE 80016434 */
/* GTMENU.EXE 80040AB0 */
/* GTOS.EXE 8003AE84 */
/* SCUS_941.94 80013278 */
uint32 data_checksum(const uint8 *data, uint32 size)
{
    uint32 sum = 0xAAAA, crc = 0x3770, i, bit;
    for (i = 0; i < size; ++i)
    {
        uint32 value = data[i];
        sum = sum + value ^ value << 8;
        for (bit = 0; bit < 8; ++bit)
        {
            crc <<= 1;
            if (crc & 0x10000)
                crc ^= 0x11021;
            crc |= value >> 7 & 1;
            value <<= 1;
        }
    }
    return sum << 16 | crc & 0xFFFF;
}

GAME_STATUS race_status;

_Static_assert(sizeof(PROFILE_FILE) == 27560 && offsetof(PROFILE_FILE, checksum) == 27556, "profile file");
_Static_assert(offsetof(GAME_STATUS, language) == 61 && offsetof(GAME_STATUS, profile) == 64, "status header");
_Static_assert(offsetof(GAME_STATUS, launch) == 0x6BF4 && offsetof(GAME_STATUS, playlists) == 0x6CC0, "launch");
_Static_assert(offsetof(GAME_STATUS, records) == 0x6CE0 && offsetof(GAME_STATUS, driver_name) == 0xB388, "saved races");
_Static_assert(offsetof(GAME_STATUS, checksum) == 0xB398 && sizeof(GAME_STATUS) == 46016, "status transfer");
_Static_assert(offsetof(CAREER, cars) == 428 && offsetof(CAREER, inventory) == 0x272C, "garage layout");
_Static_assert(offsetof(CAREER, medals) == 0x2B54 && sizeof(CAREER) == 0x2B6C, "career layout");
_Static_assert(sizeof(RACE_CONTROLS) == 41 && sizeof(RACE_OPTIONS) == 172, "options layout");
_Static_assert(offsetof(RACE_OPTIONS, arcade) == 52 && offsetof(RACE_OPTIONS, simulation) == 64, "assist offsets");
_Static_assert(offsetof(RACE_OPTIONS, controls) == 74, "control offsets");
_Static_assert(sizeof(ARCADE_TIME) == 20 && sizeof(DRIVER_TIME) == 28, "time records");
_Static_assert(offsetof(PROFILE_RESULTS, events) == 0x1518 && offsetof(PROFILE_RESULTS, trials) == 0x2A18, "events");
_Static_assert(offsetof(PROFILE_RESULTS, rankings) == 0x3000 && offsetof(PROFILE_RESULTS, best) == 0x3690, "rankings");
_Static_assert(sizeof(PROFILE_RESULTS) == 0x3F8C, "profile results");
_Static_assert(sizeof(REPLAY_TIMES) == 404 && sizeof(REPLAY_INPUT) == 8216, "replay layout");
_Static_assert(offsetof(REPLAY_INPUT, data) == 23 && offsetof(REPLAY_INPUT, length) == 16, "input layout");
_Static_assert(sizeof(CAR_SETUP) == 96 && offsetof(CAR_SETUP, variant) == 93, "setup layout");
_Static_assert(sizeof(DRIVER_CHOICE) == 6 && sizeof(REPLAY_CONFIG) == 424, "replay configuration");
_Static_assert(offsetof(REPLAY_CONFIG, choices) == 210 && offsetof(REPLAY_CONFIG, assists) == 402, "driver layout");
_Static_assert(offsetof(REPLAY_CONFIG, run_mode) == 413 && offsetof(REPLAY_CONFIG, section) == 417, "race layout");
_Static_assert(offsetof(RACE_REPLAY, input) == 828 && sizeof(RACE_REPLAY) == 9044, "record layout");
_Static_assert(sizeof(RACE_LAUNCH) == 198 && offsetof(RACE_LAUNCH, choices) == 6, "launch layout");

void race_audio_tick(void)
{
    FUNCTION_MARKER(0x80019EE8, "GTMAIN.EXE");
    sound_voice_tick_if_enabled();
    sequences_update();
}
