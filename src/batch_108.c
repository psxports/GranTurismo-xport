#include "batch.h"

uint32 sub_80010154_scus(uint32 destination, uint32 values)
{
    uint32 index, record, name, value;
    FUNCTION_MARKER(0x80010154, "SCUS_941.94");
    for (index = 0; index < 2; ++index) {
        record = destination + 28 * index;
        name = r_u32(0x8001EA04 + 4 * index);
        gtmain_string_copy(record, name);
        value = r_u32(values + 4 * index);
        w_u32(record + 12, value);
    }
    return 0;
}

uint32 sub_800101EC(uint32 destination)
{
    uint32 group, index;
    FUNCTION_MARKER(0x800101EC, "SCUS_941.94");
    for (group = 0; group < 3; ++group)
        for (index = 0; index < 8; ++index)
            sub_80010154_scus(destination + 1792 * group + 24 + 224 * index,
                0x8001EA0C + 64 * group + 8 * index);
    return 0;
}

uint32 sub_80010298(void)
{
    FUNCTION_MARKER(0x80010298, "SCUS_941.94");
    sub_800101EC(0x8004AD24);
    sub_80010B70(0x8004EE50, 10);
    return sub_80010B70(0x8004EE60, 10);
}

uint32 sub_80010428(void)
{
    FUNCTION_MARKER(0x80010428, "SCUS_941.94");
    sub_80013034(0x80037CE0);
    w_u32(0x8001EACC, 0xFFFFFFFF);
    return 0xFFFFFFFF;
}

sint32 sub_8001045C(void)
{
    uint32 ports, index, packet, kind;
    FUNCTION_MARKER(0x8001045C, "SCUS_941.94");
    ports = r_u32(0x800A4160);
    for (index = 0; index < 8; ++index) {
        if (ports & (1u << index)) {
            packet = sub_80013094(index);
            kind = r_u8(packet + 1) & 0xF0;
            if (kind == 0x20 || kind == 0x40) return index;
        }
    }
    return -1;
}

uint32 sub_80010500(void)
{
    sint32 port;
    uint32 packet;
    FUNCTION_MARKER(0x80010500, "SCUS_941.94");
    port = sub_8001045C();
    if ((uint32)port != r_u32(0x8001EACC)) sub_80013034(0x80037CE0);
    w_u32(0x8001EACC, port);
    if (port == -1) return 0;
    packet = sub_80013094(port);
    sub_800130D4(0x80037CE0, packet);
    return 0x80037CE0;
}

uint32 sub_80010B70(uint32 destination, sint32 count)
{
    FUNCTION_MARKER(0x80010B70, "SCUS_941.94");
    w_u8(destination, 0);
    w_u8(destination + 1, count);
    return sub_800117D8(destination + 2, count);
}
