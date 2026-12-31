#include "batch.h"
#include "game_pad_poll.h"
#include "psx.h"
#include "xport_trace.h"

typedef struct GT_PAD_DESCRIPTOR_BINDING
{
    uint32 state;
    uint32 reset;
    uint32 clear;
    uint32 response;
    uint32 (*receive)(uint32 port);
    uint32 prepare;
    uint32 (*prepare_packet)(uint32 port);
    uint32 pending;
    uint32 command_byte;
    uint32 ports;
    uint32 (*begin)(uint32 port);
    uint32 next_port;
} GT_PAD_DESCRIPTOR_BINDING;

static const GT_PAD_DESCRIPTOR_BINDING pad_descriptor_bindings[] = {
    {0x800B1F0C, 0x8007FB28, 0x8007FC84, 0x800811C0, sub_800811C0, 0x800810EC, sub_800810EC, 0x80081500, 0x8007FC94, 0x800B5D0C, gtmain_pad_port_begin, 0x8007FB90},
    {0x80040884, 0x800174A0, 0x800175FC, 0x80018B38, sub_80018B38, 0x80018A64, sub_80018A64, 0x80018E78, 0x8001760C, 0x800450EC, sub_8001828C,          0x80017508},
    {0x8007B5CC, 0x80041B9C, 0x80041CF8, 0x80043234, sub_80043234, 0x80043160, sub_80043160, 0x80043574, 0x80041D08, 0x8009B410, sub_80042988,          0x80041C04},
    {0x80073A5C, 0x8003DD80, 0x8003DEDC, 0x8003F418, sub_8003F418, 0x8003F344, sub_8003F344, 0x8003F758, 0x8003DEEC, 0x80076A9C, sub_8003EB6C,          0x8003DDE8},
    {0x800363E4, 0x80013610, 0x8001376C, 0x80014CA8, sub_80014CA8, 0x80014BD4, sub_80014BD4, 0x80014FE8, 0x8001377C, 0x80037DE0, sub_800143FC,          0x80013678},
};

uint32 gt_pad_port_failure_for_image(uint32 state, uint32 port)
{
    uint32 counter = r_u32(port + 76u);
    uint32 port_state = r_u8(port + 70u), result;
    w_u32(port + 76u, counter + 1u);
    if (port_state)
    {
        uint32 attempt = r_u8(port + 74u);
        if (port_state == 1u)
        {
            result = attempt + 1u;
            if (attempt < 2u)
            {
                w_u8(port + 74u, (uint8)result);
                return result;
            }
            w_u8(port + 73u, 2);
            w_u8(port + 70u, 255);
            return 255;
        }
        result = attempt + 1u;
        if (attempt < 4u)
        {
            w_u8(port + 74u, (uint8)result);
            return result;
        }
        if (r_u8(port + 73u))
            gt_pad_descriptor_invoke(state, r_u32(state - 76u), port);
    }
    if (r_u8(r_u32(port + 60u)) == 243u)
        return 243;
    w_u8(r_u32(port + 48u), 255);
    result = r_u32(port + 48u);
    w_u8(result + 1u, 0);
    w_u8(port + 232u, 0);
    return result;
}

uint32 gt_native_pad_next_port(uint32 state, uint32 reason)
{
    const GT_PAD_DESCRIPTOR_BINDING *binding = NULL;
    uint32 index;
    uint32 result;
    for (index = 0; index < sizeof(pad_descriptor_bindings) / sizeof(pad_descriptor_bindings[0]); ++index)
    {
        if (state == pad_descriptor_bindings[index].state)
        {
            binding = &pad_descriptor_bindings[index];
            break;
        }
    }
    if (!binding)
    {
        gt_draft_failure("PAD next port image", state);
    }
    do
    {
        uint32 control;
        uint32 next;
        sint32 last;
        uint32 port;
        index = r_u32(state - 16u);
        port = binding->ports + 240u * index;
        if (reason != 0xFFFFFFF7u)
        {
            if (reason)
            {
                (void)gt_pad_port_failure_for_image(state, port);
                (void)gtmain_pad_command_clear(port);
            }
            else
            {
                w_u32(state + 8u + 4u * index, 0);
            }
        }
        control = r_u32(state - 104u);
        next = r_u32(state - 16u) + 1u;
        w_u32(state - 12u, 0);
        w_u16(control + 10u, 0);
        /* native SIO disable remains an explicit device boundary */
        if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE)
        {
            gt_draft_failure("PAD next port SIO disable", control);
        }
        last = r_s32(state + 4u);
        w_u32(state - 16u, next);
        result = last < (sint32)next ? 1u : binding->begin(binding->ports + 240u * next);
        reason = 65535u;
    } while (!result);
    return result;
}

