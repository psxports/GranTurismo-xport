#include "batch.h"

/* original SCUS_941.94:80010A44, full MIPS and pseudocode */
uint32 sub_80010A44(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x80010A44, "SCUS_941.94");
    w_u8(0x80036378, 30);
    w_u8(0x80036379, 10);
    sub_800111C4_scus(0x800A3570, 0x800A35F0, 32);
    sub_800111EC(0x80038190, 0x80040190, 0x8000);
    sub_80010A38();
    sub_8001120C(6);
    frame = scus_local_stack_push(40, 0x80010A44);
    sub_8007BD58(frame.address, 0, 40);
    w_u32(frame.address + 16, 0x800108D8);
    w_u32(frame.address + 8, 0x8001095C);
    w_u32(frame.address + 12, 0x800109D4);
    w_u32(frame.address + 28, 0x80010A18);
    sub_80011424(1);
    sub_80011434(0, 0, 0, 0);
    w_u32(0x80037D38, 0);
    w_u32(0x80037D3C, 32);
    sub_80011480(0x80037D30);
    sub_80010590(0x01FF0280, 0x280, 0x800353CC);
    sub_80010590(0x01FF0340, 0x340, 0x8001EAF8);
    w_u32(0x8001EAEC, 0);
    w_u32(0x8001EAE8, 0);
    result = sub_800115A0(frame.address);
    scus_local_stack_pop(frame);
    return result;
}

/* original SCUS_941.94:80010C84, full MIPS and pseudocode */
void sub_80010C84(uint32 name, uint32 destination, uint32 sector_offset, uint32 requested_bytes)
{
    FUNCTION_MARKER(0x80010C84, "SCUS_941.94");
    w_u16(0x800A3680, 0);
    w_u32(0x800A3670, name);
    w_u32(0x800A3674, destination);
    w_u32(0x800A3678, sector_offset);
    w_u32(0x800A367C, requested_bytes);
}
