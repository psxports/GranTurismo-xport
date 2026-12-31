#include "batch.h"
#include "game_gpu_queue.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include <stdio.h>

static uint32 gpu_word_read(uint32 address)
{
    uint32 port = address & 0x1FFFFFFFu;
    if (port == 0x1F8010A8u || port == 0x1F801814u) {
        return gtend_gpu_queue_read_word(address);
    }
    /* TODO bind the remaining GPU and DMA register word contracts */
    if (address >= 0x1F801000u && address < 0x1F802000u)
        gt_draft_failure("Native GPU device word read", address);
    return r_u32(address);
}
static void gpu_word_write(uint32 address, uint32 value)
{
    if (address >= 0x1F801000u && address < 0x1F802000u)
        gt_draft_failure("Native GPU device word write", address);
    w_u32(address, value);
}
static uint32 gpu_missing(uint32 token, uint32 a0, uint32 a1)
{
    /* TODO Bind actual native device callback and its meaningful result */
    gt_draft_failure("Native GPU device callback adapter", token);
}
void gtmain_gpu_queue_callback(uint32 token, uint32 data, uint32 argument)
{
    if (token == 0x80088790u) {
        (void)gtmain_gpu_control_write(data);
        return;
    }
    if (token == 0x800887C8u) {
        gt_gpu_command_words(0x800B24B4u, data, argument);
        return;
    }
    if (token == 0x80088808u) {
        (void)gtmain_gpu_dma_submit(data);
        return;
    }
    if (token == 0x800880A4u) {
        (void)gtmain_gpu_clear_packet(data, argument);
        return;
    }
    if (token == 0x800882D4u) {
        (void)gtmain_gpu_pixels_write(data, argument);
        return;
    }
    if (token == 0x80088510u) {
        (void)gtmain_gpu_pixels_read(data, argument);
        return;
    }
    (void)gpu_missing(token, data, argument);
}
static void gpu_control(uint32 command)
{
    uint32 table = r_u32(0x800B24ACu);
    uint32 token = r_u32(table + 16u);
    if (token == 0x80088790u) { gtmain_gpu_control_write(command); return; }
    if (token == 0x80088808u) { gtmain_gpu_dma_submit(command); return; }
    /* TODO Bind unknown one-argument control callbacks */
    gt_draft_failure("Native GPU control callback", token);
}
/* Original: GTMAIN.EXE:sub_80087DC0. */ uint32 gtmain_gpu_draw_mode(uint32 dither, uint32 display, uint16 texture_page)
{
    uint32 command = display ? 0xE1000200u : 0xE1000000u;
    uint32 bits = texture_page & 0x9FFu;
    if (dither) bits |= 0x400u;
    return command | bits;
}
/* Original: GTMAIN.EXE:sub_80087F10. */ uint32 gtmain_gpu_draw_offset(sint16 x, sint16 y)
{
    return 0xE5000000u | ((uint32)y & 0x7FFu) << 11 | ((uint32)x & 0x7FFu);
}
/* Original: GTMAIN.EXE:sub_80087F2C. */ uint32 gtmain_gpu_texture_window(uint32 rectangle)
{
    uint32 x, y, width, height;
    if (!rectangle) return 0;
    x = r_u8(rectangle) >> 3;
    width = ((0u - (uint32)(sint16)r_u16(rectangle + 4u)) & 255u) >> 3;
    y = r_u8(rectangle + 2u) >> 3;
    height = ((0u - (uint32)(sint16)r_u16(rectangle + 6u)) & 255u) >> 3;
    return 0xE2000000u | (y << 15) | (x << 10) | (height << 5) | width;
}
static uint32 gpu_clip(uint32 opcode, sint16 x, sint16 y)
{
    uint32 cx = 0, cy;
    if (x >= 0) {
        sint32 limit = (sint16)r_u16(0x800B24B8u) - 1;
        uint32 unsigned_limit = r_u16(0x800B24B8u) - 1u;
        cx = limit < x ? unsigned_limit : (uint32)(sint32)x;
    }
    if (y < 0) cy = 0;
    else {
        sint32 limit = (sint16)r_u16(0x800B24BAu) - 1;
        uint32 unsigned_limit = r_u16(0x800B24BAu) - 1u;
        cy = limit < y ? unsigned_limit : (uint32)(sint32)y;
    }
    return opcode | (cy & 1023u) << 10 | (cx & 1023u);
}
/* Original: GTMAIN.EXE:sub_80087DE0. */ uint32 gtmain_gpu_clip_begin(sint16 x, sint16 y) { return gpu_clip(0xE3000000u, x, y); }
/* Original: GTMAIN.EXE:sub_80087E78. */ uint32 gtmain_gpu_clip_end(sint16 x, sint16 y) { return gpu_clip(0xE4000000u, x, y); }
/* Original: GTMAIN.EXE:sub_80089040. */ uint32 gtmain_gpu_timeout_begin(void)
{
    uint32 value = (uint32)VSync(-1) + 240u;
    w_u32(0x800B25C0u, value); w_u32(0x800B25C4u, 0);
    return value;
}
static const GT_GPU_TIMEOUT_PROFILE gtmain_gpu_timeout_profile = {
    0x800B24B4, gtmain_interrupt_mask_exchange
};

