#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "game_services.h"
#include "game_state.h"
#include "race_program.h"
#include "archive.h"
#include "car_catalog.h"
#include "game_main.h"
#include "disc_files.h"
#include "xport_trace.h"
#include "psx_spu.h"
#include "game_runtime.h"

/* GTMAIN.EXE 8001A068 */
uint32 race_program_run(void)
{
    race_program_initialize();
    mode_init();
    return race_program_exit();
}

/* GTMAIN.EXE 80019F10 */
uint32 race_program_initialize(void)
{
    ResetCallbackPSX();
    cd_init();
    race_sound_init();
    /* Native startup does not install or patch the guest BIOS card driver */
    pad_init();
    ResetGraph(3);
    InitGeom();
    frame_init(1);
    frame_events_init();
    {
        PsxTimerState timers;
        psx_root_counter_poll();
        psx_timers_export(&timers);
        timers.target[2] = 0xFFFF;
        if (!psx_timers_import(&timers))
        {
            game_failure("native timer 2 target", 0x1F801128);
        }
    }
    program_status_read(&race_status);
    race_frame.audio = (VBLANK_NODE){.invoke = race_audio_tick, .priority = 0xFFFFFFFF};
    frame_callback_insert(&race_frame.audio);
    sequences_initialize();
    voice_rate_set(60);
    sequence_rate_set(60);
    reverb_preset_set(4, 0, 0);
    reverb_enable(1);
    resource_sections_load();
    return messages_init();
}

uint32 race_program_start(void)
{
    FUNCTION_MARKER(0x80019EC0, "GTMAIN.EXE");
    return race_program_run();
}

void race_run(void)
{
    race_balance_reset();
    race_tuning_reset();
    parts_menu_reset();
    replay_menu = (REPLAY_MENU){0};
    menu_effects = (MENU_EFFECTS){0};
    race_menu = (RACE_MENU){0};
    license_panel = (LICENSE_PANEL){0};
    reward_panel = (REWARD_PANEL){0};
    disc_mount();
    runtime_environment_reset();
    race_program_start();
}

void race_main(void)
{
    race_run();
}

/* GTMAIN.EXE 8002881C */
uint32 mode_init(void)
{
    uint32 mode;
    menu_bootstrap();
    menu_status_reset();
    race_effects_load(0);
    mode = race_status.launch.exec_mode;
    race_resources.next_program = PROGRAM_ARCADE;
    race_session.mode_four = 0;
    if (mode == 2)
    {
        race_resources.next_program = PROGRAM_MENU;
        return game_mode_run();
    }
    if (mode == 3 || mode == 4)
    {
        if (mode == 4)
            race_session.mode_four = 1;
        return race_session_restore();
    }
    if (mode == 1)
        return race_session_enter();
    return 1;
}

RACE_MESSAGES race_messages;
MENU_MESSAGES race_strings;
_Static_assert(sizeof(RACE_MESSAGES) == 836, "race message section");
_Static_assert(sizeof(MENU_MESSAGES) == 5350, "menu message section");

static uint32 host_u32(const uint8 *data)
{
    return data[0] | (uint32)data[1] << 8 | (uint32)data[2] << 16 | (uint32)data[3] << 24;
}

LICENSE_LESSON license_lessons[24];

static uint32 lesson_string(const uint8 *source, uint32 offset, uint32 end, char *text, uint32 capacity)
{
    if (offset >= end)
        game_failure("lesson text offset", offset);
    uint32 length = source[offset++];
    if (!length || length > capacity || length > end - offset || source[offset + length - 1])
        game_failure("lesson text length", length);
    memcpy(text, source + offset, length);
    return offset + length;
}

