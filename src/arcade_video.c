#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "arcade_video.h"
#include "arcade_display.h"
#include "arcade_frame.h"
#include "arcade_interface.h"
#include "arcade_program.h"
#include "arcade_scenes.h"
#include "arcade_selection.h"
#include "cd.h"
#include "game_state.h"
#include "menu_frames.h"
#include "game_runtime.h"
#include "psx_spu.h"
#include "game_services.h"
#include "psx_press.h"
#include "disc_files.h"

ARCHIVE_TABLE arcade_assets_open(const char *name, uint32 size)
{
    static uint8 data[241272];
    if (size > sizeof(data))
        game_failure("arcade archive extent", size);
    ARCHIVE_TABLE table = arcade_archive_open(name, data, size);
    if (table.file_size != size)
        game_failure("arcade archive size", table.file_size);
    return table;
}

uint32 arcade_texture_upload(const ARCHIVE_TABLE *table, uint32 index, uint32 clut, uint32 pixels)
{
    static uint32 texture[77344 / 4];
    uint32 size = arcade_section_decode(table, index, (uint8 *)texture, sizeof(texture));
    return tim_upload((uint8 *)texture, size, clut, -1, pixels, -1, 1);
}

static void arcade_locale_section(FILE *file, const uint8 *directory, uint32 index, void *target, uint32 capacity)
{
    uint32 offset, stored, size;
    const uint8 *entry = directory + 16 + 12 * index;
    memcpy(&offset, entry, 4);
    memcpy(&stored, entry + 4, 4);
    memcpy(&size, entry + 8, 4);
    if (size != capacity || !stored || stored > 3046 || offset > 197658 - stored)
        game_failure("arcade locale span", index);
    uint8 *input = temp_acquire(stored + 4);
    if (fseek(file, (long)offset, SEEK_SET) || xport_fread(input, 1, stored, file) != stored)
        game_failure("arcade locale read", index);
    memset(input + stored, 0, 4);
    lz_decode(target, capacity, input, stored + 4, size);
    temp_release(input);
}

void arcade_locale_load(uint32 language, uint32 include_arcade)
{
    uint8 directory[16 + 23 * 12];
    if (language >= 6)
        game_failure("arcade language", language);
    FILE *file = xport_fopen("DATA/ARCADE2.DAT", "rb");
    if (!file || xport_fread(directory, 1, sizeof(directory), file) != sizeof(directory) || !(directory[13] & 128) || directory[14] != 23 || directory[15])
        game_failure("arcade locale directory", language);
    uint32 index = 10 + language * 2;
    if (include_arcade)
        arcade_locale_section(file, directory, index, &arcade_strings, sizeof(arcade_strings));
    arcade_locale_section(file, directory, index + 1, &race_strings, sizeof(race_strings));
    fclose(file);
}

uint32 language_assets_load(void)
{
    FUNCTION_MARKER(0x800123D4, "GTOS.EXE");
    uint8 directory[4096];
    arcade_cd_mode_set(128);
    const char *name = arcade_setting("arcade2.file");
    ARCHIVE_TABLE table = arcade_archive_open(name, directory, sizeof(directory));
    uint32 bytes = archive_section(&table, 22).size;
    uint8 *image = malloc(bytes);
    if (!image)
        game_failure("arcade language texture", bytes);
    arcade_archive_read(arcade_setting("arcade2.file"), &table, 22, image, bytes);
    tim_upload(image, bytes, 0x00FF0300, -1, 0x300, -1, 1);
    free(image);
    arcade_locale_load(arcade_status.language, 0);
    return sizeof(race_strings);
}

