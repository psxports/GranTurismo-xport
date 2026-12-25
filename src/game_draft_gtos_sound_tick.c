#include "batch.h"

static void gtos_voice_mask(uint32 address, uint32 mask)
{
    w_u16(address, mask);
    w_u16(address + 2u, mask >> 16u);
}

uint32 sub_8003BF7C(void)
{
    uint32 i, changes = 0, off = 0, on = 0, result = 0x80076364;
    FUNCTION_MARKER(0x8003BF7C, "GTOS.EXE");
    w_u32(0x80073724, r_u32(0x80073724) + 1);
    for (i = 0; i < 24; ++i) {
        uint32 row = 0x80076364 + i * 40, bit = 1 << i;
        uint32 registers = 0x1F801C00 + i * 16;
        if (r_u8(row + 4) != 2) {
            if (r_u8(row + 1) && !r_u8(row + 6)) {
                uint32 envelope = r_u16(registers + 12), finished = !envelope;
                if (envelope) {
                    uint32 limit = r_u32(row + 28), position = r_u32(row + 32);
                    finished = limit < position;
                }
                if (finished) {
                    uint32 kind = r_u8(row);
                    w_u8(row + 1, 0);
                    w_u8(row + 7, 1);
                    if (kind == 1) {
                        uint32 owner = r_u32(row + 20);
                        if (owner) w_u8(owner, 0xFF);
                        w_u32(row + 20, 0);
                        w_u8(row, 0);
                    }
                }
            }
            if (r_u8(row + 7)) {
                if (r_u8(row + 2)) {
                    off |= bit;
                    w_u8(row + 2, 0);
                }
                w_u8(row + 7, 0);
            }
            if (r_u8(row + 5)) changes |= bit;
            if (r_u8(row + 6)) {
                on |= bit;
                if (r_u8(row + 2)) off |= bit;
                w_u8(row + 2, 1);
                w_u8(row + 1, 1);
                w_u8(row + 6, 0);
            }
        }
        if (r_u8(row + 1)) {
            uint32 elapsed = r_u32(row + 24), limit = r_u32(row + 28);
            w_u32(row + 24, elapsed + 1);
            if (limit) {
                uint32 pitch = r_u16(registers + 4), position = r_u32(row + 32);
                w_u32(row + 32, position + pitch);
            }
        }
    }
    if (off) gtos_voice_mask(0x1F801D8C, off);
    for (i = 0; changes; ++i, changes >>= 1) {
        if (changes & 1) {
            uint32 row = 0x80076364 + i * 40, flags = r_u8(row + 5);
            uint32 registers = 0x1F801C00 + i * 16;
            w_u8(row + 5, 0);
            if (flags & 1) w_u16(registers + 4, r_u16(row + 12));
            if (flags & 2) {
                uint32 left = r_s16(row + 8), right = r_s16(row + 10);
                w_u16(registers, left & 0x7FFF); w_u16(registers + 2, right & 0x7FFF);
            }
            if (flags & 4) {
                uint32 attack = r_u16(row + 16), sustain = r_u16(row + 18), sample = r_u16(row + 14);
                w_u16(registers + 8, attack); w_u16(registers + 10, sustain); w_u16(registers + 6, sample);
            }
        }
    }
    if (on) gtos_voice_mask(0x1F801D88, on);
    if (r_u8(0x8007635E)) {
        uint32 mask = 0;
        for (i = 0; i < 24; ++i)
            if (r_u8(0x80076364 + i * 40 + 36)) mask |= 1 << i;
        gtos_voice_mask(0x1F801D98, mask);
        w_u8(0x8007635E, 0);
        result += 24 * 40;
    }
    return result;
}

