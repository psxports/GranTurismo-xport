#include "batch.h"

uint32 sub_8003D200(uint32 sequence)
{
    uint32 head;
    FUNCTION_MARKER(0x8003D200, "GTOS.EXE");
    head = r_u32(0x8007672Cu);
    w_u32(sequence, head);
    w_u32(0x8007672Cu, sequence);
    return 0x8007672Cu;
}

uint32 sub_8003D2A8(uint32 sequence)
{
    FUNCTION_MARKER(0x8003D2A8, "GTOS.EXE");
    sub_8003D040(sequence);
    sub_8003D21C(sequence);
    return sub_8003D200(sequence);
}

sint32 sub_8003D650(uint32 ramp, sint32 current, sint32 target, sint32 milliseconds)
{
    uint32 difference, magnitude, rate;
    sint32 steps, quotient, remainder, direction;
    FUNCTION_MARKER(0x8003D650, "GTOS.EXE");
    difference = (uint32)target - (uint32)current;
    if (!difference) {
        w_u16(ramp, 0u);
        return 0;
    }
    magnitude = (sint32)difference < 0 ? 0u - difference : difference;
    rate = r_u16(0x80076730u);
    steps = (sint32)(rate * (uint32)milliseconds) / 1000;
    if (!steps) steps = 1;
    if (steps == -1 && magnitude == 0x80000000u) gt_draft_exception(6u);
    quotient = (sint32)magnitude / steps;
    remainder = (sint32)magnitude % steps;
    direction = remainder != 0;
    if ((sint32)difference < 0) {
        quotient = (sint32)(0u - (uint32)quotient);
        direction = -direction;
    }
    w_u16(ramp + 2u, quotient);
    w_u16(ramp + 4u, direction);
    w_u16(ramp + 6u, remainder);
    w_u16(ramp + 8u, steps);
    w_u16(ramp + 10u, steps >> 1u);
    w_u16(ramp, steps);
    return direction;
}

sint32 sub_8003D788(uint32 sequence, uint16 target, sint32 milliseconds)
{
    uint32 current;
    FUNCTION_MARKER(0x8003D788, "GTOS.EXE");
    w_u16(sequence + 28u, 0u);
    current = r_u16(sequence + 4u);
    return sub_8003D650(sequence + 28u, current, target, milliseconds);
}

sint32 sub_8003D7C4(uint16 target, sint32 milliseconds)
{
    uint32 current;
    FUNCTION_MARKER(0x8003D7C4, "GTOS.EXE");
    current = r_u16(0x80076732u);
    w_u16(0x80076738u, 0u);
    return sub_8003D650(0x80076738u, current, target, milliseconds);
}
