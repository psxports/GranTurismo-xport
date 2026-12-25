#include "batch.h"
#include "game_local_stack.h"

uint32 sub_800123D4(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 name, directory, bytes, index, result;
    FUNCTION_MARKER(0x800123D4, "GTOS.EXE");
    frame = gtos_local_stack_push(0x38, 0x800123D4);
    sub_8002AE2C(128);
    name = sub_80041010(0x8004B598);
    directory = sub_8002B720(name, frame.address + 0x18, 0x80188F7C, 0x1000);
    bytes = r_u32(directory + 0x120);
    name = sub_80041010(0x8004B598);
    sub_8002B85C(name, directory, r_u32(frame.address + 0x18), 22,
        0x8008CF7C, (bytes + 3) & ~3u);
    sub_8002B9BC(0x8008CF7C, 0x00FF0300, 0xFFFFFFFF, 0x300, 0xFFFFFFFF, 1);
    index = r_u8(0x8007ABDD) * 2 + 11;
    bytes = r_u32(directory + index * 12 + 24);
    name = sub_80041010(0x8004B598);
    result = sub_8002B85C(name, directory, r_u32(frame.address + 0x18), index,
        0x80076ED0, (bytes + 3) & ~3u);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_80013170(uint32 replay)
{
    uint32 name, resource, result, language;
    sint32 count, index, palette;
    FUNCTION_MARKER(0x80013170, "GTOS.EXE");
    sub_8002AE2C(128);
    name = sub_80041010(0x8004B81C);
    resource = sub_80029DD4(name, 0x8009E77C, 0, 0);
    sub_8002BB30(resource, replay ? 5 : 4, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x00FF0300, 0xFFFFFFFF, 0x300, 0xFFFFFFFF, 1);
    sub_8002BB30(resource, 0, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x01F00240, 0xFFFFFFFF, 0x01000240, 0xFFFFFFFF, 1);
    sub_8002BB30(resource, 1, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x01F00380, 0xFFFFFFFF, 0x01000340, 0xFFFFFFFF, 1);
    sub_8002BB30(resource, 3, 0x80146F7C);
    sub_8002BC3C(0x80146F7C, 21);
    count = r_s16(0x80146F8A);
    palette = 256;
    for (index = 0; index < count; ++index) {
        sub_8002BCA0(0x80146F7C, (palette << 6) | 0x18, index);
        palette += 4;
    }
    sub_8002BB30(resource, 2, 0x8013AF7C);
    sub_8001C320(0x8013AF7C, 21);
    language = (r_u8(0x8007ABDD) + 1) * 2;
    sub_8002BB30(resource, language + 8, 0x80078890);
    result = sub_8002BB30(resource, language + 9, 0x80076ED0);
    if (replay) result = sub_80029DD4(0x8004B82C, 0x8009E77C, 0, 0);
    return result;
}
