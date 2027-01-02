#include <string.h>
#include <stdio.h>

#include "game_state.h"
#include "game_services.h"
#include "hd.h"

/* GTMAIN.EXE 8002332C */
uint32 race_phase_hud_draw(void)
{
    uint8 *ordering = render_layers.race_hud.current;
    uint32 indication;
    switch ((uint32)race_session.phase)
    {
        case 6u:
        case 9u:
            race_label_font3_draw(ordering, 68, 0x00808080, 1);
            break;
        case 7u:
        case 8u:
            race_results_panel_draw(ordering, 0, 1);
            return 1;
        case 10u:
            race_results_panel_draw(ordering, 0, 0);
            return 1;
        case 11u:
            race_results_panel_draw(ordering, 1, 0);
            return 1;
        case 12u:
            race_results_panel_draw(ordering, 2, 0);
            return 1;
        case 13u:
            race_results_panel_draw(ordering, 2, 1);
            return 1;
        default:
            break;
    }
    indication = race_status.launch.variant;
    race_labels_draw(ordering, 68, indication, indication == 2);
    race_times_draw(ordering);
    race_record_label_draw();
    race_driver_hud_draw(ordering);
    indication = race_status.launch.event;
    if (indication >= 19 && indication < 22)
        return race_meter_panel_draw(ordering, 216, 192, race_session.vehicles);
    return indication < 19;
}

/* GTMAIN.EXE 80025FCC */
uint32 race_standard_hud_draw(void)
{
    sint32 mode = (sint16)race_session.phase;
    uint8 *ordering = render_layers.race_hud.current;
    if (mode == 6 || mode == 7)
        race_label_font3_draw(ordering, 68, 0x00808080, 1);
    else if (mode >= 8 && mode < 10)
    {
        race_time_roster_draw(ordering, 68, (sint32)((uint32)race_session.result_timer << 16) >> 19);
        race_label_panel_draw(ordering, 15, 112);
        race_screen_rectangle_draw(ordering);
        return 1;
    }
    race_labels_draw(ordering, 68, race_status.launch.variant, 0);
    race_times_draw(ordering);
    race_record_label_draw();
    return race_driver_hud_draw(ordering);
}

/* GTMAIN.EXE 8002CD1C */
uint32 race_pad_present(uint32 controller)
{
    return pad_packet(controller << 2)[0] == 0;
}

/* GTMAIN.EXE 8002FAA0 */
void race_status_draw(uint8 *ordering, sint32 y, RACE_VEHICLE *car)
{
    uint32 color;
    sint32 label;
    if (!(sint16)race_session.phase)
    {
        color = 8421504;
        label = -1;
        switch (car->dynamics.event)
        {
            case 1:
                color = 128;
                label = 4;
                break;
            case 4:
                color = 32896;
                label = 6;
                break;
            case 5:
                color = 0x8000;
                label = 7;
                break;
            case 6:
                color = 0x8000;
                label = 8;
                break;
            case 0xB:
                color = 8421504;
                label = 5;
                break;
            default:
                break;
        }
        if (label >= 0)
        {
            race_label_font2_draw(ordering, y, color, label);
            race_timing_flag_clear();
        }
    }
}

/* GTMAIN.EXE 80030BF0 */
uint32 race_result_confirm_pressed(void)
{
    return (driver_pads[0].buttons.pressed & 0x6000) != 0;
}

/* GTMAIN.EXE 8002CD40 */
uint32 race_check_controllers(void)
{
    uint8 count;
    if (race_session.replay == 1)
    {
        pause_menu.disconnected[0] = 0;
        pause_menu.disconnected[1] = 0;
        return 1;
    }
    if (race_pad_present(0))
        pause_menu.disconnected[0] = 0;
    else
    {
        count = (uint8)(pause_menu.disconnected[0] + 1);
        pause_menu.disconnected[0] = count;
        if ((sint8)count >= 3)
        {
            pause_menu.disconnected[0] = 3;
            race_session.paused = 1;
            return 0;
        }
    }
    if (race_status.launch.run_mode != 2)
        return 1;
    if (race_pad_present(1))
    {
        pause_menu.disconnected[1] = 0;
        return 1;
    }
    count = (uint8)(pause_menu.disconnected[1] + 1);
    pause_menu.disconnected[1] = count;
    if ((sint8)count < 3)
        return 1;
    pause_menu.disconnected[1] = 3;
    race_session.paused = 1;
    return 0;
}

