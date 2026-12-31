#include "game_cd_command.h"
#include "game_first2_registry.h"
#include "psx_spu.h"
#include <string.h>

__declspec(noreturn) void gt_draft_failure(const char *boundary, uint32 address);


typedef struct GTNativeCdCompletion {
    CdlCB callback;
    uint8 status;
    uint8 response[8];
} GTNativeCdCompletion;

static GTNativeCdCompletion native_completions[8];
static uint32 native_completion_read, native_completion_count, native_polling;

static void gtmain_cd_completion_queue(CdlCB callback, sint32 status, const uint8 response[8])
{
    GTNativeCdCompletion *event;
    if (!callback) return;
    if (native_completion_count == 8u)
        gt_draft_failure("Native CD completion queue extent", 0x8007A2E4u);
    event = &native_completions[(native_completion_read + native_completion_count) % 8u];
    event->callback = callback;
    event->status = (uint8)status;
    memcpy(event->response, response, 8u);
    ++native_completion_count;
}

static sint32 gtmain_cd_control_native(uint8 command, uint8 *parameter)
{
    uint8 response[8] = { 0 };
    CdlCB callback;
    sint32 accepted, completion;
    if (command == 19u || command == 20u) {
        CdlLOC toc[100];
        sint32 tracks;
        uint32 track = 0;
        gt_project_disc_toc_bind();
        tracks = CdGetToc2(1, toc);
        if (tracks <= 0 || tracks >= 100)
            gt_draft_failure("Native mounted disc TOC extent", 0x8007A2E4u);
        if (command == 20u) {
            if (!parameter || (parameter[0] & 15u) > 9u || (parameter[0] >> 4) > 9u)
                gt_draft_failure("Native GetTD BCD track argument", 0x8007A2E4u);
            track = (parameter[0] >> 4) * 10u + (parameter[0] & 15u);
            if (track > (uint32)tracks)
                gt_draft_failure("Native GetTD track outside mounted TOC", 0x8007A2E4u);
        }
        callback = CdSyncCallback(NULL);
        accepted = CdControl(1u, NULL, response);
        completion = CdSync(0, NULL);
        CdSyncCallback(callback);
        if (accepted) {
            if (command == 19u) {
                response[1] = 1u;
                response[2] = (uint8)(((uint32)tracks / 10u) * 16u + (uint32)tracks % 10u);
            } else {
                response[1] = toc[track].minute;
                response[2] = toc[track].second;
            }
        }
    } else {
        /* Deliver actual completion after the caller publishes its next state */
        callback = CdSyncCallback(NULL);
        accepted = CdControl(command, parameter, response);
        completion = CdSync(0, NULL);
        CdSyncCallback(callback);
    }
    gtmain_cd_completion_queue(callback, completion, response);
    return accepted;
}

sint32 gtmain_cd_sector_native(void *destination, sint32 words)
{
    return CdGetSector(destination, words);
}

void gtmain_cd_native_poll(void)
{
    if (native_polling) return;
    native_polling = 1u;
    if (native_completion_count) {
        GTNativeCdCompletion event = native_completions[native_completion_read];
        native_completion_read = (native_completion_read + 1u) % 8u;
        --native_completion_count;
        event.callback(event.status, event.response);
    }
    native_polling = 0u;
}

sint32 gtmain_cd_command_native(uint8 command, uint8 *parameter)
{
    return gtmain_cd_control_native(command, parameter);
}























static sint32 gtmain_cd_control_guest(uint8 command, uint32 parameter)
{
    return gtmain_cd_control_native(command, parameter ? psx_addr(parameter, 1u) : 0);
}

/* GTMAIN.EXE 8007A2E4 */
/* Original: GTMAIN.EXE:sub_8007A2E4. */ sint32 gtmain_cd_command(uint8 command, uint32 parameter)
{
    FUNCTION_MARKER(0x8007A2E4, "GTMAIN.EXE");
    return gt_cd_command_publish(command, parameter, 0x800C00BC, gtmain_cd_control_guest);
}

















/* GTMAIN.EXE 80079F10 */
sint32 gtmain_cd_stream_can_read(uint32 state)
{
    /* original occurrences
     * GTEND.EXE:0x80015BE4
     * GTMAIN.EXE:0x80079F10
     * GTMENU.EXE:0x80035C84
     * GTOS.EXE:0x8002C878
     * SCUS_941.94:0x80012930
     */
    return state == 0u || state - 1u < 8u;
}







sint32 gt_cd_command_publish(uint8 command, uint32 parameter, uint32 command_slot,
    sint32 (*dispatch)(uint8 command, uint32 parameter))
{
    w_u8(command_slot, command);
    w_u32(command_slot - 4u, parameter);
    return dispatch(command, parameter);
}