/* Original: GTMAIN.EXE:sub_80089074. */
sint32 gtmain_gpu_timeout_poll(void)
{
    FUNCTION_MARKER(0x80089074, "GTMAIN.EXE");
    return gt_gpu_timeout_poll(&gtmain_gpu_timeout_profile);
}

sint32 gt_gpu_timeout_poll(const GT_GPU_TIMEOUT_PROFILE *profile)
{
    sint32 now = VSync(-1);
    uint32 counter, mask, zero, priority;
    if (r_s32(profile->state + 268) >= now) {
        counter = r_u32(profile->state + 272); w_u32(profile->state + 272, counter + 1u);
        if ((sint32)counter <= 983040) return 0;
    }
    {
        uint32 status_address = r_u32(profile->state + 216);
        uint32 discarded = gpu_word_read(status_address);
        uint32 head = r_u32(profile->state + 248);
        uint32 madr_address = r_u32(profile->state + 220);
        uint32 tail = r_u32(profile->state + 252);
        uint32 madr = gpu_word_read(madr_address);
        uint32 chcr_address = r_u32(profile->state + 228);
        uint32 status = gpu_word_read(status_address), chcr = gpu_word_read(chcr_address);
        (void)discarded;
        printf("GPU timeout:que=%d,stat=%08x,chcr=%08x,madr=%08x,", (int)((head-tail)&3u), (unsigned)status, (unsigned)chcr, (unsigned)madr);
    }
    mask = profile->mask(0);
    w_u32(profile->state + 252, 0);
    zero = r_u32(profile->state + 252);
    w_u32(profile->state + 264, mask); w_u32(profile->state + 248, zero);
    gpu_word_write(r_u32(profile->state + 228), 1025);
    priority = r_u32(profile->state + 244); gpu_word_write(priority, gpu_word_read(priority) | 0x800u);
    gpu_word_write(r_u32(profile->state + 216), 0x02000000u);
    gpu_word_write(r_u32(profile->state + 216), 0x01000000u);
    (void)profile->mask((uint16)r_u32(profile->state + 264));
    return -1;
}

/* Original: GTMAIN.EXE:sub_800882D4. */ sint32 gtmain_gpu_pixels_write(uint32 rectangle, uint32 source)
{
    return gt_gpu_image_write(0x800B24B4u, rectangle, source,
        gtmain_gpu_timeout_begin);
}
/* Original: GTMAIN.EXE:sub_80088510. */ sint32 gtmain_gpu_pixels_read(uint32 rectangle, uint32 destination)
{
    return gt_gpu_image_read(0x800B24B4u, rectangle, destination,
        gtmain_gpu_timeout_begin);
}
static void gpu_queue_pump(void)
{
    (void)sub_80088B54();
}

static const GT_GPU_QUEUE_PROFILE gtmain_gpu_queue_profile = {
    0x800B24B4, 0x800B6140, 0x80088B54,
    gtmain_gpu_timeout_begin, gtmain_gpu_timeout_poll, gpu_queue_pump,
    gtmain_interrupt_mask_exchange, gtmain_gpu_dma_callback, gtmain_gpu_queue_callback
};

/* Original: GTMAIN.EXE:sub_800888A4. */
sint32 gtmain_gpu_command_enqueue(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument)
{
    FUNCTION_MARKER(0x800888A4, "GTMAIN.EXE");
    return gt_gpu_command_enqueue(callback_token, data, copy_bytes, argument, &gtmain_gpu_queue_profile);
}

