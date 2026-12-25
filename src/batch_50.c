#include "batch.h"

uint32 sub_8002E86C(uint32 destination, uint32 source, uint32 descriptors, uint32 archive)
{
    uint32 condition, word, output, input, kind, size, value, factor;
    uint32 offset, section, stride, nested, category;
    sint32 selection;
    FUNCTION_MARKER(0x8002E86C, "GTOS.EXE");
    condition = r_u32(descriptors);
    while (condition) {
        word = r_u32(descriptors);
        output = destination + (word & 0x3FF);
        input = source + ((word >> 10) & 0x3FF);
        kind = (word >> 20) & 15;
        if ((word >> 24) == 1) {
            size = 0;
            switch (kind) {
            case 0:
                value = r_u8(input);
                w_u8(output, value);
                size = 1;
                break;
            case 1:
                value = r_u16(input);
                w_u16(output, value);
                size = 2;
                break;
            case 2:
                value = r_u32(input);
                w_u32(output, value);
                size = 4;
                break;
            case 3: size = 6; break;
            case 5: size = 12; break;
            case 6: size = 13; break;
            case 7: size = 17; break;
            case 8: size = 19; break;
            case 9:
            case 10:
                category = kind == 9 ? 36 : 37;
                offset = r_u32(archive + category * 12 + 16);
                selection = r_s16(input);
                section = archive + offset;
                stride = r_u32(section + 20);
                nested = section + ((uint32)selection - 1) * stride + 24;
                sub_8002E86C(destination, nested, kind == 9 ? 0x8005247C : 0x800524D0, archive);
                break;
            default:
                break;
            }
            if (size >= 5) gtend_memory_copy(output, input, size);
        } else {
            factor = r_u8(input);
            if (kind) {
                value = r_u16(output);
                w_u16(output, value * factor / 100);
            } else {
                value = r_u8(output);
                w_u8(output, value * factor / 100);
            }
        }
        descriptors += 4;
        condition = r_u32(descriptors);
    }
    return condition;
}

uint32 sub_8002EA88(uint32 destination, uint32 settings, uint32 archive)
{
    uint32 descriptors, cursor, type, selection, section, stride, record;
    uint32 result, index, increment, first, second, mapping;
    sint32 kind, category, next_type;
    FUNCTION_MARKER(0x8002EA88, "GTOS.EXE");
    descriptors = 0x8005254C;
    cursor = settings;
    type = r_u16(descriptors);
    result = type;
    if (!type) return result;
    for (;;) {
        selection = r_u16(cursor);
        result = type << 16;
        if (selection) {
            kind = (sint16)type;
            if (kind == 2) selection &= 0xFFF;
            category = r_s16(descriptors + 2);
            section = archive + r_u32(archive + (uint32)category * 12 + 16);
            stride = r_u32(section + 20);
            record = section + (selection - 1) * stride + 24;
            result = (uint32)kind << 2;
            if ((uint32)kind < 13) {
                result = r_u32(0x8004CA88 + (uint32)kind * 4);
                switch (kind) {
                case 0:
                    return result;
                case 2:
                    result = sub_8002E84C(destination, record);
                    break;
                case 3:
                case 7:
                    increment = r_u8(record + 18);
                    for (index = 0; index < 16; ++index) {
                        first = r_u8(destination + 52 + index);
                        w_u8(destination + 52 + index, first + increment);
                    }
                    first = r_u8(destination + 50);
                    second = r_u8(destination + 49);
                    w_u8(destination + 50, first + increment);
                    w_u8(destination + 49, second + increment);
                    goto apply_mapping;
                case 4:
                    w_u8(destination + 46, r_u8(settings + 64));
                    result = r_u8(settings + 77);
                    w_u8(destination + 47, result);
                    break;
                case 5:
                    gtend_memory_copy(destination + 26, settings + 46, 16);
                    goto apply_mapping;
                case 6:
                    w_u16(destination + 384, r_u16(record + 20));
                    goto apply_mapping;
                case 8:
                    w_u8(destination + 136, r_u8(settings + 65));
                    w_u8(destination + 137, r_u8(settings + 78));
                    goto apply_mapping;
                case 9:
                    result = r_u8(settings + 66);
                    w_u8(destination + 111, result);
                    break;
                case 10:
                    result = r_u8(settings + 79);
                    w_u8(destination + 123, result);
                    break;
                case 11:
                    w_u8(destination + 278, r_u8(settings + 68));
                    w_u8(destination + 108, r_u8(settings + 67));
                    w_u8(destination + 110, r_u8(settings + 69));
                    w_u8(destination + 115, r_u8(settings + 70));
                    w_u8(destination + 119, r_u8(settings + 71));
                    w_u8(destination + 117, r_u8(settings + 72));
                    w_u8(destination + 121, r_u8(settings + 73));
                    w_u8(destination + 279, r_u8(settings + 81));
                    w_u8(destination + 109, r_u8(settings + 80));
                    w_u8(destination + 122, r_u8(settings + 82));
                    w_u8(destination + 127, r_u8(settings + 83));
                    w_u8(destination + 131, r_u8(settings + 84));
                    w_u8(destination + 129, r_u8(settings + 85));
                    w_u8(destination + 133, r_u8(settings + 86));
                    goto apply_mapping;
                case 12:
                    w_u8(destination + 45, r_u8(settings + 63));
                    sub_8002E86C(destination, record, 0x800524EC, archive);
                    goto apply_mapping;
                case 1:
apply_mapping:
                    mapping = r_u32(descriptors + 4);
                    result = sub_8002E86C(destination, record, mapping, archive);
                    break;
                }
            }
        }
        descriptors += 8;
        next_type = r_s16(descriptors);
        type = r_u16(descriptors);
        cursor += 2;
        if (!next_type) return result;
    }
}
