#include "batch.h"
#include <string.h>

uint32 sub_800105A8(void)
{
    FUNCTION_MARKER(0x800105A8, "GTOS.EXE");
    return sub_8003AB7C(0x800756E0);
}

uint32 sub_800105D0(void)
{
    uint32 packet;
    FUNCTION_MARKER(0x800105D0, "GTOS.EXE");
    packet = sub_8003ABDC(0);
    sub_8003AC1C(0x800756E0, packet);
    return 0x800756E0;
}

uint32 sub_800108A4(void)
{
    uint32 pixels[720];
    PSX_RECT rectangle;
    sint32 row;
    FUNCTION_MARKER(0x800108A4, "GTOS.EXE");
    memset(pixels, 0, sizeof(pixels));
    DrawSync(0);
    for (row = 0; row < 480; ++row) {
        rectangle.x = 0;
        rectangle.y = row;
        rectangle.w = 960;
        rectangle.h = 1;
        LoadImagePSX(&rectangle, pixels);
        DrawSync(0);
    }
    return 0;
}

uint32 sub_80010928(void)
{
    FUNCTION_MARKER(0x80010928, "GTOS.EXE");
    VSync(0);
    sub_8002A704(0);
    return sub_800108A4();
}
