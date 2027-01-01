#include <setjmp.h>
#include <string.h>
#include <stddef.h>

#include "game_runtime.h"
#include "psx.h"
#include "psx_spu.h"
#include "xport_trace.h"
#include "game_main.h"
#include "arcade_program.h"
#include "car_catalog.h"
#include "game_services.h"
#include "game_state.h"
#include "menu_resources.h"
#include "race_program.h"

static jmp_buf program_return;
static GAME_PROGRAM current_program;

uint32 program_switch(GAME_PROGRAM program)
{
    EnterCriticalSectionPSX();
    FlushCache();
    temp_require_empty();
    if (SpuIsTransferCompleted(1) != 1 || !spu_bind_transfer(NULL))
    {
        game_failure("program SPU transfer", program);
    }
    current_program = program;
    longjmp(program_return, 1);
}

/* select the standard native GPU */
const uint32 xport_gpu_graph_type_address = 0;

void xport_main(void)
{
    xport_memory_bind_mmio(0x1F801C00, 0x200, spu_mmio_read, spu_mmio_write, NULL);
    if (setjmp(program_return) == 0)
    {
        race_main();
    }
    else if (current_program == PROGRAM_ARCADE)
    {
        arcade_file_error = 0;
        arcade_stream = (CD_STREAM){.pending = 4, .phase = 1, .filter = 1, .volume = 32767};
        arcade_frame = (FRAME_BUFFERS){0};
        menu_audio = (MENU_AUDIO){0};
        menu_mixer = (MENU_MIXER){0};
        menu_sequencer = (MENU_SEQUENCER){0};
        arcade_navigation = (MENU_NAVIGATION){0};
        arcade_pages_reset();
        arcade_choices_reset();
        arcade_selectors_reset();
        arcade_lists_init();
        arcade_settings_menu = (SETTINGS_MENU){0};
        arcade_selection = (ARCADE_SELECTION){.language = 1};
        arcade_replays = (REPLAY_MENU){0};
        arcade_text = (FONT_STATE){0};
        arcade_run();
    }
    else if (current_program == PROGRAM_MENU)
    {
        menu_file_error = 0;
        menu_stream = (CD_STREAM){.pending = 4, .phase = 1};
        menu_input_reset();
        menu_page = (MENU_PAGE){0};
        trade_menu.pulse = (MENU_PULSE){5, 100, -1};
        trade_menu.phase = 0;
        trade_menu.scroll = 0;
        menu_preview = (MENU_PREVIEW){.loaded = -1, .pitch = -96};
        menu_defaults = (MENU_DEFAULTS){0};
        menu_layout = (MENU_LAYOUT){0};
        menu_text = (MENU_TEXT){0};
        menu_frame = (FRAME_BUFFERS){0};
        menu_background = (MENU_BACKGROUND){0};
        menu_sequencer = (MENU_SEQUENCER){0};
        menu_mixer = (MENU_MIXER){0};
        simulation_run();
    }
    else if (current_program == PROGRAM_ENDING)
    {
        ending_frame = (FRAME_BUFFERS){0};
        runtime_environment_reset();
        ending_main();
    }
    else
    {
        race_file_error = 0;
        race_effect_volume = 0x4000;
        race_effects = (SOUND_BANK){0};
        menu_mixer = (MENU_MIXER){0};
        menu_sequencer = (MENU_SEQUENCER){0};
        race_stream = (CD_STREAM){.pending = 4, .phase = 1, .filter = 1, .volume = 32767};
        race_settings_menu = (SETTINGS_MENU){0};
        race_list = (MENU_LIST){8, 210, 16};
        race_frame = (FRAME_BUFFERS){0};
        race_navigation = (MENU_NAVIGATION){0};
        race_pages_reset();
        race_choices_reset();
        race_selectors_reset();
        race_text = (FONT_STATE){0};
        pause_menu = (PAUSE_MENU){0};
        race_captions = (RACE_CAPTIONS){.course = "COURSE NAME --------------------", .car = "CAR NAME  ----------------------", .session = "Xth Session ---"};
        loaded_font_page = -1;
        memset(&race_session, 0, sizeof(race_session));
        memset(&race_status, 0, sizeof(race_status));
        driver_pads[0] = driver_pads[1] = playback_pad = (RACE_PAD){0};
        race_menu_pads[0] = race_menu_pads[1] = (PAD_STATE){0};
        race_roster = (RACE_ROSTER){0};
        race_resources_reset();
        race_run();
    }
}

/* GTMENU.EXE 80030A50 */
/* GTEND.EXE 80011A84 */
/* GTOS.EXE 80029A10 */
/* GTMAIN.EXE 80069F54 */
uint32 program_status_read(GAME_STATUS *status)
{
    if (SpuSetTransferStartAddr(0x2000) != 0x2000 || SpuSetTransferMode(0) != 0 || spu_transfer_failed() || spu_read_blocks(status, 0x400, sizeof(*status) >> 6) != 1 || SpuIsTransferCompleted(1) != 1)
        game_failure("program status read", 0x2000);
    uint32 checksum = data_checksum((const uint8 *)status, 0xB398);
    if (status->magic == 0x47546F73 && status->checksum == checksum)
        return checksum;
    memset(status, 0, sizeof(*status));
    status->magic = 0x47546F73;
    return status->magic;
}

GAME_STATUS menu_status;

_Static_assert(offsetof(GAME_STATUS, menu_flags) == 0x6BE8, "menu flags");
_Static_assert(offsetof(GAME_STATUS, profile.options.music) == 0x6B67, "menu volume");
_Static_assert(offsetof(GAME_STATUS, profile.results.places) == 0x40AC, "event places");

/* GTMENU.EXE 80030B80 */
/* GTEND.EXE 80011DF0 */
/* GTOS.EXE 80029E68 */
/* GTMAIN.EXE 8006A150 */
/* SCUS_941.94 80010DC8 */
uint32 program_status_upload(GAME_STATUS *status, uint32 clock)
{
    uint32 prior, voice;
    prior = status->profile.career.elapsed;
    status->magic = 0x47546F73;
    status->profile.career.elapsed = ((sint32)(((uint32)((uint64)(((sint32)clock) * (sint64)-2004318071) >> 32)) + clock) >> 5) - ((sint32)clock >> 31) + prior;
    status->checksum = data_checksum((const uint8 *)status, 45976);
    for (voice = 0; voice < 24; ++voice)
    {
        SpuVoiceAttr mute = {.voice = 1u << voice, .mask = SPU_VOICE_VOLR};
        SpuSetVoiceAttr(&mute);
        mute.mask = SPU_VOICE_VOLL;
        SpuSetVoiceAttr(&mute);
    }
    if (SpuSetTransferStartAddr(0x2000) != 0x2000 || SpuSetTransferMode(0) != 0 || SpuWrite((uint8 *)status, sizeof(*status)) != sizeof(*status))
        game_failure("program status upload", 0x2000);
    return SpuIsTransferCompleted(1);
}