uint32 sub_8003D21C(uint32 sequence)
{
    uint32 master, product, level, group;
    FUNCTION_MARKER(0x8003D21C, "GTOS.EXE");
    master = r_u16(0x80076732u);
    product = master * r_u16(sequence + 4u);
    level = (uint32)((sint32)product >> 14u);
    w_u16(sequence + 6u, level);
    for (group = 0u; group < 4u; ++group) {
        uint32 row = sequence + 40u + 160u * group;
        uint32 first = r_u16(row + 8u), second, third, fourth;
        second = r_u16(row + 48u);
        third = r_u16(row + 88u);
        fourth = r_u16(row + 128u);
        w_u16(row + 10u, (first * level) >> 14u);
        w_u16(row + 50u, (second * level) >> 14u);
        w_u16(row + 90u, (third * level) >> 14u);
        w_u16(row + 130u, (fourth * level) >> 14u);
    }
    return level;
}

void sub_8003C240(uint32 sequence, uint32 track, uint32 note, uint32 velocity, uint32 duration)
{
    uint32 bank, index, table, instrument, product, gain, count, layer;
    sint32 level, pan_base;
    FUNCTION_MARKER(0x8003C240, "GTOS.EXE");
    bank = r_u32(sequence + 24u);
    index = r_u8(track + 17u);
    table = r_u32(bank + 36u);
    instrument = r_u32(table + 4u * index);
    gain = r_u16(track + 10u);
    product = gain * (uint32)r_s16(instrument + 2u);
    gain = r_u16(0x8004CEB8u + 2u * velocity);
    level = (sint32)product >> 14u;
    product = gain * (uint32)level;
    level = (sint32)product >> 14u;
    pan_base = r_u8(track + 16u);
    pan_base += r_u8(instrument + 1u);
    count = r_u8(instrument);
    for (layer = 0u; layer < count; ++layer) {
        GTEndSoundParameters parameters;
        uint32 sample, slot, scan, voice = 0u, elapsed, pitch, base;
        sint32 sample_volume, sample_pan, bend, amplitude, pan;
        index = r_u8(instrument + 4u + layer);
        table = r_u32(bank + 28u);
        sample = table + 20u * index;
        if ((sint32)note < r_u8(sample + 12u)) continue;
        if ((sint32)note > r_u8(sample + 13u)) continue;
        slot = r_u8(0x80076734u);
        for (scan = 0u; scan < 25u; ++scan) {
            ++slot;
            if (slot == 25u) slot = 0u;
            voice = 0x80076744u + 28u * slot;
            if (r_s8(voice + 27u) < 0) break;
        }
        if (scan == 25u) continue;
        sample_volume = r_s16(sample + 2u);
        sample_pan = r_u8(sample + 9u);
        bend = r_s16(track + 12u);
        pan = sample_pan + pan_base - 128;
        w_u8(0x80076734u, slot);
        product = (uint32)sample_volume * (uint32)level;
        amplitude = (sint32)product >> 14u;
        if (pan < 0) pan = 0;
        else if (pan >= 128) pan = 127;
        w_u32(voice, sequence);
        w_u32(voice + 4u, track);
        w_u32(voice + 12u, sample);
        w_u32(voice + 8u, instrument);
        elapsed = r_u32(sequence + 20u);
        w_u16(voice + 22u, bend);
        w_u32(voice + 16u, duration + elapsed);
        w_u8(voice + 24u, note);
        w_u8(voice + 25u, velocity);
        w_u16(voice + 20u, r_u16(track + 10u));
        w_u8(voice + 26u, r_u8(track + 16u));
        parameters.field_08 = r_u32(sample + 16u);
        parameters.field_06 = r_u16(sample);
        parameters.priority = r_u8(sample + 8u);
        parameters.field_0c = r_u16(sample + 6u);
        parameters.flags = r_u8(sample + 10u);
        pitch = note << 8u;
        if (bend != 0) {
            gain = r_u8(sample + (bend > 0 ? 15u : 14u));
            product = (uint32)bend * gain;
            pitch += (uint32)((sint32)product >> 5u);
        }
        base = r_u16(sample + 4u);
        parameters.pitch = sub_8003D420(pitch, base);
        sub_8003D3D0(&parameters, amplitude, (uint32)pan);
        sub_8003D4A0(voice + 27u, &parameters);
        count = r_u8(instrument);
    }
}

