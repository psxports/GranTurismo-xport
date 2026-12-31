#ifndef GT_GAME_PAD_POLL_H
#define GT_GAME_PAD_POLL_H

#include "xport.h"

typedef struct GT_PAD_POLL_PROFILE {
    uint32 state;
    uint32 counters;
    uint32 (*begin)(uint32 port);
    uint32 (*step)(uint32 port);
    void (*notify)(uint32 token, uint32 value);
} GT_PAD_POLL_PROFILE;

void gt_native_pad_set_rc2_wait(uint32 timer, uint32 value);
uint32 gt_native_pad_check_rc2_wait(uint32 timer);
uint32 gt_native_pad_wait_rx_ready(uint32 state);
uint32 gt_native_pad_clear_sio0_irq(uint32 state);

uint32 gt_pad_poll(const GT_PAD_POLL_PROFILE *profile);
uint32 gt_pad_poll_notify(uint32 token, uint32 value, uint32 expected, uint32 state,
    uint32 (*notify)(uint32 state, uint32 value));
uint32 gt_native_pad_next_port(uint32 state, uint32 reason);
uint32 gt_pad_port_failure_for_image(uint32 state, uint32 port);

typedef struct GT_PAD_PORT_PROFILE {
    uint32 state;
    uint32 timer;
    void (*snapshot)(uint32 timer, uint32 value);
    void (*callback)(uint32 state, uint32 token, uint32 port);
    uint32 (*wait)(uint32 state);
} GT_PAD_PORT_PROFILE;

uint32 gt_pad_port_begin(uint32 port, const GT_PAD_PORT_PROFILE *profile);
void gt_pad_descriptor_invoke(uint32 state, uint32 token, uint32 port);

typedef struct GT_PAD_STEP_PROFILE {
    uint32 state;
    uint32 timer;
    sint32 (*stage)(uint32 token, uint32 port);
    uint32 (*notify)(uint32 token, uint32 value);
    void (*snapshot)(uint32 timer, uint32 value);
    uint32 (*ack)(uint32 state);
} GT_PAD_STEP_PROFILE;

sint32 gt_pad_protocol_step(uint32 port, const GT_PAD_STEP_PROFILE *profile);

typedef struct GT_PAD_EXCHANGE_PROFILE {
    uint32 state;
    uint32 timer;
    void (*snapshot)(uint32 timer, uint32 value);
    uint32 (*expired)(uint32 timer);
} GT_PAD_EXCHANGE_PROFILE;

sint32 gt_pad_exchange_timed(uint32 port, uint8 outgoing,
    const GT_PAD_EXCHANGE_PROFILE *profile);

typedef struct GT_PAD_START_PROFILE {
    uint32 state;
    uint32 (*callback)(uint32 state, uint32 token, uint32 port);
    sint32 (*exchange)(uint32 port, sint32 command);
} GT_PAD_START_PROFILE;

sint32 gt_pad_packet_start(uint32 port, const GT_PAD_START_PROFILE *profile);
uint32 gt_pad_packet_invoke(uint32 state, uint32 token, uint32 port);

#endif
