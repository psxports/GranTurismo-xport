#ifndef GAME_SERVICES_H
#define GAME_SERVICES_H
#include "psx.h"
#include "frame.h"
#include "ending.h"
#include "game_runtime.h"
void spu_init(void);
uint32 cd_init(void);
uint32 messages_init(void);
uint32 data_checksum(const uint8 *data, uint32 size);
uint32 race_shutdown(void);
void mdec_reset(uint32 mode);
void arcade_track_preview_request(uint32 track);
void arcade_track_preview_tick(void);
void arcade_track_preview_stop(void);

sint32 arcade_vblank_init(uint32 mode);
uint32 mode_init(void);
uint32 font_init(uint32 page);
uint32 initial_frame(void);
uint32 frame_engine(void);
void frame_vblank(void);
void race_sound_init(void);
void pad_init(void);
uint32 display_init(uint32 flags);
sint32 frame_init(uint32 mode);
uint32 frame_events_init(void);
void frame_callback_insert(VBLANK_NODE *node);
__declspec(noreturn) void arithmetic_failure(uint32 code);
uint32 license_flash_tick(void);
void background_plane_draw(void);
void background_mesh_draw(uint32 side);
void background_draw(uint8 *ordering, sint32 view_index);
uint32 race_program_initialize(void);
uint32 race_program_run(void);
uint32 race_program_exit(void);
uint32 race_status_save_and_stop(void);
uint32 record_delay_begin(void);
uint32 pit_actions_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 pit_settings_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 parts_group_draw(uint8 *ordering, sint32 x, sint32 y, sint32 selection_style, sint32 intensity);
uint32 gear_setup_apply(void);
uint32 turbo_setup_apply(void);
uint32 parts_group_input(void);
uint32 parts_list_input(void);
uint32 license_accept(void);
uint32 license_menu_initialize(void);
void race_stream_resume(void);
sint32 race_music_pause_pending(void);
uint32 brake_ranges_initialize(void);
uint32 race_stream_prepare(void);
uint32 race_finish_music_start(void);
uint32 pit_actions_input(void);
uint32 front_stabilizer_apply(void);
uint32 downforce_ranges_initialize(void);
uint32 pit_adjustments_draw(uint8 *ordering, sint32 x, sint32 y, sint32 selection_style, sint32 intensity);
uint32 spring_values_apply(void);
uint32 height_values_apply(void);
uint32 damper_values_apply(void);
uint32 suspension_setup_apply(void);
uint32 race_results_chrome_draw(uint8 *ordering);
uint32 parts_list_draw(uint8 *ordering, sint32 x, sint32 y, uint32 carried_argument, sint32 intensity);
uint32 menu_model_reveal_initialize(void);
sint32 race_choice_input(MENU_CHOICE *choice, const PAD_STATE *input);
uint32 license_caption_upload(void);
uint32 license_result_draw(void);
void license_hud_draw(void);
void license_screen_draw(void);
uint32 license_test_count_get(void);
uint8 *license_medals(void);
uint32 license_final_unlocked(void);
uint32 license_first_request_draw(void);
uint32 license_second_request_draw(void);
uint32 race_display_clear(void);
sint32 race_choice_input_tick(void);
uint32 brake_setup_apply(void);
void race_labels_prepare(void);
uint32 race_result_confirm_pressed(void);

uint32 rear_stabilizer_level_read(sint32 category);
void part_install(sint32 category, uint16 part);
uint32 record_delay_tick(void);
uint32 record_cancel_enable(void);
sint32 race_choice_confirm(const PAD_STATE *input, MENU_CHOICE *choice);
uint32 race_pad_present(uint32 controller);
uint32 race_check_controllers(void);
uint32 camber_ranges_initialize(void);
uint32 stabilizer_ranges_initialize(void);
uint32 pit_transmission_select(uint32 enabled);
uint32 garage_award_car(const char *name);
uint32 event_best_times_load(uint32 alternate);
uint32 event_best_times_commit(uint32 alternate);
uint32 race_phase_hud_draw(void);
uint32 single_race_results_tick(void);
uint32 arcade_rankings_load(uint32 a0);
uint32 arcade_rankings_commit(uint32 alternate);
uint32 arcade_best_times_load(void);
uint32 race_wash_level_update(void);
#endif