/* GTMAIN.EXE 8002F8CC */
void race_labels_center(sint32 font, RACE_LABEL *labels, uint32 count)
{
    for (uint32 index = 0; index < count; ++index)
    {
        sint32 width = font_string_width_measure(font, labels[index].text);
        labels[index].x = (sint16)((320 - width) / 2);
    }
}

RACE_CAPTIONS race_captions;

/* GTMAIN.EXE 8002F960 */
void race_labels_prepare(void)
{
    static const char *const status_labels[] = {
        race_messages.resume,
        race_messages.replay,
        race_messages.test_results,
        race_messages.press_button,
        race_messages.wrong_way,
        race_messages.changing_tires,
        race_messages.rev_up,
        race_messages.ready,
        race_messages.go,
    };
    static const char *const headings[] = {
        race_messages.start, race_messages.finish, race_messages.replay, race_messages.test_run, race_messages.qualify, race_captions.session, race_captions.course, race_messages.finals, race_messages.time_trial, race_messages.trial_heading, race_messages.standing_quarter, race_messages.standing_km, race_messages.max_speed, race_messages.winner, race_captions.car, race_messages.results, race_messages.test_results, race_messages.finals_results, race_messages.point_ranking, race_messages.pass, race_messages.fail,
    };
    for (uint32 i = 0; i < 9; ++i)
    {
        race_captions.status_labels[i].text = status_labels[i];
    }
    for (uint32 i = 0; i < 21; ++i)
    {
        race_captions.headings[i].text = headings[i];
    }
    race_labels_center(2, race_captions.status_labels, 9);
    race_labels_center(3, race_captions.headings, 21);
}

/* GTMAIN.EXE 8002FDCC */
sint32 race_record_text_draw(uint32 indication, const char *text)
{
    uint8 *ordering = render_layers.race_hud.current;
    race_text_color_set(128);
    text_font(2);
    race_text_draw(ordering, 120, 66, text);
    return (sint32)strlen(text);
}

/* GTMAIN.EXE 8002FE20 */
uint32 race_signed_text_draw(char *text)
{
    sint32 original = (sint8)text[0], replacement = original;
    uint32 result;
    uint8 *ordering = render_layers.race_hud.current;
    uint32 first_color = 0x00808080, second_color = 0x00808080;
    if (original == '+')
    {
        first_color = 0x00008080;
        second_color = 0x00008000;
        replacement = '-';
    }
    else if (original == '-')
    {
        first_color = 0x00008000;
        second_color = 0x00008080;
        replacement = '+';
    }
    text_font(1);
    race_text_color_set(first_color);
    if (race_session.split_screen)
    {
        race_text_draw(ordering, 120, 82, text);
        text[0] = (char)replacement;
        race_text_color_set(second_color);
        result = race_text_draw(ordering, 120, 190, text);
        text[0] = (char)original;
    }
    else
    {
        result = race_text_draw(ordering, 120, (sint16)((sint16)race_session.phase ? 106 : 82), text);
    }
    return result;
}

/* GTMAIN.EXE 8002FF48 */
sint32 race_banner_draw(void)
{
    sint32 result = 1;
    if (race_session.replay == 1)
    {
        result = (sint8)race_session.timing.replay_blink;
        if (result >= 0)
        {
            text_font(1);
            race_text_color_set(0x00808080);
            result = font_string_draw(render_layers.race_hud.current, 16, 216, race_messages.replay);
        }
    }
    return result;
}

/* GTMAIN.EXE 800300A0 */
sint32 race_label_font2_draw(uint8 *ordering, sint32 y, uint32 color, uint32 label)
{
    if (label >= 9)
        game_failure("race label", label);
    const RACE_LABEL *entry = &race_captions.status_labels[label];
    text_font(2);
    race_text_color_set(color);
    return font_string_draw(ordering, entry->x, y, entry->text);
}

/* GTMAIN.EXE 8003011C */
sint32 race_label_font3_draw(uint8 *ordering, sint32 y, uint32 color, uint32 label)
{
    if (label >= 21)
        game_failure("race label", label);
    const RACE_LABEL *entry = &race_captions.headings[label];
    text_font(3);
    race_text_color_set(color);
    return font_string_draw(ordering, entry->x, y, entry->text);
}

