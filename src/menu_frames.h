#ifndef GT_MENU_FRAMES_H
#define GT_MENU_FRAMES_H

#include "ending.h"

void menu_frame_interval(uint32 frames);
uint32 menu_background_set(uint8 clear, uint8 red, uint8 green, uint8 blue);
sint32 menu_vblank_init(sint32 mode);
sint32 boot_scene_run(FRAME_SCENE *scene);
void ending_frame_interval(uint32 frames);
uint32 ending_layer_insert(ORDERING_LAYER *node);
uint32 ending_background_set(uint8 clear, uint8 red, uint8 green, uint8 blue);
sint32 arcade_scene_run(FRAME_SCENE *scene);
uint8 *arcade_ordering_end(uint32 index);
void menu_frame_wait(void);
void menu_frame_swap(uint32 mode);
uint8 *menu_ordering_end(uint32 index);
void menu_ordering_submit(uint32 index);
void menu_frame_send(uint32 alternate);
uint32 menu_packets_select(uint32 index);
uint32 menu_packets_for_frame(uint32 alternate);
uint32 menu_frame_clear(sint32 mode);
void menu_frame_begin(sint32 mode);
sint32 menu_vblank_stop(void);
void ending_frame_wait(void);
void race_frame_wait(void);
sint32 menu_pad_decode(PAD_STATE *state, const uint8 *packet);

#endif
