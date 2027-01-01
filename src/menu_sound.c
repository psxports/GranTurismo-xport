#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "menu_sound.h"
#include "game_state.h"
#include "menu_frames.h"
#include "menu_resources.h"
#include "game_services.h"
#include "xport_trace.h"
#include "psx_spu.h"

const uint16 menu_reverb_work[10] = {
    65534,
    64296,
    64536,
    63224,
    61956,
    59972,
    57640,
    53240,
    53240,
    63616,
};

const uint16 menu_reverb_settings[10][32] = {
    {0,   0,   0,     0,     0,     0,     0,     0,     0,     0,     0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,   0,     0    },
    {125, 91,  28032, 21688, 48848, 0,     0,     47744, 22528, 21248, 1238, 819,  1008, 551,  884,  495,  820,  437,  0,    0,    0,    0,    0,    0,    0,    0,    436,  310,  184,  92,  32768, 32768},
    {51,  37,  28912, 20392, 48352, 17424, 49392, 39936, 21120, 20160, 996,  795,  932,  687,  882,  614,  796,  605,  604,  398,  559,  309,  466,  183,  399,  181,  180,  128,  76,   38,  32768, 32768},
    {177, 127, 28912, 20392, 48352, 17680, 48880, 46272, 21120, 20160, 2308, 1899, 2084, 1631, 1954, 1558, 1900, 1517, 1516, 1070, 1295, 773,  1122, 695,  1071, 613,  612,  434,  256,  128, 32768, 32768},
    {227, 169, 28512, 20392, 48352, 17680, 48880, 42624, 22144, 21184, 3579, 2904, 3337, 2620, 3033, 2419, 2905, 2266, 2265, 1513, 2028, 1200, 1775, 978,  1514, 797,  796,  568,  340,  170, 32768, 32768},
    {421, 313, 24576, 20480, 19456, 47104, 48128, 49152, 24576, 23552, 5562, 4539, 5314, 4285, 4540, 3521, 4544, 3523, 3520, 2497, 3012, 1985, 2560, 1741, 2498, 1473, 1472, 1050, 628,  314, 32768, 32768},
    {829, 561, 32256, 20480, 46080, 45056, 19456, 45056, 24576, 21504, 7894, 6705, 7444, 6203, 7106, 5810, 6706, 5615, 5614, 4181, 4916, 3885, 4598, 3165, 4182, 2785, 2784, 1954, 1124, 562, 32768, 32768},
    {1,   1,   32767, 32767, 0,     0,     0,     33024, 0,     0,     8191, 4095, 4101, 5,    0,    0,    4101, 5,    0,    0,    0,    0,    0,    0,    0,    0,    4100, 4098, 4,    2,   32768, 32768},
    {1,   1,   32767, 32767, 0,     0,     0,     0,     0,     0,     8191, 4095, 4101, 5,    0,    0,    4101, 5,    0,    0,    0,    0,    0,    0,    0,    0,    4100, 4098, 4,    2,   32768, 32768},
    {23,  19,  28912, 20392, 48352, 17680, 48880, 34048, 24448, 21696, 881,  687,  741,  479,  688,  471,  856,  618,  470,  286,  301,  177,  287,  89,   416,  227,  88,   64,   40,   20,  32768, 32768},
};

sint32 trade_catalog_rebuild(void)
{
    FUNCTION_MARKER(0x80011C54, "GTMENU.EXE");
    lists_clear();
    return catalog_nodes_build();
}

uint32 menu_sound_start(void)
{
    FUNCTION_MARKER(0x80011F54, "GTMENU.EXE");
    sound_workspaces_clear();
    sequences_initialize();
    reverb_preset_set(4, 0, 0);
    reverb_enable(1);
    reverb_depth_set(5408, 5408);
    voice_rate_set(60);
    sequence_rate_set(60);
    menu_audio.track = -1;
    return sound_settings_apply();
}

void menu_sound_shutdown(void)
{
    FUNCTION_MARKER(0x80011FBC, "GTMENU.EXE");
    voices_shutdown();
}

void menu_session_run(void)
{
    FUNCTION_MARKER(0x800124CC, "GTMENU.EXE");
    menu_initialize();
    menu_frame_loop();
    menu_runtime_release();
}

uint32 menu_page_music_select(sint32 track)
{
    FUNCTION_MARKER(0x80012504, "GTMENU.EXE");
    return music_select(track);
}

void menu_runtime_release(void)
{
    FUNCTION_MARKER(0x80012860, "GTMENU.EXE");
    page_runtime_release();
    hitboxes_disable();
    navigation_nodes_clear();
    lists_clear();
    music_stop();
}

void race_voices_stop_if_enabled(uint32 enabled)
{
    FUNCTION_MARKER(0x8007F570, "GTMAIN.EXE");
    if (enabled)
        voices_stop_all();
}

void menu_voices_stop_if_enabled(uint32 enabled)
{
    FUNCTION_MARKER(0x80030234, "GTMENU.EXE");
    if (enabled)
        voices_stop_all();
}

void arcade_voices_stop_if_enabled(uint32 enabled)
{
    FUNCTION_MARKER(0x8003D988, "GTOS.EXE");
    if (enabled)
        voices_stop_all();
}

sint64 menu_signed_divide64(sint64 numerator, sint64 denominator, uint32 caller_link)
{
    FUNCTION_MARKER(0x800104A4, "GTMENU.EXE");
    uint64 first = numerator, second = denominator, quotient;
    uint32 negative = 0;
    if (!second)
    {
        printf("Division by Zero, called by %08X\n", caller_link);
        return 0;
    }
    if (numerator < 0)
    {
        first = int64_negate(first);
        negative ^= 1;
    }
    if (denominator < 0)
    {
        second = int64_negate(second);
        negative ^= 1;
    }
    quotient = uint64_divide(first, second, NULL);
    if (negative)
        quotient = int64_negate(quotient);
    /* preserve the original wrapping result for INT64_MIN divided by minus one */
    return quotient;
}

