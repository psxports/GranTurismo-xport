PROJECT_ROOT := $(abspath ../../..)
SHORT_NAME := GT
FULL_NAME := Gran Turismo
APP_DEFINES := -DXPORT_NATIVE_CD=1 -DXPORT_PAD_DEFAULT_ANALOG=1 -DXPORT_PAD_HACK=1 -DXPORT_GPU_RESET_PSYQ43=1 -DFIELD_RATE=60 -DWND_WIDTH=960 -DWND_HEIGHT=720 -DWND_TITLE='"Gran Turismo (xport)"' -DFULL_NAME='"Gran Turismo"'
APP_C_FLAGS := -std=c17
# keep typed callbacks intact through Binaryen post-emscripten
APP_LINK_FLAGS += -sEMULATE_FUNCTION_POINTER_CASTS=0 -Wl,--export=g_xport_audio_submitted_buffers \
    -Wl,--export=g_xport_audio_nonzero_buffers \
    -Wl,--export=g_xport_audio_peak \
    -Wl,--export=g_xport_audio_output_muted \
    -Wl,--export-memory
APP_SOURCES := \
	$(PROJECT_ROOT)/src/arcade_video.c \
	$(PROJECT_ROOT)/src/arcade_audio.c \
	$(PROJECT_ROOT)/src/arcade_selection.c \
	$(PROJECT_ROOT)/src/arcade_calibration.c \
	$(PROJECT_ROOT)/src/arcade_models.c \
	$(PROJECT_ROOT)/src/arcade_controls.c \
	$(PROJECT_ROOT)/src/arcade_display.c \
	$(PROJECT_ROOT)/src/arcade_frame.c \
	$(PROJECT_ROOT)/src/arcade_interface.c \
	$(PROJECT_ROOT)/src/arcade_options.c \
	$(PROJECT_ROOT)/src/arcade_program.c \
	$(PROJECT_ROOT)/src/arcade_replays.c \
	$(PROJECT_ROOT)/src/arcade_scenes.c \
	$(PROJECT_ROOT)/src/disc_archive.c \
	$(PROJECT_ROOT)/src/boot.c \
	$(PROJECT_ROOT)/src/camera.c \
	$(PROJECT_ROOT)/src/car_catalog.c \
	$(PROJECT_ROOT)/src/car_faces.c \
	$(PROJECT_ROOT)/src/car_geometry.c \
	$(PROJECT_ROOT)/src/car_scene.c \
	$(PROJECT_ROOT)/src/car_specification.c \
	$(PROJECT_ROOT)/src/course_clipping.c \
	$(PROJECT_ROOT)/src/course_data.c \
	$(PROJECT_ROOT)/src/course_render.c \
	$(PROJECT_ROOT)/src/render_depth_cue.c \
	$(PROJECT_ROOT)/src/disc_commands.c \
	$(PROJECT_ROOT)/src/disc_streams.c \
	$(PROJECT_ROOT)/src/ending.c \
	$(PROJECT_ROOT)/src/vehicle_engine.c \
	$(PROJECT_ROOT)/src/math_fixed.c \
	$(PROJECT_ROOT)/src/font_draw.c \
	$(PROJECT_ROOT)/src/game_format.c \
	$(PROJECT_ROOT)/src/menu_frames.c \
	$(PROJECT_ROOT)/src/render_packets.c \
	$(PROJECT_ROOT)/src/game_main.c \
	$(PROJECT_ROOT)/src/disc_files.c \
	$(PROJECT_ROOT)/src/replay_storage.c \
	$(PROJECT_ROOT)/src/save.c \
	$(PROJECT_ROOT)/src/game_runtime.c \
	$(PROJECT_ROOT)/src/race_hud.c \
	$(PROJECT_ROOT)/src/race_events.c \
	$(PROJECT_ROOT)/src/menu_catalog.c \
	$(PROJECT_ROOT)/src/menu_effects.c \
	$(PROJECT_ROOT)/src/menu_events.c \
	$(PROJECT_ROOT)/src/menu_font.c \
	$(PROJECT_ROOT)/src/menu_garage.c \
	$(PROJECT_ROOT)/src/menu_layout.c \
	$(PROJECT_ROOT)/src/menu_resources.c \
	$(PROJECT_ROOT)/src/menu_input.c \
	$(PROJECT_ROOT)/src/menu_installation.c \
	$(PROJECT_ROOT)/src/menu_models.c \
	$(PROJECT_ROOT)/src/menu_navigation.c \
	$(PROJECT_ROOT)/src/menu_offers.c \
	$(PROJECT_ROOT)/src/menu_pages.c \
	$(PROJECT_ROOT)/src/menu_performance.c \
	$(PROJECT_ROOT)/src/menu_pointer.c \
	$(PROJECT_ROOT)/src/menu_preview.c \
	$(PROJECT_ROOT)/src/menu_preview_geometry.c \
	$(PROJECT_ROOT)/src/menu_session.c \
	$(PROJECT_ROOT)/src/menu_shop.c \
	$(PROJECT_ROOT)/src/menu_sound.c \
	$(PROJECT_ROOT)/src/menu_text.c \
	$(PROJECT_ROOT)/src/menu_versus.c \
	$(PROJECT_ROOT)/src/race_menu_text.c \
	$(PROJECT_ROOT)/src/race_opponents.c \
	$(PROJECT_ROOT)/src/parts_inventory.c \
	$(PROJECT_ROOT)/src/parts_tuning.c \
	$(PROJECT_ROOT)/src/parts_menu.c \
	$(PROJECT_ROOT)/src/parts_settings.c \
	$(PROJECT_ROOT)/src/pit_menu.c \
	$(PROJECT_ROOT)/src/polygon_clipping.c \
	$(PROJECT_ROOT)/src/polygon_colors.c \
	$(PROJECT_ROOT)/src/render_projection.c \
	$(PROJECT_ROOT)/src/race_audio.c \
	$(PROJECT_ROOT)/src/race_balance.c \
	$(PROJECT_ROOT)/src/race_flow.c \
	$(PROJECT_ROOT)/src/hd.c \
	$(PROJECT_ROOT)/src/race_frame.c \
	$(PROJECT_ROOT)/src/race_input.c \
	$(PROJECT_ROOT)/src/race_menu_main.c \
	$(PROJECT_ROOT)/src/race_menu_lists.c \
	$(PROJECT_ROOT)/src/race_menu_options.c \
	$(PROJECT_ROOT)/src/race_music.c \
	$(PROJECT_ROOT)/src/race_prizes.c \
	$(PROJECT_ROOT)/src/race_program.c \
	$(PROJECT_ROOT)/src/race_results.c \
	$(PROJECT_ROOT)/src/race_rankings.c \
	$(PROJECT_ROOT)/src/race_scene.c \
	$(PROJECT_ROOT)/src/race_selectors.c \
	$(PROJECT_ROOT)/src/race_timing.c \
	$(PROJECT_ROOT)/src/race_transitions.c \
	$(PROJECT_ROOT)/src/race_trials.c \
	$(PROJECT_ROOT)/src/replay.c \
	$(PROJECT_ROOT)/src/game_saved_settings.c \
	$(PROJECT_ROOT)/src/vehicle_setup.c \
	$(PROJECT_ROOT)/src/render_sky.c \
	$(PROJECT_ROOT)/src/vehicle_suspension.c \
	$(PROJECT_ROOT)/src/vehicle_collision.c \
	$(PROJECT_ROOT)/src/vehicle_contact.c \
	$(PROJECT_ROOT)/src/vehicle_physics.c \
	$(PROJECT_ROOT)/src/vehicle_preview.c

WEB_EXCLUDE_FILES := DATA/SCUS_941.94 DATA/GTMAIN.EXE DATA/GTOS.EXE DATA/GTMENU.EXE DATA/GTEND.EXE \
    DATA/GTMAIN.payload.bin DATA/GTOS.payload.bin DATA/GTMENU.payload.bin DATA/GTEND.payload.bin \
    DATA/SCUS_941.94.payload.bin DATA/GTMAIN.launch.bin DATA/GTMAIN.bios-kernel.bin \
    DATA/MEASURE.QA DATA/GAMEMENU.DAT DATA/STREAM.DAT

include ../../../../xport/src/platform/web/Makefile
