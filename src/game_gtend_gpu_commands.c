#include "batch.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include <string.h>

void gt_gpu_command_direction(uint32 state, uint32 direction)
{
    uint32 control = r_u32(state + 216u);
    if (control != 0x1F801814u) {
        gt_draft_failure("GPU command control binding", control);
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE ||
        gpu_transfer_observation_failed() || gpu_linked_submit_failed()) {
        gt_draft_failure("GPU prior command failure", direction);
    }
    if (gpu_port_write(4u, 0x04000000u | direction) != 1) {
        gt_draft_failure("GPU command control service", direction);
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU command control route", control);
    }
}

void gtend_gpu_command_direction(uint32 direction)
{
    gt_gpu_command_direction(0x8004091Cu, direction);
}

void gt_gpu_command_words(uint32 state, uint32 data, uint32 words)
{
    uint32 packet[256];
    if (words > 255u || (words && (data & 3u))) {
        gt_draft_failure("GPU command stream domain", words);
    }
    if (words && r_u32(state + 212u) != 0x1F801810u) {
        gt_draft_failure("GPU command data binding", data);
    }
    gt_gpu_command_direction(state, 0);
    if (words) {
        packet[0] = words << 24;
        memcpy(packet + 1, psx_addr(data, words * 4u), words * 4u);
        gpu_packet(packet);
        if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE ||
            gpu_transfer_observation_failed()) {
            gt_draft_failure("GPU command stream submission", data);
        }
    }
}

void gtend_gpu_sdk_cwb(uint32 data, uint32 words)
{
    gt_gpu_command_words(0x8004091Cu, data, words);
}

void gt_gpu_linked_draw(uint32 state, uint32 linked_commands)
{
    uint32 physical = linked_commands & 0x00FFFFFFu;
    if ((physical & 3u) || physical > 0x001FFFFCu ||
        r_u32(state + 220u) != 0x1F8010A0u ||
        r_u32(state + 224u) != 0x1F8010A4u ||
        r_u32(state + 228u) != 0x1F8010A8u) {
        gt_draft_failure("GPU linked command binding", linked_commands);
    }
    gt_gpu_command_direction(state, 2);
    DrawOTag(psx_addr(physical, 4u));
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE ||
        gpu_transfer_observation_failed() || gpu_linked_submit_failed()) {
        gt_draft_failure("GPU linked command submission", linked_commands);
    }
}

void gtend_gpu_sdk_cwc(uint32 linked_commands)
{
    gt_gpu_linked_draw(0x8004091Cu, linked_commands);
}

uint32 gt_gpu_control_command(uint32 state, uint32 shadow, uint32 command)
{
    uint32 opcode = command >> 24;
    uint32 control = r_u32(state + 216u);
    if (control != 0x1F801814u ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE ||
        gpu_transfer_observation_failed() || gpu_linked_submit_failed()) {
        gt_draft_failure("GPU control command binding", command);
    }
    if (gpu_port_write(4u, command) != 1 ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU control command service", command);
    }
    w_u8(shadow + opcode, (uint8)command);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU control command history", command);
    }
    return opcode;
}