/* GTMAIN.EXE 800308D0 */
uint32 race_label_panel_draw(uint8 *ordering, uint32 label, uint32 color)
{
    static const sint16 heading_box[4] = {0, 0, 320, 24};
    static const sint16 subtitle_box[4] = {0, 24, 320, 48};
    race_label_font3_draw(ordering, 12, 0x00808080, label);
    packet_rectangle_draw(ordering, heading_box, color);
    return gpu_packet_link((uintptr)packet_rectangle_draw(ordering, subtitle_box, 0));
}

/* GTMAIN.EXE 8002A500 */
uint32 course_route_caption_update(void)
{
    static const char *const classes[] = {"B", "A", "IA"};
    uint32 route = race_status.launch.event;
    if (route >= 3)
        game_failure("license class", route);
    snprintf(race_captions.route, sizeof(race_captions.route), "%s/%s-%d", race_messages.license, classes[route], race_status.launch.race + 1);
    return course_caption_copy(race_captions.route);
}

/* GTMAIN.EXE 8002C994 */
uint32 race_meter_panel_draw(uint8 *ordering, uint32 x, uint32 y, RACE_VEHICLE *source)
{
    uint32 left = x + 1, right = x + 12, row = y + 2;
    race_meter_rectangle_draw(ordering, (sint16)left, (sint16)row, (sint8)source->dynamics.wheels[0].wear_meter);
    race_meter_rectangle_draw(ordering, (sint16)right, (sint16)row, (sint8)source->dynamics.wheels[1].wear_meter);
    row = y + 17;
    race_meter_rectangle_draw(ordering, (sint16)left, (sint16)row, (sint8)source->dynamics.wheels[2].wear_meter);
    race_meter_rectangle_draw(ordering, (sint16)right, (sint16)row, (sint8)source->dynamics.wheels[3].wear_meter);
    packet_sprite_draw(ordering, x & 65535 | y << 16, 0x1F1A6280, 0x001A0010, 0);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 0x206));
}

/* GTMAIN.EXE 8002C8E4 */
uint32 race_meter_color_calculate(sint32 value)
{
    uint32 scaled = (uint32)value << 2;
    if ((sint32)scaled < -255)
        return 0;
    if ((sint32)scaled < 0)
        return (scaled + 255 & 255) << 8 | ((0 - scaled) & 255) << 16;
    if ((sint32)scaled < 256)
        return scaled & 255 | 0xFF00;
    return (scaled & 0xFC ^ 0xFF) << 8 | 0xFF;
}

/* GTMAIN.EXE 8002C944 */
uint32 race_meter_rectangle_draw(uint8 *ordering, sint16 x, sint16 y, sint32 value)
{
    sint16 corners[4];
    uint32 color;
    corners[0] = x;
    corners[1] = y;
    corners[2] = (sint16)(x + 2);
    corners[3] = (sint16)(y + 6);
    color = race_meter_color_calculate(value);
    return gpu_packet_link((uintptr)packet_rectangle_draw(ordering, corners, color));
}

static const uint32 race_icons_data[] = {
    0x000010A0, 0x03000800, 0x0003002C, 0x01F00100, 0x00010010, 0xFF001F00, 0x7B7BDE7F, 0x6318006F, 0x4A5256B5, 0x8C003DEF, 0x08294A31, 0x0018C621, 0x08421084, 0x00000421, 0x2B01DC02, 0x04010002, 0x00941A00, 0x0E000CEE, 0xE0001102, 0xAE30070F, 0x09EAAAAA, 0xAE1F0607, 0x0700FFEA, 0x07000C00, 0x07320002, 0x07084705, 0x1A070000, 0x0D070277, 0x0000BF80, 0x00000000,
};
const PACKED_TEXTURE race_icons = {race_icons_data, sizeof(race_icons_data), 272};