uint32 arcade_options_load(uint32 replay)
{
    FUNCTION_MARKER(0x80013170, "GTOS.EXE");
    arcade_cd_mode_set(128);
    ARCHIVE_TABLE table = arcade_assets_open(arcade_setting("arcade2.file"), 197658);
    arcade_selection.archive = table;
    arcade_texture_upload(&table, replay ? 5 : 4, 0x00FF0300, 0x300);
    arcade_texture_upload(&table, 0, 0x01F00240, 0x01000240);
    arcade_texture_upload(&table, 1, 0x01F00380, 0x01000340);
    static uint32 texture[33376 / 4];
    uint32 size = arcade_section_decode(&table, 3, (uint8 *)texture, sizeof(texture));
    CAR_TEXTURE image = car_texture_view((uint8 *)texture, size);
    texture_page_upload(&image, 21);
    for (uint32 i = 0; i < image.colors; ++i)
    {
        texture_palette_upload(&image, (256 + 4 * i) << 6 | 0x18, i);
    }
    size = arcade_section_decode(&table, 2, (uint8 *)car_models[0].file, sizeof(car_models[0].file));
    arcade_model_bind(&car_models[0], size, 21);
    arcade_locale_load(arcade_status.language, 1);
    if (replay)
        demo_archive_load();
    return sizeof(race_strings);
}

void arcade_model_bind(CAR_GEOMETRY *resource, uint32 size, uint32 page)
{
    FUNCTION_MARKER(0x8001C320, "GTOS.EXE");
    model_bundle_relocate(resource, size, page);
}

sint32 arcade_car_directory(void)
{
    FUNCTION_MARKER(0x80018594, "GTOS.EXE");
    static uint8 directory[4096];
    arcade_selection.directory = arcade_archive_open("carcade.dat", directory, sizeof(directory));
    return printf("arcs = %d\n", (sint32)arcade_selection.directory.entries);
}

const char *arcade_setting_find(const char *name, uint32 length)
{
    FUNCTION_MARKER(0x8004228C, "GTOS.EXE");
    return catalog_setting(name, length);
}

const char *arcade_setting(const char *name)
{
    FUNCTION_MARKER(0x80041010, "GTOS.EXE");
    uint32 length = (uint32)strlen(name);
    const char *entry = arcade_setting_find(name, length);
    return entry ? entry + length + 1 : NULL;
}

const char *arcade_sound_path_get(void)
{
    FUNCTION_MARKER(0x8002FCAC, "GTOS.EXE");
    return arcade_setting("sound");
}

void arcade_samples_upload(uint32 spu_address, const uint8 *source, uint32 bytes)
{
    FUNCTION_MARKER(0x8003D600, "GTOS.EXE");
    if (!bytes)
        return;
    if (SpuSetTransferStartAddr(spu_address) != spu_address || SpuSetTransferMode(0) != 0)
        game_failure("arcade sample address", spu_address);
    uint32 count = bytes > 0x7EFF0 ? 0x7EFF0 : bytes;
    if (SpuWrite(source, count) != count || SpuIsTransferCompleted(1) != 1)
        game_failure("arcade samples", bytes);
}

uint32 arcade_intro_clear(void)
{
    uint8 *mode;
    FUNCTION_MARKER(0x8001060C, "GTOS.EXE");
    mode = arcade_texture_page(render_layers.arcade_intro.current, 0x40);
    static const sint16 intro_area[4] = {0, 0, 640, 480};
    return arcade_fill_rect(mode, intro_area, 0x02101010);
}

static sint32 intro_step(void)
{
    intro_frame_advance();
    sint32 result = intro_delay_elapsed();
    if (!result)
        arcade_intro_clear();
    return result;
}

uint32 arcade_intro_delay(void)
{
    FRAME_SCENE scene = {.step = intro_step, .before_swap = intro_wait_vblank};
    FUNCTION_MARKER(0x800106A0, "GTOS.EXE");
    arcade_tables_bind();
    arcade_packets_bind();
    /* the intro fades over the previous contents of the entire display */
    arcade_display_mask_set(0);
    PSX_RECT screen = {0, 0, 640, 480};
    DrawSync(0);
    ClearImage(&screen, 0, 0, 0);
    DrawSync(0);
    arcade_display_init(6);
    arcade_frame_interval(1);
    arcade_background_set(0, 0, 0, 0);
    render_layers.arcade_intro = (ORDERING_LAYER){.priority = 0, .count = 32};
    arcade_layer_insert(&render_layers.arcade_intro);
    return arcade_scene_run(&scene);
}

void mdec_reset(uint32 mode)
{
    if (mode > 1)
    {
        game_failure("MDEC reset mode", mode);
        return;
    }
    if (!mode)
        ResetCallback();
    DecDCTReset(mode);
}

