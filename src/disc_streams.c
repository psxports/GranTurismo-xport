#include <string.h>

#include "arcade_interface.h"
#include "game_state.h"
#include "psx.h"
#include "cd.h"
#include "stream.h"

uint32 ending_cd_reset(void)
{
    FUNCTION_MARKER(0x800140F8, "GTEND.EXE");
    ending_stream.pending = (uint8)4;
    ending_stream.cache = (uint8)0;
    ending_stream.phase = (uint8)1;
    ending_stream.mode = (uint8)0;
    return ending_directory_reset();
}

uint32 ending_stream_error(uint8 event, uint32 flags)
{
    FUNCTION_MARKER(0x80014658, "GTEND.EXE");
    if (event != 5)
    {
        return 5;
    }
    if ((flags & 16) != 0)
    {
        ending_cd_reset();
        return ending_stream_callbacks_restore();
    }
    if ((flags & 1) == 0)
    {
        return 15;
    }
    if (ending_stream.state == 15)
    {
        ending_stream.state = (uint8)16;
        return 16;
    }
    return ending_stream_stop_request();
}

void ending_stream_ready(uint8 event, uint8 *response)
{
    FUNCTION_MARKER(0x800148D0, "GTEND.EXE");
    uint8 sector[4];
    uint8 state;
    if (!response)
    {
        game_failure("missing CD response", event);
    }
    ending_stream.status = event;
    memcpy(&ending_stream.response, response, sizeof(uint32));
    if (event != 1)
    {
        ending_stream_error(event, ending_stream.response);
        return;
    }
    if (!CdGetSector(sector, 1))
    {
        game_failure("missing CD sector header", event);
    }
    state = ending_stream.state;
    if (ending_stream.on_sector && ending_stream.on_sector())
    {
        ending_stream.request = 2;
        if (state == 16)
        {
            ending_stream_stop_request();
        }
    }
    else if (!(sector[1] & 128) && state == 16)
    {
        ending_position_update(sector);
    }
}

static void cd_stop_location_request(void)
{
    cd_command_send(16, 0);
}

uint32 ending_cd_stop_state(uint32 stop)
{
    FUNCTION_MARKER(0x800124A0, "GTEND.EXE");
    if (ending_cd_init_pending())
    {
        return 3;
    }
    return cd_stop_state(stop, &ending_stream.state, cd_stop_location_request);
}

uint32 arcade_cd_stop_state(uint32 stop)
{
    FUNCTION_MARKER(0x8002FAD8, "GTOS.EXE");
    if (arcade_cd_init_pending())
    {
        return 3;
    }
    return cd_stop_state(stop, &arcade_stream.state, cd_stop_location_request);
}

static sint32 cd_stop_query(uint32 stop)
{
    return arcade_cd_stop_state(stop);
}

sint32 arcade_cd_stop_request(void)
{
    FUNCTION_MARKER(0x8002FB6C, "GTOS.EXE");
    return cd_stop_request(&arcade_stream.request, cd_stop_query);
}

uint32 arcade_cd_stop_wait(uint32 wait)
{
    FUNCTION_MARKER(0x8002BA84, "GTOS.EXE");
    return cd_stop_wait(wait, arcade_cd_stop_request, cd_stop_query);
}

static void ending_cd_init_error(void)
{
    ending_cd_reset();
}

static void ending_cd_init_command(uint8 command, uint8 *parameter)
{
    ending_cd_command(command, parameter);
}

static const GT_CD_INIT_PROFILE ending_cd_init_profile = {&ending_stream, ending_cd_init_error, ending_bcd_decode, ending_bcd_encode, ending_cd_init_sync, ending_cd_init_command};

/* GTEND.EXE 800127F0 */
void ending_cd_init_sync(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x800127F0, "GTEND.EXE");
    cd_init_sync(status, result, &ending_cd_init_profile);
}

/* GTEND.EXE 800129D8 */
uint32 ending_cd_init_pending(void)
{
    FUNCTION_MARKER(0x800129D8, "GTEND.EXE");
    return cd_init_pending(&ending_cd_init_profile);
}

/* GTEND.EXE 80012AE4 */
uint32 ending_cd_mode_set(uint32 mode)
{
    FUNCTION_MARKER(0x80012AE4, "GTEND.EXE");
    return cd_mode_set(mode, &ending_stream.cache);
}

