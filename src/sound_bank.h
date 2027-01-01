#ifndef GT_GAME_SOUND_BANK_LOAD_H
#define GT_GAME_SOUND_BANK_LOAD_H
#include "psx.h"

typedef struct
{
    uint16 start;
    sint16 gain;
    uint16 reference, duration;
    uint8 priority, pan, flags, reserved, low, high, bend_down, bend_up;
    uint16 adsr1, adsr2;
} SOUND_SAMPLE;

typedef struct
{
    uint8 count, pan;
    sint16 gain;
    uint8 layers[12];
} SOUND_PROGRAM;

typedef struct
{
    SOUND_SAMPLE samples[34];
    SOUND_PROGRAM programs[10];
    uint32 sample_count, program_count, effect_base;
} SOUND_BANK;

typedef struct
{
    sint16 reference, begin, end, gain;
    uint32 pitch, address;
} ENGINE_SAMPLE;

typedef struct
{
    ENGINE_SAMPLE samples[9];
    uint32 count;
} ENGINE_BANK;

typedef struct
{
    sint8 handle, entry, previous;
    sint16 left, right;
    uint16 pitch;
} ENGINE_VOICE;

typedef struct
{
    const ENGINE_BANK *bank;
    ENGINE_VOICE voices[2];
    uint8 priority;
    uint16 speed;
    sint16 pitch_scale, left, right;
} ENGINE_CHANNEL;

typedef struct
{
    ENGINE_CHANNEL engine, exhaust;
    sint8 effect21, effect24;
} CAR_AUDIO;

extern CAR_AUDIO car_audio[6];

typedef void (*SAMPLE_UPLOAD)(uint32 address, const uint8 *source, uint32 bytes);

extern SOUND_BANK race_effects, ending_effects;
extern uint32 race_effect_volume;
const SOUND_SAMPLE *race_sample(uint32 index);
void sound_bank_load(SOUND_BANK *bank, const char *path, uint32 address, uint32 section, SAMPLE_UPLOAD upload);
#endif