static uint32 gtos_sound_delta(uint32 *cursor, uint32 byte)
{
    uint32 value = byte;
    if (byte & 128u) {
        value = byte & 127u;
        do {
            byte = r_u8((*cursor)++);
            value = (value << 7u) + (byte & 127u);
        } while (byte & 128u);
    }
    return value;
}

void sub_8003C530(uint32 sequence)
{
    uint32 i;
    FUNCTION_MARKER(0x8003C530, "GTOS.EXE");
    for (i = 0u; i < 16u; ++i) {
        uint32 row = sequence + 40u + 40u * i, cursor = r_u32(row), remaining;
        if (!cursor) continue;
        remaining = r_u32(row + 4u) - r_u32(sequence + 20u);
        w_u32(row + 4u, remaining);
        while ((sint32)remaining <= 0) {
            uint32 command = r_u8(cursor++);
            if (command & 128u) {
                uint32 first = r_u8(cursor + 1u);
                uint32 velocity = r_u8(cursor), duration;
                cursor += 2u;
                duration = gtos_sound_delta(&cursor, first);
                sub_8003C240(sequence, row, command & 127u, velocity,
                    duration + r_u32(sequence + 20u) + remaining);
                remaining = r_u32(row + 4u);
            } else if (command & 64u) {
                uint32 low = r_u8(cursor++);
                remaining = r_u32(row + 4u);
                w_u16(row + 12u, (low | ((command & 63u) << 8u)) - 0x2000u);
            } else if (command & 32u) {
                sint32 depth = (sint8)r_u8(row + 18u) + 1;
                w_u8(row + 36u + (uint32)depth, (command & 31u) + 1u);
                w_u32(row + 20u + 4u * (uint32)depth, cursor);
                remaining = r_u32(row + 4u);
                w_u8(row + 18u, (uint8)depth);
            } else {
                switch (command) {
                case 0: cursor = 0u; goto track_done;
                case 1: {
                    sint32 depth = (sint8)r_u8(row + 18u) + 1;
                    uint32 repeat = r_u8(cursor++);
                    w_u8(row + 36u + (uint32)depth, repeat);
                    w_u32(row + 20u + 4u * (uint32)depth, cursor);
                    remaining = r_u32(row + 4u);
                    w_u8(row + 18u, (uint8)depth);
                    break;
                }
                case 2: {
                    sint32 depth = (sint8)r_u8(row + 18u);
                    uint32 repeat = r_u8(row + 36u + (uint32)depth);
                    if (!repeat) {
                        remaining = r_u32(row + 4u);
                        w_u8(row + 18u, (uint8)(depth - 1));
                    } else {
                        if (repeat != 255u) {
                            w_u8(row + 36u + (uint32)depth, repeat - 1u);
                            depth = (sint8)r_u8(row + 18u);
                            remaining = r_u32(row + 4u);
                        }
                        cursor = r_u32(row + 20u + 4u * (uint32)depth);
                    }
                    break;
                }
                case 3: {
                    uint32 program = r_u8(cursor++);
                    remaining = r_u32(row + 4u);
                    w_u8(row + 17u, program);
                    break;
                }
                case 4: {
                    uint32 index = r_u8(cursor++), volume;
                    remaining = r_u32(row + 4u);
                    volume = r_u16(0x8004CEB8u + 2u * index);
                    w_u16(row + 8u, volume);
                    w_u16(row + 10u, (uint16)((sint32)((uint32)r_u16(sequence + 6u) * volume) >> 14u));
                    break;
                }
                case 5: {
                    uint32 pan = r_u8(cursor++);
                    remaining = r_u32(row + 4u);
                    w_u8(row + 16u, pan);
                    break;
                }
                case 6: {
                    uint32 high = r_u8(cursor), low, middle;
                    low = r_u8(cursor + 2u);
                    middle = r_u8(cursor + 1u);
                    w_u32(sequence + 8u, (high << 16u) | low | (middle << 8u));
                    remaining = r_u32(row + 4u);
                    cursor += 3u;
                    break;
                }
                default: break;
                }
            }
            {
                uint32 first = r_u8(cursor++);
                remaining += gtos_sound_delta(&cursor, first);
            }
            w_u32(row + 4u, remaining);
        }
track_done:
        w_u32(row, cursor);
    }
}

