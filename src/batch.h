#ifndef GT_BATCH_H
#define GT_BATCH_H

/* retain reviewed legacy declarations while address families are reconciled */
#include "game_first2_registry.h"
#include "game_draft_registry.h"
#include "game_gtend_registry.h"
#include "game_local_stack.h"
void gt_native_exec_prepare(uint32 header);
void gtmenu_native_run(uint32 argc, uint32 argv, uint32 stack);
#include "game_frame_run.h"
#include "game_startup.h"
#include "game_cd_init.h"

sint32 gtos_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity);
sint32 gtend_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity);
void gtmain_native_run(uint32 argc, uint32 argv);
#include "game_format.h"

/* existing native boundaries shared by legacy modules */
uint32 sub_8007BC84(void);
void gt_native_boot_snapshot_seed(void);
void xport_bind_native_spu_transfer(void);
void gtmain_load_bios_kernel(void);
void gtmain_load_image(void);
uint32 gtmain_launch_stack_bound(void);
sint32 gtos_native_file_location(uint32 guest_path, uint32 *sector);

sint32 sub_800229B8(void);
sint32 sub_800229EC(void);
sint32 sub_80028088(void);
sint32 sub_80028324(void);

uint32 gt_bios_a0_06(sint32 status);

uint32 gtend_gpu_queue_read_word(uint32 guest_hardware_address);
uint32 gtend_gpu_completion_exchange(uint32 callback);
void gtend_gpu_sdk_clr(uint32 rectangle, uint32 color);
void gtend_gpu_sdk_dws(uint32 rectangle, uint32 data);
void gtend_gpu_sdk_drs(uint32 rectangle, uint32 data);
void gtend_gpu_sdk_cwb(uint32 data, uint32 words);
void gtend_gpu_sdk_cwc(uint32 linked_commands);
void gtend_gpu_command_direction(uint32 direction);
void gt_gpu_command_direction(uint32 state, uint32 direction);
void gt_gpu_command_words(uint32 state, uint32 data, uint32 words);
uint32 gt_gpu_control_command(uint32 state, uint32 shadow, uint32 command);
sint32 gt_gpu_rectangle_report(uint32 state, uint32 expected_printf, uint32 bad_format, uint32 label_format, uint32 values_format, uint32 label, uint32 rectangle);
uint32 gt_gpu_display_environment(uint32 environment, uint32 state, uint32 video_mode_address, uint32 expected_printf, uint32 log_format, void (*control)(uint32 command));
sint32 gt_gpu_image_write(uint32 state, uint32 rectangle, uint32 data, uint32 (*begin)(void));
sint32 gt_gpu_image_read(uint32 state, uint32 rectangle, uint32 data, uint32 (*begin)(void));
void gt_gpu_linked_draw(uint32 state, uint32 linked_commands);
sint32 gt_gpu_clear_packet(uint32 rectangle, uint32 packed_color, uint32 dimensions, uint32 packet, uint32 status_pointer, void (*submit)(uint32 packet));

uint32 gtend_pad_sdk_receive_load_info(uint32 guest_context);
void gtend_pad_sdk_send_load_act(uint32 guest_context);
uint32 gtend_pad_sdk_receive_load_act(uint32 guest_context);
void gtend_pad_sdk_send_align(uint32 guest_context);
uint32 gtend_pad_sdk_receive_align(uint32 guest_context);
void gtend_pad_sdk_send_main_mode(uint32 guest_context);
uint32 gtend_pad_sdk_receive_main_mode(uint32 guest_context);

uint32 sub_800158E8(void);

uint32 sub_800145AC(uint32 sector_position);

uint32 sub_80014E60(void);
uint32 sub_80014498(void);
uint32 sub_80014554(void);

sint32 sub_80013678(uint32 filename, uint32 descriptor);
sint32 sub_8002C2BC(uint32 filename, uint32 descriptor);
sint32 sub_8001508C(uint32 destination, uint32 sector, uint32 bytes);
sint32 sub_80015250(uint32 destination, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes);
sint32 sub_8002FEB0(uint32 destination, uint32 sector, uint32 bytes);
sint32 sub_80030074(uint32 destination, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes);

uint32 sub_80048B94(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, uint32 mode, uint32 footer);

#define sub_80012164 sub_80011ED4

typedef uint32 (*SCUS_LOGO_CALLBACK)(uint32 position, uint32 color);
sint32 sub_80019BA8(void);
uint32 sub_80045958(uint32 output, uint32 path);
void sub_80035F5C(uint32 frames);
uint32 sub_80035F6C(uint8 clear, uint8 red, uint8 green, uint8 blue);
uint32 sub_80036010(uint32 callbacks);
/* pending adapters must use the existing SDK owner without synthetic progress */
void gtend_native_idle(void);
uint32 sub_8001425C(uint32 destination, uint32 font, uint32 source);
uint32 sub_800149E8(void);
uint32 sub_80044AC0(void);
uint32 sub_80010204(void);
uint32 sub_80030FA8(uint32 state);
void sub_80040674(void);
sint32 sub_800406B8(sint32 mode);
uint32 sub_8003089C(uint32 mode);
uint32 sub_80030A50(uint32 state);
uint32 sub_800414E4(void);
uint32 sub_80041A3C(uint32 first, uint32 second);
uint32 sub_800420BC(void);
void sub_800420DC(void);
uint32 sub_80049CF0(uint32 destination, uint32 bytes);
uint32 sub_80049BE0(uint32 source, uint32 bytes);
uint32 sub_80049C40(sint32 blocking);
void sub_80010A38(void);
sint32 sub_800115A0(uint32 descriptor);
uint32 sub_80010DC8(uint32 snapshot);
void sub_80012F90(void);
uint32 sub_80010F18(uint32 image);
uint32 sub_80012590_gtend(uint32 first, uint32 second, uint32 count);
uint32 sub_800125B8(uint32 first, uint32 second, uint32 capacity);
uint32 sub_800125D8(uint32 mode);
uint32 sub_800129D8(void);
uint32 sub_80012AE4(uint32 mode);
void sub_80012B38_gtend(uint32 frames);
uint32 sub_80012B48(uint32 node);
uint32 sub_80012C38(uint8 clear, uint8 red, uint8 green, uint8 blue);
uint32 sub_80012C84(uint32 font);
uint32 sub_80010D0C(uint32 callbacks);

uint32 gt_resource_sections_bind(uint32 resource);

uint32 sub_80030AEC(uint32 name, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes);
uint32 sub_8004588C(uint32 name);
uint32 sub_8004172C(uint32 state, uint32 port, uint32 slot);
uint32 sub_80041104(void);
uint32 sub_80031134(uint32 name, uint32 archive, uint32 sector, sint32 index, uint32 destination, uint32 capacity);
uint32 sub_80030FF8(uint32 name, uint32 sector, uint32 destination, uint32 bytes);

uint32 sub_800160A8(void);
uint32 sub_80013204(void);

sint32 sub_80040DF0(uint32 destination, uint32 format, const uint32 *arguments, uint32 argument_count);
uint32 sub_80041DA4(uint32 size);
uint32 sub_800117D8(uint32 destination, sint32 count);
uint32 sub_80013034(uint32 state);
uint32 sub_80013094(uint32 port);
uint32 sub_800130D4(uint32 state, uint32 packet);
uint32 sub_80010618(uint32 ordering, uint32 position, uint32 texture, uint32 page, uint32 color);
uint32 sub_80010F6C(uint32 destination, uint32 resource);
uint32 sub_80010FC8(uint32 image, sint32 first_xy, sint32 first_wh, sint32 second_xy, sint32 second_wh, uint32 reverse_order);
uint32 sub_80011090(uint32 ordering, uint32 corners, uint32 color);
uint32 sub_80010CB4(void);
uint32 sub_80011130(uint32 ordering, uint32 position, uint32 texture, uint32 size, uint32 color);
uint32 sub_80011180(uint32 ordering, uint32 mode);
uint32 sub_80012A94(uint32 index);

uint32 sub_80029500(uint32 ordering, sint32 x, sint32 y, uint32 camera_yaw, uint32 camera_pitch, uint32 camera_roll, uint32 object_yaw, uint32 object_pitch, uint32 object_roll, uint32 translation_x, uint32 translation_y, uint32 translation_z, uint32 offset_y, uint32 mesh, uint32 page_first, uint32 clut_first, uint32 page_second, uint32 clut_second, uint32 projection, uint32 width, uint32 height);

sint32 sub_8001498C(uint32 ordering, sint32 x, sint32 y, uint32 text, sint32 font);

uint32 sub_8004520C(void);
uint32 sub_8002AF9C(uint32 input, uint32 output);
uint32 sub_80029DD4(uint32 name, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes);
uint32 sub_80010450(uint32 mode);
uint32 sub_80029FB8(uint32 executable);
uint32 sub_800123D4(void);
uint32 sub_80013170(uint32 replay);
uint32 sub_80029D78(void);
uint32 sub_80011644(void);
void sub_800109A0(void);
uint32 sub_80013058(void);
uint32 sub_800127A8(void);
void sub_80012EEC(void);
uint32 sub_8002AE2C(uint32 mode);
uint32 sub_80041010(uint32 name);
uint32 sub_8002B720(uint32 name, uint32 sector_out, uint32 destination, uint32 capacity);
uint32 sub_8002B85C(uint32 name, uint32 directory, uint32 sector, uint32 index, uint32 destination, uint32 capacity);
uint32 sub_8001C320(uint32 resource, uint32 page);

uint32 sub_800382BC(uint32 context, sint32 radius, uint32 kind);
sint32 sub_8002A4CC(uint32 descriptor);
uint32 sub_8003A49C(sint16 output[2], const sint16 input[2]);
uint32 sub_8003A5C0(uint32 value, uint32 fractional_bits);

uint32 sub_800305DC(uint32 destination, const uint8 *rom_glyph, sint32 pitch);

uint32 sub_8001F028(uint32 font, uint32 ordering, sint32 x, sint32 y, uint32 text, uint32 spacing);
uint32 sub_8002BD5C(uint32 state);

uint32 sub_80013BA0(uint32 callback);
uint32 sub_8003AD4C(void);
uint32 sub_8003AC1C(uint32 state, uint32 packet);

uint32 sub_80017D50(void);
uint32 sub_80030F48(uint32 font, uint32 page, uint32 resource);

/* src/batch_13.c */
uint32 sub_800163F4(uint32 address);
uint32 sub_8001640C(uint32 mode);
uint32 sub_8001E874(uint32 name, uint32 length);
uint32 sub_8001E600_gtend(uint32 name);
uint32 sub_8001E914(uint32 destination, sint32 capacity);
uint32 sub_8001E854(uint32 destination);