void menu_sound_bank_load(const char *name)
{
    FUNCTION_MARKER(0x80012080, "GTMENU.EXE");
    MENU_DATA image = menu_image_read(name);
    MENU_DATA samples = instrument_bank_decode(&menu_audio.bank, &image, 0x1010);
    if (menu_audio.bank.sample_count != 30 || menu_audio.bank.program_count != 10)
        game_failure("menu bank shape", menu_audio.bank.sample_count);
    sound_samples_upload(0x1010, samples.data, samples.size);
    free(image.data);
}

uint32 music_select(sint32 track)
{
    uint32 current;
    static const char *const tracks[] = {"home.seq", "map.seq", "gtf.seq", "wash.seq", "aston.seq", "chr.seq", "mitsu.seq", "tvr.seq", "subaru.seq", "honda.seq", "mazda.seq", "toyota.seq", "che.seq", "nissan.seq"};
    FUNCTION_MARKER(0x80012150, "GTMENU.EXE");
    current = menu_audio.track;
    if ((uint32)track == current)
        return current;
    music_stop();
    if ((uint32)track >= 14)
        game_failure("menu track", track);
    SEQUENCE_SOURCE source = sequence_relocate(menu_sequence_find(tracks[track]), 0);
    sequence_initialize(&menu_audio.sequence, &source, &menu_audio.bank);
    menu_audio.track = track;
    return music_start();
}

uint32 music_start(void)
{
    FUNCTION_MARKER(0x800121E4, "GTMENU.EXE");
    sequence_start(&menu_audio.sequence);
    return sequence_fade(&menu_audio.sequence, menu_audio.level, 100);
}

void music_stop(void)
{
    FUNCTION_MARKER(0x80012224, "GTMENU.EXE");
    sequence_fade(&menu_audio.sequence, 0, 1000);
    sequence_stop(&menu_audio.sequence);
}

uint32 music_fade_in(sint32 milliseconds)
{
    FUNCTION_MARKER(0x80012260, "GTMENU.EXE");
    sequence_start(&menu_audio.sequence);
    return sequence_fade(&menu_audio.sequence, menu_audio.level, milliseconds);
}

uint32 sound_tick_register(void)
{
    FUNCTION_MARKER(0x80011FDC, "GTMENU.EXE");
    menu_frame.audio = (VBLANK_NODE){.invoke = sound_tick, .priority = 0xFFFFFFFF};
    return menu_vblank_insert(&menu_frame.audio);
}

void sound_tick(void)
{
    FUNCTION_MARKER(0x80011E98, "GTMENU.EXE");
    voices_update();
    sequences_update();
}

/* GTMENU.EXE 8002F4EC */
/* GTOS.EXE 8003CB90 */
void sound_music_volume_set(uint16 volume)
{
    menu_sequencer.volume = volume;
    for (MENU_SEQUENCE *sequence = menu_sequencer.head; sequence; sequence = sequence->next)
    {
        sequence_volume_apply(sequence);
    }
}

/* GTMENU.EXE 8002F5DC */
/* GTOS.EXE 8003CD30 */
/* GTMAIN.EXE 8007EBA8 */
void sequence_rate_set(uint16 rate)
{
    menu_sequencer.rate = rate;
}

/* GTMENU.EXE 8002E878 */
/* GTOS.EXE 8003CC5C */
/* GTMAIN.EXE 8007EAD4 */
/* GTEND.EXE 800168BC */
void voice_rate_set(sint32 rate)
{
    menu_mixer.rate = (uint16)rate;
    menu_mixer.step = (uint16)((sint32)((uint32)rate << 8) / 60);
}

/* GTMENU.EXE 8002E7FC */
/* GTEND.EXE 80016840 */
void voices_initialize(void)
{
    if (menu_mixer.enabled)
        return;
    spu_init();
    SpuCommonAttr master = {.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR};
    master.mvol.left = master.mvol.right = 0x3FFF;
    SpuSetCommonAttr(&master);
    SpuSetTransferMode(0);
    menu_mixer = (MENU_MIXER){.last = 23};
    voice_rate_set(60);
    menu_mixer.enabled = 1;
}

/* GTMENU.EXE 8002E8AC */
/* GTEND.EXE 800168F0 */
void voices_update(void)
{
    if (menu_mixer.enabled)
        voices_commit();
}

/* GTMENU.EXE 8002E8D8 */
/* GTOS.EXE 8003BF7C */
/* GTMAIN.EXE 8007DE44 */
/* GTEND.EXE 8001691C */
void voices_commit(void)
{
    uint32 changed = 0, key_off = 0, key_on = 0;
    ++menu_mixer.ticks;
    for (uint32 i = 0; i < 24; ++i)
    {
        MENU_VOICE *voice = &menu_mixer.voices[i];
        uint32 bit = 1u << i;
        if (voice->state != 2)
        {
            if (voice->active && !voice->pending)
            {
                /* a queued key-on can still have a zero envelope before the first mix */
                sint32 status = SpuGetKeyStatus(bit);
                if (status == SPU_OFF || status == SPU_ON_ENV_OFF || voice->length < voice->cursor)
                {
                    voice->active = 0;
                    voice->stop = 1;
                    if (voice->type == 1)
                    {
                        if (voice->owner)
                            *voice->owner = -1;
                        voice->owner = NULL;
                        voice->type = 0;
                    }
                }
            }
            if (voice->stop)
            {
                if (voice->keyed)
                    key_off |= bit;
                voice->keyed = voice->stop = 0;
            }
            if (voice->dirty)
                changed |= bit;
            if (voice->pending)
            {
                key_on |= bit;
                if (voice->keyed)
                    key_off |= bit;
                voice->keyed = voice->active = 1;
                voice->pending = 0;
            }
        }
        if (voice->active)
        {
            ++voice->elapsed;
            if (voice->length)
            {
                SpuVoiceAttr current = {.voice = bit};
                SpuGetVoiceAttr(&current);
                voice->cursor += current.pitch;
            }
        }
    }
    if (key_off)
        SpuSetKey(SPU_OFF, key_off);
    for (uint32 i = 0; changed; ++i, changed >>= 1)
    {
        if (!(changed & 1))
            continue;
        MENU_VOICE *voice = &menu_mixer.voices[i];
        uint8 dirty = voice->dirty;
        voice->dirty = 0;
        if (dirty & 1)
            SpuSetVoicePitch(i, voice->pitch);
        if (dirty & 2)
            SpuSetVoiceVolume(i, voice->left & 0x7FFF, voice->right & 0x7FFF);
        if (dirty & 4)
        {
            SpuVoiceAttr attr = {.voice = 1u << i, .mask = SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2};
            attr.adsr1 = voice->adsr1;
            attr.adsr2 = voice->adsr2;
            SpuSetVoiceAttr(&attr);
            SpuSetVoiceStartAddr(i, (uint32)voice->start << 3);
        }
    }
    if (key_on)
        SpuSetKey(SPU_ON, key_on);
    if (menu_mixer.update_reverb)
    {
        uint32 mask = 0;
        for (uint32 i = 0; i < 24; ++i)
        {
            if (menu_mixer.voices[i].reverb)
                mask |= 1u << i;
        }
        SpuSetReverbVoice(SPU_OFF, 0xFFFFFF & ~mask);
        SpuSetReverbVoice(SPU_ON, mask);
        menu_mixer.update_reverb = 0;
    }
}