void license_lessons_load(const uint8 *source, uint32 size)
{
    if (size < 48 || size > 9924)
        game_failure("license messages", size);
    for (uint32 i = 0; i < 24; ++i)
    {
        LICENSE_LESSON *lesson = &license_lessons[i];
        uint32 pos = source[2 * i] | (uint32)source[2 * i + 1] << 8;
        uint32 end = i == 23 ? size : source[2 * i + 2] | (uint32)source[2 * i + 3] << 8;
        if (pos < 48 || end > size || pos + 2 >= end || source[pos] > 4)
            game_failure("lesson header", i);
        lesson->groups = source[pos];
        pos = lesson_string(source, pos + 2, end, lesson->title, sizeof(lesson->title));
        uint32 count = 0;
        for (uint32 g = 0; g < lesson->groups; ++g)
        {
            lesson->starts[g] = (uint8)count;
            if (pos >= end || source[pos] > 68 - count)
                game_failure("lesson words", i);
            uint32 words = source[pos++];
            for (uint32 w = 0; w < words; ++w)
            {
                pos = lesson_string(source, pos, end, lesson->words[count++], sizeof(lesson->words[0]));
            }
        }
        lesson->starts[lesson->groups] = (uint8)count;
    }
}

uint32 messages_init(void)
{
    uint8 header[2048];
    uint32 language = race_status.language;
    uint32 result;
    FILE *file = xport_fopen("DATA/MESSAGES.DAT", "rb");
    if (!file)
        game_failure("MESSAGES.DAT open", 0);
    if (xport_fread(header, 1, sizeof(header), file) != sizeof(header))
    {
        fclose(file);
        game_failure("MESSAGES.DAT header", sizeof(header));
    }
    if (language >= 6 || header[13] & 0x80)
        game_failure("race language", language);
    const uint8 *entry = header + 16 + language * 12;
    if (host_u32(entry + 8) != sizeof(race_messages) || host_u32(entry + 80) != sizeof(race_strings) || fseek(file, (long)host_u32(entry), SEEK_SET) || xport_fread(&race_messages, 1, sizeof(race_messages), file) != sizeof(race_messages) || fseek(file, (long)host_u32(entry + 72), SEEK_SET) || xport_fread(&race_strings, 1, sizeof(race_strings), file) != sizeof(race_strings))
        game_failure("race messages", language);
    result = 1026;
    if (race_status.launch.exec_mode == 2 && race_status.launch.run_mode == 4)
    {
        uint32 bytes = host_u32(entry + 224);
        uint8 *data = bytes <= 9924 ? malloc(bytes) : NULL;
        if (!data || fseek(file, (long)host_u32(entry + 216), SEEK_SET) || xport_fread(data, 1, bytes, file) != bytes)
            game_failure("license messages", language);
        license_lessons_load(data, bytes);
        free(data);
        race_file_error = 0;
        result = bytes;
    }
    fclose(file);
    return result;
}

uint32 race_shutdown(void)
{
    uint32 i;
    for (i = 0; (sint32)i < race_roster.active_count; ++i)
    {
        race_sound_car_stop(&car_audio[i]);
    }
    program_status_upload(&race_status, race_frame.clock);
    for (i = 0; i < 8; ++i)
    {
        sint32 handle = race_frame.card_handles[i];
        DisableEvent(handle);
        CloseEvent(handle);
    }
    /* Guest CD and card kernel teardown is unnecessary for native host services */
    sound_shutdown();
    if (race_frame.registered)
    {
        race_frame.registered = 0;
        VSyncCallback(NULL);
    }
    StopCallback();
    return 0;
}

RACE_SESSION race_session;
PAUSE_MENU pause_menu;

const char *pause_item_text(uint32 item)
{
    static const char *const labels[] = {NULL, race_messages.resume, race_messages.pit_in, race_messages.exit_race, race_messages.start_qualify, race_messages.start_finals, race_messages.skip_qualify, race_messages.ghost};
    if (!item || item >= 8)
        game_failure("pause item", item);
    return labels[item];
}

__declspec(noreturn) void game_failure(const char *boundary, uint32 address);

FRAME_SCENE *race_context_get(void)
{
    FRAME_SCENE *scene = frame_context_get();
    if (!scene)
        game_failure("race scene unavailable", 0x8002BBD4);
    return scene;
}

static sint32 race_step(void)
{
    race_frame_tick();
    sint32 result = race_frame_status_check();
    if (!result)
        race_frame_draw();
    return result;
}

RACE_RESOURCES race_resources = {.track = 0xFFFFFFFF, .camera = 0xFFFFFFFF};

void race_resources_reset(void)
{
    course_release();
    race_resources = (RACE_RESOURCES){.track = 0xFFFFFFFF, .camera = 0xFFFFFFFF};
}