static const uint32 race_hud_data[] = {
    0x000010A0, 0x03000800, 0x0003002C, 0x01040160, 0x00010010, 0xFF001F00, 0x7B7BDE7F, 0x6318006F, 0x4A5256B5, 0x8C003DEF, 0x08294A31, 0x0018C621, 0x08421084, 0x00000421, 0x0006CC00, 0x5C017300, 0x00242001, 0x04EE0018, 0xE1FFFE00, 0xFEEE0001, 0x0300FEFE, 0x0D000B02, 0x0400015F, 0x051D030B, 0xEF0E0201, 0x90FF3707, 0xE0000EFF, 0x00000D00, 0xEF600F02, 0xE1E1E111, 0x26030300, 0x2457C0AC, 0xCA753222, 0x1D002905, 0x0115E51C, 0x01210001, 0x457ACE0E, 0x53222220, 0x4711ECA7, 0x0005EEE1, 0x2602EE48, 0x11136ADF, 0x2222C021, 0xFDA63212, 0x1B004705, 0xFE000109, 0xAD2C011E, 0x40111136, 0x21222222, 0x4705DA63, 0x07AA5EAE, 0x47008F80, 0x0A010300, 0x11450049, 0x12110140, 0x04941211, 0x24EF9180, 0x4601E511, 0x4701E515, 0x1100149E, 0x10111222, 0x84211121, 0x4703E941, 0xAAAAAAA0, 0x098F8006, 0xE1EE7301, 0x215A0C00, 0x95003122, 0x68A20DCA, 0x98122123, 0x01EFFFA6, 0x80042681, 0x00E1EE8F, 0x15AF0047, 0xA9531222, 0x8A0020DC, 0x61221236, 0x0AEEFFFA, 0xD78001FE, 0xD78007EA, 0x11E615EF, 0xFF800101,
    0x5222239E, 0x00FFFEC9, 0x9CEEE30E, 0xE9312126, 0x00111E84, 0xE611EF1F, 0x00010015, 0xFE1EE611, 0x222239EF, 0xFFEC9500, 0xCEEE30EF, 0x12124069, 0xE511EE93, 0x82FF470A, 0x938104FE, 0x621127DF, 0x00120067, 0xFFFFFB0E, 0xFE2227AE, 0x81021E06, 0xAD8105B6, 0x127DFFEF, 0xE6761421, 0x00B05900, 0xE2227A03, 0xE1EEFF18, 0x0005470B, 0x1851217D, 0x00FD2DEA, 0x8E160147, 0x1E06FFA2, 0x05C28103, 0x1217DF00, 0xD20ADEA5, 0x01E04300, 0xFA28C480, 0xE51A15EF, 0xEA038201, 0x02078208, 0x1217EF00, 0xCFFFB718, 0x013D8101, 0xFFFB3E16, 0xA1810203, 0x217E0007, 0xFCFFFB71, 0x03FEEE04, 0xEFFFB347, 0x1251FEE1, 0x81229F47, 0x010E0F03, 0xFF22BF28, 0x1229470D, 0x153F00E8, 0x02EF1AE5, 0x01FBC680, 0x47127782, 0x8FE7113A, 0x47020803, 0x460A7301, 0x017113AF, 0xE12C7681, 0x004703E1, 0x8012EE00, 0x8C16EF8F, 0x470BFB42, 0x216E000B, 0x8D2501B4, 0x02FF4708, 0x470D4383, 0x0452219F, 0x4713110E, 0x22E52219, 0x76124D47, 0x4706C342, 0xEFEEEEEF, 0xDF1D810B, 0x376124F0, 0x024700FC, 0x83011F81, 0x111E01AC, 0x221A4711,
    0xD78007EB, 0x8611111E, 0x077E011E, 0xB221AF00, 0x828002BE, 0x4700FE26, 0xE3111E00, 0x26EF4713, 0x840651C6, 0xEE47000D, 0x0F06EE1E, 0x6E6C0002, 0x04570512, 0x013E8F80, 0x820FB182, 0x138CCF87, 0x010A0592, 0xEE1EFE47, 0x11158301, 0x213C0007, 0x1E4707F9, 0xE118EE11, 0x470CE3EF, 0xEE968001, 0x111EAFFE, 0x061D8104, 0x84038F80, 0xEE3A0370, 0x31341AFF, 0x8F8008FC, 0x0B4901E1, 0xC000EF47, 0x11EFE000, 0x81027EE1, 0x1F81088E, 0x820851C2, 0xEE515E86, 0xCD810527, 0x111C4703, 0xF884011E, 0x02378409, 0x5EFEE147, 0x0BF82114, 0x47061E47, 0xF01EEEEF, 0x8215EE1E, 0x0A9C8006, 0x84068F80, 0x8F8003C7, 0x124EFE10, 0x1E4715FA, 0x51506E11, 0x09A124EE, 0x4901E347, 0x850AB3FE, 0x8F800457, 0x8504112E, 0x5E470573, 0xC9AF8106, 0x128F8002, 0xD78008C1, 0x86033EFF, 0x60470E0C, 0x222EE111, 0x3E820411, 0x10EF4700, 0xE1111111, 0x6E348608, 0x2248EE51, 0x4708B112, 0x210013EF, 0x8603D7FE, 0x3F82055B, 0xEFAF8103, 0xEF6C8607, 0x830A2002, 0x02EE1E7B, 0x01000425, 0x8F800328, 0x00000000,
};
const PACKED_TEXTURE race_hud = {race_hud_data, sizeof(race_hud_data), 1792};