static uint32 movie_bits(const uint8 *data, uint32 bytes, uint32 position)
{
    uint32 word = position / 16, shift = position & 15, value = 0, index;
    for (index = 0; index < 3; ++index)
    {
        uint32 offset = (word + index) * 2;
        uint32 part = offset + 1 < bytes ? data[offset] | (uint32)data[offset + 1] << 8 : 0;
        if (index == 0)
        {
            value = part << (16 + shift);
        }
        else if (index == 1)
        {
            value |= part << shift;
        }
        else if (shift)
        {
            value |= part >> (16 - shift);
        }
    }
    return value;
}

static const uint32 movie_vlc[11][64] = {
    {0x14000002, 0x14000002, 0x14000002, 0x14000002, 0x14000002, 0x14000002, 0x14000002, 0x14000002, 0x140003FE, 0x140003FE, 0x140003FE, 0x140003FE, 0x140003FE, 0x140003FE, 0x140003FE, 0x140003FE, 0x14000801, 0x14000801, 0x14000801, 0x14000801, 0x14000801, 0x14000801, 0x14000801, 0x14000801, 0x14000BFF, 0x14000BFF, 0x14000BFF, 0x14000BFF, 0x14000BFF, 0x14000BFF, 0x14000BFF, 0x14000BFF, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x10000401, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF, 0x100007FF},
    {0x24003401, 0x240037FF, 0x24000006, 0x240003FA, 0x24003001, 0x240033FF, 0x24002C01, 0x24002FFF, 0x24000C02, 0x24000FFE, 0x24000403, 0x240007FD, 0x24000005, 0x240003FB, 0x24002801, 0x24002BFF, 0x18000003, 0x18000003, 0x18000003, 0x18000003, 0x18000003, 0x18000003, 0x18000003, 0x18000003, 0x180003FD, 0x180003FD, 0x180003FD, 0x180003FD, 0x180003FD, 0x180003FD, 0x180003FD, 0x180003FD, 0x18001001, 0x18001001, 0x18001001, 0x18001001, 0x18001001, 0x18001001, 0x18001001, 0x18001001, 0x180013FF, 0x180013FF, 0x180013FF, 0x180013FF, 0x180013FF, 0x180013FF, 0x180013FF, 0x180013FF, 0x18000C01, 0x18000C01, 0x18000C01, 0x18000C01, 0x18000C01, 0x18000C01, 0x18000C01, 0x18000C01, 0x18000FFF, 0x18000FFF, 0x18000FFF, 0x18000FFF, 0x18000FFF, 0x18000FFF, 0x18000FFF, 0x18000FFF},
    {0x1C001C01, 0x1C001C01, 0x1C001C01, 0x1C001C01, 0x1C001C01, 0x1C001C01, 0x1C001C01, 0x1C001C01, 0x1C001FFF, 0x1C001FFF, 0x1C001FFF, 0x1C001FFF, 0x1C001FFF, 0x1C001FFF, 0x1C001FFF, 0x1C001FFF, 0x1C001801, 0x1C001801, 0x1C001801, 0x1C001801, 0x1C001801, 0x1C001801, 0x1C001801, 0x1C001801, 0x1C001BFF, 0x1C001BFF, 0x1C001BFF, 0x1C001BFF, 0x1C001BFF, 0x1C001BFF, 0x1C001BFF, 0x1C001BFF, 0x1C000402, 0x1C000402, 0x1C000402, 0x1C000402, 0x1C000402, 0x1C000402, 0x1C000402, 0x1C000402, 0x1C0007FE, 0x1C0007FE, 0x1C0007FE, 0x1C0007FE, 0x1C0007FE, 0x1C0007FE, 0x1C0007FE, 0x1C0007FE, 0x1C001401, 0x1C001401, 0x1C001401, 0x1C001401, 0x1C001401, 0x1C001401, 0x1C001401, 0x1C001401, 0x1C0017FF, 0x1C0017FF, 0x1C0017FF, 0x1C0017FF, 0x1C0017FF, 0x1C0017FF, 0x1C0017FF, 0x1C0017FF},
    {0x20000802, 0x20000802, 0x20000802, 0x20000802, 0x20000802, 0x20000802, 0x20000802, 0x20000802, 0x20000BFE, 0x20000BFE, 0x20000BFE, 0x20000BFE, 0x20000BFE, 0x20000BFE, 0x20000BFE, 0x20000BFE, 0x20002401, 0x20002401, 0x20002401, 0x20002401, 0x20002401, 0x20002401, 0x20002401, 0x20002401, 0x200027FF, 0x200027FF, 0x200027FF, 0x200027FF, 0x200027FF, 0x200027FF, 0x200027FF, 0x200027FF, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x200003FC, 0x200003FC, 0x200003FC, 0x200003FC, 0x200003FC, 0x200003FC, 0x200003FC, 0x200003FC, 0x20002001, 0x20002001, 0x20002001, 0x20002001, 0x20002001, 0x20002001, 0x20002001, 0x20002001, 0x200023FF, 0x200023FF, 0x200023FF, 0x200023FF, 0x200023FF, 0x200023FF, 0x200023FF, 0x200023FF},
    {0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000},
    {0x2C004001, 0x2C004001, 0x2C004001, 0x2C004001, 0x2C0043FF, 0x2C0043FF, 0x2C0043FF, 0x2C0043FF, 0x2C001402, 0x2C001402, 0x2C001402, 0x2C001402, 0x2C0017FE, 0x2C0017FE, 0x2C0017FE, 0x2C0017FE, 0x2C000007, 0x2C000007, 0x2C000007, 0x2C000007, 0x2C0003F9, 0x2C0003F9, 0x2C0003F9, 0x2C0003F9, 0x2C000803, 0x2C000803, 0x2C000803, 0x2C000803, 0x2C000BFD, 0x2C000BFD, 0x2C000BFD, 0x2C000BFD, 0x2C000404, 0x2C000404, 0x2C000404, 0x2C000404, 0x2C0007FC, 0x2C0007FC, 0x2C0007FC, 0x2C0007FC, 0x2C003C01, 0x2C003C01, 0x2C003C01, 0x2C003C01, 0x2C003FFF, 0x2C003FFF, 0x2C003FFF, 0x2C003FFF, 0x2C003801, 0x2C003801, 0x2C003801, 0x2C003801, 0x2C003BFF, 0x2C003BFF, 0x2C003BFF, 0x2C003BFF, 0x2C001002, 0x2C001002, 0x2C001002, 0x2C001002, 0x2C0013FE, 0x2C0013FE, 0x2C0013FE, 0x2C0013FE},
    {0x3400000B, 0x3400000B, 0x340003F5, 0x340003F5, 0x34002002, 0x34002002, 0x340023FE, 0x340023FE, 0x34001003, 0x34001003, 0x340013FD, 0x340013FD, 0x3400000A, 0x3400000A, 0x340003F6, 0x340003F6, 0x34000804, 0x34000804, 0x34000BFC, 0x34000BFC, 0x34001C02, 0x34001C02, 0x34001FFE, 0x34001FFE, 0x34005401, 0x34005401, 0x340057FF, 0x340057FF, 0x34005001, 0x34005001, 0x340053FF, 0x340053FF, 0x34000009, 0x34000009, 0x340003F7, 0x340003F7, 0x34004C01, 0x34004C01, 0x34004FFF, 0x34004FFF, 0x34004801, 0x34004801, 0x34004BFF, 0x34004BFF, 0x34000405, 0x34000405, 0x340007FB, 0x340007FB, 0x34000C03, 0x34000C03, 0x34000FFD, 0x34000FFD, 0x34000008, 0x34000008, 0x340003F8, 0x340003F8, 0x34001802, 0x34001802, 0x34001BFE, 0x34001BFE, 0x34004401, 0x34004401, 0x340047FF, 0x340047FF},
    {0x38002802, 0x38002802, 0x38002BFE, 0x38002BFE, 0x38002402, 0x38002402, 0x380027FE, 0x380027FE, 0x38001403, 0x38001403, 0x380017FD, 0x380017FD, 0x38000C04, 0x38000C04, 0x38000FFC, 0x38000FFC, 0x38000805, 0x38000805, 0x38000BFB, 0x38000BFB, 0x38000407, 0x38000407, 0x380007F9, 0x380007F9, 0x38000406, 0x38000406, 0x380007FA, 0x380007FA, 0x3800000F, 0x3800000F, 0x380003F1, 0x380003F1, 0x3800000E, 0x3800000E, 0x380003F2, 0x380003F2, 0x3800000D, 0x3800000D, 0x380003F3, 0x380003F3, 0x3800000C, 0x3800000C, 0x380003F4, 0x380003F4, 0x38006801, 0x38006801, 0x38006BFF, 0x38006BFF, 0x38006401, 0x38006401, 0x380067FF, 0x380067FF, 0x38006001, 0x38006001, 0x380063FF, 0x380063FF, 0x38005C01, 0x38005C01, 0x38005FFF, 0x38005FFF, 0x38005801, 0x38005801, 0x38005BFF, 0x38005BFF},
    {0x1800001F, 0x1800001F, 0x180003E1, 0x180003E1, 0x1800001E, 0x1800001E, 0x180003E2, 0x180003E2, 0x1800001D, 0x1800001D, 0x180003E3, 0x180003E3, 0x1800001C, 0x1800001C, 0x180003E4, 0x180003E4, 0x1800001B, 0x1800001B, 0x180003E5, 0x180003E5, 0x1800001A, 0x1800001A, 0x180003E6, 0x180003E6, 0x18000019, 0x18000019, 0x180003E7, 0x180003E7, 0x18000018, 0x18000018, 0x180003E8, 0x180003E8, 0x18000017, 0x18000017, 0x180003E9, 0x180003E9, 0x18000016, 0x18000016, 0x180003EA, 0x180003EA, 0x18000015, 0x18000015, 0x180003EB, 0x180003EB, 0x18000014, 0x18000014, 0x180003EC, 0x180003EC, 0x18000013, 0x18000013, 0x180003ED, 0x180003ED, 0x18000012, 0x18000012, 0x180003EE, 0x180003EE, 0x18000011, 0x18000011, 0x180003EF, 0x180003EF, 0x18000010, 0x18000010, 0x180003F0, 0x180003F0},
    {0x1C000028, 0x1C000028, 0x1C0003D8, 0x1C0003D8, 0x1C000027, 0x1C000027, 0x1C0003D9, 0x1C0003D9, 0x1C000026, 0x1C000026, 0x1C0003DA, 0x1C0003DA, 0x1C000025, 0x1C000025, 0x1C0003DB, 0x1C0003DB, 0x1C000024, 0x1C000024, 0x1C0003DC, 0x1C0003DC, 0x1C000023, 0x1C000023, 0x1C0003DD, 0x1C0003DD, 0x1C000022, 0x1C000022, 0x1C0003DE, 0x1C0003DE, 0x1C000021, 0x1C000021, 0x1C0003DF, 0x1C0003DF, 0x1C000020, 0x1C000020, 0x1C0003E0, 0x1C0003E0, 0x1C00040E, 0x1C00040E, 0x1C0007F2, 0x1C0007F2, 0x1C00040D, 0x1C00040D, 0x1C0007F3, 0x1C0007F3, 0x1C00040C, 0x1C00040C, 0x1C0007F4, 0x1C0007F4, 0x1C00040B, 0x1C00040B, 0x1C0007F5, 0x1C0007F5, 0x1C00040A, 0x1C00040A, 0x1C0007F6, 0x1C0007F6, 0x1C000409, 0x1C000409, 0x1C0007F7, 0x1C0007F7, 0x1C000408, 0x1C000408, 0x1C0007F8, 0x1C0007F8},
    {0x20000412, 0x20000412, 0x200007EE, 0x200007EE, 0x20000411, 0x20000411, 0x200007EF, 0x200007EF, 0x20000410, 0x20000410, 0x200007F0, 0x200007F0, 0x2000040F, 0x2000040F, 0x200007F1, 0x200007F1, 0x20001803, 0x20001803, 0x20001BFD, 0x20001BFD, 0x20004002, 0x20004002, 0x200043FE, 0x200043FE, 0x20003C02, 0x20003C02, 0x20003FFE, 0x20003FFE, 0x20003802, 0x20003802, 0x20003BFE, 0x20003BFE, 0x20003402, 0x20003402, 0x200037FE, 0x200037FE, 0x20003002, 0x20003002, 0x200033FE, 0x200033FE, 0x20002C02, 0x20002C02, 0x20002FFE, 0x20002FFE, 0x20007C01, 0x20007C01, 0x20007FFF, 0x20007FFF, 0x20007801, 0x20007801, 0x20007BFF, 0x20007BFF, 0x20007401, 0x20007401, 0x200077FF, 0x200077FF, 0x20007001, 0x20007001, 0x200073FF, 0x200073FF, 0x20006C01, 0x20006C01, 0x20006FFF, 0x20006FFF},
};