MENU_SEQUENCER menu_sequencer;

static uint16 menu_gain(uint32 index)
{
    static const uint16 levels[128] = {
        0, 129, 258, 387, 516, 645, 774, 903, 1032, 1161, 1290, 1419, 1548, 1677, 1806, 1935, 2064, 2193, 2322, 2451, 2580, 2709, 2838, 2967, 3096, 3225, 3354, 3483, 3612, 3741, 3870, 3999, 4128, 4257, 4386, 4515, 4644, 4773, 4902, 5031, 5160, 5289, 5418, 5547, 5676, 5805, 5934, 6063, 6192, 6321, 6450, 6579, 6708, 6837, 6966, 7095, 7224, 7353, 7482, 7611, 7740, 7869, 7998, 8127, 8257, 8386, 8515, 8644, 8773, 8902, 9031, 9160, 9289, 9418, 9547, 9676, 9805, 9934, 10063, 10192, 10321, 10450, 10579, 10708, 10837, 10966, 11095, 11224, 11353, 11482, 11611, 11740, 11869, 11998, 12127, 12256, 12385, 12514, 12643, 12772, 12901, 13030, 13159, 13288, 13417, 13546, 13675, 13804, 13933, 14062, 14191, 14320, 14449, 14578, 14707, 14836, 14965, 15094, 15223, 15352, 15481, 15610, 15739, 15868, 15997, 16126, 16255, 16384,
    };
    if (index >= 128)
        game_failure("menu sequence gain", index);
    return levels[index];
}

static uint8 channel_byte_read(MENU_READER *stream)
{
    if (stream->cursor >= stream->end)
        game_failure("menu channel end", 0);
    return *stream->cursor++;
}

static uint32 channel_interval_read(MENU_READER *stream)
{
    uint32 interval = 0, byte;
    do
    {
        byte = channel_byte_read(stream);
        interval = (interval << 7) + (byte & 127);
    } while (byte & 128);
    return interval;
}

static uint16 menu_note_pitch(const SOUND_SAMPLE *sample, uint32 key, sint16 bend)
{
    return (uint16)voice_pitch((key << 8) + (((bend > 0 ? sample->bend_up : sample->bend_down) * bend) >> 5), sample->reference);
}

static void menu_note_volume_calculate(const MENU_NOTE *note, MENU_VOICE_PARAMS *params)
{
    const MENU_CHANNEL *channel = note->channel;
    sint32 pan = channel->pan + note->sample->pan + note->program->pan - 128;
    sint32 gain = (sint32)(channel->volume * (uint32)note->program->gain) >> 14;
    gain = (sint32)(menu_gain(note->velocity) * (uint32)gain) >> 14;
    gain = (sint32)(note->sample->gain * (uint32)gain) >> 14;
    if (pan < 0)
        pan = 0;
    else if (pan > 127)
        pan = 127;
    voice_pan(params, gain, pan);
}

/* GTMENU.EXE 8002EB9C */
/* GTOS.EXE 8003C240 */
/* GTMAIN.EXE 8007E108 */
void sequence_note_start(MENU_SEQUENCE *sequence, MENU_CHANNEL *track, sint32 note, uint32 velocity, uint32 delay)
{
    if (track->program >= sequence->bank->program_count)
        game_failure("menu instrument", track->program);
    const SOUND_PROGRAM *program = &sequence->bank->programs[track->program];
    for (uint32 layer = 0; layer < program->count; ++layer)
    {
        const SOUND_SAMPLE *sample = &sequence->bank->samples[program->layers[layer]];
        if (note < sample->low || note > sample->high)
            continue;
        MENU_NOTE *slot = NULL;
        for (uint32 n = 1; n <= 25; ++n)
        {
            uint32 index = (menu_sequencer.last + n) % 25;
            if (menu_sequencer.notes[index].handle < 0)
            {
                menu_sequencer.last = (uint8)index;
                slot = &menu_sequencer.notes[index];
                break;
            }
        }
        if (!slot)
            continue;
        slot->owner = sequence;
        slot->channel = track;
        slot->sample = sample;
        slot->program = program;
        slot->bend = track->bend;
        slot->due = delay + sequence->step;
        slot->key = (uint8)note;
        slot->velocity = (uint8)velocity;
        slot->volume = track->volume;
        slot->pan = track->pan;
        MENU_VOICE_PARAMS params;
        params.adsr1 = sample->adsr1;
        params.adsr2 = sample->adsr2;
        params.start = sample->start;
        params.priority = sample->priority;
        params.duration = sample->duration;
        params.flags = sample->flags;
        params.pitch = menu_note_pitch(sample, slot->key, track->bend);
        menu_note_volume_calculate(slot, &params);
        voice_start(&slot->handle, &params);
    }
}

