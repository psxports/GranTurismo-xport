#include "batch.h"

uint32 sub_8003B9D8(uint32 mode)
{
    uint32 result = mode < 2u ? mode : 0u;
    FUNCTION_MARKER(0x8003B9D8, "GTOS.EXE");
    w_u32(0x80074184u, mode);
    w_u32(0x80074130u, result);
    return result;
}

uint32 sub_8003CB90(uint16 volume)
{
    uint32 sequence, result = 0x8007672Cu;
    FUNCTION_MARKER(0x8003CB90, "GTOS.EXE");
    sequence = r_u32(0x8007672Cu);
    w_u16(0x80076732u, volume);
    while (sequence) {
        result = sub_8003D21C(sequence);
        sequence = r_u32(sequence);
    }
    return result;
}

uint32 sub_8003CC5C(uint32 frequency)
{
    sint32 scaled = (sint32)(frequency << 8u);
    FUNCTION_MARKER(0x8003CC5C, "GTOS.EXE");
    w_u16(0x80076360u, frequency);
    w_u16(0x80076362u, scaled / 60);
    return 0x8007635Cu;
}

void sub_8003CD30(uint16 frequency)
{
    FUNCTION_MARKER(0x8003CD30, "GTOS.EXE");
    w_u16(0x80076730u, frequency);
}

void sub_8003CBE0(void)
{
    FUNCTION_MARKER(0x8003CBE0, "GTOS.EXE");
    if (r_u32(0x80073734u)) return;
    gt_native_spu_init();
    w_u16(0x1F801D80u, 0x3FFFu);
    w_u16(0x1F801D82u, 0x3FFFu);
    sub_8003B9D8(0u);
    sub_8007BD58(0x8007635Cu, 0u, 968u);
    w_u8(0x8007635Cu, 23u);
    sub_8003CC5C(60u);
    w_u32(0x80073734u, 1u);
}

void sub_8003CC90(void)
{
    uint32 group;
    FUNCTION_MARKER(0x8003CC90, "GTOS.EXE");
    if (r_u32(0x80073744u)) return;
    sub_8007BD58(0x8007672Cu, 0u, 724u);
    w_u32(0x8007672Cu, 0u);
    w_u16(0x80076732u, 0x3FFFu);
    w_u8(0x80076734u, 0u);
    w_u8(0x8007675Fu, 255u);
    for (group = 0u; group < 6u; ++group) {
        uint32 row = 0x80076760u + 112u * group;
        w_u8(row + 55u, 255u);
        w_u8(row + 83u, 255u);
        w_u8(row + 111u, 255u);
        w_u8(row + 27u, 255u);
    }
    sub_8003CD30(60u);
    w_u32(0x80073744u, 1u);
}

uint32 sub_8003CD40(uint8 mode, uint32 delay, uint32 feedback)
{
    uint32 record = 0x80073768u + 64u * mode;
    uint32 address = 0x80073754u + 2u * mode;
    uint32 control, group;
    FUNCTION_MARKER(0x8003CD40, "GTOS.EXE");
    if (mode == 7u || mode == 8u) {
        uint32 scaled = (delay << 13u) / 127u;
        uint32 half = (uint32)((sint32)scaled >> 1u);
        uint32 first = r_u16(record), second, third, fourth, fifth, sixth;
        second = r_u16(record + 2u);
        third = r_u16(record + 26u);
        fourth = r_u16(record + 34u);
        fifth = r_u16(record + 56u);
        sixth = r_u16(record + 58u);
        w_u16(record + 20u, scaled - first);
        w_u16(record + 22u, half - second);
        w_u16(record + 24u, third + half);
        w_u16(record + 32u, fourth + half);
        w_u16(record + 52u, fifth + half);
        w_u16(record + 54u, sixth + half);
    }
    if (mode == 7u) {
        sint32 scaled = (sint32)(((feedback << 7u) + feedback) << 8u);
        w_u16(record + 14u, scaled / 127);
    }
    control = r_u16(0x1F801DAAu);
    w_u16(0x1F801D84u, 0u);
    w_u16(0x1F801D86u, 0u);
    w_u16(0x1F801DAAu, control & 0xFF7Fu);
    w_u16(0x1F801DA2u, r_u16(address));
    for (group = 0u; group < 4u; ++group) {
        uint32 source = record + 16u * group;
        uint32 target = 0x1F801DC0u + 16u * group;
        uint32 first = r_u32(source), second, third, fourth;
        second = r_u32(source + 4u);
        third = r_u32(source + 8u);
        fourth = r_u32(source + 12u);
        w_u16(target, first);
        w_u16(target + 2u, first >> 16u);
        w_u16(target + 6u, second >> 16u);
        w_u16(target + 10u, third >> 16u);
        w_u16(target + 14u, fourth >> 16u);
        w_u16(target + 4u, second);
        w_u16(target + 8u, third);
        w_u16(target + 12u, fourth);
    }
    control = r_u16(0x1F801DAAu);
    w_u16(0x1F801DAAu, control | 0x80u);
    w_u8(0x8007635Du, 1u);
    return (0x10000u - r_u16(address)) << 3u;
}

uint32 sub_8003D9AC(void)
{
    uint32 enabled, voice, result;
    FUNCTION_MARKER(0x8003D9AC, "GTOS.EXE");
    enabled = r_u32(0x80073734u);
    w_u32(0x80073734u, 0u);
    for (voice = 0u; voice < 24u; ++voice) {
        uint32 row = 0x80076364u + 40u * voice;
        uint32 owner = r_u32(row + 20u);
        w_u8(row + 5u, 2u);
        w_u32(row + 8u, 0u);
        w_u8(row + 7u, 1u);
        w_u8(row + 6u, 0u);
        w_u8(row + 4u, 0u);
        w_u8(row, 0u);
        if (owner) {
            w_u8(owner, 255u);
            w_u32(row + 20u, 0u);
        }
    }
    result = sub_8003BF7C();
    w_u32(0x80073734u, enabled);
    return result;
}

void sub_8003CF40(void)
{
    FUNCTION_MARKER(0x8003CF40, "GTOS.EXE");
    if (!r_u32(0x80073734u)) return;
    w_u32(0x80073734u, 0u);
    sub_8003D9AC();
    if (r_u8(0x8007635Du)) {
        sub_8003CD40(0u, 0u, 0u);
        gtend_sound_reverb_enable(0u);
    }
    gtos_spu_shutdown();
}