sint32 gt_gpu_command_enqueue(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument, const GT_GPU_QUEUE_PROFILE *profile)
{
    uint32 head, tail, mask, table, pointer;
    sint32 index;
    (void)profile->begin();
    for (;;) {
        head = r_u32(profile->state + 248);
        tail = r_u32(profile->state + 252);
        if (((head + 1u) & 3u) != tail) break;
        if (profile->poll()) return -1;
        profile->pump();
    }
    mask = profile->mask(0); w_u32(profile->state + 256, mask);
    { uint32 enabled = r_u8(profile->state + 1); w_u32(profile->state + 8, 1);
      if (enabled) {
        head = r_u32(profile->state + 248); tail = r_u32(profile->state + 252);
        if (head != tail) goto queued;
        if (gpu_word_read(r_u32(profile->state + 228)) & 0x01000000u) goto queued;
        if (r_u32(profile->state + 12)) goto queued;
      }
    }
    pointer = r_u32(profile->state + 216);
    while (!(gpu_word_read(pointer) & 0x04000000u)) {}
    (void)profile->callback(callback_token, data, argument);
    (void)profile->mask((uint16)r_u32(profile->state + 256));
    return 0;
queued:
    profile->install(2, profile->pump_token);
    if (copy_bytes) {
        pointer = data; index = 0;
        while (index < copy_bytes / 4) {
            uint32 value = r_u32(pointer); pointer += 4u;
            head = r_u32(profile->state + 248); table = profile->queue + 12 + 96u * head + 4u * index;
            ++index; w_u32(table, value);
        }
        head = r_u32(profile->state + 248); tail = r_u32(profile->state + 248);
        w_u32(profile->queue + 4 + 96u * head, profile->queue + 12 + 96u * tail);
    } else w_u32(profile->queue + 4 + 96u * r_u32(profile->state + 248), data);
    w_u32(profile->queue + 8 + 96u * r_u32(profile->state + 248), argument);
    w_u32(profile->queue + 96u * r_u32(profile->state + 248), callback_token);
    head = r_u32(profile->state + 248); mask = r_u32(profile->state + 256);
    w_u32(profile->state + 248, (head + 1u) & 3u);
    (void)profile->mask((uint16)mask);
    profile->pump();
    head = r_u32(profile->state + 248); tail = r_u32(profile->state + 252);
    return (head - tail) & 3u;
}

