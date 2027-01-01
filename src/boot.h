#ifndef GT_BOOT_H
#define GT_BOOT_H

#include "game_state.h"

void boot_snapshot_seed(void);
uint32 boot_playlist_shuffle(uint8 *destination, sint32 count);
uint32 boot_pad_reset(PAD_STATE *state);
uint32 boot_pad_decode(PAD_STATE *state, const uint8 *packet);
uint32 boot_ordering_clear(uint32 index);
sint32 boot_controls_initialize(RACE_CONTROLS *controls);
uint32 arcade_catalog_load(void);
uint32 boot_license_targets(DRIVER_TIME *records, const uint32 *times);
uint32 boot_license_initialize(PROFILE_RESULTS *results);
uint32 boot_results_initialize(void);
uint32 boot_pad_initialize(void);
sint32 boot_pad_find(void);
PAD_STATE *boot_pad_poll(void);
uint32 boot_playlist_initialize(PLAYLIST *playlist, sint32 count);
void boot_packets_bind(void);
uint32 boot_display_init(uint32 mode);
uint32 boot_tables_clear(sint32 mode);
void boot_ordering_partition(void);
void boot_frame_interval(uint32 frames);
uint32 boot_background_set(uint32 clear, uint32 red, uint32 green, uint32 blue);
uint32 boot_layer_insert(ORDERING_LAYER *node);
uint32 boot_tables_prepare(sint32 mode);
void boot_frame_swap(uint32 mode);
void boot_frame_send(uint32 draw);
void boot_buffers_apply(void);
uint32 boot_frame_packets_select(uint32 draw);
void boot_frame_wait(void);
void boot_display_mask_set(uint32 mode);
void boot_ordering_submit(uint32 index);
void boot_display_apply(uint32 draw);
void boot_drawing_apply(uint32 draw);
uint32 boot_packets_select(uint32 index);
uint8 *boot_ordering_end(uint32 index);
void boot_ordering_init(void);
uint32 boot_tables_bind(void);
sint32 boot_vblank_init(uint32 mode);
sint32 boot_vblank_stop(void);
void boot_vblank_insert(VBLANK_NODE *node);
void boot_vblank_remove(VBLANK_NODE *node);
void boot_pad_start(void);
uint32 boot_wait_vblank(void);
void boot_graph_reset(void);

#endif