const char *const arcade_courses[] = {"testline", "mountain", "short", "shortway", "autumn", "test_in2", "highway", "circuit", NULL};
const char *const hifi_courses[] = {"hifi_shortway", "hifi_highway", "hifi_outbahn", NULL};
const char *const trial_courses[] = {"testline", "mini", "short", "shortway", "mountain", "autumn", "test_in2", "highway", "circuit", "outbahn", "rev_testline", "rev_mini", "rev_short", "rev_shortway", "rev_mountain", "rev_autumn", "rev_test_in2", "rev_highway", "rev_circuit", "rev_outbahn", "speed", NULL};

static const char *const opponent_pool_1[] = {"hnsnn", "hnsrn", "hnssn", "siprn", "hnsbn", "nv22n", "mlnon", "sipbn", "tsonn", "tspnn", "sipan", "afa7n", "afd7n", "afb7n", "sipsn", "sipdn", "afo7n", "hnsxn", "mgtmn", "mgntn", "mgotn", "mgttn", "mlnnn", "tcegn", "tmr2n", "sipwn", "siptn", "tspon", "nr02n", "tchvn", "afx7n", "nv34n", "slgan", "slgbn", "slgwn", "nr34n", "nzxsn", "nr33n", "nn32n", "nr32n", "nv33n", "sipcn", "nzx2n", "nv12n", "slgnn", "tm2vn", "sipzn", "cc67n", NULL};
static const char *const opponent_pool_2[] = {"mgaln", "tsoan", "mecln", "tsoon", "nplon", "nt33n", "ns15n", "ns14n", "tsgtn", "acoen", "afc7n", "ns23n", "tsorn", "tsprn", "n18nn", "hpnen", "hinrn", "n180n", "hpnvn", "hprvn", "afr7n", "mftnn", "nt32n", "nzx3n", "nzxvn", "mfton", "mftxn", "ssvxn", "ssv4n", "ns13n", "hinsn", "acosn", "tchsn", "n432n", "tmrln", "mgnon", "mgton", "mgoon", "tm2sn", NULL};
static const char *const opponent_pool_3[] = {"hcvon", "nm32n", "mftgn", "texvn", "tceln", "mftrn", "hpren", "mmgon", "hcrxn", "hcvrn", "nq14n", "nq15n", "hacsn", "nprin", "mmgrn", "hdesn", "arodn", "aminn", "amisn", "altsn", "npron", "amivn", "tlevn", "hcfon", "tstln", "ttrnn", "amian", "tlvon", "ttron", "hdern", "hcvnn", "nq23n", "hcfnn", "hdegn", "mgagn", "n18sn", "nq13n", "hacwn", "an16n", "as16n", "av16n", "hdeln", "ademn", "adgln", "adlxn", NULL};
static const char *const opponent_pool_4[] = {"hinrn", "hpnvn", "mecln", "hcrxn", "mftnn", "hcvon", "tlevn", "nprin", "hcvrn", "tstln", "altsn", "hdesn", "tceln", NULL};
static const char *const opponent_pool_5[] = {"tspnn", "afd7n", "ns15n", "ns14n", "tspon", "ns23n", "nzxsn", "n180n", "n18nn", "afc7n", "ttron", "tlvon", NULL};
static const char *const opponent_pool_6[] = {"mgtmn", "siprn", "mlnon", "sipcn", "nr34n", "mlnnn", "tcegn", "nplon", "slgan", "ssvxn", NULL};
static const char *const opponent_pool_7[] = {"hnsrn", "tspnn", "afd7n", "nv34n", "nn32n", "mlnon", "tchvn", "hcvnn", NULL};
static const char *const opponent_pool_8[] = {"hnsnn", "t-rdn", "sipbn", "afa7n", "nr34n", "mlnnn", NULL};
static const char *const opponent_pool_9[] = {"hinrn", "hcvon", "hcvrn", "tlvon", "ttron", "tlevn", "ttrnn", "h-rxn", "mmgrn", "ademn", "mmgon", "tstln", NULL};
static const char *const opponent_pool_10[] = {"sipxr", "nr32r", "dvprr", "ccrvr", "ccrcr", "dvpgr", "mgntr", "ccamr", "mlnnr", "n-00r", "dcphn", NULL};
static const char *const opponent_pool_11[] = {"afa7r", "vgrfr", "afd7r", "tspnr", "hnsnr", "tspor", "vcrbr", "vgr5r", "ld7cr", "ld7vr", "acoer", NULL};
static const char *const opponent_pool_12[] = {"dvpgr", "ccrvr", "ccrcr", "dvprr", "vgrfr", "vcrbr", "ld7cr", "ld7vr", "ccamr", "vgr5r", "dcphn", NULL};
static const char *const opponent_pool_13[] = {"nv34n", "mgntn", "tspnn", "hnssn", "tsoan", "tspon", "tmr2n", "nzx2n", "acoen", NULL};
static const char *const opponent_pool_14[] = {"tstln", "tmrln", "hcfon", "tlevn", "ademn", "mmgon", "hcvnn", "mmgrn", "nq15n", NULL};
static const char *const opponent_pool_15[] = {"sipcn", "tmr2n", "n18nn", "ns15n", "nt33n", "mftnn", "mecln", "hinrn", "hpnvn", "hcvrn", NULL};
static const char *const opponent_pool_16[] = {"hnsnn", "vgr5n", "dvpgn", "mgtmn", "tspnn", "nv34n", "sipbn", "mlnnn", NULL};
static const char *const opponent_pool_17[] = {"mgntr", "sipxr", "nr32r", "tcegr", "tsplr", "hnslr", "nl33r", "mlnnr", "npror", "hacsr", "texvr", "altsr", NULL};
static const char *const opponent_pool_18[] = {"nr32r", "mgntr", "hnslr", "tsplr", "sipxr", "nl33r", "tcegr", "mlnnr", "npror", "texvr", "hacsr", "altsr", NULL};
static const char *const opponent_pool_19[] = {"mgntr", "nr32r", "tsplr", "hnslr", "nl33r", "sipxr", "tcegr", "npror", "mlnnr", "texvr", "hacsr", "altsr", NULL};
static const char *const opponent_pool_20[] = {"tspnn", "afd7n", "nv34n", "hnsrn", "nn32n", "mlnon", "tchvn", "hcvnn", NULL};
const char *const *const arcade_opponents[] = {opponent_pool_1, opponent_pool_2, opponent_pool_3, NULL};