/* src/batch_14.c */
uint32 sub_8001E5A4(uint32 destination, uint32 source, uint32 capacity);
uint32 sub_8001E768(void);
uint32 sub_8001E28C(uint32 destination, uint32 source);

/* src/batch_15.c */
void sub_800105A0(void);
uint32 sub_8001064C(void);
uint32 sub_80010668(void);
uint32 sub_80010CCC(uint32 source);
uint32 sub_80010D1C(uint32 destination);
uint32 sub_80010D88(void);
uint32 sub_80010DE4(uint32 destination, uint32 source, uint32 size);
void sub_80010E38(uint32 source);
uint32 sub_80010E78(uint32 source);
uint32 sub_80010EE8(uint32 destination);

/* pending GTOS callees with reviewed original argument positions */
uint32 sub_8002AE80(uint32 destination, uint32 spu_address, uint32 workspace, uint32 capacity, uint32 section);
uint32 sub_8002AF44(uint32 instrument, uint32 alternate);
uint32 sub_80029920(uint32 instrument, sint32 gain, uint32 pan, sint32 priority);
void sub_8002A704(uint32 mode);
uint32 sub_80017C1C(void);
uint32 sub_8001409C(uint32 index);
sint32 sub_80013C00(uint32 descriptor);
uint32 sub_80017B94(uint32 state);
sint32 sub_8002BAC0(uint32 image);
uint32 sub_8002BA84(uint32 mode);
sint32 sub_8002C0DC(uint32 index);
uint32 sub_8002C10C(uint32 resource, uint32 mode);
uint32 sub_8002C1D0(void);
uint32 sub_8002C1F0(void);
uint32 sub_8003D4A0(uint32 handle, const GTEndSoundParameters *parameters);

/* src/batch_16.c */
uint32 sub_80010F68(uint32 flags);
uint32 sub_80010FA0(uint32 destination, uint32 workspace, uint32 size);
uint32 sub_80010FD8(uint32 index);
uint32 sub_80011010(uint32 index, sint32 gain, uint32 pan, sint32 priority);
uint32 sub_800113F8(uint32 selection);
uint32 sub_80011494(void);
uint32 sub_80011634(void);
void sub_80011780(void);

/* src/batch_17.c */
uint32 sub_80012190(void);
uint32 sub_800123B4(void);
sint32 sub_80012590(uint32 row, uint32 column);
sint32 sub_800125CC(uint32 row, uint32 column);
uint32 sub_80012718(void);
uint32 sub_8001276C(void);
sint32 sub_8001349C(uint32 archive, sint32 index);
uint32 sub_800134E0(uint32 archive, uint32 index, uint16 first, uint16 second, uint32 name, uint16 third, uint8 mode_30, uint8 mode_31, uint32 value_34, uint8 mode_2e, uint8 mode_2f, uint32 value_38);
uint32 sub_80013564(uint32 archive, uint32 index, uint32 name);

/* src/batch_18.c */
void sub_80017B70(uint32 state);
uint32 sub_80017BF4(void);
sint32 sub_8003040C(void);
uint32 sub_8003041C(uint32 index);
uint32 sub_8003D3D0(GTEndSoundParameters *parameters, sint32 amplitude, uint32 pan);
uint32 sub_8003D420(uint32 pitch, uint32 base);

/* src/batch_19.c */
sint32 sub_8003DA40(uint32 priority);
void sub_8003DBA0(uint32 voice, const GTEndSoundParameters *parameters);

/* src/batch_20.c */
uint32 sub_80013AA8(uint32 archive, uint32 name, uint32 index);
sint32 sub_80013C50(void);
uint32 sub_80013CAC(uint32 mode);
uint32 sub_800148C8(void);
void sub_800148D8(void);
void sub_80014DB4(void);
uint32 sub_80014DC0(void);
uint32 sub_80017CCC(void);
uint32 sub_80017CE8(void);
uint32 sub_80017D08(void);
uint32 sub_80017D3C(void);

/* src/batch_21.c */
uint32 sub_8002B460(sint32 font);
void sub_8002B530(uint32 flags);
uint32 sub_8002B544(uint32 color);
uint32 sub_8002B5D0(sint32 font, uint32 text);
uint32 sub_8001F1B4(sint32 font, uint32 text, uint32 spacing);
uint32 sub_800148A0(uint32 text);
uint32 sub_80014AF4(sint32 intensity);

/* src/batch_22.c */
uint32 sub_8002B558(sint32 font, uint32 text);
uint32 sub_8002E778(uint32 font, uint32 ordering);
uint32 sub_8002FD80(uint32 font, uint32 ordering, uint32 x, uint32 y, uint32 text);
uint32 sub_8002B6E0(uint32 ordering, uint32 x, uint32 y, uint32 text);

/* src/batch_23.c */
uint32 sub_80030374(uint32 block, uint32 position, uint32 size);
uint32 sub_8002B9BC(uint32 image, uint32 clut_position, uint32 clut_size, uint32 pixel_position, uint32 pixel_size, uint32 pixels_first);

/* src/batch_24.c */
uint32 sub_8002A00C(uint32 ordering, uint32 mode);
uint32 sub_8002C26C(uint32 ordering, uint32 position, uint32 texture, uint32 size, uint32 color);
uint32 sub_80018080(uint32 ordering, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue);

/* src/batch_25.c */
uint32 sub_8002F394(void);
uint32 sub_8002A3AC(uint32 node);
uint32 sub_8003AB7C(uint32 state);
uint32 sub_80017F00(uint32 state);

/* src/batch_26.c */
uint32 sub_8002A118(uint32 first, uint32 second, uint32 capacity);
uint32 sub_8002A138(uint32 mode);
void sub_8002A350(uint32 frames);
uint32 sub_8002A360(uint32 clear, uint32 red, uint32 green, uint32 blue);
uint32 sub_8002C21C(uint32 page);
uint32 sub_80017E58(uint32 context);

/* src/batch_27.c */
uint32 sub_8002F2D8(uint32 first, uint32 second, uint32 count);
uint32 sub_80038C24(uint32 index);
uint32 sub_8002F2F8(sint32 mode);
uint32 sub_8002A0F0(uint32 first, uint32 second, uint32 count);

/* src/batch_28.c */
uint32 sub_80013AD0(uint32 archive);
sint32 sub_80013B24(uint32 archive);

/* src/batch_29.c */
uint32 sub_8003ABDC(uint32 port);
uint32 sub_800140C4(void);
uint32 sub_800142CC(uint32 mode);
uint32 sub_800143A4(void);
uint32 sub_80014414(void);
uint32 sub_80017F54(uint32 state, uint32 descriptor);
uint32 sub_80017FBC(uint32 state, uint32 descriptor);

/* src/batch_30.c */
uint32 sub_8003BB14(uint32 state, uint32 port, uint32 slot);
uint32 sub_8003BC70(uint32 state);

/* src/batch_31.c */
uint32 sub_8002BD18(uint32 state);
uint32 sub_800146B4(void);
uint32 sub_800146E4(void);
uint32 sub_8001429C(void);
uint32 sub_80014134(void);
uint32 sub_8001F16C(uint32 ordering, sint32 x, sint32 y, uint32 text, uint32 spacing);
uint32 sub_80014764(uint32 ordering, sint32 x, sint32 y, uint32 text);

/* src/batch_33.c */
uint32 sub_8002BE24(uint32 state, uint32 character, uint32 ordering, uint32 position, uint32 size);

/* src/batch_34.c */
sint32 sub_80018038(void);

/* reviewed GTOS angle helpers */
sint32 sub_80038F60(sint16 value);
sint32 sub_80038FE4(sint16 y, sint16 x);

/* src/batch_36.c */
sint32 sub_80031790(uint32 output, uint32 matrix);

/* src/batch_37.c */
sint32 sub_80038DD8(uint32 context);
sint32 sub_80038E9C(uint32 context);
uint32 sub_80031524(uint32 context);

/* src/batch_38.c */
uint32 sub_8002CE3C(uint32 context);
uint32 sub_80031D14(uint32 context, uint32 matrix);
sint32 sub_800381D8(uint32 context, sint32 scale);
uint32 sub_80038244(uint32 context, sint32 x, sint32 y, sint32 z);

/* src/batch_39.c */
uint32 sub_8003A5C4(void);

/* src/batch_40.c */
sint32 sub_8002F17C(void);
uint32 sub_80038DB8(uint32 strings, uint32 index);
uint32 sub_80038DAC(uint32 index);
uint32 sub_8003A438(uint32 index);
uint32 sub_80038CA0(uint32 draw);

/* src/game_draft_gtos_polygons_clipped.c */
uint32 sub_80033DDC(uint32 model, uint32 context);

/* src/batch_41.c */
uint32 sub_8003A6AC(void);

/* src/game_draft_gtos_arcade.c */
sint32 sub_8002D1E8(uint32 context, uint32 levels, uint32 mode);

/* src/game_draft_gtos_frame.c */
uint32 sub_8003A874(void);
void sub_8003A8F8(uint32 node);

/* src/batch_42.c */
uint32 sub_8003A758(uint32 bit);
sint32 sub_8003A774(void);
sint32 sub_8003A794(void);
sint32 sub_8003A7B4(void);
sint32 sub_8003A7D4(void);
sint32 sub_8003A7F4(void);
sint32 sub_8003A814(void);
sint32 sub_8003A834(void);
sint32 sub_8003A854(void);
uint32 sub_8003BA00(uint32 event_class, uint32 specification, uint32 mode, PsxEventCallback callback);

/* src/batch_43.c */
void sub_8003A9A4(void);
uint32 sub_8003AA00(uint32 port);
void sub_8003AA64(void);
sint32 sub_8003AAC8(void);

/* src/game_draft_gtos_sound_tick.c */
uint32 sub_8003BF7C(void);
void sub_8003C240(uint32 sequence, uint32 track, uint32 note, uint32 velocity, uint32 duration);
void sub_8003C530(uint32 sequence);
void sub_8003C820(void);
void sub_8003C954(void);
uint32 sub_8003D21C(uint32 sequence);
uint32 sub_8003D810(uint32 owner);
uint32 sub_8003D860(uint32 owner);
uint32 sub_8003D8C0(uint32 owner, uint16 pitch);
uint32 sub_8003D920(uint32 owner, const GTEndSoundParameters *parameters);
sint32 sub_8001F24C(uint32 list, uint32 input);
sint32 sub_80023D98(uint32 list, uint32 input);
uint32 sub_8003D040(uint32 sequence);
uint32 sub_8003CFA0(uint32 sequence);
uint32 sub_8003D09C(uint32 sequence, uint32 data, uint32 bank);
sint32 sub_80010408(void);
uint32 sub_8002D798(uint32 context, uint32 model, sint32 roll, sint32 steering, sint32 yaw);
uint32 sub_8002D91C(uint32 context, uint32 mesh);