/* GTMENU.EXE 8003089C */
uint32 menu_cd_mode_set(uint32 mode)
{
    FUNCTION_MARKER(0x8003089C, "GTMENU.EXE");
    return cd_mode_set(mode, &menu_stream.cache);
}

static sint32 stream_sdk_pause(void)
{
    return CdControlF(9, NULL);
}

static sint32 arcade_stream_sdk_pause(void)
{
    return cd_command_send(9, NULL);
}

static void ending_pause_scale(uint32 shift)
{
    ending_stream_volume_apply(shift);
}

static void arcade_pause_scale(uint32 shift)
{
    arcade_stream_volume_apply(shift);
}

void arcade_stream_buffers_set(uint32 first, uint32 second, uint32 mode)
{
    FUNCTION_MARKER(0x8002FA64, "GTOS.EXE");
    cd_buffers_publish(first, second, mode, &arcade_stream);
}

uint32 ending_stream_callbacks_restore(void)
{
    FUNCTION_MARKER(0x80014498, "GTEND.EXE");
    return stream_callbacks_restore(&ending_stream.state, ending_cd_default_sync);
}

uint32 arcade_stream_callbacks_restore(void)
{
    FUNCTION_MARKER(0x800308BC, "GTOS.EXE");
    return stream_callbacks_restore(&arcade_stream.state, arcade_cd_default_sync);
}

sint32 ending_stream_pause(void)
{
    FUNCTION_MARKER(0x800144D0, "GTEND.EXE");
    return stream_pause(ending_pause_scale, stream_sdk_pause);
}

sint32 arcade_stream_pause(void)
{
    FUNCTION_MARKER(0x800308F4, "GTOS.EXE");
    return stream_pause(arcade_pause_scale, arcade_stream_sdk_pause);
}

uint32 ending_stream_stop_request(void)
{
    FUNCTION_MARKER(0x80014554, "GTEND.EXE");
    return stream_pause_state(&ending_stream.state, 9, ending_stream_pause);
}

uint32 ending_stream_restart_request(void)
{
    FUNCTION_MARKER(0x80014580, "GTEND.EXE");
    return stream_pause_state(&ending_stream.state, 10, ending_stream_pause);
}

uint32 arcade_stream_stop_request(void)
{
    FUNCTION_MARKER(0x80030978, "GTOS.EXE");
    return stream_pause_state(&arcade_stream.state, 9, arcade_stream_pause);
}

uint32 arcade_stream_restart_request(void)
{
    FUNCTION_MARKER(0x800309A4, "GTOS.EXE");
    return stream_pause_state(&arcade_stream.state, 10, arcade_stream_pause);
}

sint32 ending_cd_command(uint8 command, uint8 *parameter)
{
    FUNCTION_MARKER(0x800141DC, "GTEND.EXE");
    return cd_command_publish(command, parameter, &ending_stream, cd_command_send);
}

sint32 menu_cd_command(uint8 command, uint8 *parameter)
{
    FUNCTION_MARKER(0x800404F8, "GTMENU.EXE");
    return cd_command_publish(command, parameter, &menu_stream, cd_command_send);
}

sint32 arcade_cd_command(uint8 command, uint8 *parameter)
{
    FUNCTION_MARKER(0x8002FC7C, "GTOS.EXE");
    return cd_command_publish(command, parameter, &arcade_stream, cd_command_send);
}

sint32 boot_cd_command(uint8 command, uint8 *parameter)
{
    FUNCTION_MARKER(0x80012CF8, "SCUS_941.94");
    return cd_command_publish(command, parameter, &boot_stream, cd_command_send);
}

void ending_stream_install(void)
{
    FUNCTION_MARKER(0x80014458, "GTEND.EXE");
    stream_callbacks_install(&ending_stream.complete, ending_stream_sync, ending_stream_ready);
}

void arcade_stream_install(void)
{
    FUNCTION_MARKER(0x8003087C, "GTOS.EXE");
    stream_callbacks_install(&arcade_stream.complete, arcade_stream_sync, arcade_stream_ready);
}