static const RACE_EVENT race_events[22] = {
    {{"mini", "testline", "short"},                                                {45760, 74434, 83068},                        {1500, 3000, 1000, 500, 400, 300, 200, 15000},            opponent_pool_14, {"a-emn"},          2,  3, 1},
    {{"autumn", "shortway", "mountain"},                                           {81918, 56996, 93163},                        {2500, 7000, 5000, 2000, 1000, 700, 500, 20000},          opponent_pool_15, {"c-30n"},          2,  3, 1},
    {{"circuit", "test_in2", "highway", "mountain"},                               {110025, 75621, 82872, 86853},                {5000, 10000, 7000, 3000, 2000, 1000, 500, 25000},        opponent_pool_16, {"t-hvr"},          3,  4, 1},
    {{"testline", "mountain", "circuit", "highway", "test_in2", "outbahn"},        {54315, 80830, 101611, 77239, 70114, 112595}, {10000, 20000, 10000, 5000, 3000, 2000, 1000, 50000},     opponent_pool_17, {0},                3,  6, 0},
    {{"rev_mini", "rev_short", "rev_shortway", "rev_test_in2", "outbahn"},         {41634, 75375, 60370, 87368, 136110},         {10000, 50000, 10000, 5000, 4000, 2000, 500, 100000},     opponent_pool_8,  {"t-pnn", "s-pbn"}, 5,  5, 2},
    {{"rev_testline", "rev_circuit", "rev_shortway", "rev_autumn", "rev_outbahn"}, {57427, 105212, 57097, 73712, 116744},        {10000, 50000, 30000, 20000, 10000, 5000, 1000, 100000},  opponent_pool_7,  {"n-32n", "t-ron"}, 5,  5, 2},
    {{"rev_mini", "shortway", "rev_test_in2"},                                     {40648, 57888, 84116},                        {2000, 5000, 3000, 2500, 2000, 1000, 500, 10000},         opponent_pool_9,  {"a-ian", "h-vrn"}, 2,  3, 2},
    {{"rev_test_in2", "short", "outbahn"},                                         {86030, 73670, 134866},                       {1500, 5000, 2000, 1500, 1000, 500, 300, 10000},          opponent_pool_4,  {"t-eln", "h-rxn"}, 2,  3, 2},
    {{"rev_short", "test_in2", "rev_circuit"},                                     {72579, 83398, 120292},                       {1500, 5000, 2000, 1500, 1000, 500, 300, 10000},          opponent_pool_5,  {"n-18n", "n-13n"}, 2,  3, 2},
    {{"rev_mountain", "circuit", "rev_highway"},                                   {92799, 116627, 86861},                       {1500, 5000, 2000, 1500, 1000, 500, 300, 10000},          opponent_pool_6,  {"s-v4n", "m-nnn"}, 2,  3, 2},
    {{"testline"},                                                                 {72393},                                      {500, 1000, 500, 400, 300, 200, 100, 0},                  opponent_pool_2,  {0},                2,  1, 0},
    {{"short"},                                                                    {78750},                                      {500, 1000, 500, 400, 300, 200, 100, 0},                  opponent_pool_2,  {0},                2,  1, 0},
    {{"mini"},                                                                     {45560},                                      {500, 1000, 500, 400, 300, 200, 100, 0},                  opponent_pool_3,  {0},                2,  1, 0},
    {{"mountain"},                                                                 {101287},                                     {500, 1000, 500, 400, 300, 200, 100, 0},                  opponent_pool_1,  {0},                2,  1, 0},
    {{"test_in2"},                                                                 {95039},                                      {500, 1000, 500, 400, 300, 200, 100, 0},                  opponent_pool_3,  {0},                2,  1, 0},
    {{"testline", "speed", "rev_testline"},                                        {54700, 62115, 55969},                        {5000, 15000, 10000, 5000, 2000, 1000, 500, 30000},       opponent_pool_13, {"t-oan", "l-7cn"}, 2,  3, 2},
    {{"rev_mountain", "highway", "testline", "rev_short", "outbahn"},              {82830, 79135, 55870, 62135, 116100},         {3000, 10000, 7000, 5000, 2000, 1000, 500, 20000},        opponent_pool_10, {"m-tor", "d-pgr"}, 3,  5, 2},
    {{"rev_mountain", "highway", "testline", "rev_short", "outbahn"},              {83601, 80237, 56841, 63588, 116171},         {3000, 10000, 7000, 5000, 2000, 1000, 500, 20000},        opponent_pool_11, {"h-err", "v-rbr"}, 3,  5, 2},
    {{"rev_mountain", "highway", "testline", "rev_short", "outbahn"},              {82831, 79135, 56841, 63991, 116100},         {3000, 10000, 7000, 5000, 2000, 1000, 500, 20000},        opponent_pool_12, {"a-a7r", "d-phr"}, 3,  5, 2},
    {{"circuit"},                                                                  {104477},                                     {20000, 300000, 200000, 150000, 100000, 50000, 10000, 0}, opponent_pool_18, {"t-plr"},          60, 1, 1},
    {{"outbahn"},                                                                  {116439},                                     {20000, 150000, 100000, 50000, 30000, 20000, 10000, 0},   opponent_pool_19, {"n-15r"},          30, 1, 1},
    {{"rev_outbahn"},                                                              {120448},                                     {20000, 150000, 100000, 50000, 30000, 20000, 10000, 0},   opponent_pool_20, {"n-33n"},          30, 1, 1},
};