/* src/batch_44.c */
uint32 sub_8003AE34(uint32 node);
void sub_8003BF50(void);

/* src/batch_45.c */
uint32 sub_8003B9D8(uint32 mode);
uint32 sub_8003CB90(uint16 volume);
uint32 sub_8003CC5C(uint32 frequency);
void sub_8003CD30(uint16 frequency);
void sub_8003CBE0(void);
void sub_8003CC90(void);
uint32 sub_8003CD40(uint8 mode, uint32 delay, uint32 feedback);
uint32 sub_8003D9AC(void);
void sub_8003CF40(void);

/* src/batch_46.c */
uint32 sub_8003D200(uint32 sequence);
uint32 sub_8003D2A8(uint32 sequence);
sint32 sub_8003D650(uint32 ramp, sint32 current, sint32 target, sint32 milliseconds);
sint32 sub_8003D788(uint32 sequence, uint16 target, sint32 milliseconds);
sint32 sub_8003D7C4(uint16 target, sint32 milliseconds);

/* src/batch_47.c */
sint32 sub_800299F0(uint32 shift);
uint32 sub_8002B24C(uint8 character);
void sub_8002B334(sint16 x, sint16 y);
uint32 sub_8002B364(uint32 ordering);
uint32 sub_8002B3F0(uint32 ordering, sint16 x, sint16 y, uint32 text);
uint32 sub_8002BB30(uint32 resource, uint32 index, uint32 destination);
uint32 sub_8002BB70(uint32 index);
uint32 sub_8002BC10(uint32 index);
sint32 sub_8002BC3C(uint32 resource, sint32 page);
sint32 sub_8002BCA0(uint32 resource, sint32 palette, uint32 index);

/* src/batch_48.c */
sint32 sub_8003043C(void);
uint32 sub_8003044C(uint32 index);
sint32 sub_8002BBA0(uint32 name);
sint32 sub_800307FC(uint32 name);
uint32 sub_8002CB00(uint32 ordering, uint32 bounds, uint32 color);
uint32 sub_8002CC74(uint32 section);
uint32 sub_8002CCEC(uint32 section, uint32 page);
uint32 sub_8002CD78(uint32 bundle, uint32 page);
uint32 sub_8002CE68(uint32 state);

/* src/batch_49.c */
sint32 sub_8002CEA4(uint32 matrix, sint16 yaw, sint16 pitch, sint16 roll);
uint32 sub_8002D0C8(uint32 object, uint32 parent);
uint32 sub_8002D130(uint32 destination, uint32 source);
uint32 sub_8002E720(uint32 ordering, uint32 offset, uint32 top_left, uint32 bottom_right);
uint32 sub_8002E7D0(uint32 index);
uint32 sub_8002E7FC(uint32 ordering, uint32 endpoints, uint32 color);
uint32 sub_8002E84C(uint32 destination, uint32 source);
uint32 sub_8002F00C(sint32 expected, uint32 category, uint32 selection, uint32 archive);
sint32 sub_8002F06C(uint32 category, uint32 selection, uint32 archive);
uint32 sub_8002F0A8(uint32 category, uint32 selection, uint32 archive);
uint32 sub_8002F0E0(uint32 base, uint32 category);

/* src/batch_50.c */
uint32 sub_8002E86C(uint32 destination, uint32 source, uint32 descriptors, uint32 archive);
uint32 sub_8002EA88(uint32 destination, uint32 settings, uint32 archive);

/* src/batch_51.c */
uint32 sub_8003A474(uint32 index);
uint32 sub_8003EA48(void);

/* src/batch_52.c */
uint32 sub_8007A468(uint32 flags);
uint32 sub_8007A484(void);
uint32 sub_8007A4A4(void);
uint32 sub_8007A4C4(void);
uint32 sub_8007A4E4(void);
uint32 sub_8007A504(void);
uint32 sub_8007A524(void);
uint32 sub_8007A544(void);
uint32 sub_8007A564(void);

/* src/game_draft_bootstrap.c */
uint32 sub_8007BD58(uint32 address, uint32 value, uint32 size);
uint32 sub_80019EC0(uint32 argument0, uint32 argument1);
void gtmain_native_main(void);
uint32 gtmain_heap_alloc(uint32 bytes);