void sub_8003C820(void)
{
    uint32 sequence;
    FUNCTION_MARKER(0x8003C820, "GTOS.EXE");
    if (!r_u32(0x80073734u)) return;
    if (!r_u32(0x80073744u)) return;
    sequence = r_u32(0x8007672Cu);
    while (sequence) {
        uint32 remaining = r_u32(sequence + 12u);
        w_u32(sequence + 20u, 0u);
        if ((sint32)remaining > 0) {
            uint32 period = r_u32(sequence + 8u);
            do {
                remaining -= period;
                w_u32(sequence + 20u, r_u32(sequence + 20u) + 1u);
                w_u32(sequence + 12u, remaining);
            } while ((sint32)remaining > 0);
        }
        w_u32(sequence + 12u, remaining + r_u32(sequence + 16u));
        sub_8003C530(sequence);
        if (r_u16(sequence + 28u)) {
            sint32 change = gtmain_sound_ramp_step(sequence + 28u);
            w_u16(sequence + 4u, (uint16)(r_u16(sequence + 4u) + change));
            sub_8003D21C(sequence);
        }
        sequence = r_u32(sequence);
    }
    if (r_u16(0x80076738u)) {
        sint32 change = gtmain_sound_ramp_step(0x80076738u);
        w_u16(0x80076732u, (uint16)(r_u16(0x80076732u) + change));
        for (sequence = r_u32(0x8007672Cu); sequence; sequence = r_u32(sequence))
            sub_8003D21C(sequence);
    }
    sub_8003C954();
}

uint32 sub_8003D810(uint32 owner)
{
    sint32 index;
    uint32 row, lock;
    FUNCTION_MARKER(0x8003D810, "GTOS.EXE");
    index = r_s8(owner);
    if (index < 0) return (uint32)index;
    row = 0x80076364u + 40u * (uint32)index;
    lock = r_u8(row + 4u);
    w_u8(row + 4u, 1u);
    if (r_u32(row + 20u) == owner) w_u16(row + 6u, 256u);
    w_u8(row + 4u, lock);
    return row;
}

uint32 sub_8003D860(uint32 owner)
{
    sint32 index;
    uint32 row, lock;
    FUNCTION_MARKER(0x8003D860, "GTOS.EXE");
    index = r_s8(owner);
    if (index < 0) return (uint32)index;
    row = 0x80076364u + 40u * (uint32)index;
    lock = r_u8(row + 4u);
    w_u8(row + 4u, 1u);
    if (r_u32(row + 20u) == owner) {
        w_u8(owner, 255u);
        w_u32(row + 20u, 0u);
    }
    w_u8(row + 4u, lock);
    return row;
}

uint32 sub_8003D8C0(uint32 owner, uint16 pitch)
{
    sint32 index;
    uint32 row, lock, flags;
    FUNCTION_MARKER(0x8003D8C0, "GTOS.EXE");
    index = r_s8(owner);
    if (index < 0) return (uint32)index;
    row = 0x80076364u + 40u * (uint32)index;
    lock = r_u8(row + 4u);
    w_u8(row + 4u, 1u);
    if (r_u32(row + 20u) == owner) {
        w_u8(row + 4u, 2u);
        flags = r_u8(row + 5u);
        w_u16(row + 12u, pitch);
        w_u8(row + 5u, flags | 1u);
    }
    w_u8(row + 4u, lock);
    return row;
}