const RACE_EVENT *current_race_event(void)
{
    uint32 event = race_status.launch.event;
    if (event >= 22)
        game_failure("event index", event);
    return &race_events[event];
}

/* GTMAIN.EXE 80022164 */
void race_cars_invalidate(void)
{
    race_resources.models_loaded = 0;
}

/* GTMAIN.EXE 80024D38 */
sint32 race_track_invalidate(void)
{
    race_resources.track = 0xFFFFFFFF;
    return -1;
}

/* GTMAIN.EXE 8002CE4C */
void race_text_bind(const uint8 *items)
{
    static const uint8 standard[] = {1, 3, 0};
    pause_menu.items = items ? items : standard;
}

/* GTMAIN.EXE 80031DCC */
void race_effects_load(uint32 mode)
{
    race_instrument_load(&race_effects, 0x1010, mode);
}

/* GTMAIN.EXE 800274EC */
sint32 race_track_find(const char *const *names, const char *name)
{
    for (uint32 index = 0; names[index]; ++index)
    {
        if (!strcmp(names[index], name))
            return index;
    }
    return -1;
}

/* GTMAIN.EXE 8002756C */
sint32 race_track_index(uint32 track)
{
    const char *name = race_course_name_get(track);
    if (!strncmp(name, "arcade_", 7))
        name += 7;
    return race_track_find(arcade_courses, name);
}

