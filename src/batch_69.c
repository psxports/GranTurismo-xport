#include "batch.h"

uint32 sub_800186E8(void)
{
    FUNCTION_MARKER(0x800186E8, "GTOS.EXE");
    if (r_s8(0x8004E2D0) == 1) return 0;
    w_u8(0x800762D0, 0);
    w_u8(0x800762D1, 0);
    w_u8(0x800762C8, 0);
    w_u8(0x8004E2D0, 1);
    return 1;
}

uint32 sub_8001872C(sint32 category, uint32 player)
{
    uint32 index, cursor, pair, row, archive, entry;
    FUNCTION_MARKER(0x8001872C, "GTOS.EXE");
    index = r_s8(0x8004E2FC + (uint32)category);
    cursor = r_u32(player ? 0x800786E0 : 0x800786E4);
    for (pair = 0; pair < 4; ++pair) {
        row = 0x800787F0 + player * 80 + pair * 20;
        w_u32(row, cursor);
        archive = r_u32(0x800762A8);
        entry = archive + index * 12;
        w_u32(row + 4, r_u32(entry + 24));
        cursor = (cursor + r_u32(entry + 20) + 3) & ~3u;
        entry = archive + (index + 1) * 12;
        w_u32(row + 8, cursor);
        w_u32(row + 12, r_u32(entry + 24));
        cursor = (cursor + r_u32(entry + 20) + 3) & ~3u;
        index += 2;
        w_u8(row + 16, 0);
    }
    w_u8(0x800762D2 + player, 0);
    w_u8(0x800762D6 + player, 0);
    return 0;
}

uint32 sub_800189F8(void)
{
    uint32 result;
    FUNCTION_MARKER(0x800189F8, "GTOS.EXE");
    result = sub_8002C94C();
    w_u8(0x8004E2D0, 0);
    return result;
}

uint32 sub_80018DBC(uint32 entries, uint32 progress, uint32 index, uint32 style)
{
    uint32 record;
    FUNCTION_MARKER(0x80018DBC, "GTOS.EXE");
    record = entries + index * 12;
    w_u32(record + 4, 0x8004E4E4 + style * 16);
    w_u8(progress + index * 4, 0);
    return record;
}

uint32 sub_80018DF0(uint32 destination, uint32 category)
{
    uint32 source, index;
    FUNCTION_MARKER(0x80018DF0, "GTOS.EXE");
    source = 0x8004DF30 + category * 40;
    for (index = 0; index < 4; ++index) {
        w_u8(destination, 0);
        w_u8(destination + 1, r_u8(source - 2));
        w_u8(destination + 2, r_u8(source - 1));
        w_u8(destination + 3, r_u8(source));
        source += 10;
        destination += 4;
    }
    return 0;
}

sint32 sub_80019720(sint32 count, sint32 index, uint32 forward)
{
    FUNCTION_MARKER(0x80019720, "GTOS.EXE");
    if (forward) {
        if (index >= count) return (sint32)((uint32)count - 1);
        return index;
    }
    index = (sint32)((uint32)count - ((uint32)index + 1));
    return index < 0 ? 0 : index;
}

uint32 sub_800198CC(uint32 player)
{
    uint32 result;
    sint32 owner;
    FUNCTION_MARKER(0x800198CC, "GTOS.EXE");
    owner = r_s8(0x8004E330);
    result = player + 1;
    if ((uint32)owner == result) {
        result = sub_800189F8();
        w_u8(0x8004E330, 0);
    }
    w_u8(0x800762E2 + player, 0);
    return result;
}

uint32 sub_8001994C(uint32 index)
{
    uint32 value;
    FUNCTION_MARKER(0x8001994C, "GTOS.EXE");
    value = r_u8(0x8004E334 + index);
    w_u8(0x8004E38C, value);
    w_u8(0x8004E3A8, value);
    w_u8(0x8004E3C4, value);
    return value;
}