/* native spans for the reviewed GTOS 8002AF9C container transform */
static sint32 movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity, uint32 title)
{
    const uint16 *header = (const uint16 *)source;
    const uint8 *tail;
    uint8 *dc, *packed;
    uint16 *cursor = (uint16 *)(output + 1), *end;
    uint32 blocks, compressed, block, position = 0, tail_bytes;
    sint32 result = -1;
    if (bytes < 14 || !header[2] || !header[3] || header[0] >= capacity)
    {
        return -1;
    }
    blocks = 6 * ((header[2] + 15) / 16) * ((header[3] + 15) / 16);
    compressed = header[4];
    if (blocks > 3840 || compressed > bytes - 14)
    {
        return -1;
    }
    dc = (uint8 *)malloc(blocks * 2);
    packed = (uint8 *)calloc(1, compressed + 8);
    if (!dc || !packed)
    {
        free(dc);
        free(packed);
        return -1;
    }
    /* the original LWL/LWR loads include aligned lookahead */
    memcpy(packed, (const uint8 *)source + 10, compressed);
    lz_decode(dc, blocks * 2, packed, compressed + 8, blocks * 2);
    free(packed);
    tail = (const uint8 *)source + 10 + compressed;
    tail_bytes = bytes - 10 - compressed;
    output[0] = source[0];
    end = (uint16 *)(output + header[0] + 1);
    for (block = 0; block < blocks; ++block)
    {
        if (cursor >= end)
        {
            goto done;
        }
        *cursor++ = dc[block] << 8 | dc[block + blocks];
        for (;;)
        {
            uint32 bits = movie_bits(tail, tail_bytes + (title ? 4 : 0), position), value, count, zeros, shift;
            if (cursor >= end || position >= tail_bytes * 8)
            {
                goto done;
            }
            if (title)
                xport_gte_write_data(30, bits & 0xFFFFFFFF << (position & 15));
            if (bits & 0x80000000)
            {
                if (bits >> 29 < 6)
                {
                    *cursor++ = 0xFE00;
                    position += 2;
                    break;
                }
                value = bits >> 29 == 6 ? 1 : 1023;
                count = 3;
            }
            else
            {
                for (zeros = 0; zeros < 32 && !(bits & 0x80000000 >> zeros); ++zeros)
                {
                }
                if (zeros > 11)
                {
                    goto done;
                }
                if (!(bits >> 23))
                {
                    position += 9;
                    bits = movie_bits(tail, tail_bytes + (title ? 4 : 0), position);
                    shift = 23 - (zeros - 9);
                }
                else if (zeros == 5)
                {
                    position += 6;
                    bits = movie_bits(tail, tail_bytes + (title ? 4 : 0), position);
                    value = bits >> 16;
                    count = 16;
                    goto emit;
                }
                else
                {
                    shift = 23 - zeros;
                }
                value = movie_vlc[zeros - 1][bits >> (shift + 2) & 63];
                count = value >> 26;
                if (!count)
                {
                    goto done;
                }
            }
        emit:
            if (position + count > tail_bytes * 8)
            {
                goto done;
            }
            *cursor++ = (uint16)value;
            position += count;
        }
    }
    while (cursor < end)
    {
        *cursor++ = 0xFE00;
    }
    result = 0;
done:
    free(dc);
    return result;
}

