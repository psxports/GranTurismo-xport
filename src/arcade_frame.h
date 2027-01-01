#ifndef GT_ARCADE_FRAME_H
#define GT_ARCADE_FRAME_H

#include "game_state.h"

uint32 arcade_pad_decode(PAD_STATE *state, const uint8 *packet);
uint32 arcade_frame_buffers_initialize(void);
uint32 arcade_font_upload(uint32 page);
void arcade_ordering_partition(void);
uint32 arcade_layer_insert(ORDERING_LAYER *node);
uint32 arcade_pad_reset(PAD_STATE *state);
uint32 arcade_menu_input_reset(void);
void arcade_packets_bind(void);
uint32 arcade_display_init(uint32 mode);
void arcade_frame_interval(uint32 frames);
uint32 arcade_background_set(uint32 clear, uint32 red, uint32 green, uint32 blue);
uint32 arcade_font_defaults(uint32 page);
void arcade_scene_init(FRAME_SCENE *context);
void arcade_ordering_init(void);
uint32 arcade_ordering_clear(uint32 index);
uint32 arcade_tables_clear(sint32 mode);
uint32 arcade_tables_bind(void);
uint32 arcade_replay_seal(REPLAY_DIRECTORY *directory);
sint32 arcade_replay_header_check(REPLAY_DIRECTORY *directory);
sint32 arcade_music_count_get(void);
const char *arcade_music_code(uint32 index);
uint32 arcade_packets_select(uint32 index);
uint32 arcade_packets_for_frame(uint32 draw);
uint32 arcade_pad_start(void);
uint32 arcade_card_event(uint32 bit);
sint32 arcade_card_hardware_complete(void);
sint32 arcade_card_hardware_error(void);
sint32 arcade_card_hardware_timeout(void);
sint32 arcade_card_hardware_new(void);
sint32 arcade_card_software_complete(void);
sint32 arcade_card_software_error(void);
sint32 arcade_card_software_timeout(void);
sint32 arcade_card_software_new(void);
uint32 arcade_event_open(uint32 event_class, uint32 specification, uint32 mode, PsxEventCallback callback);
void arcade_events_close(void);
uint32 arcade_controller_ready(uint32 port);
void arcade_controllers_stop(void);
sint32 arcade_vblank_stop(void);
uint32 arcade_vblank_remove(VBLANK_NODE *node);
void arcade_voices_update(void);
void arcade_display_apply(uint32 draw);
void arcade_drawing_apply(uint32 draw);
void arcade_buffers_apply(void);
void arcade_frame_wait(void);
void arcade_ordering_submit(uint32 index);
void arcade_graph_reset(void);
uint32 arcade_frame_prepare(uint32 draw);
void arcade_frame_swap(uint32 mode);
void arcade_frame_send(uint32 draw);

#endif