/* GTMAIN.EXE 800275F0 */
sint32 race_arcade_track(uint32 track)
{
    char name[32] = "arcade_";
    strcat(name, race_course_name_get(track));
    return course_name_find(name);
}

/* GTMAIN.EXE 80024D48 */
sint32 race_track_load(uint32 track)
{
    const char *resource;
    uint32 previous = race_resources.track;
    uint8 directory[4096];
    if (previous == track)
        return previous;
    race_resources.track = track;
    race_cars_invalidate();
    printf("Loading: %d(%s) - %s\n", (sint32)track, race_course_name_get(track), catalog_course(track)->title);
    resource = course_file_environment();
    ARCHIVE_TABLE table = archive_open(resource, directory, sizeof(directory));
    TEXTURE_SET textures = texture_records_load(resource, &table, track * 2);
    if (textures.entries)
        temp_release(textures.entries);
    uint32 index = track * 2 + 1;
    ARCHIVE_SECTION section = archive_section(&table, index);
    uint8 *data = archive_read_section(resource, &table, index);
    return course_resource_bind(data, section.size);
}

/* GTMAIN.EXE 800221E8 */
sint32 race_cars_load(void)
{
    uint32 count = race_roster.configured_count, mode = race_status.launch.run_mode;
    race_roster.slot_count = ROSTER_CAPACITY;
    race_roster.active_count = (sint16)count;
    if (mode == 1 && race_status.records[1].config.car_count)
        race_roster.active_count = (sint16)(count + 1);
    if (race_roster.active_count > ROSTER_CAPACITY)
        game_failure("race car count", (uint32)race_roster.active_count);
    if (race_resources.models_loaded)
    {
        race_saved_flag();
        return 0;
    }
    race_resources.models_loaded = 1;
    race_resources.palettes_loaded = 0;
    roster_initialize();
    race_course_car_filter();
    uint8 *directory = temp_acquire(20480);
    ARCHIVE_TABLE table = car_archive_open(directory, 20480);
    roster_decode_models(&table, race_roster.active_count, car_models, ROSTER_CAPACITY);
    temp_release(directory);
    race_saved_flag();
    return 1;
}

/* GTMAIN.EXE 80022468 */
sint32 race_car_palettes(uint32 track)
{
    sint32 value = race_resources.palettes_loaded, index = 0;
    const COURSE_LIGHTING *lighting;
    uint8 input[512], output[512];
    PSX_RECT rectangle;
    if (value)
        return value;
    race_resources.palettes_loaded = 1;
    lighting = course_entry(track);
    while (index < race_roster.active_count)
    {
        const RACE_CAR_ENTRY *car = &race_roster.cars[index];
        uint32 location = car->clut, row = location >> 6;
        rectangle.x = (sint16)((location & 63) << 4);
        rectangle.y = (sint16)row;
        rectangle.w = 64;
        rectangle.h = 4;
        StoreImage(&rectangle, (uint32 *)input);
        DrawSync(0);
        car_palette_tint(output, input, &lighting->tints[2], car->tint_masks);
        rectangle.y = (sint16)row;
        LoadImagePSX(&rectangle, (uint32 *)output);
        DrawSync(0);
        car_palette_tint(output, input, &lighting->tints[1], car->tint_masks);
        rectangle.y = (sint16)(row + 4);
        LoadImagePSX(&rectangle, (uint32 *)output);
        DrawSync(0);
        car_palette_tint(output, input, &lighting->tints[0], car->tint_masks);
        rectangle.y = (sint16)(row + 8);
        LoadImagePSX(&rectangle, (uint32 *)output);
        DrawSync(0);
        ++index;
        value = index < race_roster.active_count;
    }
    return value;
}

