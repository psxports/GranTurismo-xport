#include "batch.h"
#include "game_local_stack.h"
#include <stdio.h>

uint32 sub_80028978(uint32 descriptors, uint32 entries, sint32 count,
    uint32 category, uint32 context)
{
    uint32 car, flags, address, inventory, record, offset, found = 0, result = 0;
    sint32 index, available, kind, slot;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80028978, "GTOS.EXE");
    frame = gtos_local_stack_push(0x118, 0x80028978);
    car = r_u16(context) & 0xFFF;
    for (index = 0; index < count; ++index) {
        address = descriptors + (uint32)index * 8;
        flags = r_u8(address);
        w_u8(address, flags | 0x40);
        address = entries + (uint32)index * 8;
        w_u16(address, 0);
        w_u32(address + 4, 0x8004E8F8);
    }
    flags = r_u8(descriptors);
    w_u8(descriptors, flags & 0x3F);
    context = r_u32(0x80079EE4);
    if (r_u8(context + 95)) {
        printf((const char *)psx_addr(0x8004C7EC, 27));
        flags = r_u8(descriptors);
        w_u8(descriptors, flags | 0x40);
    }
    inventory = sub_8002F0E0(r_u32(0x80079EE8), category);
    w_u32(frame.address + 0x110, inventory);
    available = gtmain_menu_default_callback();
    for (index = 1; index <= available; ++index) {
        found = sub_8002F00C(car, category, index, 0x8008CF7C);
        if (found)
            break;
    }
    if (!found) {
        printf((const char *)psx_addr(0x8004C808, 23));
        flags = r_u8(descriptors);
        result = flags | 0x40;
        w_u8(descriptors, result);
    }
    for (index = 1; index <= available; ++index) {
        offset = (uint32)index - 1;
        inventory = r_u32(frame.address + 0x110);
        flags = r_u8(inventory + (offset >> 3));
        if (flags & (1u << (offset & 7))) {
            kind = sub_8002F06C(category, index, 0x8008CF7C);
            context = r_u32(0x80079EE4);
            car = r_u16(context) & 0xFFF;
            slot = (uint32)kind + 1;
            if (sub_8002F00C(car, category, index, 0x8008CF7C)) {
                printf((const char *)psx_addr(0x8004C820, 42), index, kind,
                    (const char *)psx_addr(0x8004C84C, 5));
                if (slot < count && slot > 0) {
                    if (category == 34)
                        slot = r_s8(0x8004F28C + (uint32)slot);
                    record = entries + ((uint32)slot << 3);
                    address = descriptors + ((uint32)slot << 3);
                    w_u16(record, index);
                    flags = r_u8(address);
                    w_u8(address, flags & 0x3F);
                }
            } else {
                printf((const char *)psx_addr(0x8004C854, 42), index, kind,
                    (const char *)psx_addr(frame.address + 0x10, 256));
            }
        }
        result = 1;
    }
    gt_local_stack_pop(frame);
    return result;
}
