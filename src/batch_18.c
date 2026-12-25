#include "batch.h"

uint32 sub_8001409C(uint32 index)
{
    FUNCTION_MARKER(0x8001409C, "GTOS.EXE");
    return sub_80011010(index, 0x4000, 64, 0);
}

void sub_80017B70(uint32 state)
{
    FUNCTION_MARKER(0x80017B70, "GTOS.EXE");
    w_u32(0x800762A0, state);
}

uint32 sub_80017BF4(void)
{
    FUNCTION_MARKER(0x80017BF4, "GTOS.EXE");
    w_u8(0x800762A6, 0);
    return sub_8002BA84(1);
}

uint32 sub_80017B94(uint32 selection)
{
    uint32 resource;
    FUNCTION_MARKER(0x80017B94, "GTOS.EXE");
    if (r_s8(0x800762A6)) sub_80017BF4();
    w_u8(0x800762A6, 1);
    resource = sub_8002C0DC(selection);
    return sub_8002C10C(resource, 1);
}

uint32 sub_80017C1C(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80017C1C, "GTOS.EXE");
    if (r_s8(0x800762A6) != 1) return 1;
    result = sub_8002C1D0();
    if (result) return result;
    return sub_8002C1F0();
}

void sub_8002A704(uint32 mode)
{
    FUNCTION_MARKER(0x8002A704, "GTOS.EXE");
    w_u32(0x8007A140, mode);
    SetDispMask(mode != 0);
}

uint32 sub_8002AF44(uint32 instrument, uint32 alternate)
{
    FUNCTION_MARKER(0x8002AF44, "GTOS.EXE");
    if (alternate) {
        sub_80029920(instrument, 0x4000, 0, 0);
        return sub_80029920(instrument + 20, 0x4000, 127, 0);
    }
    return sub_80029920(instrument, 0x4000, 64, 0);
}

sint32 sub_8003040C(void)
{
    FUNCTION_MARKER(0x8003040C, "GTOS.EXE");
    return r_s16(0x801B16CE);
}

uint32 sub_8003041C(uint32 index)
{
    uint32 table;
    FUNCTION_MARKER(0x8003041C, "GTOS.EXE");
    table = r_u32(0x801B16E4);
    return table + index * 6 + 32;
}

sint32 sub_8002BAC0(uint32 name)
{
    sint32 count, index;
    FUNCTION_MARKER(0x8002BAC0, "GTOS.EXE");
    count = sub_8003040C();
    if (count <= 0) return -1;
    for (index = 0; index < count; ++index) {
        uint32 entry = sub_8003041C(index);
        if (!gtmain_string_compare(name, entry)) return index;
    }
    return -1;
}

uint32 sub_8003D3D0(GTEndSoundParameters *parameters, sint32 amplitude, uint32 pan)
{
    uint32 offset, product;
    FUNCTION_MARKER(0x8003D3D0, "GTOS.EXE");
    offset = pan << 1;
    product = r_u16(0x8004D0B6 - offset) * (uint32)amplitude;
    parameters->left = (sint32)product >> 14;
    product = r_u16(0x8004CFB8 + offset) * (uint32)amplitude;
    parameters->right = (sint32)product >> 14;
    return offset;
}

uint32 sub_8003D420(uint32 pitch, uint32 base)
{
    uint32 remainder, value, shift;
    sint32 octave = -2;
    FUNCTION_MARKER(0x8003D420, "GTOS.EXE");
    remainder = pitch - base;
    if ((sint32)remainder < 0) {
        do {
            remainder += 3072;
            --octave;
        } while ((sint32)remainder < 0);
    } else {
        while (remainder >= 3072) {
            remainder -= 3072;
            ++octave;
        }
    }
    value = r_u16(0x8004CBB8 + (remainder >> 3) * 2);
    if (octave > 0) {
        shift = (uint32)octave & 31;
        return (value << shift) & 65535;
    }
    shift = (uint32)(-octave) & 31;
    return (value >> shift) & 65535;
}

uint32 sub_80029920(uint32 instrument, sint32 gain, uint32 pan, sint32 priority)
{
    GTEndSoundParameters parameters;
    uint32 master, product, pitch;
    sint32 amplitude;
    FUNCTION_MARKER(0x80029920, "GTOS.EXE");
    master = r_u32(0x8004F69C);
    if (!master) return 0;
    product = (uint32)gain * master;
    amplitude = (sint32)product / 16384;
    product = (uint32)amplitude * (uint32)r_s16(instrument + 2);
    amplitude = (sint32)product / 16384;
    sub_8003D3D0(&parameters, amplitude, pan);
    pitch = r_u8(instrument + 12) << 8;
    parameters.pitch = sub_8003D420(pitch, r_u16(instrument + 4));
    parameters.field_0c = r_u16(instrument + 6);
    parameters.field_08 = r_u32(instrument + 16);
    parameters.field_06 = r_u16(instrument);
    if (priority < 0) parameters.priority = r_u8(instrument + 8);
    else parameters.priority = priority;
    parameters.flags = r_u8(instrument + 10);
    return sub_8003D4A0(0, &parameters);
}