uint32 sub_8003D920(uint32 owner, const GTEndSoundParameters *parameters)
{
    sint32 index;
    uint32 row, lock, binding, volumes, flags;
    FUNCTION_MARKER(0x8003D920, "GTOS.EXE");
    index = r_s8(owner);
    if (index < 0) return (uint32)index;
    row = 0x80076364u + 40u * (uint32)index;
    lock = r_u8(row + 4u);
    w_u8(row + 4u, 1u);
    binding = r_u32(row + 20u);
    volumes = (uint16)parameters->left | ((uint32)(uint16)parameters->right << 16u);
    if (binding == owner) {
        w_u8(row + 4u, 2u);
        flags = r_u8(row + 5u);
        w_u32(row + 8u, volumes);
        w_u8(row + 5u, flags | 2u);
    }
    w_u8(row + 4u, lock);
    return row;
}

void sub_8003C954(void)
{
    uint32 i;
    FUNCTION_MARKER(0x8003C954, "GTOS.EXE");
    for (i = 0u; i < 25u; ++i) {
        uint32 voice = 0x80076744u + 28u * i, owner = voice + 27u;
        uint32 sequence, track, sample, instrument, remaining, product, level;
        sint32 previous_bend, bend;
        if (r_s8(owner) < 0) continue;
        sequence = r_u32(voice);
        if (!sequence) {
            sub_8003D810(owner);
            sub_8003D860(owner);
            continue;
        }
        remaining = r_u32(voice + 16u);
        if ((sint32)remaining > 0) {
            remaining -= r_u32(sequence + 20u);
            w_u32(voice + 16u, remaining);
            if ((sint32)remaining <= 0) sub_8003D810(owner);
        }
        track = r_u32(voice + 4u);
        previous_bend = r_s16(voice + 22u);
        bend = r_s16(track + 12u);
        if (previous_bend != bend) {
            uint32 weight, note, base, pitch;
            sample = r_u32(voice + 12u);
            weight = r_u8(sample + (bend > 0 ? 15u : 14u));
            product = weight * (uint32)bend;
            note = r_u8(voice + 24u);
            base = r_u16(sample + 4u);
            pitch = (note << 8u) + (uint32)((sint32)product >> 5u);
            sub_8003D8C0(owner, (uint16)sub_8003D420(pitch, base));
            track = r_u32(voice + 4u);
            w_u16(voice + 22u, r_s16(track + 12u));
        }
        level = r_u16(track + 10u);
        if (r_u16(voice + 20u) == level) {
            uint32 previous_pan = r_u8(voice + 26u);
            if (previous_pan == r_u8(track + 16u)) continue;
        }
        {
            GTEndSoundParameters parameters;
            uint32 velocity, curve, track_pan;
            sint32 gain, sample_gain, sample_pan, instrument_pan, pan, amplitude;
            instrument = r_u32(voice + 8u);
            velocity = r_u8(voice + 25u);
            gain = r_s16(instrument + 2u);
            product = level * (uint32)gain;
            curve = r_u16(0x8004CEB8u + 2u * velocity);
            sample = r_u32(voice + 12u);
            track_pan = r_u8(track + 16u);
            sample_gain = r_s16(sample + 2u);
            sample_pan = r_u8(sample + 9u);
            instrument_pan = r_u8(instrument + 1u);
            pan = sample_pan + (sint32)track_pan + instrument_pan - 128;
            level = (uint32)((sint32)product >> 14u);
            product = curve * level;
            level = (uint32)((sint32)product >> 14u);
            product = (uint32)sample_gain * level;
            amplitude = (sint32)product >> 14u;
            if (pan < 0) pan = 0;
            else if (pan >= 128) pan = 127;
            sub_8003D3D0(&parameters, amplitude, (uint32)pan);
            sub_8003D920(owner, &parameters);
        }
        track = r_u32(voice + 4u);
        w_u16(voice + 20u, r_u16(track + 10u));
        w_u8(voice + 26u, r_u8(track + 16u));
    }
}

void sub_80010154(void)
{
    FUNCTION_MARKER(0x80010154, "GTOS.EXE");
    sub_8003BF50();
    sub_8003C820();
}