static const GT_STREAM_POSITION_PROFILE ending_stream_position_profile = {&ending_stream, ending_stream_stop_request, ending_stream_restart_request};

static const GT_STREAM_POSITION_PROFILE arcade_stream_position_profile = {&arcade_stream, arcade_stream_stop_request, arcade_stream_restart_request};

uint32 ending_stream_filter(void)
{
    FUNCTION_MARKER(0x800144FC, "GTEND.EXE");
    return stream_filter_apply(&ending_stream, ending_stream_volume_apply, CdControlF);
}

uint32 arcade_stream_filter(void)
{
    FUNCTION_MARKER(0x80030920, "GTOS.EXE");
    return stream_filter_apply(&arcade_stream, arcade_stream_volume_apply, cd_command_send);
}

uint32 ending_position_update(const uint8 *sector_position)
{
    FUNCTION_MARKER(0x800145AC, "GTEND.EXE");
    return stream_position_update(CdPosToInt((CdlLOC *)sector_position), &ending_stream_position_profile);
}

uint32 arcade_position_update(const uint8 *sector_position)
{
    FUNCTION_MARKER(0x800309D0, "GTOS.EXE");
    return stream_position_update(CdPosToInt((CdlLOC *)sector_position), &arcade_stream_position_profile);
}

static void ending_sync_error(uint8 status, uint32 response)
{
    ending_stream_error(status, response);
}

static void arcade_sync_error(uint8 status, uint32 response)
{
    if (status == 5 && !(response & 0x10))
    {
        arcade_stream_error(status, response);
    }
}

static const GT_STREAM_SYNC_PROFILE ending_stream_sync_profile = {&ending_stream, ending_sync_error, ending_stream_callbacks_restore, ending_stream_filter, ending_stream_stop_request, ending_stream_restart_request, ending_position_update, CdControlF};

static const GT_STREAM_SYNC_PROFILE arcade_stream_sync_profile = {&arcade_stream, arcade_sync_error, arcade_stream_callbacks_restore, arcade_stream_filter, arcade_stream_stop_request, arcade_stream_restart_request, arcade_position_update, cd_command_send};

void ending_stream_sync(uint8 status, uint8 *response)
{
    FUNCTION_MARKER(0x800146D4, "GTEND.EXE");
    stream_sync(status, response, &ending_stream_sync_profile);
}

void arcade_stream_sync(uint8 status, uint8 *response)
{
    FUNCTION_MARKER(0x80030AF8, "GTOS.EXE");
    stream_sync(status, response, &arcade_stream_sync_profile);
}

static void ending_stream_request_stop(uint32 stop)
{
    ending_cd_stop_state(stop);
}

static void arcade_stream_request_stop(uint32 stop)
{
    arcade_cd_stop_state(stop);
}

static const GT_STREAM_REQUEST_PROFILE ending_stream_request_profile = {&ending_stream, ending_cd_init_pending, ending_stream_request_stop, ending_stream_install, ending_stream_filter};

static const GT_STREAM_REQUEST_PROFILE arcade_stream_request_profile = {&arcade_stream, arcade_cd_init_pending, arcade_stream_request_stop, arcade_stream_install, arcade_stream_filter};

uint32 ending_directory_reset(void)
{
    FUNCTION_MARKER(0x80014E60, "GTEND.EXE");
    return cd_directory_reset(&ending_stream);
}

sint32 menu_directory_reset(void)
{
    FUNCTION_MARKER(0x80030680, "GTMENU.EXE");
    return cd_directory_reset(&menu_stream);
}

sint32 arcade_directory_reset(void)
{
    FUNCTION_MARKER(0x8003121C, "GTOS.EXE");
    return cd_directory_reset(&arcade_stream);
}

sint32 boot_directory_reset(void)
{
    FUNCTION_MARKER(0x8001230C, "SCUS_941.94");
    return cd_directory_reset(&boot_stream);
}

static void ending_default_sync_error(void)
{
    ending_cd_reset();
}

static void menu_default_sync_error(void)
{
    menu_cd_reset();
}

static void arcade_default_sync_error(void)
{
    arcade_cd_reset();
}

static void boot_default_sync_error(void)
{
    boot_cd_reset();
}