/* GTMENU.EXE 8002EE8C */
/* GTOS.EXE 8003C530 */
/* GTMAIN.EXE 8007E3F8 */
void sequence_tracks_update(MENU_SEQUENCE *sequence)
{
    for (uint32 channel = 0; channel < 16; ++channel)
    {
        MENU_CHANNEL *track = &sequence->channels[channel];
        MENU_READER *stream = &track->stream;
        if (!stream->cursor)
            continue;
        track->elapsed -= sequence->step;
        while ((sint32)track->elapsed <= 0)
        {
            uint32 command = channel_byte_read(stream);
            if (!command)
            {
                stream->cursor = NULL;
                break;
            }
            if (command & 128)
            {
                uint32 velocity = channel_byte_read(stream);
                uint32 delay = channel_interval_read(stream) + sequence->step + track->elapsed;
                sequence_note_start(sequence, track, command & 127, velocity, delay);
            }
            else if (command & 64)
            {
                uint32 value = (command & 63) << 8 | channel_byte_read(stream);
                track->bend = (sint16)(value - 0x2000);
            }
            else if (command & 32 || command == 1)
            {
                if (track->depth >= 3)
                    game_failure("menu channel loop depth", channel);
                sint32 depth = ++track->depth;
                track->repeats[depth] = command == 1 ? channel_byte_read(stream) : (uint8)((command & 31) + 1);
                track->loop[depth] = stream->cursor;
            }
            else if (command == 2)
            {
                sint32 depth = track->depth;
                if (depth < 0)
                    game_failure("menu channel loop end", channel);
                if (!track->repeats[depth])
                {
                    --track->depth;
                }
                else
                {
                    if (track->repeats[depth] != 255)
                        --track->repeats[depth];
                    stream->cursor = track->loop[depth];
                }
            }
            else if (command == 3)
            {
                track->program = channel_byte_read(stream);
            }
            else if (command == 4)
            {
                track->level = menu_gain(channel_byte_read(stream));
                track->volume = (uint16)((sint32)((uint32)sequence->volume * track->level) >> 14);
            }
            else if (command == 5)
            {
                track->pan = channel_byte_read(stream);
            }
            else if (command == 6)
            {
                uint32 tempo = channel_byte_read(stream);
                tempo = tempo << 8 | channel_byte_read(stream);
                sequence->tempo = tempo << 8 | channel_byte_read(stream);
            }
            track->elapsed += channel_interval_read(stream);
        }
    }
}

/* GTMENU.EXE 8002FDF0 */
/* GTMAIN.EXE 8007F39C */
/* GTOS.EXE 8003D724 */
sint32 sequence_fade_step(MENU_FADE *state)
{
    if (!state->remaining)
        return 0;
    sint32 increment = state->increment;
    --state->remaining;
    if (state->carry)
    {
        state->accumulator = (sint16)(state->accumulator - state->remainder);
        if (state->remainder < 0)
        {
            state->accumulator = (sint16)(state->accumulator + state->frames);
            increment += state->carry;
        }
    }
    return increment;
}

/* GTMENU.EXE 8002F17C */
/* GTOS.EXE 8003C820 */
/* GTMAIN.EXE 8007E6E8 */
void sequences_update(void)
{
    if (!menu_mixer.enabled || !menu_sequencer.initialized)
        return;
    for (MENU_SEQUENCE *sequence = menu_sequencer.head; sequence; sequence = sequence->next)
    {
        sequence->step = 0;
        if (!sequence->tempo && (sint32)sequence->elapsed > 0)
            game_failure("menu tempo", 0);
        while ((sint32)sequence->elapsed > 0)
        {
            sequence->elapsed -= sequence->tempo;
            ++sequence->step;
        }
        sequence->elapsed += sequence->period;
        sequence_tracks_update(sequence);
        if (sequence->fade.remaining)
        {
            sequence->gain = (uint16)(sequence->gain + sequence_fade_step(&sequence->fade));
            sequence_volume_apply(sequence);
        }
    }
    if (menu_sequencer.fade.remaining)
    {
        menu_sequencer.volume = (uint16)(menu_sequencer.volume + sequence_fade_step(&menu_sequencer.fade));
        for (MENU_SEQUENCE *sequence = menu_sequencer.head; sequence; sequence = sequence->next)
        {
            sequence_volume_apply(sequence);
        }
    }
    sequence_notes_update();
}

/* GTMENU.EXE 8002F2B0 */
/* GTOS.EXE 8003C954 */
/* GTMAIN.EXE 8007E81C */
void sequence_notes_update(void)
{
    for (uint32 i = 0; i < 25; ++i)
    {
        MENU_NOTE *slot = &menu_sequencer.notes[i];
        if (slot->handle < 0)
            continue;
        if (!slot->owner)
        {
            voice_stop(&slot->handle);
            voice_detach(&slot->handle);
            continue;
        }
        if ((sint32)slot->due > 0)
        {
            slot->due -= slot->owner->step;
            if ((sint32)slot->due <= 0)
                voice_stop(&slot->handle);
        }
        MENU_CHANNEL *track = slot->channel;
        if (slot->bend != track->bend)
        {
            voice_pitch_set(&slot->handle, menu_note_pitch(slot->sample, slot->key, track->bend));
            slot->bend = track->bend;
        }
        if (slot->volume != track->volume || slot->pan != track->pan)
        {
            MENU_VOICE_PARAMS params;
            menu_note_volume_calculate(slot, &params);
            voice_volume_set(&slot->handle, &params);
            slot->volume = track->volume;
            slot->pan = track->pan;
        }
    }
}

/* GTMENU.EXE 800300BC */
/* GTOS.EXE 8003D810 */
/* GTMAIN.EXE 8007F018 */
void voice_stop(sint8 *handle)
{
    sint32 index = *handle;
    if (index < 0)
        return;
    if (index >= 24)
        game_failure("menu voice handle", index);
    MENU_VOICE *voice = &menu_mixer.voices[index];
    uint8 state = voice->state;
    voice->state = 1;
    if (voice->owner == handle)
    {
        voice->pending = 0;
        voice->stop = 1;
    }
    voice->state = state;
}