/* src/game_draft_agent2_small.c */
void sub_80019EE8(void);
uint32 gt_draft_8002AD7C(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
uint32 gt_draft_80029E3C(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
uint32 gt_draft_8002FC74(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
uint32 gt_draft_80029C28(void);
uint32 gtmain_menu_transition_enter(uint32 a0);
uint32 gt_draft_8002A500(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
uint32 gt_draft_80030E1C(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
uint32 gt_draft_80030938(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
uint32 gt_draft_8001ECA8(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
uint32 gt_draft_8001DD9C(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);

/* src/batch_53.c */
sint32 sub_80011C54(void);
uint32 sub_80011F54(void);
void sub_80011FBC(void);
uint32 sub_800124CC(void);
uint32 sub_80012504(sint32 track);
uint32 sub_80012860(void);

/* src/batch_54.c */
void sub_80011908(void);
uint32 sub_80017298(sint8 make, sint8 kind);

/* src/game_draft_gtos_sound.c */
sint32 sub_8001017C(void);
void gtos_sequence_init(void);
void gtos_reverb_init(void);
void gtos_sound_init(void);

/* src/game_draft_gtos_sound_tick.c */
void sub_80010154(void);

/* src/batch_55.c */
uint32 sub_800105A8(void);
uint32 sub_800105D0(void);
uint32 sub_800108A4(void);
uint32 sub_80010928(void);

/* src/game_draft_gtos_startup.c */
void gtos_input_reset(void);
uint32 gtos_input_poll(void);
uint32 sub_800114DC(void);
sint32 sub_8001AB7C(uint32 mode);
void gtos_arcade_track_preview_initialize(void);
uint32 gtos_saved_data_store(uint32 state);
uint32 gtos_native_transition(uint32 executable);

/* src/batch_56.c */
void sub_80011044(void);
void sub_800110D4(uint32 image, const PSX_RECT *rectangle);

/* src/game_draft_gtos_startup.c */
uint32 sub_800111C4(void);

/* src/game_draft_gtos_movie.c */

/* src/game_draft_gtos_startup.c */
uint32 sub_80011918(uint32 archive, uint32 name, uint32 destination);
sint32 sub_80013A40(uint32 archive, uint32 entry, sint32 ordinal);

/* src/game_draft_gtos_startup.c */
uint32 sub_800104C0(void);

/* src/batch_57.c */
uint32 sub_8001055C(void);
uint32 sub_80040D10(uint32 address, uint32 size);
uint32 sub_80040D90(void);

/* src/batch_58.c */
sint32 sub_80010680(void);

/* src/game_draft_gtos_intro.c */
uint32 sub_8001060C(void);
uint32 sub_800106A0(void);

/* src/game_draft_gtos_arcade.c */
uint32 sub_8002A050(uint32 ordering, uint32 corners, uint32 color);

uint32 sub_8001B14C(uint32 tag, sint32 x, sint32 y, uint32 intensity);
uint32 gtos_menu_page_draw(uint32 state, sint32 x, sint32 y, uint32 previous);
typedef uint32 (*GTOS_PAGE_CALLBACK)(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color);
GTOS_PAGE_CALLBACK gtos_page_callback_resolve(uint32 callback);
uint32 sub_8001E694(GTOS_PAGE_CALLBACK callback, uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color);
void gtos_data_unpack(uint32 output, uint32 input, uint32 bytes);
void gtos_arcade_font_init(void);

/* src/batch_59.c */
void sub_8002FCD0(uint32 draw);
void sub_8002FD24(uint32 draw);
void sub_8002B224(void);
void sub_80038CE0(void);
void sub_80038D2C(uint32 index);
void sub_8002F3E4(void);
uint32 sub_8002F40C(uint32 draw);
void sub_8002F438(uint32 mode);
void sub_8002F4C0(uint32 draw);

/* src/batch_60.c */
sint32 sub_80012504_gtos(uint8 restore);
sint32 sub_800125EC(void);
uint32 sub_80013398(void);
uint32 sub_8001340C(void);

/* src/game_draft_gtos_startup.c */
sint32 sub_80012654(sint32 index);

/* src/game_draft_gtos_startup.c */
void sub_800117A8(void);

/* src/batch_63.c */
sint32 sub_80018594(void);

/* src/game_draft_gtos_arcade.c */

/* src/batch_64.c */
uint32 sub_8004228C(uint32 name, uint32 length);

/* empty transfer preserves the preceding relocation result */
uint32 sub_8003D600(uint32 spu_address, uint32 source, uint32 bytes, uint32 empty_result);

/* src/batch_65.c */
uint32 sub_8002FCAC(void);

/* src/game_draft_gtos_cd.c */
void gtos_cd_stream_start(void);
void gt_project_disc_toc_bind(void);
uint32 gtos_cd_dispatch(void);
void gtos_cd_movie_mode(void);

/* src/game_draft_gtos_bank.c */
void gtos_sound_bank_load(void);
void gtos_arcade_sound_bank_load(void);

/* src/batch_66.c */
uint32 sub_8003B9C0(uint32 address);

sint32 sub_8004A260(uint32 archive, sint32 index);

/* src/batch_67.c */
uint32 sub_8004A364(uint32 archive, uint32 bytes, uint32 name, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f);
uint32 sub_8004A5BC(uint32 archive, sint32 index);
uint32 sub_8004A74C(uint32 archive, uint32 name, uint32 bytes, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f);
uint32 sub_800135A0(uint32 archive, uint32 bytes, uint32 name, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f);
uint32 sub_800137F8(uint32 archive, sint32 index);
uint32 sub_80013988(uint32 archive, uint32 name, uint32 bytes, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f);

uint32 sub_80013CBC(uint32 index, sint32 intensity);
uint32 sub_80013E60(sint32 intensity);

/* src/batch_68.c */
uint32 sub_80013BC0(uint32 name);
sint32 sub_80013F2C(sint32 channel, sint32 intensity);
sint32 sub_80013FCC(uint16 buttons, sint32 selection, sint32 count, uint32 decrement_mask, uint32 increment_mask, sint32 sound, uint32 wrap);

uint32 sub_80018D08(sint32 category, sint32 selected, uint32 player);
uint32 sub_80019758(uint32 index);
uint32 sub_800197E4(uint32 player);
uint32 sub_8001881C(sint32 category, uint32 player);
uint32 sub_80019824(uint32 player);
void sub_80019924(void);
sint32 sub_800185E8(sint32 index, uint32 destination);

/* src/batch_69.c */
uint32 sub_800186E8(void);
uint32 sub_8001872C(sint32 category, uint32 player);
void sub_800189F8(void);
uint32 sub_80018DBC(uint32 entries, uint32 progress, uint32 index, uint32 style);
uint32 sub_80018DF0(uint32 destination, uint32 category);
sint32 sub_80019720(sint32 count, sint32 index, uint32 forward);
void sub_800198CC(uint32 player);
uint32 sub_8001994C(uint32 index);

uint32 sub_8001E1BC(uint32 destination, sint32 value, uint32 suffix);
uint32 sub_8001E108(uint32 ordering, sint32 x, sint32 y, uint32 text, sint32 cell_width, sint32 font);

/* src/game_draft_gtos_arcade.c */
uint32 sub_8001E4F4(uint32 image, uint32 ordering, sint32 x, sint32 y, uint32 intensity);
uint32 sub_800191F8(uint32 kind, uint32 ordering, sint32 x, sint32 y, uint32 intensity);
uint32 sub_80018E4C(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 value, sint32 limit);
uint32 sub_80019084(uint32 ordering, uint32 rows, sint32 x, sint32 y, sint32 intensity, sint32 selected);
uint32 sub_800192F0(uint32 ordering, sint32 category, sint32 selected, sint32 number_x, sint32 number_y, sint32 class_x, sint32 class_y, sint32 intensity, uint32 small);
uint32 sub_800194B8(uint32 ordering, uint32 output, uint32 rows, uint32 player, uint32 badges, sint32 badge_x, sint32 badge_y, sint32 number_x, sint32 number_y, uint32 small, sint32 class_x, sint32 class_y, sint32 stats_x, sint32 stats_y);

/* src/batch_70.c */
uint32 sub_8001E1FC(uint32 destination, sint32 value, uint32 suffix, sint32 thousands);
uint32 sub_8001E32C(uint32 ordering, sint32 x, sint32 y, uint32 text);
uint32 sub_8001E410(uint32 ordering, sint32 x, sint32 y, uint32 text);

/* src/game_draft_gtos_arcade.c */

uint32 sub_8001E56C(uint32 descriptor, uint32 ordering, sint16 x, sint16 y, uint8 intensity, sint32 scale);

/* src/batch_71.c */
uint32 gt_packet_partial_ordering_link(uint32 ordering, uint32 packet);
uint32 sub_8001ECF8(uint32 ordering, uint32 coordinates, uint32 color);
uint32 sub_8001ED64(uint32 ordering, sint32 x, sint32 y, uint32 color);
uint32 sub_8001EDAC(uint32 ordering, sint32 x, sint32 y, uint32 color);
uint32 sub_8001EDF4(uint32 ordering, sint32 x, sint32 y, uint32 color);
uint32 sub_8001EE3C(uint32 ordering, sint32 x, sint32 y, uint32 color);
uint32 sub_8001EE84(uint32 ordering, uint32 coordinates, uint32 colors);

/* src/batch_72.c */
void gt_settings_payload_copy96(uint32 destination, uint32 source);
uint32 sub_8001EF30(uint32 ordering, sint32 x, sint32 y, sint32 width, sint32 height, sint32 intensity, uint8 r0, uint8 g0, uint8 b0, uint8 r1, uint8 g1, uint8 b1);
uint32 sub_8001F7AC(uint32 owner, sint32 index);
uint32 sub_8001F8C0(uint32 owner, sint32 index);
uint32 sub_8001F9B8(uint32 data);
sint32 sub_8001F9E4(uint32 data);

/* src/batch_73.c */
uint32 sub_80019974(uint32 ordering, sint32 x, sint32 y, uint32 palette, sint32 intensity);
uint32 sub_80019A3C(void);
uint32 sub_80019A80(void);

/* src/game_draft_gtos_arcade.c */
uint32 sub_8001F314(uint32 ordering, uint32 descriptor, sint32 x, sint32 y, sint32 intensity, uint32 color_flag, uint32 reverse, uint32 lower_title);
/* src/game_draft_gtos_resources.c */
uint32 sub_80019AB4(void);
void gtos_music_prepare(uint32 name_index, uint32 repeat);
void gtos_music_location_init(void);
void gtos_resources_init(void);

sint32 sub_80022BC0(uint32 ordering, uint32 selector, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity, uint32 publish, uint32 output);

/* src/batch_74.c */
sint32 sub_80019E70(void);
sint32 sub_80019EA8(sint32 previous);
sint32 sub_80019EA0(void);
sint32 sub_80022AE4(uint32 selector, uint32 input);
sint32 sub_80019EE0(void);
sint32 sub_8001A014(void);
sint32 sub_8001A050(void);

/* src/game_draft_gtos_arcade.c */
sint32 sub_80019F7C(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);

/* src/batch_75.c */
uint32 sub_80023C00(sint32 competitor);
uint32 sub_80023C54(void);

/* src/game_draft_gtos_arcade.c */
sint32 sub_80019D74(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
sint32 sub_8001A130(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);

/* src/game_draft_gtos_startup.c */
sint32 sub_8001A084(uint32 state);
sint32 sub_8001A290(void);

/* src/game_draft_gtos_arcade.c */

/* src/batch_76.c */
uint32 sub_80023C9C(void);
uint32 sub_80023CF0(void);
sint32 sub_80023B5C(void);
sint32 sub_80023BE0(void);

/* src/batch_77.c */
uint32 sub_8002341C(uint32 ordering, uint32 x, uint32 y, sint32 intensity, sint32 competitor);
sint32 sub_800235E8(void);
sint32 sub_80023784(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);

/* src/batch_78.c */
sint32 sub_8002460C(sint32 mode);
sint32 sub_80024660(sint32 mode);

/* src/game_draft_gtos_arcade.c */
uint32 sub_80023FD0(uint32 ordering, uint32 descriptor, sint32 x, sint32 y, sint32 intensity);

/* src/game_draft_gtos_arcade.c */
uint32 sub_80024170(uint32 output, uint32 ordering, uint32 selector, sint32 x, sint32 y, sint32 intensity, uint32 flags);
/* src/batch_79.c */
uint32 sub_800246B4(uint32 settings, sint32 kind);
uint32 sub_80024790(uint32 original, uint32 replacement, uint32 mapping);
sint32 sub_80024854(sint32 button, sint32 action, uint32 mapping);

/* src/batch_80.c */
sint32 sub_8002499C(sint32 kind, sint32 direction, uint32 mapping);
uint32 sub_80024C20(uint32 original, uint32 replacement, uint32 mapping);

/* src/batch_81.c */
sint32 sub_80024D30(sint32 button, sint32 action, uint32 mapping);
sint32 sub_80024EB8(sint32 kind, sint32 direction, uint32 mapping);
uint32 sub_80024F00(sint32 original, sint32 replacement, uint32 mapping);

/* src/batch_82.c */
sint32 sub_80025010(sint32 button, sint32 action, uint32 mapping);
sint32 sub_80025180(uint32 input);
void sub_8002524C(sint32 row, uint32 input, uint32 player, uint32 settings);

/* src/batch_83.c */
uint32 sub_800253A4(uint32 device, uint32 player);
uint32 sub_80025444(sint32 mode, uint32 ordering, uint32 x, uint32 base_y, uint32 row_y, sint32 intensity, sint32 variant, sint32 line_intensity, uint32 side);

/* src/batch_84.c */
uint32 sub_80025A04(sint32 mode, uint32 ordering, uint32 x, uint32 base_y, uint32 row_y, sint32 intensity, sint32 variant, uint32 side);
uint32 sub_80025B90(sint32 action, uint32 ordering, uint32 x, uint32 y, sint32 intensity, sint32 variant, sint32 preset, uint32 side);
uint32 sub_80025E48(uint32 ordering, uint32 x, uint32 base_y, sint32 intensity, uint32 rows, uint32 settings, uint32 player, sint32 selected, uint32 reserved, uint32 enabled);

/* src/batch_85.c */
sint32 sub_80026290(sint32 value, sint32 lower, sint32 upper);
sint32 sub_800262B8(sint32 first, sint32 second);
sint32 sub_800262D4(sint32 first, sint32 second);
sint32 sub_800262F0(uint32 position, uint32 first_extent, uint32 second_extent, sint32 lower, sint32 upper);
sint32 sub_8002638C(sint32 value, sint32 lower, sint32 upper, uint32 decrement, uint32 increment);
sint32 sub_80026418(uint32 player, uint32 settings);

/* src/batch_86.c */
sint32 sub_8002648C(sint32 selection, uint32 input, uint32 reserved, uint32 settings, sint32 mode);
sint32 sub_80026484(sint32 selection, uint32 input, uint32 reserved, uint32 settings);
sint32 sub_800265CC(sint32 selection, uint32 input, uint32 alternate, uint32 player, uint32 settings);

/* src/batch_87.c */
sint32 sub_80026B1C(sint32 value, sint32 divisor);
uint32 sub_80026B54(sint32 value, uint32 output);
sint32 sub_80026C14(uint32 ordering, uint32 text, sint32 x, sint32 y, sint32 number, sint32 intensity, uint32 pulse);

/* src/batch_88.c */
uint32 sub_80026D14(uint32 ordering, sint32 first, sint32 second, sint32 lower, sint32 upper, sint32 x, sint32 divisor, sint32 y, uint32 palette, sint32 intensity);
uint32 sub_80026E30(sint32 value, sint32 lower, sint32 upper, uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 alternate);

/* src/batch_90.c */
uint32 sub_800270AC(sint32 value, sint32 lower, sint32 upper, sint32 center, sint32 inner, sint32 outer, uint32 ordering, sint32 x, sint32 y, sint32 intensity, uint32 selection, sint32 left_limit, sint32 right_limit);

/* src/batch_91.c */
uint32 sub_80027704(sint32 value, sint32 lower, sint32 upper, sint32 inner, sint32 outer, uint32 ordering, sint32 x, sint32 y, sint32 intensity, uint32 selection, uint32 label);

/* src/batch_92.c */
uint32 sub_80027A3C(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, uint32 settings, uint32 player, uint32 enabled);

/* src/batch_93.c */
uint32 sub_80028364(uint32 table, sint32 count, uint32 context);
uint32 sub_8002835C(uint32 table, sint32 count);
uint32 sub_8002845C(void);

/* src/batch_94.c */
sint32 sub_80028544(uint32 target, sint32 category, uint32 context);
sint32 sub_8002853C(uint32 target, sint32 category);
sint32 sub_8002865C(uint32 target);

/* src/batch_95.c */
uint32 sub_800287E8(uint32 group);
uint32 sub_80028938(void);

/* src/batch_96.c */
uint32 sub_80028978(uint32 descriptors, uint32 entries, sint32 count, uint32 category, uint32 context);

/* src/batch_97.c */
sint32 sub_80028C8C(uint32 request, uint32 controls);

/* src/batch_98.c */
uint32 sub_80028FA4(uint32 ordering, uint32 request, sint32 x, sint32 y, sint32 intensity);

/* src/batch_99.c */
uint32 sub_800290E0(uint32 ordering, uint32 request, sint32 x, sint32 y, sint32 intensity);
uint32 sub_8002926C(uint32 ordering, uint32 request, sint32 x, sint32 y, sint32 intensity);

/* src/batch_100.c */

/* src/batch_101.c */
uint32 sub_80029860(uint32 pose, uint32 ordering, sint32 x, sint32 y, uint32 offset_y, uint32 mesh, uint32 page_first, uint32 clut_first, uint32 page_second, uint32 clut_second, uint32 projection, uint32 width, uint32 height);

/* src/batch_102.c */
sint32 sub_80029AAC(uint32 context);

/* src/batch_103.c */
sint32 sub_80010B98(uint32 context);

/* src/batch_104.c */
uint32 sub_80029B98(uint32 path, uint32 destination, uint32 requested_bytes);
sint32 sub_80029E68(uint32 snapshot);

/* src/batch_105.c */
uint32 sub_8002C9B4(uint32 destination, uint32 milliseconds);
void sub_8002EDB4(uint32 settings, uint32 category, uint32 source);

/* src/batch_106.c */
uint32 sub_80042200(void);
sint32 sub_80042224(sint8 character);
uint32 sub_800423B0(uint32 destination);
uint32 sub_80042464(uint32 destination, sint32 capacity);

/* src/batch_108.c */
uint32 sub_80010154_scus(uint32 destination, uint32 values);
uint32 sub_800101EC(uint32 destination);
uint32 sub_80010298(void);
uint32 sub_80010428(void);
sint32 sub_8001045C(void);
uint32 sub_80010500(void);
uint32 sub_80010B70(uint32 destination, sint32 count);

/* src/batch_109.c */
uint32 sub_80010590(uint32 first_position, uint32 second_position, uint32 resource);
uint32 sub_800105F0(uint32 ordering, uint32 color);
uint32 sub_800107AC(void);
uint32 sub_800107D4(uint32 position, uint32 color);
uint32 sub_80010808(uint32 position, uint32 color);
uint32 sub_8001095C(void);
uint32 sub_800109D4(void);

/* src/batch_111.c */
uint32 sub_800111EC(uint32 first, uint32 second, uint32 capacity);
uint32 sub_8001120C(uint32 mode);
uint32 sub_80011C08(sint32 mode);
uint32 sub_80011CA4(void);

/* src/batch_112.c */
void sub_80011424(uint32 frames);
uint32 sub_80011434(uint32 clear, uint32 red, uint32 green, uint32 blue);
uint32 sub_80011480(uint32 node);

/* src/batch_113.c */
uint32 sub_80011D1C(sint32 mode);
void sub_80011D48(uint32 mode);
void sub_80011DD0(uint32 draw);
void sub_80012B10(void);
uint32 sub_80012B38(uint32 draw);
void sub_80012B78(void);
void sub_80012BC4(uint32 mode);
void sub_80012BEC(uint32 index);
void sub_80012D6C(uint32 draw);
void sub_80012DC0(uint32 draw);
uint32 sub_80012E1C(uint32 index);
uint32 sub_80012E58(uint32 index);

/* src/batch_114.c */
uint32 sub_8001631C(uint32 bytes);
uint32 sub_800168DC(void);
uint32 sub_80016984(uint32 destination);
uint32 sub_80016A24(uint32 destination, sint32 capacity);

/* src/batch_115.c */
uint32 sub_800167FC(uint32 start, uint32 size);
uint32 sub_8001687C(void);
uint32 sub_80011BE8(uint32 first, uint32 second, uint32 count);
uint32 sub_800111C4_scus(uint32 first, uint32 second, uint32 count);

/* src/batch_116.c */
uint32 sub_80016144(void);
uint32 sub_80016180(void);
uint32 sub_800163F4_scus(uint32 destination, uint32 source);

/* src/batch_117.c */
uint32 sub_80012EC4(uint32 mode);
uint32 sub_80012FF4(void);
void sub_80013340(uint32 node);
void sub_800133CC(uint32 node);

/* src/batch_118.c */
void sub_80012E80(void);

/* src/batch_119.c */
uint32 sub_8001BD48(uint32 page);
uint32 sub_80023520(uint32 state);

/* src/batch_120.c */
uint32 sub_800174E8(uint32 image);
uint32 sub_80018618(void);
void sub_80032418(uint32 enabled);

/* src/batch_121.c */
sint32 sub_80024440(void);
uint32 sub_80024930(uint32 ordering, sint32 x, uint32 y, uint32 width, uint32 slow);

/* src/batch_122.c */
uint32 sub_80019D38(uint32 ordering, uint32 x, uint32 y, uint32 width, uint32 height);
uint32 sub_80019D8C(uint32 ordering, sint32 x, uint32 y, uint32 width, uint32 node);
uint32 sub_80019FA8(uint32 ordering, sint32 x, uint32 y, uint32 width, uint32 node);
uint32 sub_8001A0BC(uint32 ordering, uint32 owner);

/* src/batch_123.c */
uint32 sub_80019D18(void);
uint32 sub_8001A488(uint32 event);
void sub_8001A8B8(uint8 active);

/* src/batch_124.c */
uint32 sub_80023ABC(void);
uint32 sub_800308F0(uint32 path, uint32 destination, uint32 requested_bytes);

/* src/game_draft_first2_resource_sections.c */
uint32 sections_read_retry(uint32 path, uint32 destination, uint32 requested_bytes);
uint32 gtmain_resource_sections_load(uint32 path, uint32 destination, uint32 requested_bytes);

/* src/batch_125.c */
uint32 sub_80020688(void);

/* src/batch_126.c */
void sub_80035594(uint32 pixels, const uint8 *bitmap, uint32 colors, sint32 pitch);

/* src/batch_127.c */
void sub_8003697C(void);
void sub_80032390(uint32 mode);

/* src/batch_128.c */
uint32 sub_8003EC68(uint32 index);
void sub_80036954(uint32 index);
void sub_80032350(uint32 alternate);

/* src/batch_129.c */
uint32 sub_80032E54(void);
uint32 sub_80032EAC(uint32 destination, uint32 capacity);

/* src/batch_130.c */
uint32 sub_80017590(uint32 name);
uint32 sub_80017668(uint32 name);

/* src/batch_131.c */
uint32 sub_80040420(uint32 index);
uint32 sub_8003E618(uint32 alternate);
uint32 sub_80034C24(sint32 mode);
uint32 sub_8002394C(sint32 mode);

/* src/batch_132.c */
uint32 sub_80041888(uint32 state);

/* src/batch_134.c */
uint32 sub_80040A24(uint32 node);
uint32 sub_80041558(uint32 node);

/* src/batch_135.c */
uint32 sub_800414A4(uint32 mode);
uint32 sub_800414CC(uint32 address);

/* src/batch_136.c */
uint32 sub_80014798(uint32 ordering, sint32 x, sint32 y, uint32 text);

/* src/batch_137.c */
uint32 sub_80014C44(void);

uint32 sub_8001ACE0(uint32 ordering, sint32 x, sint32 y, uint32 intensity, uint32 record, uint32 color);
uint32 sub_8001AE80(uint32 ordering, sint32 x, sint32 y, uint32 intensity, sint32 selected, uint32 preview, sint32 vertical, uint32 parity_offset);

/* src/batch_138.c */
sint32 sub_80018AFC(void);

sint32 sub_80018ADC(void);

uint32 sub_8001A694(uint32 tag, sint32 x, sint32 y, sint32 intensity);

uint32 sub_8001AA34(uint32 unlocked);

/* src/batch_139.c */
sint32 sub_80018240(sint32 selected, uint32 player);
uint32 sub_8001AA2C(void);
uint32 sub_8001AB3C(void);

uint32 sub_80018274(sint32 category, sint32 choice, uint32 player);
sint32 sub_8001A2F8(void);

/* src/batch_140.c */
uint32 sub_8001F240(uint32 descriptor);

/* src/batch_141.c */
uint32 sub_8001C204(uint32 unlocked);
uint32 sub_8001C1FC(void);

uint32 sub_8001C340(uint32 tag, sint32 x, sint32 y, sint32 rotation, uint32 model, uint32 page, uint32 palette, uint32 texture, uint32 color, sint32 distance, uint32 flags);

/* src/batch_142.c */
uint32 sub_8001C2C0(void);

/* src/batch_143.c */
sint32 sub_8001C8E0(sint32 value, sint32 minimum, sint32 maximum);
uint32 sub_8001C908(uint32 input);
uint32 sub_8001CAE8(uint32 value);
uint32 sub_8001CB08(uint32 input);
sint32 sub_8001CC94(void);

/* src/batch_144.c */
uint32 sub_8001D250(uint32 ordering, sint32 x, sint32 y, uint32 strings, uint32 index, sint32 intensity);
uint32 sub_8001D2E4(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 value);
uint32 sub_8001D3D0(uint32 ordering, sint32 x, sint32 intensity, uint32 output);
uint32 sub_8001D648(uint32 ordering, sint32 x, sint32 intensity, uint32 output);

/* src/batch_145.c */
uint32 sub_8001D7D8(sint32 index, uint32 ordering, sint32 x, sint32 y, sint32 intensity);
uint32 sub_8001D8E4(sint32 index, uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity);
uint32 sub_8001DD9C(void);
uint32 sub_8001DDE4(uint32 ordering, sint32 x, sint32 y, sint32 intensity);

/* src/batch_146.c */
uint32 sub_8001DCA8(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color);

uint32 sub_80041164(uint32 destination, uint32 source);

/* src/batch_147.c */
sint32 sub_8001F8B8(sint32 index);
uint32 sub_80020CB0(void);
sint32 sub_80020CC0(uint32 index, uint32 ghost);
uint32 sub_80021250(uint32 text, sint32 width);

/* src/batch_148.c */
uint32 sub_8001057C(void);
void sub_800408C0(void);
sint32 sub_8004091C(uint32 port);
void sub_80040980(void);
sint32 sub_800409E4(void);

sint32 sub_800102CC(void);
uint32 sub_80030B80(uint32 state);
uint32 sub_80030CD0(uint32 executable);

/* src/batch_149.c */
uint32 sub_80010314(void);

/* src/batch_150.c */
uint32 sub_80035158(uint32 input, uint32 output);

uint32 sub_8001A7C8(uint32 ordering, uint32 node);

/* src/batch_151.c */
void sub_80013C88(uint32 ordering, uint32 owner);
void sub_80014014(uint32 ordering, uint32 owner);

/* src/batch_152.c */
uint32 sub_80018920(uint32 state, uint32 column, uint32 ordering, uint32 rectangle);
void sub_80018BC4(uint32 state, uint32 column, uint32 ordering);
void sub_80018C18(uint32 state, uint32 column, uint32 ordering, uint32 steady);

/* src/batch_153.c */
void sub_80018C90(uint32 state, uint32 column, uint32 ordering, uint32 rectangle);
uint32 sub_80018DE4(uint32 state, uint32 column, uint32 ordering, uint32 rectangle, sint32 phase);
void sub_80018E5C(uint32 state, uint32 column, uint32 ordering);
uint32 sub_80018FF8(uint32 state, uint32 ordering);

void sub_80019464(uint32 state, uint32 event, uint32 column);
void sub_80019330(uint32 state);
uint32 sub_80045BE4(uint32 name, sint32 index, uint32 output);
uint32 sub_80019A7C(void);

/* src/batch_154.c */
uint32 sub_80019068(uint32 state, uint32 event);
void sub_80019808(uint32 state, uint32 event);
void sub_80019854(void);
uint32 sub_80019924_gtmenu(uint32 event);
uint32 sub_80019AC4(void);
uint32 sub_80019B34(void);
uint32 sub_80019C18(void);
sint32 sub_80045754(uint32 first, uint32 second);

/* src/batch_155.c */
uint32 sub_800198D4(uint32 event);

/* src/batch_156.c */
uint32 sub_8001A888(uint32 node);
void sub_8001B424(uint32 ordering, sint16 x, sint16 y, uint32 text);

/* src/batch_157.c */
sint32 sub_80031380(uint32 name);
uint32 sub_80031590(uint32 destination);
uint32 sub_800368B0(void);
sint32 sub_800368E0(void);
uint32 sub_80036914(uint32 section);

/* src/batch_158.c */
uint32 sub_800473D4(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, sint32 disabled, uint32 highlight, uint32 alternate);

/* src/batch_159.c */
uint32 sub_800472C8(uint32 ordering, sint32 x, sint32 y, sint32 state);
void sub_80047B24(uint32 ordering, sint32 x, sint32 y, uint32 carried_argument, sint32 intensity);

/* src/batch_160.c */
uint32 sub_800477E0(uint32 owner);
uint32 sub_80047CA0(uint32 owner);

/* src/batch_161.c */
uint32 sub_8004A328(uint32 data, uint32 index, uint32 text);
uint32 sub_8004A86C(uint32 data, uint32 text, uint32 index);
sint32 sub_8004A894(uint32 data);
uint32 sub_8004E3A0(uint32 ordering, uint32 x, uint32 y, uint8 red, uint8 green, uint8 blue);
sint32 sub_8004E07C(uint32 ordering, uint32 x, uint32 y, sint32 intensity);

/* src/batch_162.c */
sint32 sub_8001B414(uint32 player);

/* src/batch_163.c */
sint32 sub_8001B584(uint32 player, uint32 input, uint32 category_selector, uint32 selector, uint32 entries, uint32 progress, uint32 first_transition, uint32 second_transition);
sint32 sub_8001BA1C(void);

uint32 gtos_arcade_car_model(uint32 tag, sint32 x, sint32 y, uint32 player, sint32 selected, sint32 rotation, sint32 distance, uint32 flags);

/* src/batch_164.c */
uint32 sub_8001BB84(uint32 selector, uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
sint32 sub_8001BD20(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);

/* src/batch_166.c */
uint32 sub_80018A20(void);

/* src/batch_169.c */
uint32 sub_800190C8(uint32 state);

/* src/batch_171.c */
uint32 sub_800199EC(void);

/* src/batch_172.c */
uint32 sub_80019C84(void);

/* src/batch_173.c */
uint32 sub_80012298(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color);

/* src/batch_174.c */
uint32 sub_8001B338(void);

/* src/batch_175.c */
uint32 sub_8001083C(SCUS_LOGO_CALLBACK first, SCUS_LOGO_CALLBACK second, uint32 intensity);
uint32 sub_800108D8(void);

/* src/batch_176.c */
uint32 sub_80010A44(void);
void sub_80010C84(uint32 name, uint32 destination, uint32 sector_offset, uint32 requested_bytes);

/* src/batch_178.c */
uint32 sub_800102DC(void);

/* src/batch_179.c */
uint32 sub_80010A18(void);

/* src/batch_181.c */

/* src/batch_182.c */

/* src/batch_184.c */
uint32 sub_800103AC(void);
uint32 sub_80010450_gtmenu(void);

/* src/batch_187.c */
uint32 sub_80030D24(uint32 clut_position, uint32 pixel_position, uint32 image);
uint32 sub_80030D64(uint32 ordering, uint32 position, uint32 uv_clut, uint16 page);
uint32 sub_80030E28(void);
uint32 sub_80030E8C(uint32 workspace);

/* src/batch_188.c */
uint32 sub_8001E0DC(void);

/* src/game_gtmenu_native_file.c */
uint32 sub_80035E34(uint32 name, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes);

/* src/game_gtos_native_save.c */
uint32 sub_80011ED4(void);
uint32 sub_80011BB0(void);

/* src/game_gtos_native_save.c */
sint32 gtos_native_profile_load(void);
sint32 gtos_native_profile_action(uint32 loading);

/* src/game_gtos_native_save.c */
void gtos_native_autoload_begin(uint8 restore);

/* src/batch_189.c */
uint32 sub_80045488(uint32 pointer, uint32 bytes);

/* src/batch_190.c */
void sub_800163B8(sint32 event_handle);

/* src/batch_191.c */
void sub_80014808(uint32 event);
uint32 sub_80014920(uint32 state);
uint32 sub_8001499C(uint32 event);

/* src/game_gtmenu_native_trade.c */
uint32 gtmenu_trade_open(void);
uint32 gtmenu_menu_back(void);

/* src/batch_192.c */
uint32 sub_80049898(uint32 workspace, uint8 mode);

/* src/batch_193.c */
uint32 sub_800492EC(uint32 workspace, uint32 bytes, sint32 mode, sint32 exec_mode, uint32 course, uint32 run_mode);

/* src/batch_194.c */
uint32 sub_800499C0(uint32 ordering, sint32 x, sint32 y, uint32 unused, sint32 intensity);
sint32 sub_8004A1F8(uint32 controls);

#define GT_NATIVE_SAVE_CAREER 0u
#define GT_NATIVE_SAVE_SETTINGS 1u
#define GT_NATIVE_SAVE_REPLAY 2u

/* src/game_native_save_storage.c */
sint32 gt_native_load_payload(uint32 kind, void *destination, sint32 capacity);
sint32 gt_native_save_payload(uint32 kind, const void *payload, sint32 size);

/* src/game_native_settings.c */
sint32 gtmain_native_settings_action(uint32 loading);

/* src/batch_195.c */
sint32 sub_80044B28(void);

/* src/game_native_replay.c */
sint32 gtmain_native_replay_save(void);

/* src/game_native_replay.c */
sint32 gtmain_native_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode);

/* src/game_native_replay.c */
sint32 gtmain_native_replay_load(void);

/* src/batch_196.c */
sint32 sub_8004E45C(void);

/* src/batch_197.c */
sint32 sub_8004E6F8(void);

/* src/batch_198.c */
uint32 sub_80049234(uint32 ordering, sint32 x, sint32 y, sint32 entry, uint32 mode);
uint32 sub_8004965C(uint32 ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade, uint32 mode, uint32 footer);
uint32 sub_8004E67C(uint32 ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade);

/* src/batch_199.c */
uint32 sub_80048BA4(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer, uint32 incoming_animation, uint32 records);
uint32 sub_80048B94(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, uint32 mode, uint32 footer);

/* src/batch_200.c */
uint32 sub_8004E25C(uint32 ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade);

/* src/batch_201.c */
sint32 sub_80029CF8(void);

/* src/batch_202.c */
uint32 sub_800140F8(void);
uint32 sub_80014658(uint8 event, uint32 flags);

/* src/batch_203.c */
uint32 sub_800148D0(uint8 event, uint32 packet);

/* src/batch_204.c */

/* src/batch_205.c */
uint32 sub_80018A30(void);

/* src/batch_206.c */
uint32 sub_80016EC8(uint32 enabled, uint32 unchanged_result);

/* src/batch_207.c */
uint32 sub_80018A64(uint32 context);
uint32 sub_80018B38(uint32 context);

/* src/batch_209.c */
uint32 sub_8001C28C(void);

/* src/game_native_replay.c */
sint32 gtmain_native_replay_delete(void);

/* src/game_native_replay.c */
sint32 gtmain_native_replay_menu_initialize(void);
sint32 gtmain_native_replay_menu_tick(void);

/* src/batch_210.c */
sint32 sub_80011EBC(uint32 image, uint32 stack_base);

/* src/batch_211.c */
uint32 sub_8001E758(sint32 status);

/* src/batch_212.c */
uint32 sub_80035FE4(uint32 previous_count, uint32 callback_token);

/* src/game_native_replay.c */
sint32 gtos_native_replay_save(void);
sint32 gtos_native_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode);
sint32 gtos_native_replay_load(void);

/* src/game_native_replay.c */
sint32 gtos_native_replay_menu_tick(void);
sint32 gtos_native_replay_menu_initialize(void);

/* src/game_gtend_movie.c */
uint32 gtend_render_initialize(void);
uint32 gtend_render_enable(uint8 clip);
uint32 gtend_render_tick(void);
uint32 gtend_render_disable(void);
uint32 gtend_render_wait(void);
uint32 gtend_reject_movie_cd_callback(uint32 callback);

uint32 sub_80040CA4(void);
uint32 sub_80029A10(uint32 state);
uint32 _bu_init(void);

/* src/batch_213.c */
void sub_8001022C(void);

sint32 sub_8001DCE8(sint32 (*emit)(sint8), uint32 format, uint32 argument_address);

/* src/batch_214.c */
sint32 sub_80013208(uint32 ordering, sint16 x, sint16 y, uint32 format, uint32 argument_address);

/* pending GTMENU secondary loader entry; nonlocal continuation remains unresolved */
uint32 sub_8001004C(uint32 result);

/* src/batch_216.c */
uint32 sub_80035FC0(void);

/* src/batch_217.c */
uint32 sub_8002C1F8(uint32 enabled);

/* src/batch_218.c */
uint32 sub_800212EC(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer);

uint32 gtend_8001d3c8(uint32 bytes);
uint32 gtend_8001d478(uint32 allocation);
uint32 sub_80042164(uint32 allocation);
uint32 sub_80013820(uint32 filename, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes);
uint32 sub_8002F1B0(uint32 filename, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes);
uint32 sub_80011D5C(uint32 filename, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes);

/* src/batch_219.c */
uint32 sub_8002BB4C(uint32 output, uint32 ordering, uint32 widget);

uint32 sub_8002AD20(void);
void sub_8003087C(void);
uint32 sub_80030920(void);
uint32 sub_8002FAD8(uint32 query);

/* src/game_native_gtos_xa.c */
uint32 sub_80030EA4(void);

uint32 sub_80040CE0(void);

/* src/batch_220.c */
void gtos_restore_loader_context(GTMainStartupState *state);
void sub_80010000(GTMainStartupState *state);

/* TODO bind list renderer tokens to native callbacks with these two guest arguments */
uint32 gtmenu_list_callback_invoke(uint32 callback, uint32 ordering, uint32 node);

uint32 gt_controller_ready(uint32 port);
uint32 gt_pad_events_take(uint32 event_address);

/* src/batch_222.c */
uint32 gtend_controller_ready(uint32 port);
uint32 sub_80012F2C(uint32 port);
uint32 gtmain_pad_events_take(void);
uint32 sub_80018168(void);
uint32 sub_80042864(void);
uint32 sub_800142D8(void);

uint32 sub_8001D260(void);
uint32 sub_8001D100(sint32 status);

/* src/batch_220.c */
void gt_loader_restore(GTMainStartupState *state, uint32 saved);
void gt_loader_prepare(GTMainStartupState *state, uint32 saved, uint32 text_end, uint32 data_reference, uint32 bss_start, uint32 bss_end);

/* src/batch_223.c */
void gtend_restore_loader_context(GTMainStartupState *state);
void sub_80010000_gtend(GTMainStartupState *state);

uint32 gtend_archive_table_load_native(uint32 path, uint32 sector_out, uint32 buffer, uint32 capacity);
uint32 gtend_archive_section_load_native(uint32 path, uint32 directory, uint32 sector, uint32 index, uint32 destination, uint32 capacity);

/* src/batch_224.c */
uint32 sub_80011F94(uint32 destination, uint32 spu_address, uint32 workspace, uint32 capacity, uint32 section);

sint32 gt_cd_stop_state(uint32 stop, uint32 state_address, void (*request)(void));

/* src/batch_225.c */
uint32 sub_800124A0(uint32 stop);

/* src/batch_226.c */
sint32 sub_80013D88(void);
sint32 sub_8002FB6C(void);

/* src/batch_227.c */
uint32 gtend_80011f40(uint32 image);

/* src/batch_228.c */
uint32 gtend_80012534(uint32 alternate);

/* reviewed GTEND CD command and callback boundaries */
sint32 sub_800141DC(uint8 command, uint32 parameter);
void sub_800127F0(uint8 status, uint8 *result);

/* src/batch_233.c */
void gtend_80012c10(uint32 mode);

/* reviewed pending stream callback and volume boundaries */
void sub_80015778(uint8 status, uint8 *result);
void sub_80031460(uint8 status, uint8 *result);
sint32 sub_800157BC(uint32 shift);

/* src/batch_235.c */
void sub_80013D14(uint32 first, uint32 second, uint32 mode);
void sub_8002FA64(uint32 first, uint32 second, uint32 mode);
uint32 sub_800308BC(void);
sint32 sub_800144D0(void);
sint32 sub_800308F4(void);
uint32 sub_80014580(void);
uint32 sub_80030978(void);
uint32 sub_800309A4(void);

/* src/batch_236.c */
sint32 sub_800404F8(uint8 command, uint32 parameter);
sint32 sub_8002FC7C(uint8 command, uint32 parameter);
sint32 sub_80012CF8(uint8 command, uint32 parameter);

/* src/batch_238.c */
void gtend_8001440c(void);
void sub_8007A1FC(void);

/* reviewed pending stream callback guest packet boundaries */
void sub_800146D4(uint8 event, uint32 packet);
void sub_80030AF8(uint8 event, uint32 packet);
uint32 sub_80030CF4(uint8 event, uint32 packet);

/* src/batch_239.c */
void sub_80014458(void);

/* src/batch_240.c */
uint32 sub_800144FC(void);
uint32 sub_800309D0(uint32 sector_position);

uint32 sub_80030A7C(uint8 status, uint32 response);

/* src/batch_242.c */
uint32 sub_80014A80(void);
uint32 sub_80030E0C(void);

/* src/batch_243.c */
sint32 sub_80030680(void);
sint32 sub_8003121C(void);
sint32 sub_8001230C(void);

uint32 sub_8003E8BC(void);
uint32 sub_8002FB98(void);
uint32 sub_80012C14(void);

/* src/batch_244.c */
void sub_8003E878(uint8 status, uint8 *result);
void sub_80012D28(uint8 status, uint8 *result);

/* src/batch_245.c */
sint32 sub_800162E8(uint32 event_class, uint32 specification, uint32 mode, uint32 callback_token);

uint32 sub_8001828C(uint32 port);
uint32 sub_800184A0(uint32 port);
uint32 sub_80042988(uint32 port);
uint32 sub_80042B9C(uint32 port);
uint32 sub_8003EB6C(uint32 port);
uint32 sub_8003ED80(uint32 port);
uint32 sub_800143FC(uint32 port);
uint32 sub_80014610(uint32 port);

/* src/batch_246.c */
uint32 sub_80017FFC(void);
uint32 sub_800426F8(void);
uint32 sub_8003E8DC(void);
uint32 sub_8001416C(void);

sint32 gtend_pad_stage_callback(uint32 token, uint32 port);
sint32 gtmenu_pad_stage_callback(uint32 token, uint32 port);
sint32 gtos_pad_stage_callback(uint32 token, uint32 port);
sint32 scus_pad_stage_callback(uint32 token, uint32 port);

/* src/batch_249.c */
sint32 sub_80018740(uint32 port, uint8 outgoing);
sint32 sub_80042E3C(uint32 port, uint8 outgoing);
sint32 sub_8003F020(uint32 port, uint8 outgoing);
sint32 sub_800148B0(uint32 port, uint8 outgoing);

sint32 gt_native_pad_sio_rw(uint32 port, sint32 command);

/* src/batch_250.c */
sint32 sub_800198D0(uint32 port);
sint32 sub_80043FCC(uint32 port);
sint32 sub_800401B0(uint32 port);
sint32 sub_80015A40(uint32 port);

uint32 gtend_gpu_alarm_begin(void);
uint32 gtmenu_gpu_alarm_begin(void);
uint32 gtos_gpu_alarm_begin(void);
uint32 scus_gpu_alarm_begin(void);
uint32 gtend_gpu_intr_mask(uint16 value);
uint32 gtmenu_gpu_intr_mask(uint16 value);
uint32 gtos_gpu_intr_mask(uint16 value);
uint32 scus_gpu_intr_mask(uint16 value);
void gtend_gpu_dma_callback(uint32 channel, uint32 callback_token);
void gtmain_gpu_dma_callback(uint32 channel, uint32 callback_token);
void gtmenu_gpu_dma_callback(uint32 channel, uint32 callback_token);
void gtos_gpu_dma_callback(uint32 channel, uint32 callback_token);
void scus_gpu_dma_callback(uint32 channel, uint32 callback_token);
void gtend_gpu_queue_callback(uint32 token, uint32 data, uint32 argument);
void gtmenu_gpu_queue_callback(uint32 token, uint32 data, uint32 argument);
void gtos_gpu_queue_callback(uint32 token, uint32 data, uint32 argument);
void scus_gpu_queue_callback(uint32 token, uint32 data, uint32 argument);
sint32 sub_8001C7AC(void);
sint32 sub_8004D31C(void);
sint32 sub_80048B0C(void);
sint32 sub_8001C9DC(void);
uint32 sub_8004CDFC(void);
uint32 sub_800485EC(void);
uint32 sub_8001C4BC(void);

/* src/batch_251.c */
sint32 sub_8001BFDC(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument);
sint32 sub_8004CB4C(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument);
sint32 sub_8004833C(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument);
sint32 sub_8001C20C(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument);

/* src/batch_252.c */
sint32 sub_8001C4EC(uint32 mode);
sint32 sub_8004D05C(uint32 mode);
sint32 sub_8004884C(uint32 mode);
sint32 sub_8001C71C(uint32 mode);

/* src/batch_253.c */
sint32 sub_8001C63C(sint32 mode);
sint32 sub_8004D1AC(sint32 mode);
sint32 sub_8004899C(sint32 mode);
sint32 sub_8001C86C(sint32 mode);

void gtend_runtime_finalizer_invoke(uint32 callback);
void gtmenu_runtime_finalizer_invoke(uint32 callback);
void gtos_runtime_finalizer_invoke(uint32 callback);
void scus_runtime_finalizer_invoke(uint32 callback);
uint32 gtend_runtime_destructor_invoke(uint32 callback);
uint32 gtmenu_runtime_destructor_invoke(uint32 callback);
uint32 gtos_runtime_destructor_invoke(uint32 callback);
uint32 scus_runtime_destructor_invoke(uint32 callback);

/* src/batch_255.c */
uint32 sub_8004499C(sint32 status);
uint32 sub_80040B80(sint32 status);
uint32 sub_80016020(sint32 status);
uint32 sub_8001D130(void);
uint32 sub_800449CC(void);
uint32 sub_80040BB0(void);
uint32 sub_80016050(void);
uint32 sub_8001D188(void);
uint32 sub_80044A24(void);
uint32 sub_80040C08(void);

/* src/batch_256.c */
uint32 sub_8001D224(void);

/* src/batch_257.c */
uint32 sub_8004515C(void);
uint32 sub_8004518C(uint32 address, uint32 size);

/* src/batch_258.c */
uint32 sub_80045D28(void);

/* src/batch_259.c */
sint32 sub_8001D5E4(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 source);
sint32 sub_80046024(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 source);
sint32 sub_800411A4(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 source);

/* src/batch_260.c */
sint32 sub_8001D9A8(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point);
sint32 sub_800463E8(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point);
sint32 sub_80041568(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point);

/* src/batch_261.c */
sint32 sub_8001DAF8(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign);
sint32 sub_8001DBB8(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, uint32 letter);
sint32 sub_80046538(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign);
sint32 sub_800465F8(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, uint32 letter);
sint32 sub_800416B8(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign);
sint32 sub_80041778(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, uint32 letter);

/* src/batch_262.c */

sint32 sub_80046728(sint32 (*emit)(sint8), uint32 format, uint32 argument_address);
sint32 sub_800418A8(sint32 (*emit)(sint8), uint32 format, uint32 argument_address);

/* src/batch_263.c */
sint32 sub_8004A1C0(uint32 ordering, sint32 x, sint32 y, sint32 intensity);
uint32 sub_8004E374(void);
sint32 sub_8006A2B0(uint32 image, uint32 stack_base);
sint32 sub_80030C4C(uint32 image, uint32 stack_base);
sint32 sub_80029F34(uint32 image, uint32 stack_base);
sint32 sub_80010E94(uint32 image, uint32 stack_base);

/* src/game_draft_agent3_80040998.c */
void sub_80040998(uint32 mode);

/* src/batch_264.c */
uint32 sub_80078C94(void);
uint32 sub_8006FB2C(uint8 event, uint32 flags);

/* src/batch_265.c */
uint32 sub_8006FDA4(uint8 event, uint32 packet);

/* src/batch_266.c */
uint32 sub_8007F570(uint32 enabled, uint32 unchanged_result);
uint32 sub_80030234(uint32 enabled, uint32 unchanged_result);
uint32 sub_8003D988(uint32 enabled, uint32 unchanged_result);
uint32 sub_8004312C(void);
uint32 sub_8003F310(void);
uint32 sub_80014BA0(void);

/* src/batch_267.c */
uint32 sub_80043160(uint32 context);
uint32 sub_8003F344(uint32 context);
uint32 sub_80014BD4(uint32 context);

/* src/batch_268.c */
uint32 sub_80043234(uint32 context);
uint32 sub_8003F418(uint32 context);
uint32 sub_80014CA8(uint32 context);

/* src/batch_269.c */

/* src/batch_270.c */
void gtmenu_restore_loader_context(GTMainStartupState *state);
void scus_restore_loader_context(GTMainStartupState *state);
void sub_80010000_gtmenu(GTMainStartupState *state);
void sub_80010000_scus(GTMainStartupState *state);

/* src/batch_271.c */
sint64 sub_800104A4(sint64 numerator, sint64 denominator, uint32 caller_link);

uint32 gtmenu_vsync_callback_exchange(uint32 callback);

/* src/batch_272.c */
uint32 sub_80012018(void);
uint32 sub_80012A38(uint32 pointer, uint32 bytes);

/* src/batch_272.c */
uint32 sub_80010A18_scus(void);

uint32 gtmenu_spu_read(uint32 guest_destination, uint32 bytes);
uint32 gtos_spu_read(uint32 guest_destination, uint32 bytes);
void gtos_spu_shutdown(void);
void scus_spu_shutdown(void);

/* src/batch_274.c */
uint32 sub_80030E58(void);
uint32 sub_80030E74(void);
uint32 sub_80013300(uint32 address);
uint32 sub_80013318(uint32 mode);

uint32 sub_8003EDC0(uint32 context);
uint32 sub_8003EE84(uint32 context);

/* src/batch_275.c */
uint32 sub_80032EEC(uint32 view);
uint32 sub_80036EC8(uint32 context);
uint32 sub_80036BE0(sint32 section, uint32 destination, uint32 limit);

typedef uint32 (*GT_CLIPPED_TEXTURE_DRAW)(uint32 context);
uint32 gt_clipped_model_triangles(uint32 model, uint32 context, uint32 *source_io, uint32 *model_io, uint32 result, uint32 material, GT_CLIPPED_TEXTURE_DRAW texture_clip);
uint32 gt_clipped_model_quads(uint32 model, uint32 context, uint32 *source_io, uint32 *model_io, uint32 result, uint32 material, GT_CLIPPED_TEXTURE_DRAW texture_clip);

/* src/batch_277.c */
uint32 sub_800397D0(uint32 model, uint32 context);

/* src/batch_278.c */
void sub_8003E904(uint8 status, const uint8 *result);
uint32 sub_8003EAEC(void);
uint32 sub_8004048C(uint32 value);
uint32 sub_8002FC10(uint32 value);
uint32 sub_80012C8C(uint32 value);

void sub_80078CDC(uint8 status, const uint8 *result);

/* src/batch_279.c */
uint32 sub_80040550(sint16 output[2], const sint16 input[2]);

/* src/batch_283.c */
sint32 sub_8004131C(uint32 state, uint32 packet);

/* src/batch_284.c */
uint64 sub_80044B1C(uint64 numerator, uint64 denominator, uint32 remainder_address);

/* src/batch_285.c */
uint32 sub_8004526C(uint32 allocation);
uint32 sub_800452F8(uint32 bytes);

/* src/batch_286.c */
sint32 sub_80045698(uint32 destination, uint32 format, const uint32 *arguments, uint32 argument_count);
sint32 sub_80045E14(sint8 character);
sint32 sub_80045E38(uint32 destination, uint32 format, GTMainFormatArguments *arguments);

/* src/batch_287.c */
uint32 sub_800457CC(uint32 destination, uint32 source);
uint32 sub_800458D4(uint32 destination, uint32 source, uint32 capacity);
uint32 sub_80045E7C(uint32 name, uint32 length);

/* src/batch_288.c */
uint32 sub_80045F1C(uint32 destination);
uint32 sub_80046C74(uint32 destination, sint32 capacity);

/* src/batch_289.c */
uint32 sub_80014B34(uint32 ordering, sint32 x, sint32 y, uint32 text, sint32 intensity);
uint32 sub_80014BA4(uint32 ordering, sint32 x, sint32 y, uint32 first_text, uint32 second_text, sint32 intensity);

/* src/batch_290.c */
sint32 sub_80017C5C(void);

/* src/batch_291.c */
sint32 sub_80020148(uint32 input);

/* src/batch_292.c */
uint32 sub_80021A44(uint32 workspace, uint32 required_bytes, sint32 mode, uint32 exec_mode, uint32 course, uint32 run_mode);

/* src/batch_293.c */
sint32 sub_8002272C(uint32 input);

/* src/batch_294.c */
sint32 sub_80042248(uint32 destination, uint32 format, uint32 arguments);
uint32 sub_80020DB8(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, uint32 show_pending);

/* src/batch_295.c */
uint32 sub_8002198C(uint32 ordering, sint32 x, sint32 y, sint32 entry, uint32 column);
uint32 sub_80021DB4(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, sint32 mode, uint32 footer);

/* src/batch_296.c */
uint32 sub_800212FC(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer, uint32 animation, uint32 records);

/* src/batch_297.c */
uint32 sub_80028C14(uint32 request, uint32 source);

/* src/batch_298.c */
uint32 sub_800282A8(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity);

/* src/batch_299.c */
uint32 sub_8001DFC4(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity);

/* src/batch_301.c */
void sub_8002FA28(uint8 mode);
void sub_8002FA3C(uint8 file, uint8 channel);
void sub_8002FA54(uint16 repeat);

/* src/batch_302.c */
uint32 sub_8002F18C(void);

/* src/batch_303.c */
uint32 sub_80042108(uint32 destination, uint32 text, uint32 capacity);
uint32 sub_80016680(uint32 destination, uint32 text, uint32 capacity);

/* src/batch_304.c */
sint32 sub_8002B39C(uint32 ordering, sint16 x, sint16 y, uint32 format, uint32 argument_address);

/* src/batch_305.c */
uint32 sub_80041E7C(uint32 destination, uint32 source);

/* src/batch_306.c */
void sub_80011CF4(void);

/* src/batch_307.c */
uint32 gt_settings_roster_build(uint32 owner, uint32 state, uint32 selector, uint32 formats, sint32 (*check)(uint32));
uint32 sub_8001FF38(uint32 owner);

/* src/batch_308.c */
uint32 gt_settings_save_roster_build(uint32 owner, uint32 state, uint32 selector, uint32 formats);
uint32 sub_800203F8(uint32 owner);

/* src/game_draft_agent1_80047F04.c */
sint32 gt_settings_saved_entry_input(uint32 owner, uint32 input, uint32 state, uint32 selector, uint32 formats, uint32 (*sound)(sint32), sint32 (*select_input)(uint32, uint32), uint32 (*rebuild)(uint32));

/* src/batch_309.c */
sint32 sub_8002065C(uint32 owner, uint32 input);

uint32 gt_tim_block_upload(uint32 block, sint32 xy, sint32 wh);

/* src/batch_310.c */
uint32 sub_80011B50(uint32 block, sint32 xy, sint32 wh);

uint32 gt_tim_upload(uint32 image, sint32 first_xy, sint32 first_wh, sint32 second_xy, sint32 second_wh, uint32 reverse_order, uint32 (*upload_block)(uint32, sint32, sint32));

uint32 gt_playlist_shuffle(uint32 output, sint32 count, GT_LOCAL_STACK_FRAME (*push)(uint32, uint32), void (*pop)(GT_LOCAL_STACK_FRAME), uint32 owner);

uint32 gt_texture_decode_with(uint32 destination, uint32 resource, uint32 (*allocate)(uint32));

void sub_8002AB38(uint8 status, const uint8 *result);
void sub_80011E64(uint8 status, const uint8 *result);
uint32 sub_8001204C(void);

sint32 gt_input_decode_with(uint32 state, uint32 packet, void (*clear)(uint32), uint32 (*update)(uint32, uint32), sint32 (*repeat)(uint32, uint32));

uint32 sub_8003AB08(void);
void sub_8002A47C(void);
void sub_80011550(void);

/* src/batch_316.c */
uint32 gt_frame_callbacks_run(uint32 head_slot, uint32 first_slot, uint32 second_slot, void (*dispatch)(uint32));

void gt_frame_counter_tick(uint32 tick_slot, uint32 callback_slot, uint32 frame_slot, void (*dispatch)(uint32));

void gtmenu_event_callback_invoke(uint32 callback, uint32 event);

uint32 gtmenu_debug_message(uint32 text);
uint32 gtmenu_debug_integer(uint32 format, sint32 value);
uint32 gtmenu_debug_string(uint32 format, uint32 text);

sint32 gtmenu_ascii_lower(sint32 character);
uint32 gtmenu_string_find(uint32 text, uint32 needle);

uint32 gtos_native_run(uint32 argc, uint32 argv, uint32 bound);
uint32 gtmenu_spu_write(uint32 source, uint32 bytes);

#endif