void ending_cd_default_sync(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x80015778, "GTEND.EXE");
    cd_default_sync(status, result, &ending_stream, ending_default_sync_error, 0x80015778);
}

void menu_cd_default_sync(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x8003E878, "GTMENU.EXE");
    cd_default_sync(status, result, &menu_stream, menu_default_sync_error, 0x8003E878);
}

void arcade_cd_default_sync(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x80031460, "GTOS.EXE");
    cd_default_sync(status, result, &arcade_stream, arcade_default_sync_error, 0x80031460);
}

void boot_cd_default_sync(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x80012D28, "SCUS_941.94");
    cd_default_sync(status, result, &boot_stream, boot_default_sync_error, 0x80012D28);
}

sint32 ending_stream_volume_apply(uint32 shift)
{
    FUNCTION_MARKER(0x800157BC, "GTEND.EXE");
    return cd_audio_output_scale(ending_stream.volume, shift, 0x800157BC);
}

uint32 race_cd_reset(void)
{
    FUNCTION_MARKER(0x80078C94, "GTMAIN.EXE");
    race_stream.pending = (uint8)4;
    race_stream.cache = (uint8)0;
    race_stream.phase = (uint8)1;
    race_stream.mode = (uint8)0;
    return race_cd_directory_reset();
}

uint32 menu_cd_reset(void)
{
    FUNCTION_MARKER(0x8003E8BC, "GTMENU.EXE");
    menu_stream.pending = (uint8)4;
    menu_stream.cache = (uint8)0;
    menu_stream.phase = (uint8)1;
    menu_stream.mode = (uint8)0;
    return menu_directory_reset();
}

uint32 arcade_cd_reset(void)
{
    FUNCTION_MARKER(0x8002FB98, "GTOS.EXE");
    arcade_stream.pending = (uint8)4;
    arcade_stream.cache = (uint8)0;
    arcade_stream.phase = (uint8)1;
    arcade_stream.mode = (uint8)0;
    return arcade_directory_reset();
}

uint32 boot_cd_reset(void)
{
    FUNCTION_MARKER(0x80012C14, "SCUS_941.94");
    boot_stream.pending = (uint8)4;
    boot_stream.cache = (uint8)0;
    boot_stream.phase = (uint8)1;
    boot_stream.mode = (uint8)0;
    return boot_directory_reset();
}

uint32 race_stream_error(uint8 event, uint32 flags)
{
    FUNCTION_MARKER(0x8006FB2C, "GTMAIN.EXE");
    if (event != 5)
    {
        return 5;
    }
    if ((flags & 16) != 0)
    {
        race_cd_reset();
        return race_stream_callbacks_restore();
    }
    if ((flags & 1) == 0)
    {
        return 15;
    }
    if (race_stream.state == 15)
    {
        race_stream.state = (uint8)16;
        return 16;
    }
    return stream_stop_request();
}

uint32 arcade_stream_error(uint8 status, uint32 response)
{
    FUNCTION_MARKER(0x80030A7C, "GTOS.EXE");
    if (status != 5)
    {
        return 5;
    }
    if ((response & 16) != 0)
    {
        arcade_cd_reset();
        return arcade_stream_callbacks_restore();
    }
    if ((response & 1) == 0)
    {
        return 15;
    }
    if (arcade_stream.state == 15)
    {
        arcade_stream.state = (uint8)16;
        return 16;
    }
    return arcade_stream_stop_request();
}

void race_stream_ready(uint8 event, uint8 *response)
{
    FUNCTION_MARKER(0x8006FDA4, "GTMAIN.EXE");
    uint8 sector[4];
    uint8 state;
    if (!response)
    {
        game_failure("missing CD response", event);
    }
    if (event == 5 && response[0] & 0x10)
    {
        return;
    }
    race_stream.status = event;
    memcpy(&race_stream.response, response, sizeof(uint32));
    if (event != 1)
    {
        race_stream_error(event, race_stream.response);
        return;
    }
    if (!CdGetSector(sector, 1))
    {
        game_failure("missing CD sector header", event);
    }
    state = race_stream.state;
    if (race_stream.on_sector && race_stream.on_sector())
    {
        race_stream.request = 2;
        if (state == 16)
        {
            stream_stop_request();
        }
    }
    else if (!(sector[1] & 128) && state == 16)
    {
        race_stream_position_update(sector);
    }
}