static const uint32 race_overlay_data[] = {
    0x000010A0, 0x03000800, 0x0003002C, 0x00100280, 0x00010010, 0xDEFFFF00, 0x9CF7BDFB, 0xEF7B00F3, 0xE739EB5A, 0xF700E318, 0xB5DAD6DE, 0x00D294D6, 0xCA52CE73, 0x0000C631, 0x2B028C22, 0x00040000, 0x10FFFF2D, 0xFFFEEFCF, 0xADEF0000, 0xEFFE04DB, 0xDBED0700, 0x01DDEEBD, 0xD9DF1100, 0xEEABDEEB, 0xEEFF00FF, 0xB8ADBDDE, 0xDF00FEEE, 0x798BBCDE, 0x00FEDD93, 0x4589B9EE, 0xEFEC7683, 0x48ACED00, 0xDA463213, 0x8CEE00FE, 0x74236133, 0xEF00FEDC, 0x024245BD, 0x00FFED41, 0x3865CDFF, 0xFDED8314, 0xC8BEEF00, 0xFDA47996, 0xDEFF00FE, 0xCB99BC9A, 0xDE00FFEE, 0xDCDDDEAD, 0x00FDFEDD, 0xEEEEDEFF, 0xFFDFEEDE, 0xFEFFEF00, 0xFFDEEFFF, 0x80352DFF, 0x800584BF, 0xFE4600BF, 0xDCAE8001, 0xEDEE00EF, 0xCEFEEEFF, 0xDB00FEB6, 0xEDEDEFEC, 0x00BDDB8E, 0xDDDDD8B8, 0xEABDCEDB, 0xEC838B00, 0xECEFEDBD, 0x917700AB, 0xFFFEDEDE, 0x3B00ECEE, 0xEDEDAB38, 0x00B9BCDE, 0x8DE8207C, 0x747BEFED, 0xFD435110, 0xBF8001BE, 0x00EB6320, 0x9EFFECAD,
    0xDDBA8171, 0xDD270001, 0xDBD8A495, 0xDF00FFED, 0xCDE8DD9B, 0x00FFFFB8, 0xFDCBDDFF, 0xFFFDAADE, 0xDCEFFF40, 0x00DCEFFE, 0xEED8FF07, 0x0600FFFF, 0x88BF8035, 0x067F8106, 0xFEEF8C00, 0x00005200, 0x01FEEDDE, 0xBDEF080C, 0xEE0F01BA, 0x82537BDE, 0xEE1000DB, 0xD93346CD, 0xDE200700, 0xD80137BB, 0x158A0F01, 0x0F020042, 0xB830148B, 0x00DD2800, 0x764389CB, 0xCDEFFFED, 0xBBCCCD00, 0xEFFEEC86, 0xEDCD20DD, 0x00DD88DD, 0x40FEDC17, 0xFEED9BEE, 0x2300AEEF, 0x58015FDE, 0x02D38101, 0x0B00F181, 0x8CBF8037, 0xDDBF8005, 0xFF450181, 0xFDAADFFF, 0x3F8202DD, 0xDDEEEA00, 0xFFFDADFD, 0xDADE00DF, 0xECCDB89D, 0x8D00EFFE, 0xDEDB68D8, 0x00DEDAED, 0xD8447A8C, 0xDEFED9DE, 0x653ADE00, 0xFFCBED96, 0x4BEE00DE, 0xFEEC6388, 0x9E00DEFF, 0xFC336588, 0x00DFFFEE, 0x751120BF, 0xEFFEDEED, 0x3001AE00, 0xFED9DCA8, 0x4CEE40FF, 0xDED83594, 0xDD0E8101, 0x9DEB3800, 0x9EFFFFFD, 0xEEDC68EE, 0xB48001DF, 0x7D8101EF, 0x00000005, 0x00000000,
};
const PACKED_TEXTURE race_overlay = {race_overlay_data, sizeof(race_overlay_data), 768};