static uint16 gpu_dimension(uint16 bits, uint32 limit_address)
{
    if ((sint16)bits < 0) return 0;
    {
        sint32 limit = (sint16)r_u16(limit_address) - 1;
        uint32 limit_bits = r_u16(limit_address) - 1u;
        return (uint16)(limit < (sint16)bits ? limit_bits : bits);
    }
}
/* Original: GTMAIN.EXE:sub_80087B50. */ uint32 gtmain_gpu_draw_packet(uint32 packet, uint32 environment)
{
    uint32 value, length = 7, xy, wh, color;
    sint16 x = (sint16)r_u16(environment), y = (sint16)r_u16(environment + 2u);
    w_u32(packet + 4u, gtmain_gpu_clip_begin(x, y));
    {
        uint32 width = r_u16(environment + 4u), xbits = r_u16(environment);
        uint32 ybits = r_u16(environment + 2u), height;
        x = (sint16)(width + xbits - 1u); height = r_u16(environment + 6u);
        y = (sint16)(ybits + height - 1u);
    }
    w_u32(packet + 8u, gtmain_gpu_clip_end(x, y));
    x = (sint16)r_u16(environment + 8u); y = (sint16)r_u16(environment + 10u);
    w_u32(packet + 12u, gtmain_gpu_draw_offset(x, y));
    {
        uint32 dither = r_u8(environment + 23u), display = r_u8(environment + 22u);
        uint16 texture = r_u16(environment + 20u);
        value = gtmain_gpu_draw_mode(dither, display, texture);
    }
    w_u32(packet + 16u, value);
    w_u32(packet + 20u, gtmain_gpu_texture_window(environment + 12u));
    w_u32(packet + 24u, 0xE6000000u);
    if (r_u8(environment + 24u)) {
        uint32 xb = r_u16(environment), yb = r_u16(environment + 2u);
        uint16 width = r_u16(environment + 4u), height = r_u16(environment + 6u);
        width = gpu_dimension(width, 0x800B24B8u);
        height = gpu_dimension(height, 0x800B24BAu);
        xy = xb | (yb << 16); wh = width | ((uint32)height << 16);
        if ((xb & 63u) || (width & 63u)) {
            uint32 offset_x = r_u16(environment + 8u), offset_y;
            xb = (xb - offset_x) & 65535u;
            offset_y = r_u16(environment + 10u); yb = (yb - offset_y) & 65535u;
            xy = xb | (yb << 16); value = 0x60000000u;
        } else value = 0x02000000u;
        color = r_u8(environment + 27u) << 16;
        color |= r_u8(environment + 26u) << 8;
        color |= r_u8(environment + 25u);
        w_u32(packet + 28u, value | color);
        w_u32(packet + 32u, xy); w_u32(packet + 36u, wh); length = 10;
    }
    value = length - 1u; w_u8(packet + 3u, (uint8)value); return value;
}
static uint16 gpu_clear_dimension(sint32 dimension, uint16 bits, uint32 limit_address)
{
    sint32 limit;
    uint32 limit_bits;
    if (dimension < 0) return 0;
    limit = r_s16(limit_address) - 1;
    limit_bits = r_u16(limit_address) - 1u;
    return (uint16)(limit < dimension ? limit_bits : bits);
}
static uint32 gpu_drawing_register(uint32 status_pointer, uint32 index)
{
    uint32 value;
    if (index < 3u || index > 5u ||
        r_u32(status_pointer) != 0x1F801814u ||
        r_u32(status_pointer - 4u) != 0x1F801810u ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU drawing register binding", index);
    }
    if (gpu_port_write(4u, 0x10000000u | index) != 1 ||
        gpu_port_read(0u, &value) != 1 ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU drawing register service", index);
    }
    return value & 0x00FFFFFFu;
}
/* Original: GTMAIN.EXE:sub_800880A4. */ sint32 gt_gpu_clear_packet(uint32 rectangle, uint32 packed_color,
    uint32 dimensions, uint32 packet, uint32 status_pointer,
    void (*submit)(uint32 packet))
{
    sint32 dimension = r_s16(rectangle + 4u);
    uint16 width = r_u16(rectangle + 4u), height;
    width = gpu_clear_dimension(dimension, width, dimensions);
    dimension = r_s16(rectangle + 6u);
    height = r_u16(rectangle + 6u); w_u16(rectangle + 4u, width);
    height = gpu_clear_dimension(dimension, height, (dimensions + 2u));
    { uint32 x = r_u16(rectangle) & 63u; w_u16(rectangle + 6u, height);
      if (x || (r_u16(rectangle + 4u) & 63u)) {
        uint32 status;
        w_u32(packet, (0x08000000u | ((packet + 40u) & 0x00FFFFFFu)));
        w_u32((packet + 16u), 0xE6000000u);
        {
            uint32 status_address = r_u32(status_pointer);
            w_u32((packet + 4u), 0xE3000000u);
            w_u32((packet + 8u), 0xE4FFFFFFu);
            w_u32((packet + 12u), 0xE5000000u);
            status = gpu_word_read(status_address);
        }
        w_u32((packet + 24u), (packed_color & 0xFFFFFFu) | 0x60000000u);
        w_u32((packet + 20u), (status & 0x7FFu) | ((packed_color >> 31) << 10) | 0xE1000000u);
        w_u32((packet + 28u), r_u32(rectangle));
        { uint32 wh = r_u32(rectangle + 4u); w_u32((packet + 40u), 0x03FFFFFFu); w_u32((packet + 32u), wh); }
        w_u32((packet + 44u), gpu_drawing_register(status_pointer, 3) | 0xE3000000u);
        w_u32((packet + 48u), gpu_drawing_register(status_pointer, 4) | 0xE4000000u);
        w_u32((packet + 52u), gpu_drawing_register(status_pointer, 5) | 0xE5000000u);
      } else {
        uint32 status;
        w_u32(packet, 0x05FFFFFFu); w_u32((packet + 4u), 0xE6000000u);
        status = gpu_word_read(r_u32(status_pointer));
        w_u32((packet + 12u), (packed_color & 0xFFFFFFu) | 0x02000000u);
        w_u32((packet + 8u), (status & 0x7FFu) | ((packed_color >> 31) << 10) | 0xE1000000u);
        w_u32((packet + 16u), r_u32(rectangle)); w_u32((packet + 20u), r_u32(rectangle + 4u));
      }
    }
    submit(packet);
    return 0;
}

static void gpu_clear_submit_main(uint32 packet)
{
    (void)gtmain_gpu_dma_submit(packet);
}