/* GTMENU.EXE 8003010C */
/* GTOS.EXE 8003D860 */
/* GTMAIN.EXE 8007F068 */
void voice_detach(sint8 *handle)
{
    sint32 index = *handle;
    if (index < 0)
        return;
    if (index >= 24)
        game_failure("menu voice handle", index);
    MENU_VOICE *voice = &menu_mixer.voices[index];
    uint8 state = voice->state;
    voice->state = 1;
    if (voice->owner == handle)
    {
        *handle = -1;
        voice->owner = NULL;
    }
    voice->state = state;
}

/* GTMENU.EXE 8003016C */
/* GTOS.EXE 8003D8C0 */
/* GTMAIN.EXE 8007EEE8 */
void voice_pitch_set(sint8 *handle, uint16 pitch)
{
    sint32 index = *handle;
    if (index < 0)
        return;
    if (index >= 24)
        game_failure("menu voice handle", index);
    MENU_VOICE *voice = &menu_mixer.voices[index];
    uint8 state = voice->state;
    voice->state = 1;
    if (voice->owner == handle)
    {
        voice->state = 2;
        voice->pitch = pitch;
        voice->dirty |= 1;
    }
    voice->state = state;
}

/* GTMENU.EXE 800301CC */
/* GTOS.EXE 8003D920 */
/* GTMAIN.EXE 8007EF48 */
void voice_volume_set(sint8 *handle, const MENU_VOICE_PARAMS *parameters)
{
    sint32 index = *handle;
    if (index < 0)
        return;
    if (index >= 24)
        game_failure("menu voice handle", index);
    MENU_VOICE *voice = &menu_mixer.voices[index];
    uint8 state = voice->state;
    voice->state = 1;
    if (voice->owner == handle)
    {
        voice->state = 2;
        voice->left = parameters->left;
        voice->right = parameters->right;
        voice->dirty |= 2;
    }
    voice->state = state;
}

/* GTMENU.EXE 8002F53C */
/* GTOS.EXE 8003CC90 */
/* GTMAIN.EXE 8007EB08 */
void sequences_initialize(void)
{
    if (menu_sequencer.initialized)
        return;
    menu_sequencer.volume = 0x3FFF;
    for (uint32 i = 0; i < 25; ++i)
    {
        menu_sequencer.notes[i].handle = -1;
    }
    sequence_rate_set(60);
    menu_sequencer.initialized = 1;
}

/* GTMENU.EXE 8002F5EC */
/* GTOS.EXE 8003CD40 */
/* GTMAIN.EXE 8007EBB8 */
/* GTEND.EXE 80016F80 */
uint32 reverb_preset_set(uint8 preset, uint32 delay, sint32 feedback)
{
    if (preset >= 10)
        game_failure("menu reverb preset", preset);
    uint16 values[32];
    memcpy(values, menu_reverb_settings[preset], sizeof(values));
    if (preset == 7 || preset == 8)
    {
        uint32 scaled = (delay << 13) / 127;
        uint32 half = scaled >> 1;
        values[10] = (uint16)(scaled - values[0]);
        values[11] = (uint16)(half - values[1]);
        values[12] = (uint16)(values[13] + half);
        values[16] = (uint16)(values[17] + half);
        values[26] = (uint16)(values[28] + half);
        values[27] = (uint16)(values[29] + half);
    }
    if (preset == 7)
        values[7] = (uint16)((sint32)(feedback * 33024u) / 127);
    reverb_depth_set(0, 0);
    reverb_enable(0);
    SpuReverbControl state;
    spu_reverb_export(&state);
    state.work_address = menu_reverb_work[preset];
    memcpy(state.parameters, values, sizeof(values));
    if (!spu_reverb_import(&state, NULL, NULL))
        game_failure("reverb parameters", preset);
    reverb_enable(1);
    menu_mixer.reverb = 1;
    return (65536 - menu_reverb_work[preset]) * 8;
}

/* GTMENU.EXE 8002F79C */
/* GTMAIN.EXE 8007ED68 */
/* GTOS.EXE 8003CEF0 */
/* GTEND.EXE 80017130 */
uint32 reverb_enable(uint32 enabled)
{
    uint32 control;
    if (!spu_mmio_read(NULL, 0x1F801DAA, 2, &control))
        game_failure("SPU routing read", 0x1F801DAA);
    control = control & 0xFF7F | (enabled & 1) << 7;
    if (!spu_mmio_write(NULL, 0x1F801DAA, 2, control, 3))
        game_failure("SPU routing write", 0x1F801DAA);
    return control;
}

/* GTMENU.EXE 8002F7CC */
/* GTMAIN.EXE 8007EDF8 */
/* GTOS.EXE 8003CF20 */
uint32 reverb_depth_set(sint16 left, sint16 right)
{
    SpuReverbControl state;
    spu_reverb_export(&state);
    state.depth_left = left;
    state.depth_right = right;
    if (!spu_reverb_import(&state, NULL, NULL))
        game_failure("reverb depth", 0x1F801D84);
    return 0x1F801C00;
}

/* GTMENU.EXE 8002F7EC */
/* GTEND.EXE 80016BE0 */
void voices_shutdown(void)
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

/* GTMENU.EXE 80030258 */
/* GTOS.EXE 8003D9AC */
/* GTMAIN.EXE 8007F594 */
/* GTEND.EXE 80016EEC */
void voices_stop_all(void)
{
    uint32 saved = menu_mixer.enabled;
    menu_mixer.enabled = 0;
    for (uint32 i = 0; i < 24; ++i)
    {
        MENU_VOICE *voice = &menu_mixer.voices[i];
        voice->dirty = 2;
        voice->left = voice->right = 0;
        voice->stop = 1;
        voice->pending = voice->state = voice->type = 0;
        if (voice->owner)
        {
            *voice->owner = -1;
            voice->owner = NULL;
        }
    }
    voices_commit();
    menu_mixer.enabled = saved;
}

/* GTMENU.EXE 8002FC58 */
/* GTOS.EXE 8003D21C */
/* GTMAIN.EXE 8007F4A4 */
uint32 sequence_volume_apply(MENU_SEQUENCE *sequence)
{
    uint32 result = (sint32)((uint32)menu_sequencer.volume * sequence->gain) >> 14;
    sequence->volume = (uint16)result;
    for (uint32 i = 0; i < 16; ++i)
    {
        MENU_CHANNEL *track = &sequence->channels[i];
        track->volume = (uint16)((track->level * result) >> 14);
    }
    return result;
}

