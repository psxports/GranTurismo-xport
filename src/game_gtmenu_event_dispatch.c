#include "batch.h"

void gtmenu_event_callback_invoke(uint32 callback, uint32 event)
{
    switch (callback) {
    case 0x8001499C: sub_8001499C(event); return;
    case 0x800167DC: gtmenu_model_info_event(event); return;
    case 0x800198D4: sub_800198D4(event); return;
    case 0x80019924: sub_80019924_gtmenu(event); return;
    case 0x8001A488: sub_8001A488(event); return;
    case 0x8001F70C: gtmenu_model_detail_event(event); return;
    case 0x8001FDA4: gtmenu_model_info_actions_event(event); return;
    case 0x800200E4: gtmenu_model_more_event(event); return;
    case 0x80020CC4: gtmenu_confirmation_event(event); return;
    case 0x80026874: gtmenu_used_sell_event(event); return;
    case 0x80026FB0: gtmenu_car_wash_event(event); return;
    case 0x800289A4: gtmenu_race_info_event(event); return;
    default:
        gt_draft_failure("GTMENU event callback target", callback);
        return;
    }
}