sint32 gtmain_gpu_clear_packet(uint32 rectangle, uint32 packed_color)
{
    return gt_gpu_clear_packet(rectangle, packed_color, 0x800B24B8u,
        0x800B5F7Cu, 0x800B258Cu, gpu_clear_submit_main);
}
uint32 gt_gpu_display_environment(uint32 environment, uint32 state,
    uint32 video_mode_address, uint32 expected_printf, uint32 log_format,
    void (*control)(uint32 command))
{
    uint32 mode = 0x08000000u, command, changed, index, cached_word, input_word;
    sint32 start_x, end_x, start_y, end_y, value;
    if (r_u8(state + 2u) >= 2u) {
        uint32 token = r_u32(state - 4u);
        if (token != expected_printf) {
            gt_draft_failure("GPU display environment diagnostic callback", token);
        }
        (void)printf(psx_addr(log_format, gtmain_string_length(log_format) + 1u),
            (unsigned)environment);
    }
    {
        uint32 y = r_u16(environment + 2u), x = r_u16(environment);
        command = 0x05000000u | ((y & 1023u) << 10) | (x & 1023u);
    }
    control(command);
    changed = 0;
    for (index = 0; index < 4u; ++index) {
        sint32 cached = r_s16(state + 116u + 2u * index);
        sint32 input = r_s16(environment + 8u + 2u * index);
        if (cached != input) { changed = 1; break; }
    }
    if (changed) {
        uint32 pal = r_u32(video_mode_address);
        sint32 screen_x = r_s16(environment + 8u), screen_y, width, height;
        w_u8(environment + 18u, (uint8)pal);
        screen_y = r_s16(environment + 10u);
        start_x = 10 * screen_x + 608;
        start_y = screen_y + ((pal & 255u) ? 19 : 16);
        width = r_s16(environment + 12u);
        end_x = start_x + (width ? 10 * width : 2560);
        height = r_s16(environment + 14u);
        end_y = start_y + (height ? height : 240);
        if (start_x < 500) start_x = 500;
        else if (start_x >= 3291) start_x = 3290;
        value = start_x + 80;
        if (end_x >= value) value = end_x < 3291 ? end_x : 3290;
        end_x = value;
        if (start_y < 16) start_y = 16;
        else if (r_u8(environment + 18u)) {
            if (start_y >= 311) start_y = r_u8(environment + 18u) ? 310 : 256;
        } else if (start_y >= 257) start_y = r_u8(environment + 18u) ? 310 : 256;
        value = start_y + 2;
        if (end_y >= value) {
            if (r_u8(environment + 18u)) {
                value = end_y;
                if (end_y >= 313) value = r_u8(environment + 18u) ? 312 : 258;
            } else {
                value = end_y;
                if (end_y >= 259) value = r_u8(environment + 18u) ? 312 : 258;
            }
        }
        end_y = value;
        control(0x06000000u | ((uint32)end_x & 4095u) << 12 | ((uint32)start_x & 4095u));
        control(0x07000000u | ((uint32)end_y & 1023u) << 10 | ((uint32)start_y & 1023u));
    }
    cached_word = r_u32(state + 124u);
    input_word = r_u32(environment + 16u);
    changed = cached_word != input_word;
    if (!changed) {
        for (index = 0; index < 4u; ++index) {
            sint32 cached = r_s16(state + 108u + 2u * index);
            sint32 input = r_s16(environment + 2u * index);
            if (cached != input) {
                changed = 1;
                break;
            }
        }
    }
    if (changed) {
        uint32 pal = r_u32(video_mode_address);
        w_u8(environment + 18u, (uint8)pal);
        if ((pal & 255u) == 1u) mode |= 8u;
        if (r_u8(environment + 17u)) mode |= 16u;
        if (r_u8(environment + 16u)) mode |= 32u;
        if (r_u8(state + 3u)) mode |= 128u;
        value = r_s16(environment + 4u);
        if (value >= 281) {
            if (value < 353) mode |= 1u;
            else if (value < 401) mode |= 64u;
            else if (value < 561) mode |= 2u;
            else mode |= 3u;
        }
        {
            uint32 pal_field = r_u8(environment + 18u);
            value = r_s16(environment + 6u);
            if (value >= (pal_field ? 289 : 257)) mode |= 0x24u;
        }
        control(mode);
    }
    (void)gtmain_memory_copy(state + 108u, environment, 20);
    return environment;
}

/* Original: GTMAIN.EXE:sub_80087324. */
uint32 gtmain_gpu_display_environment(uint32 environment)
{
    return gt_gpu_display_environment(environment, 0x800B24B4u,
        0x800B3874u, 0x8008B7D8u, 0x8008F08Cu, gpu_control);
}

/* Original: GTMAIN.EXE:sub_8008AB2C. */ uint32 gtmain_video_mode_get(void)
{
    return r_u32(0x800B3874u);
}