/* GTMENU.EXE 8002FA7C */
/* GTOS.EXE 8003D040 */
/* GTMAIN.EXE 8007F808 */
void sequence_unlink(MENU_SEQUENCE *sequence)
{
    for (MENU_SEQUENCE **link = &menu_sequencer.head; *link; link = &(*link)->next)
    {
        if (*link == sequence)
        {
            *link = sequence->next;
            return;
        }
    }
}

/* GTMENU.EXE 8002FD1C */
/* GTOS.EXE 8003D650 */
/* GTMAIN.EXE 8007F2C8 */
sint32 sequence_fade_initialize(MENU_FADE *state, uint32 current, uint32 target, sint32 milliseconds)
{
    sint32 difference, magnitude, frames, increment, remainder, extra;
    difference = target - current;
    if (!difference)
    {
        state->remaining = 0;
        return 0;
    }
    magnitude = difference > 0 ? difference : 0u - difference;
    frames = (sint32)(menu_sequencer.rate * (uint32)milliseconds) / 1000;
    if (!frames)
        frames = 1;
    if (frames == -1 && magnitude == -2147483647 - 1)
        arithmetic_failure(6);
    increment = magnitude / frames;
    remainder = magnitude % frames;
    extra = remainder != 0;
    if (difference <= 0)
    {
        increment = 0u - increment;
        extra = -extra;
    }
    state->increment = (sint16)increment;
    state->carry = (sint16)extra;
    state->remainder = (sint16)remainder;
    state->frames = (sint16)frames;
    state->accumulator = (sint16)(frames >> 1);
    state->remaining = (uint16)frames;
    return extra;
}

/* GTMENU.EXE 8002FE54 */
/* GTOS.EXE 8003D788 */
/* GTMAIN.EXE 8007F400 */
uint32 sequence_fade(MENU_SEQUENCE *sequence, uint16 target, sint32 milliseconds)
{
    sequence->fade.remaining = 0;
    return sequence_fade_initialize(&sequence->fade, sequence->gain, target, milliseconds);
}

/* GTMENU.EXE 8002FEDC */
/* GTOS.EXE 8003CFA0 */
void sequence_stop(MENU_SEQUENCE *sequence)
{
    sequence_unlink(sequence);
    for (uint32 i = 0; i < 25; ++i)
    {
        MENU_NOTE *note = &menu_sequencer.notes[i];
        if (note->owner == sequence)
            note->owner = NULL;
    }
}

/* GTMENU.EXE 8002F84C */
/* GTOS.EXE 8003D510 */
/* GTMAIN.EXE 8007F178 */
/* GTEND.EXE 80016C40 */
MENU_DATA instrument_bank_decode(SOUND_BANK *bank, const MENU_DATA *image, uint32 sample_address)
{
    uint32 header[10];
    _Static_assert(sizeof(SOUND_SAMPLE) == 20, "menu sample record");
    if (image->size < sizeof(header))
        game_failure("menu bank header", image->size);
    memcpy(header, image->data, sizeof(header));
    uint32 size = header[2];
    uint32 data = header[5] - header[1];
    uint32 samples = header[7] - header[1];
    uint32 programs = header[9] - header[1];
    if (header[0] != 0x54534E49 || size > image->size || data < size || data > image->size || header[6] > 34 || samples > size || size - samples < header[6] * 20 || header[8] > 10 || programs > size || size - programs < header[8] * 4)
        game_failure("menu bank layout", size);
    bank->sample_count = header[6];
    bank->program_count = header[8];
    memcpy(bank->samples, image->data + samples, bank->sample_count * sizeof(SOUND_SAMPLE));
    uint32 bytes = header[4];
    if (bytes > image->size - data)
        bytes = image->size - data;
    for (uint32 i = 0; i < bank->sample_count; ++i)
    {
        SOUND_SAMPLE *sample = &bank->samples[i];
        if (sample->start * 8 - header[3] >= bytes)
            game_failure("menu sample start", i);
        sample->start = (uint16)(sample->start + ((sample_address - header[3]) >> 3));
    }
    bank->effect_base = 0;
    for (uint32 i = 0; i < bank->program_count; ++i)
    {
        uint32 offset;
        memcpy(&offset, image->data + programs + i * 4, 4);
        offset -= header[1];
        if (offset > size || size - offset < 4)
            game_failure("menu program", i);
        SOUND_PROGRAM *program = &bank->programs[i];
        const uint8 *entry = image->data + offset;
        program->count = entry[0];
        program->pan = entry[1];
        memcpy(&program->gain, entry + 2, 2);
        if (program->count > sizeof(program->layers) || program->count > size - offset - 4)
            game_failure("menu layers", i);
        memcpy(program->layers, entry + 4, program->count);
        for (uint32 j = 0; j < program->count; ++j)
        {
            if (program->layers[j] >= bank->sample_count)
                game_failure("menu layer sample", i);
        }
        if (i < 9)
            bank->effect_base += program->count;
    }
    return (MENU_DATA){image->data + data, bytes};
}

/* GTMENU.EXE 8002F98C */
/* GTOS.EXE 8003D2E0 */
SEQUENCE_SOURCE sequence_relocate(MENU_READER archive, uint32 index)
{
    uint32 size = (uint32)(archive.end - archive.cursor);
    uint32 header[3];
    if (size < 12)
        game_failure("sequence header", size);
    memcpy(header, archive.cursor, 12);
    if (header[0] != 0x47514553 || index >= header[2] || header[2] > (size - 12) / 72)
        game_failure("sequence index", index);
    const uint8 *data = archive.cursor + 12 + index * 72;
    SEQUENCE_SOURCE source;
    memcpy(&source.gain, data, 2);
    memcpy(&source.tempo, data + 4, 4);
    for (uint32 i = 0; i < 16; ++i)
    {
        uint32 offset;
        memcpy(&offset, data + 8 + i * 4, 4);
        offset -= header[1];
        if (offset >= size || offset < 12 + header[2] * 72)
            game_failure("sequence offset", offset);
        source.channels[i] = (MENU_READER){archive.cursor + offset, archive.end};
    }
    return source;
}

