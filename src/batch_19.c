#include "batch.h"

sint32 sub_8003DA40(uint32 priority)
{
    uint32 voice, node, attempt, candidate = 0, selected = 0;
    FUNCTION_MARKER(0x8003DA40, "GTOS.EXE");
    voice = r_s8(0x8007635C);
    node = 0x80076364 + voice * 40;
    for (attempt = 0; attempt < 24; ++attempt) {
        uint32 reserved, state;
        node += 40;
        if (voice == 23) {
            node = 0x80076364;
            voice = 0xFFFFFFFF;
        }
        reserved = r_u8(node + 4);
        state = r_u8(node);
        ++voice;
        if (!reserved && !state) {
            w_u8(node + 4, 1);
            if (!r_u8(node)) {
                w_u8(node + 3, priority);
                w_u8(0x8007635C, voice);
                return voice;
            }
            w_u8(node + 4, 0);
        }
    }
    for (attempt = 0; attempt < 24; ++attempt) {
        uint32 reserved;
        node += 40;
        if (voice == 23) {
            node = 0x80076364;
            voice = 0xFFFFFFFF;
        }
        reserved = r_u8(node + 4);
        ++voice;
        if (!reserved) {
            uint32 state;
            w_u8(node + 4, 1);
            state = r_u32(node);
            if (!(state & 0xFF)) {
                w_u8(node + 3, priority);
                w_u8(0x8007635C, voice);
                return voice;
            }
            if ((state & 0xFF) == 1 && (state >> 24) >= priority) {
                /* all comparison branches select the current candidate */
                (void)r_u32(node + 24);
                if (!((state >> 16) & 0xFF)) (void)r_u8(node + 6);
                if (candidate) w_u8(candidate + 4, 0);
                selected = voice;
                candidate = node;
            } else {
                w_u8(node + 4, 0);
            }
        }
    }
    if (!candidate) return -1;
    {
        uint32 handle = r_u32(candidate + 20);
        if (handle) {
            w_u32(candidate + 20, 0);
            w_u8(handle, 0xFF);
        }
    }
    w_u32(candidate + 4, 0x01000001);
    w_u8(0x8007635C, selected);
    return selected;
}

void sub_8003DBA0(uint32 voice, const GTEndSoundParameters *parameters)
{
    uint32 node, duration, rate, volumes, pitch, data;
    uint8 flags;
    FUNCTION_MARKER(0x8003DBA0, "GTOS.EXE");
    node = 0x80076364 + voice * 40;
    w_u8(node + 4, 2);
    duration = parameters->field_0c;
    rate = r_u16(0x80076362);
    w_u8(node + 1, 0);
    duration *= rate;
    w_u32(node + 24, 0);
    w_u32(node + 32, 0);
    volumes = (uint16)parameters->left | ((uint32)(uint16)parameters->right << 16);
    pitch = parameters->pitch | ((uint32)parameters->field_06 << 16);
    data = parameters->field_08;
    flags = parameters->flags;
    w_u32(node + 8, volumes);
    w_u32(node + 12, pitch);
    w_u32(node + 16, data);
    w_u32(node + 28, duration);
    w_u8(node + 36, flags & 1);
    w_u8(0x8007635E, 1);
    w_u32(node + 4, 0x10700);
}

uint32 sub_8003D4A0(uint32 handle, const GTEndSoundParameters *parameters)
{
    sint32 voice;
    uint32 record;
    FUNCTION_MARKER(0x8003D4A0, "GTOS.EXE");
    voice = sub_8003DA40(parameters->priority);
    if (handle) w_u8(handle, voice);
    if (voice < 0) return voice;
    record = 0x8007635C + (uint32)voice * 40;
    w_u8(record + 8, 1);
    w_u32(record + 28, handle);
    sub_8003DBA0(voice, parameters);
    return record;
}