/* GTMAIN.EXE 80027430 */
sint32 race_session_prepare(void)
{
    sint32 result;
    race_session.record_enabled = 0;
    race_session.replay = 0;
    result = race_session_loop();
    if (result == 2)
    {
        race_session.replay = 1;
        race_session_loop();
    }
    return result;
}

/* GTMAIN.EXE 8002BBD4 */
sint32 race_session_loop(void)
{
    FRAME_SCENE scene;
    uint32 restarted = 0;
    sint32 value, selection;
restart:
    scene = (FRAME_SCENE){.before_prepare = race_ordering_reset, .step = race_step, .after_swap = race_frame_finish};
    race_buffers_bind();
    race_scene_nodes_bind();
    race_configuration_snapshot();
    race_message_tables_prepare();
    race_resources_load();
    race_updates_reset();
    race_cars_initialize();
    license_menu_initialize();
    race_stream_prepare();
    race_pad_contexts_reset();
    race_pause_menu_measure();
    race_labels_prepare();
    race_overlay_textures_load();
    if ((uint32)race_status.launch.run_mode == 3)
    {
        if ((uint32)race_status.launch.variant == 2)
            goto select;
    }
    else if (((uint32)race_status.launch.run_mode == 1 || (uint32)race_status.launch.run_mode == 5) && !restarted && !race_session.replay)
    {
        if ((uint32)race_status.launch.exec_mode == 2)
            goto select;
    }
frame:
    race_stream_resume();
    race_buffers_bind();
    race_scene_nodes_bind();
    race_background_draw(0, 0, 0, 0);
    frame_enabled(race_session.frame_interval);
    race_session.action = 0;
    race_display_clear();
    value = frame_run(&scene);
    race_display_clear();
    race_audio_stop_wait();
    race_rumble_clear();
    if (value != 5)
        goto done;
select:
    race_session.paused = 0;
    restarted = 1;
    race_track_invalidate();
    car_archive_records_load();
    selection = pit_menu_run(((sint8)race_session.results_panel));
    if (selection < 0)
    {
        value = selection == -1 ? 7 : 4;
        goto done;
    }
    if (selection == 1)
    {
        value = 3;
        goto done;
    }
    if (selection > 2)
    {
        value = 4;
        goto done;
    }
    player_configuration_build();
    race_track_load(race_session.course);
    race_sound_banks_update();
    race_selected_vehicle_initialize();
    race_updates_reset();
    race_overlay_textures_load();
    if ((uint32)race_status.launch.run_mode == 1 || (uint32)race_status.launch.run_mode == 5)
    {
        race_session_save();
        goto restart;
    }
    goto frame;
done:
    if (value == 7)
        event_results_begin();
    race_session_save();
    race_result_snapshot_store();
    return value;
}

static sint32 session_panel_run(uint32 mode)
{
    switch (mode)
    {
        case 0:
            return menu_quick_end_mode3(1);
        case 1:
            return trial_mode4_continue(1);
        case 2:
            return two_player_continue(1);
        default:
            return alternate_trial_mode8_continue(1);
    }
}