const uint32 license_texture[] = {
    0x00000010, 0x00000008, 0x0000008C, 0x01FF03FF, 0x00040010, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x7F9F0000, 0x527B731C, 0x319541F8, 0x1D302552, 0x08AB10ED, 0x08670C89, 0x04230445, 0x00000421, 0x7FFF0000, 0x635A6B9C, 0x4A945AF7, 0x39EF3E31, 0x316B35AD, 0x20C62908, 0x10421884, 0x00000421, 0x7FFF0000, 0x279D43FF, 0x12D8175B, 0x09F10E75, 0x012B058E, 0x04C700E9, 0x08630485, 0x00000421, 0x0000008C, 0x01800160, 0x00100004, 0xEEEEEFFF, 0xFFFEEEEE, 0x41467EFF, 0xFFE77898, 0x73578EEF, 0xFEE98AB9, 0x7467841E, 0xE4298AB9, 0x74679B4E, 0xE5B98AB9, 0x7568AE7E, 0xE7EA8AB9, 0x8778EB8E, 0xE8BE8ABA, 0x878988EF, 0xFE779ABA, 0x789EEEFF, 0xFFEEE9AB, 0x99EFFFFF, 0xFFFFFE9A, 0x9EFFFFFF, 0xFFFFFFEA, 0x9EFFFFFF, 0xFFFFFFEA, 0x9EEFFFFF, 0xFFFFFEEA, 0x799EFFFF, 0xFFFFE887, 0x4568EFFF, 0xFFFE8865, 0xEEEEFFFF, 0xFFFFEEEE,
};

/* GTMAIN.EXE 8002C028 */
uint32 race_rpm_scale_draw(uint8 *ordering, sint32 x, sint32 y, const TACHOMETER *meter)
{
    uint32 position = (uint32)y << 16 | x;
    sint32 count = meter->count, index, filled;
    uint8 *packet = race_frame.cursor;
    uint32 result;
    for (index = 0; index < count; ++index)
    {
        ((uint32 *)packet)[0] = 0x03000000;
        ((uint32 *)packet)[1] = (index & 3) ? 0x40C0C0C0 : 0x40FFFFFF;
        const TACHOMETER_MARK *mark = &meter->marks[index];
        ((uint32 *)packet)[2] = position + mark->tick;
        ((uint32 *)packet)[3] = position + mark->outer;
        AddPrim(ordering, packet);
        packet += 16u;
    }
    filled = meter->redline;
    for (index = 0; index < count - 1; ++index)
    {
        ((uint32 *)packet)[0] = 0x05000000;
        ((uint32 *)packet)[1] = index < filled ? 0x28000000 : 0x28000080;
        const TACHOMETER_MARK *mark = &meter->marks[index];
        ((uint32 *)packet)[2] = position + mark->outer;
        ((uint32 *)packet)[3] = position + mark->inner;
        ((uint32 *)packet)[4] = position + mark[1].outer;
        ((uint32 *)packet)[5] = position + mark[1].inner;
        AddPrim(ordering, packet);
        packet += 24u;
    }
    race_frame.cursor = packet;
    text_font(0);
    result = race_text_color_set(0x00808080);
    count = meter->count;
    for (index = 0; index < count; index += 4)
    {
        sint32 tx, ty;
        uint32 words[1] = {(uint32)(index / 4)};
        FORMAT_ARGUMENTS arguments = {words, 0, 1, 0};
        const TACHOMETER_MARK *mark = &meter->marks[index];
        tx = x + (uint32)(sint16)mark->label - (index < 40 ? 3 : 7);
        ty = y + (uint32)(sint16)(mark->label >> 16) - 3;
        text_format(ordering, (sint16)tx, (sint16)ty, "%d", &arguments);
    }
    return count > 0 ? (uint32)index << 4 : result;
}