sint32 arcade_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity)
{
    return movie_decode(source, bytes, output, capacity, 0);
}

sint32 ending_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity)
{
    return movie_decode(source, bytes, output, capacity, 0);
}

sint32 title_image_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity)
{
    FUNCTION_MARKER(0x8002AF9C, "GTOS.EXE");
    /* title archive includes four bytes of bounded bitstream lookahead */
    return movie_decode(source, bytes, output, capacity, 1);
}

void arcade_intro_play(void)
{
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    sint32 result;
    presentation.width = 320;
    presentation.height = 240;
    presentation.video_y = 24;
    presentation.interlace = 1;
    presentation.controllers = 1;
    presentation.skip_buttons = PADstart | PADRdown;
    playback.presentation = &presentation;
    playback.preserve_volume = 1;
    playback.preserve_vsync = 1;
    arcade_input_reset();
    arcade_intro_blank();
    result = xport_fmv_play_decoded("DATA/VIDEO_SOURCE/GT_10.STR", 0, 0, &playback, arcade_movie_decode);
    disc_mount();
    arcade_intro_blank();
    if (result != 1 && result != 2)
        game_failure("GTOS intro playback", 0x800109A0);
}

static const char *const preview_paths[] = {"DATA/VIDEO_SOURCE/GT_00.STR", "DATA/VIDEO_SOURCE/GT_01.STR", "DATA/VIDEO_SOURCE/GT_02.STR", "DATA/VIDEO_SOURCE/GT_03.STR", "DATA/VIDEO_SOURCE/GT_04.STR", "DATA/VIDEO_SOURCE/GT_05.STR", "DATA/VIDEO_SOURCE/GT_06.STR", "DATA/VIDEO_SOURCE/GT_07.STR", "DATA/VIDEO_SOURCE/GT_08.STR"};