/* GTMENU.EXE 8002FAD8 */
/* GTOS.EXE 8003D09C */
/* GTMAIN.EXE 8007F864 */
void sequence_initialize(MENU_SEQUENCE *sequence, const SEQUENCE_SOURCE *data, const SOUND_BANK *bank)
{
    sequence_unlink(sequence);
    sequence->next = NULL;
    sequence->gain = data->gain;
    sequence->volume = (uint16)((sint32)((uint32)menu_sequencer.volume * data->gain) >> 14);
    sequence->bank = bank;
    if (!menu_sequencer.rate)
        arithmetic_failure(7);
    sequence->period = 480000000 / menu_sequencer.rate;
    sequence->elapsed = sequence->period;
    sequence->tempo = data->tempo;
    for (uint32 i = 0; i < 16; ++i)
    {
        MENU_CHANNEL *track = &sequence->channels[i];
        track->stream = data->channels[i];
        track->elapsed = channel_interval_read(&track->stream);
        track->level = 0x4000;
        track->bend = 0;
        track->pan = track->program = 0;
        track->depth = -1;
        track->volume = sequence->volume;
    }
}

/* GTMENU.EXE 8002FC3C */
/* GTOS.EXE 8003D200 */
/* GTMAIN.EXE 8007F488 */
void sequence_link(MENU_SEQUENCE *sequence)
{
    sequence->next = menu_sequencer.head;
    menu_sequencer.head = sequence;
}

/* GTMENU.EXE 8002FCE4 */
/* GTOS.EXE 8003D2A8 */
/* GTMAIN.EXE 8007F530 */
void sequence_start(MENU_SEQUENCE *sequence)
{
    sequence_unlink(sequence);
    sequence_volume_apply(sequence);
    sequence_link(sequence);
}

void sound_samples_upload(uint32 sample_address, const uint8 *data, uint32 bytes)
{
    FUNCTION_MARKER(0x8002F93C, "GTMENU.EXE");
    if (!bytes)
        return;
    SpuSetTransferStartAddr(sample_address & ~7);
    SpuSetTransferMode(0);
    SpuWrite(data, (bytes > 0x7EFF0 ? 0x7EFF0 : bytes));
    SpuIsTransferCompleted(1);
}

/* GTMENU.EXE 800302EC */
/* GTOS.EXE 8003DA40 */
/* GTMAIN.EXE 8007F628 */
/* GTEND.EXE 80017160 */
sint32 voice_allocate(uint32 priority)
{
    uint32 index = menu_mixer.last;
    MENU_VOICE *selected = NULL;
    sint32 selected_index = -1;
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        for (uint32 count = 0; count < 24; ++count)
        {
            index = (index + 1) % 24;
            MENU_VOICE *voice = &menu_mixer.voices[index];
            if (voice->state || !pass && voice->type)
                continue;
            voice->state = 1;
            if (!voice->type)
            {
                voice->priority = (uint8)priority;
                menu_mixer.last = (uint8)index;
                return index;
            }
            if (pass && voice->type == 1 && voice->priority >= priority)
            {
                if (selected)
                    selected->state = 0;
                selected = voice;
                selected_index = index;
            }
            else
                voice->state = 0;
        }
    }
    if (!selected)
        return -1;
    if (selected->owner)
    {
        *selected->owner = -1;
        selected->owner = NULL;
    }
    selected->state = 1;
    selected->dirty = selected->pending = 0;
    selected->stop = 1;
    menu_mixer.last = (uint8)selected_index;
    return selected_index;
}

/* GTMENU.EXE 8003044C */
/* GTOS.EXE 8003DBA0 */
/* GTMAIN.EXE 8007F788 */
/* GTEND.EXE 800172C0 */
void voice_configure(uint32 index, const MENU_VOICE_PARAMS *parameters)
{
    MENU_VOICE *voice = &menu_mixer.voices[index];
    voice->state = 2;
    voice->active = 0;
    voice->elapsed = voice->cursor = 0;
    voice->left = parameters->left;
    voice->right = parameters->right;
    voice->pitch = parameters->pitch;
    voice->start = parameters->start;
    voice->adsr1 = parameters->adsr1;
    voice->adsr2 = parameters->adsr2;
    voice->length = (uint32)parameters->duration * menu_mixer.step;
    voice->reverb = parameters->flags & 1;
    menu_mixer.update_reverb = 1;
    voice->dirty = 7;
    voice->pending = 1;
    voice->stop = voice->state = 0;
}

/* GTMENU.EXE 8003004C */
/* GTOS.EXE 8003D4A0 */
/* GTMAIN.EXE 8007EFA8 */
/* GTEND.EXE 80016E50 */
sint32 voice_start(sint8 *handle, const MENU_VOICE_PARAMS *parameters)
{
    sint32 index = voice_allocate(parameters->priority);
    if (handle)
        *handle = (sint8)index;
    if (index < 0)
        return index;
    MENU_VOICE *voice = &menu_mixer.voices[index];
    voice->type = 1;
    voice->owner = handle;
    voice_configure(index, parameters);
    return index;
}

/* GTMENU.EXE 8002FE90 */
/* GTOS.EXE 8003D7C4 */
/* GTMAIN.EXE 8007F43C */
sint32 sound_master_fade(uint16 target, sint32 milliseconds)
{
    menu_sequencer.fade.remaining = 0;
    return sequence_fade_initialize(&menu_sequencer.fade, menu_sequencer.volume, target, milliseconds);
}