/* GTMAIN.EXE 8002C318 */
uint32 race_instruments_draw(uint8 *ordering, sint32 x, sint32 y, RACE_VEHICLE *car)
{
    sint32 numerator = (sint16)car->dynamics.rpm * 2298;
    uint32 slot = car->slot;
    if (slot >= ROSTER_CAPACITY)
        game_failure("tachometer slot", slot);
    const TACHOMETER *meter = &race_session.tachometers[slot];
    sint32 denominator = meter->maximum;
    uint32 angle;
    sint32 speed;
    uint8 *packet;
    const char *label;
    uint32 words[1];
    sint16 bounds[4];
    FORMAT_ARGUMENTS arguments = {words, 0, 1, 0};
    if (!denominator)
        game_failure("Original instrument BREAK 7", 0x8002C370);
    angle = (sint16)(numerator / denominator + 1399u);
    packet = race_frame.cursor;
    ((uint32 *)packet)[1] = 0x388080FF;
    ((uint16 *)packet)[4] = (uint16)601;
    ((uint16 *)packet)[8] = (uint16)601;
    ((uint32 *)packet)[3] = 128;
    ((uint32 *)packet)[5] = 0x008080FF;
    ((uint16 *)packet)[12] = (uint16)-156;
    ((uint32 *)packet)[7] = 128;
    ((uint16 *)packet)[16] = (uint16)-156;
    ((uint32 *)packet)[0] = 0x08000000;
    ((uint16 *)packet)[5] = (uint16)9;
    ((uint16 *)packet)[9] = (uint16)-9;
    ((uint16 *)packet)[13] = (uint16)24;
    ((uint16 *)packet)[17] = (uint16)-24;
    hd_needle(packet, slot, x, y, (sint16)car->dynamics.rpm, denominator);
    race_point_rotate((uint32 *)packet + 2, angle, x, y);
    race_point_rotate((uint32 *)packet + 4, angle, x, y);
    race_point_rotate((uint32 *)packet + 6, angle, x, y);
    race_point_rotate((uint32 *)packet + 8, angle, x, y);
    AddPrim(ordering, packet);
    race_frame.cursor = packet + 36;
    race_rpm_scale_draw(ordering, x, y, meter);
    speed = (sint16)car->dynamics.speed;
    if (speed < 0)
        speed = -speed;
    race_text_color_set(0x4080);
    text_font(2);
    words[0] = speed;
    text_format(ordering, (sint16)(x + 26u), (sint16)(y + 48u), "%3d", &arguments);
    text_font(1);
    label = "mph";
    if (!race_status.profile.options.speed_unit)
        label = "km/h";
    font_text_draw(ordering, x + 42u, y + 66u, label);
    bounds[0] = (sint16)(x + 47u);
    bounds[2] = (sint16)(x + 63u);
    bounds[1] = (sint16)(y + 28u);
    bounds[3] = (sint16)(y + 44u);
    return race_gear_draw(ordering, x + 50u, y + 28u, bounds, car);
}

/* GTMAIN.EXE 8002C568 */
sint32 race_meters_prepare(TACHOMETER *meter, uint8 redline, uint8 cutoff)
{
    sint32 thousands = (cutoff * 100 + 999) / 1000;
    sint32 limit = thousands * 4 - 2;
    sint32 result = redline * 100 / 250;
    meter->maximum = (sint16)(thousands * 1000);
    meter->count = (sint16)(limit + 1);
    meter->redline = (sint16)result;
    for (sint32 index = 0; index <= limit; ++index)
    {
        TACHOMETER_MARK *mark = &meter->marks[index];
        uint32 angle = (uint32)(sint16)(2298 * index / limit + 1399);
        mark->tick = !(index & 3) ? 512 : (index & 1) ? 556 : 534;
        mark->outer = 624;
        mark->inner = 512;
        race_point_rotate(&mark->tick, angle, 0, 0);
        race_point_rotate(&mark->outer, angle, 0, 0);
        race_point_rotate(&mark->inner, angle, 0, 0);
        mark->label = 416;
        race_point_rotate(&mark->label, angle, 0, 0);
        result = limit < index + 1;
    }
    return result;
}