static void preview_restart(void)
{
    uint32 index, base = arcade_selection.video_sector;
    uint32 selected = arcade_stream.base;
    for (index = 0; index < 9; ++index)
    {
        const STREAM_EXTENT *entry = &system_catalog.videos[index];
        if (entry->sector + base == selected && selected + entry->sectors - 1 == arcade_stream.end)
            break;
    }
    if (index == 9)
        game_failure("GTOS track movie source", selected);
    arcade_selection.preview_phase = 0;
    arcade_selection.preview_slot = 1;
    arcade_selection.preview_frames = 1;
    xport_fmv_close();
    if (xport_fmv_open_decoded(preview_paths[index], arcade_movie_decode) <= 0)
        game_failure("GTOS track movie open", index);
}

void arcade_track_preview_initialize(void)
{
    arcade_selection.preview_active = 0;
    xport_fmv_close();
}

void arcade_track_preview_request(uint32 track)
{
    uint32 start;
    track &= 255;
    if (track >= 9)
        game_failure("GTOS track movie index", track);
    const STREAM_EXTENT *entry = &system_catalog.videos[track];
    start = entry->sector + arcade_selection.video_sector;
    arcade_selection.preview_active = 1;
    arcade_selection.preview_delay = 15;
    arcade_selection.preview_ready = 0;
    arcade_selection.preview_warmup = 2;
    arcade_stream.base = start;
    arcade_stream.end = start + entry->sectors - 1;
}