uint32 gt_pad_packet_invoke(uint32 state, uint32 token, uint32 port)
{
    uint32 index;
    for (index = 0; index < sizeof(pad_descriptor_bindings) / sizeof(pad_descriptor_bindings[0]); ++index)
    {
        const GT_PAD_DESCRIPTOR_BINDING *binding = &pad_descriptor_bindings[index];
        if (state != binding->state)
        {
            continue;
        }
        if (token == binding->prepare)
        {
            return binding->prepare_packet(port);
        }
        if (token == binding->response)
        {
            return binding->receive(port);
        }
        if (token == binding->reset)
        {
            return psx_pad_owner_cleanup(port);
        }
        if (token == binding->clear)
        {
            return gtmain_pad_command_clear(port);
        }
        if (token == binding->pending)
        {
            return gtmain_pad_response_pending(port);
        }
        if (token == binding->command_byte)
        {
            return gtmain_pad_command_byte(port);
        }
        if (token == binding->next_port)
        {
            return gt_native_pad_next_port(state, port);
        }
        /* unsupported target; TODO bind its original owner and result */
        gt_draft_failure("PAD packet callback target", token);
    }
    gt_draft_failure("PAD packet callback image", state);
}

void gt_pad_descriptor_invoke(uint32 state, uint32 token, uint32 port)
{
    uint32 index;
    for (index = 0; index < sizeof(pad_descriptor_bindings) / sizeof(pad_descriptor_bindings[0]); ++index)
    {
        const GT_PAD_DESCRIPTOR_BINDING *binding = &pad_descriptor_bindings[index];
        if (state != binding->state)
        {
            continue;
        }
        if (token == binding->reset)
        {
            (void)psx_pad_owner_cleanup(port);
            return;
        }
        if (token == binding->clear)
        {
            (void)gtmain_pad_command_clear(port);
            return;
        }
        if (token == binding->response)
        {
            (void)binding->receive(port);
            return;
        }
        /* unsupported target; TODO bind its original owner */
        gt_draft_failure("PAD descriptor callback target", token);
    }
    gt_draft_failure("PAD descriptor callback image", state);
}

static const GT_PAD_PORT_PROFILE gtend_pad_port_profile = {0x80040884, 0x800596A0, gt_native_pad_set_rc2_wait, gt_pad_descriptor_invoke, gt_native_pad_wait_rx_ready};
static const GT_PAD_PORT_PROFILE gtmenu_pad_port_profile = {0x8007B5CC, 0x800A8830, gt_native_pad_set_rc2_wait, gt_pad_descriptor_invoke, gt_native_pad_wait_rx_ready};
static const GT_PAD_PORT_PROFILE gtos_pad_port_profile = {0x80073A5C, 0x8007AB90, gt_native_pad_set_rc2_wait, gt_pad_descriptor_invoke, gt_native_pad_wait_rx_ready};
static const GT_PAD_PORT_PROFILE scus_pad_port_profile = {0x800363E4, 0x800A42D0, gt_native_pad_set_rc2_wait, gt_pad_descriptor_invoke, gt_native_pad_wait_rx_ready};

uint32 sub_8001828C(uint32 port)
{
    FUNCTION_MARKER(0x8001828C, "GTEND.EXE");
    return gt_pad_port_begin(port, &gtend_pad_port_profile);
}

uint32 sub_80042988(uint32 port)
{
    FUNCTION_MARKER(0x80042988, "GTMENU.EXE");
    return gt_pad_port_begin(port, &gtmenu_pad_port_profile);
}

uint32 sub_8003EB6C(uint32 port)
{
    FUNCTION_MARKER(0x8003EB6C, "GTOS.EXE");
    return gt_pad_port_begin(port, &gtos_pad_port_profile);
}

uint32 sub_800143FC(uint32 port)
{
    FUNCTION_MARKER(0x800143FC, "SCUS_941.94");
    return gt_pad_port_begin(port, &scus_pad_port_profile);
}