/* GTMAIN.EXE 80027640 */
sint32 race_session_enter(void)
{
    uint32 first, mode;
    sint32 value, branch;
    race_effects_load(0);
    race_status.records[0].config.assists = race_status.profile.options.arcade;
    mode = race_status.launch.run_mode;
    race_session.course = race_status.launch.event;
    if (mode == 0 || mode == 1)
    {
        race_session.course = (uint8)race_arcade_track(race_session.course);
        race_session.event_index = (uint8)race_track_index(race_session.course);
        if (!mode)
        {
            race_roster.configured_count = ROSTER_CAPACITY;
            race_arcade_roster();
        }
        else
        {
            race_session.laps = (uint16)2;
            race_roster.configured_count = 1;
            race_record_context_check();
            roster_reset();
        }
        race_driver_configurations(1, mode, 3);
        race_track_invalidate();
        race_header_update(0);
        if (mode == 1)
        {
            static const uint8 pause_actions_ghost[] = {1, 7, 3, 0};
            race_text_bind(pause_actions_ghost);
            race_track_load(race_session.course);
            race_cars_load();
            race_car_palettes(race_session.course);
            if (trial_mode4_course_options() == -1)
                return -1;
        }
    }
    else if (mode == 2)
    {
        race_session.players[0].grid_pos = 0;
        race_session.players[1].grid_pos = 1;
        two_player_course_select();
        first = race_status.profile.options.arcade_laps;
        race_roster.configured_count = 2;
        race_session.laps = battle_laps(first);
        roster_reset();
        race_driver_configurations(1, 2, 3);
        race_track_invalidate();
        race_header_update(0);
    }
    else if (mode == 6)
    {
        uint32 course = race_session.course;
        race_session.frame_interval = 1;
        race_status.launch.run_mode = 1;
        race_session.event_index = (uint8)arcade_course_index(course);
        race_session.laps = (uint16)2;
        race_record_context_check();
        race_roster.configured_count = 1;
        roster_reset();
        race_driver_configurations(1, 1, 3);
        race_track_invalidate();
        race_header_update(0);
    }
    else
        return 1;
setup:
    if (!mode)
    {
        race_session.players[0].grid_pos = 5;
        race_cars_invalidate();
        race_session.laps = (uint16)2;
        race_roster.configured_count = ROSTER_CAPACITY;
        race_status.launch.variant = 1;
        arcade_best_times_load();
        if (race_session_prepare() != 4)
        {
            value = race_results_commit();
            if (value)
                return value;
        }
    }
    else if (mode == 1)
    {
        race_driver_setup_if_needed(1);
        race_session.players[0].grid_pos = 0;
        arcade_rankings_load(0);
        if (race_session_prepare() != 4)
            arcade_rankings_commit(0);
    }
    else if (mode == 2)
    {
        two_player_times_reset();
        if (race_session_prepare() != 4)
            two_player_result_show();
    }
    else
    {
        race_session.players[0].grid_pos = 0;
        arcade_rankings_load(1);
        if (race_session_prepare() != 4)
            arcade_rankings_commit(1);
    }
    for (;;)
    {
        branch = session_panel_run(mode);
        if (branch == -1)
            return -1;
        if (branch)
            goto setup;
        race_session.replay = 1;
        race_session_loop();
    }
}

/* GTMAIN.EXE 80028598 */
sint32 race_session_restore(void)
{
    RACE_REPLAY *record = &race_status.records[0];
    REPLAY_CONFIG *config = &record->config;
    race_session.timing.total_time = record->times.total;
    memcpy(race_session.timing.lap_times, record->times.laps, sizeof(record->times.laps));
    race_session.course = (uint8)config->course;
    memcpy(race_roster.selections, config->selections, sizeof(config->selections));
    race_session.players[0].car_id = config->car_id[0];
    race_session.players[1].car_id = config->car_id[1];
    memcpy(race_roster.setup, config->setup, sizeof(race_roster.setup));
    race_status.launch.event = config->event;
    race_status.launch.race = config->race;
    race_status.launch.choices = config->choices;
    race_session.players[1].grid_pos = 1;
    race_session.frame_interval = config->frame_interval;
    race_status.launch.run_mode = config->run_mode;
    race_status.launch.exec_mode = config->exec_mode;
    race_status.launch.variant = config->variant;
    race_session.players[0].grid_pos = config->grid_position;
    race_roster.configured_count = config->car_count;
    race_session.laps = config->laps;
    race_effects_load((uint32)race_status.launch.run_mode == 4);
    race_header_update(0);
    if (race_status.launch.exec_mode == 1)
        race_session.event_index = (uint8)race_track_index(race_session.course);
    if ((uint32)race_status.launch.run_mode == 4)
        course_route_caption_update();
    else if ((uint32)race_status.launch.run_mode == 5)
        trial_caption_select(race_status.launch.variant);
    race_driver_configurations(3, race_status.launch.run_mode, config->section);
    race_session.replay = 1;
    return race_session_loop();
}

uint16 battle_laps(uint32 selection)
{
    static const uint8 laps[10] = {1, 2, 3, 5, 7, 10, 15, 20, 30, 0};
    if (selection >= 10)
        game_failure("battle lap selection", selection);
    return laps[selection];
}
