#include "batch.h"
#include "game_draft_agent3_support.h"

/* Unverified draft from complete exported pseudocode with guest address operations */
/* TODO Provisional raw argument types and nonstandard callee result carriers need integration review */
/* Original: GTMAIN.EXE:sub_80019F10. */ uint32 gt_draft_80019F10(void)
{
    ResetCallbackPSX();
    uint32 cd_result = gtmain_cd_init();
    gtmain_sound_init(cd_result);
    /* Native startup does not install or patch the guest BIOS card driver */
    gtmain_pad_init();
    gtmain_graph_reset(3u);
    InitGeom();
    gtmain_frame_init(1u);
    gtmain_frame_events_init();
    {
        PsxTimerState timers;
        psx_root_counter_poll();
        psx_timers_export(&timers);
        timers.target[2] = 0xFFFF;
        if (!psx_timers_import(&timers))
        {
            gt_draft_failure("native timer 2 target", 0x1F801128);
        }
    }
    gtmain_sound_saved_data_init(0x800C4C00u);
    w_u32((uint32)(0x800B3908u), (uint32)((sint32)(0x80019EE8u)));
    w_u32((uint32)(0x800B390Cu), (uint32)((sint32)(0u - (uint32)(1))));
    gtmain_frame_callback_insert(0x800B3900u);
    gtmain_sound_sequence_init();
    gtmain_sound_tempo(60u);
    w_u16(0x800B59A0u, 60u);
    gtmain_sound_reverb(4u, 0u, 0u);
    gtmain_sound_reverb_enable(1u);
    gtmain_resource_init(0x8008B848u, 0x800C0BF0u, 0x4000u);
    return gtmain_messages_init();
}