void arcade_track_preview_tick(void)
{
    XportFmvFrame frame;
    static const sint16 preview_y[2] = {0, 128};
    uint32 slot;
    sint32 status, delay;
    if (!(sint8)arcade_selection.preview_active)
        return;
    delay = (sint8)arcade_selection.preview_delay;
    if (delay > 0)
    {
        arcade_selection.preview_delay = (uint8)(delay - 1);
        if (delay == 1)
            preview_restart();
        return;
    }
    slot = arcade_selection.preview_slot;
    if (slot >= 2)
        game_failure("GTOS track movie texture slot", slot);
    status = xport_fmv_next_vram(448, preview_y[slot], 160, 80, &frame);
    if (!status)
        return;
    if (status == 2)
    {
        preview_restart();
        return;
    }
    if (status != 1)
        game_failure("GTOS track movie frame", 0x80018BCC);
    preview_frame_ready();
    arcade_selection.preview_slot = slot + 1 == 2 ? 0 : slot + 1;
}

sint32 preview_visible_slot(void)
{
    FUNCTION_MARKER(0x80018ADC, "GTOS.EXE");
    if (!((sint8)arcade_selection.preview_ready) || !((sint8)arcade_selection.preview_active))
        return -1;
    return preview_delayed_slot();
}

void arcade_track_preview_stop(void)
{
    arcade_selection.preview_active = 0;
    xport_fmv_close();
    disc_mount();
    printf("movie stop\n");
}