void arcade_stream_ready(uint8 event, uint8 *response)
{
    FUNCTION_MARKER(0x80030CF4, "GTOS.EXE");
    uint8 sector[4];
    uint8 state;
    if (!response)
    {
        game_failure("missing CD response", event);
    }
    if (event == 5 && response[0] & 0x10)
    {
        return;
    }
    arcade_stream.status = event;
    memcpy(&arcade_stream.response, response, sizeof(uint32));
    if (event != 1)
    {
        arcade_stream_error(event, arcade_stream.response);
        return;
    }
    if (!CdGetSector(sector, 1))
    {
        game_failure("missing CD sector header", event);
    }
    state = arcade_stream.state;
    if (arcade_stream.on_sector && arcade_stream.on_sector())
    {
        arcade_stream.request = 2;
        if (state == 16)
        {
            arcade_stream_stop_request();
        }
    }
    else if (!(sector[1] & 128) && state == 16)
    {
        arcade_position_update(sector);
    }
}

static void menu_cd_init_error(void)
{
    menu_cd_reset();
}

static void menu_cd_init_sync_callback(uint8 status, uint8 *result)
{
    if (result && result[0] & 0x10)
    {
        return;
    }
    menu_cd_init_sync(status, result);
}

static void menu_cd_init_command(uint8 command, uint8 *parameter)
{
    menu_cd_command(command, parameter);
}

static const GT_CD_INIT_PROFILE menu_cd_init_profile = {&menu_stream, menu_cd_init_error, ending_bcd_decode, menu_encode_bcd, menu_cd_init_sync_callback, menu_cd_init_command};

void menu_cd_init_sync(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x8003E904, "GTMENU.EXE");
    cd_init_sync(status, result, &menu_cd_init_profile);
}

uint32 menu_cd_init_pending(void)
{
    FUNCTION_MARKER(0x8003EAEC, "GTMENU.EXE");
    return cd_init_pending(&menu_cd_init_profile);
}

uint32 menu_encode_bcd(uint32 value)
{
    FUNCTION_MARKER(0x8004048C, "GTMENU.EXE");
    return race_bcd_encode(value);
}

uint32 arcade_encode_bcd(uint32 value)
{
    FUNCTION_MARKER(0x8002FC10, "GTOS.EXE");
    return race_bcd_encode(value);
}

uint32 boot_encode_bcd(uint32 value)
{
    FUNCTION_MARKER(0x80012C8C, "SCUS_941.94");
    return race_bcd_encode(value);
}

static void arcade_init_error(void)
{
    arcade_cd_reset();
}

static void boot_init_error(void)
{
    boot_cd_reset();
}

static void arcade_init_callback(uint8 status, uint8 *result)
{
    arcade_cd_init_sync(status, result);
}

static void boot_init_callback(uint8 status, uint8 *result)
{
    boot_cd_init_sync(status, result);
}

static void arcade_init_command(uint8 command, uint8 *parameter)
{
    arcade_cd_command(command, parameter);
}

static void boot_init_command(uint8 command, uint8 *parameter)
{
    boot_cd_command(command, parameter);
}

static const GT_CD_INIT_PROFILE arcade_init_profile = {&arcade_stream, arcade_init_error, ending_bcd_decode, arcade_encode_bcd, arcade_init_callback, arcade_init_command};

static const GT_CD_INIT_PROFILE boot_init_profile = {&boot_stream, boot_init_error, ending_bcd_decode, boot_encode_bcd, boot_init_callback, boot_init_command};

void arcade_cd_init_sync(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x8002AB38, "GTOS.EXE");
    cd_init_sync(status, result, &arcade_init_profile);
}

uint32 arcade_cd_init_pending(void)
{
    FUNCTION_MARKER(0x8002AD20, "GTOS.EXE");
    return cd_init_pending(&arcade_init_profile);
}

void boot_cd_init_sync(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x80011E64, "SCUS_941.94");
    cd_init_sync(status, result, &boot_init_profile);
}

uint32 boot_cd_init_pending(void)
{
    FUNCTION_MARKER(0x8001204C, "SCUS_941.94");
    return cd_init_pending(&boot_init_profile);
}