/* GTMENU.EXE 8002FF7C */
/* GTOS.EXE 8003D3D0 */
/* GTMAIN.EXE 8007EE18 */
/* GTEND.EXE 80016D80 */
void voice_pan(MENU_VOICE_PARAMS *parameters, sint32 volume, sint32 pan)
{
    static const uint16 gains[128] = {
        0, 203, 405, 608, 810, 1013, 1215, 1417, 1619, 1820, 2021, 2222, 2423, 2623, 2823, 3022, 3221, 3420, 3618, 3815, 4012, 4208, 4403, 4598, 4792, 4986, 5178, 5370, 5561, 5752, 5941, 6129, 6317, 6503, 6689, 6873, 7057, 7239, 7420, 7600, 7779, 7957, 8133, 8309, 8483, 8655, 8827, 8997, 9166, 9333, 9499, 9663, 9826, 9987, 10147, 10306, 10462, 10617, 10771, 10923, 11073, 11222, 11368, 11513, 11657, 11798, 11938, 12076, 12212, 12346, 12478, 12609, 12737, 12863, 12988, 13111, 13231, 13350, 13466, 13580, 13693, 13803, 13911, 14017, 14121, 14223, 14322, 14419, 14515, 14607, 14698, 14787, 14873, 14957, 15038, 15117, 15194, 15269, 15341, 15411, 15479, 15544, 15607, 15667, 15726, 15781, 15834, 15885, 15934, 15980, 16023, 16064, 16103, 16139, 16173, 16204, 16233, 16259, 16283, 16304, 16323, 16339, 16353, 16364, 16373, 16379, 16383, 16384,
    };
    if ((uint32)pan >= 128)
        game_failure("menu pan", pan);
    parameters->left = (sint16)((sint32)(gains[127 - pan] * (uint32)volume) >> 14);
    parameters->right = (sint16)((sint32)(gains[pan] * (uint32)volume) >> 14);
}

/* GTMENU.EXE 8002FFCC */
/* GTOS.EXE 8003D420 */
/* GTMAIN.EXE 8007EE68 */
/* GTEND.EXE 80016DD0 */
uint32 voice_pitch(uint32 note, uint32 reference)
{
    sint32 difference, octave = -2;
    uint32 index, pitch;
    difference = note - reference;
    if (difference < 0)
    {
        do
        {
            difference += 3072;
            --octave;
        } while (difference < 0);
    }
    else if (difference >= 3072)
    {
        do
        {
            difference -= 3072;
            ++octave;
        } while (difference >= 3072);
    }
    index = (uint32)difference >> 3;
    static const uint16 pitches[384] = {
        16384, 16414, 16443, 16473, 16503, 16533, 16562, 16592, 16622, 16652, 16682, 16713, 16743, 16773, 16803, 16834, 16864, 16895, 16925, 16956, 16986, 17017, 17048, 17079, 17109, 17140, 17171, 17202, 17233, 17264, 17296, 17327, 17358, 17390, 17421, 17452, 17484, 17516, 17547, 17579, 17611, 17643, 17674, 17706, 17738, 17770, 17802, 17835, 17867, 17899, 17931, 17964, 17996, 18029, 18061, 18094, 18127, 18160, 18192, 18225, 18258, 18291, 18324, 18357, 18390, 18424, 18457, 18490, 18524, 18557, 18591, 18624, 18658, 18692, 18725, 18759, 18793, 18827, 18861, 18895, 18929, 18963, 18998, 19032, 19066, 19101, 19135, 19170, 19205, 19239, 19274, 19309, 19344, 19379, 19414, 19449, 19484, 19519, 19554, 19590, 19625, 19661, 19696, 19732, 19767, 19803, 19839, 19875, 19911, 19947, 19983, 20019, 20055, 20091, 20127, 20164, 20200, 20237, 20273, 20310, 20347, 20383, 20420, 20457, 20494, 20531, 20568, 20605,
        20643, 20680, 20717, 20755, 20792, 20830, 20867, 20905, 20943, 20981, 21019, 21057, 21095, 21133, 21171, 21209, 21247, 21286, 21324, 21363, 21401, 21440, 21479, 21518, 21556, 21595, 21634, 21674, 21713, 21752, 21791, 21831, 21870, 21910, 21949, 21989, 22028, 22068, 22108, 22148, 22188, 22228, 22268, 22309, 22349, 22389, 22430, 22470, 22511, 22552, 22592, 22633, 22674, 22715, 22756, 22797, 22838, 22880, 22921, 22962, 23004, 23045, 23087, 23129, 23170, 23212, 23254, 23296, 23338, 23381, 23423, 23465, 23507, 23550, 23593, 23635, 23678, 23721, 23763, 23806, 23849, 23893, 23936, 23979, 24022, 24066, 24109, 24153, 24196, 24240, 24284, 24328, 24372, 24416, 24460, 24504, 24548, 24593, 24637, 24682, 24726, 24771, 24816, 24860, 24905, 24950, 24995, 25041, 25086, 25131, 25177, 25222, 25268, 25313, 25359, 25405, 25451, 25497, 25543, 25589, 25635, 25681, 25728, 25774, 25821, 25868, 25914, 25961,
        26008, 26055, 26102, 26149, 26196, 26244, 26291, 26339, 26386, 26434, 26482, 26530, 26577, 26625, 26674, 26722, 26770, 26818, 26867, 26915, 26964, 27013, 27062, 27110, 27159, 27209, 27258, 27307, 27356, 27406, 27455, 27505, 27554, 27604, 27654, 27704, 27754, 27804, 27855, 27905, 27955, 28006, 28056, 28107, 28158, 28209, 28260, 28311, 28362, 28413, 28464, 28516, 28567, 28619, 28671, 28723, 28774, 28826, 28879, 28931, 28983, 29035, 29088, 29140, 29193, 29246, 29299, 29351, 29405, 29458, 29511, 29564, 29618, 29671, 29725, 29778, 29832, 29886, 29940, 29994, 30048, 30103, 30157, 30212, 30266, 30321, 30376, 30430, 30485, 30541, 30596, 30651, 30706, 30762, 30817, 30873, 30929, 30985, 31041, 31097, 31153, 31209, 31266, 31322, 31379, 31435, 31492, 31549, 31606, 31663, 31720, 31778, 31835, 31893, 31950, 32008, 32066, 32124, 32182, 32240, 32298, 32357, 32415, 32474, 32532, 32591, 32650, 32709,
    };
    pitch = pitches[index];
    if (octave > 0)
    {
        return pitch << ((uint32)octave & 31) & 0xFFFF;
    }
    return (sint32)pitch >> ((0 - (uint32)octave) & 31) & 0xFFFF;
}
