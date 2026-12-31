#include "batch.h"

uint32 sub_80043160(uint32 context)
{
    uint32 state, callback;
    FUNCTION_MARKER(0x80043160, "GTMENU.EXE");
    if (r_u8(r_u32(context + 0x3Cu)) == 0xF3u && r_u8(context + 0xE8u) == 0) {
        (void)gtmain_pad_config_command(context, 0);
        return 0;
    }
    state = r_u8(context + 0x46u);
    if (state == 1) {
        (void)gtmain_pad_config_command(context, 1);
    } else if (state == 254) {
        (void)gtmain_pad_config_command(context, 0);
    } else if (state != 0 && state != 255) {
        callback = r_u32(context + 0x14u);
        if (callback != 0) {
            gtend_pad_send_callback(callback, context);
        } else {
            gtend_pad_sdk_send_load_info(context);
        }
    }
    return 0;
}

uint32 sub_8003F344(uint32 context)
{
    uint32 state, callback;
    FUNCTION_MARKER(0x8003F344, "GTOS.EXE");
    if (r_u8(r_u32(context + 0x3Cu)) == 0xF3u && r_u8(context + 0xE8u) == 0) {
        (void)gtmain_pad_config_command(context, 0);
        return 0;
    }
    state = r_u8(context + 0x46u);
    if (state == 1) {
        (void)gtmain_pad_config_command(context, 1);
    } else if (state == 254) {
        (void)gtmain_pad_config_command(context, 0);
    } else if (state != 0 && state != 255) {
        callback = r_u32(context + 0x14u);
        if (callback != 0) {
            gtend_pad_send_callback(callback, context);
        } else {
            gtend_pad_sdk_send_load_info(context);
        }
    }
    return 0;
}

uint32 sub_80014BD4(uint32 context)
{
    uint32 state, callback;
    FUNCTION_MARKER(0x80014BD4, "SCUS_941.94");
    if (r_u8(r_u32(context + 0x3Cu)) == 0xF3u && r_u8(context + 0xE8u) == 0) {
        (void)gtmain_pad_config_command(context, 0);
        return 0;
    }
    state = r_u8(context + 0x46u);
    if (state == 1) {
        (void)gtmain_pad_config_command(context, 1);
    } else if (state == 254) {
        (void)gtmain_pad_config_command(context, 0);
    } else if (state != 0 && state != 255) {
        callback = r_u32(context + 0x14u);
        if (callback != 0) {
            gtend_pad_send_callback(callback, context);
        } else {
            gtend_pad_sdk_send_load_info(context);
        }
    }
    return 0;
}

