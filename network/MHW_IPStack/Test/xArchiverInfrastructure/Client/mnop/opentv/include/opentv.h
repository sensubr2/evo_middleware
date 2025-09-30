/*
 * =======================================================================
 * THIS SOFTWARE IS CONFIDENTIAL AND PROPRIETARY PROPERTY OF OPENTV, INC.
 *
 * Copyright (c) 1994-2003 OpenTV, Inc. All rights reserved.
 *
 * OpenTV, the OpenTV logo, OpenTV Hardware Porting Kit, OpenTV Software
 * Development Kit, It's the Experience and Powered by OpenTV are either
 * service marks, trademarks and/or registered trademarks of OpenTV, Inc.
 * in the United States and other countries. All other trademarks are the
 * property of their respective owners.
 *
 * This software and the accompanying documentation are the confidential
 * and proprietary products of OpenTV, Inc., the use of which is governed
 * by the terms and conditions of a separate license agreement. This 
 * software may not be copied, compiled, decompiled, distributed, modified,
 * or transferred without the prior written permission of OpenTV, Inc. and
 * its licensors, if any. See 'Release Notes' for more information.
 * 
 * 275 Sacramento Street
 * San Francisco, CA 94111-3810
 * Tel: (415) 962-5000, Fax: (415) 962-5300
 * 
 * =======================================================================
 */

/*
 * -----------------------------------------------------------
 *
 * Version 1.32A07
 * Tue Apr 11 16:58:42 PDT 2006
 *
 * ---------------------------------------------------------------------------
 */

#ifndef __OPENTV_H__
#define __OPENTV_H__

#ifndef __AV_TB_H__
#define __AV_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_av_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_memory_open, ARG_LIST    )
OPENTV_F(RET_1, O_av_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_video, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_audio, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_sync_audio, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_sound, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_blank_screen, ARG_LIST    )
OPENTV_F(RET_1, O_av_unblank_screen, ARG_LIST    )
OPENTV_F(RET_1, O_av_mute_audio, ARG_LIST    )
OPENTV_F(RET_1, O_av_unmute_audio, ARG_LIST    )
OPENTV_F(RET_1, O_av_stop, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_pause, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_resume, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_feed_data, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_mark_data, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_flush_data, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_report_time_code, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_cancel_time_code_freeze, ARG_LIST    )
OPENTV_F(RET_1, O_av_get_time_code, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_av_freeze_frame_at_time_code, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_current_video_stream, ARG_LIST    )
OPENTV_F(RET_1, O_av_current_audio_stream, ARG_LIST    )
OPENTV_F(RET_1, O_av_turn_audio_sync_on, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_turn_audio_sync_off, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_cancel_time_code_report, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_play, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_set_request, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_clear_request, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_stop, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_vbi_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_vbi_play, ARG_LIST    )
OPENTV_F(RET_0, O_tltxt_vbi_stop, ARG_LIST    )
OPENTV_F(RET_0, O_tltxt_vbi_close, ARG_LIST    )
OPENTV_F(RET_1, O_video_set_window, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_video_get_window, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_video_set_scaling, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_scaling, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_video_get_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_video_set_auto_mode, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_auto_mode, ARG_LIST    )
OPENTV_F(RET_1, O_video_fill, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_background_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_background_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_background_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_background_transparency, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_window, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_get_window, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_image_set_scaling, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_scaling, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_set_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_image_get_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_image_set_auto_mode, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_auto_mode, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_background_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_background_transparency, ARG_LIST    )
OPENTV_F(RET_1, O_image_screen_new, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_new_from_still, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_screen_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_screen, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_screen, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_screen, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_screen, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_split_screen, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_get_width, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_get_height, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_paint_still, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_screen_paint_object, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_show_objects, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_hide_objects, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_fill, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_screen_copy_rect, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_object_new_from_still, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_new_from_screen, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_set_xy, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_x, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_y, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_width, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_height, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_set_image_screen, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_image_screen, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_set_display_depth, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_display_depth, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_show, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_hide, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_visible, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_set_volume, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_get_volume, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_device_mute, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_device_unmute, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_set_format, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_get_format, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_start_streaming_g729, ARG_LIST    )
OPENTV_F(RET_1, O_av_stop_streaming_g729, ARG_LIST    )
OPENTV_F(RET_1, O_av_set_g729_stream_info, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_xyman_get_nb_device, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_get_device_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_xyman_set_filter, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_set_cursor, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_dummy_1, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_dummy_2, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_dummy_3, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_dummy_4, ARG_LIST    )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 3, f##_token)

#define av_tb_number 3

OPENTV_F(RET_1, O_av_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_memory_open, ARG_LIST    )
OPENTV_F(RET_1, O_av_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_video, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_audio, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_sync_audio, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_play_sound, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_blank_screen, ARG_LIST    )
OPENTV_F(RET_1, O_av_unblank_screen, ARG_LIST    )
OPENTV_F(RET_1, O_av_mute_audio, ARG_LIST    )
OPENTV_F(RET_1, O_av_unmute_audio, ARG_LIST    )
OPENTV_F(RET_1, O_av_stop, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_pause, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_resume, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_feed_data, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_mark_data, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_flush_data, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_report_time_code, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_cancel_time_code_freeze, ARG_LIST    )
OPENTV_F(RET_1, O_av_get_time_code, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_av_freeze_frame_at_time_code, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_current_video_stream, ARG_LIST    )
OPENTV_F(RET_1, O_av_current_audio_stream, ARG_LIST    )
OPENTV_F(RET_1, O_av_turn_audio_sync_on, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_turn_audio_sync_off, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_cancel_time_code_report, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_play, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_set_request, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_clear_request, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_stop, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_vbi_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tltxt_vbi_play, ARG_LIST    )
OPENTV_F(RET_0, O_tltxt_vbi_stop, ARG_LIST    )
OPENTV_F(RET_0, O_tltxt_vbi_close, ARG_LIST    )
OPENTV_F(RET_1, O_video_set_window, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_video_get_window, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_video_set_scaling, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_scaling, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_video_get_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_video_set_auto_mode, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_auto_mode, ARG_LIST    )
OPENTV_F(RET_1, O_video_fill, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_background_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_background_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_background_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_background_transparency, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_window, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_get_window, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_image_set_scaling, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_scaling, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_set_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_image_get_offset_vector, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_image_set_auto_mode, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_auto_mode, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_background_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_background_transparency, ARG_LIST    )
OPENTV_F(RET_1, O_image_screen_new, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_new_from_still, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_screen_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_set_screen, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_video_get_screen, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_screen, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_get_screen, ARG_LIST    )
OPENTV_F(RET_1, O_image_set_split_screen, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_get_width, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_get_height, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_paint_still, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_screen_paint_object, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_show_objects, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_hide_objects, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_image_screen_fill, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_image_screen_copy_rect, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_object_new_from_still, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_new_from_screen, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_set_xy, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_x, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_y, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_width, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_height, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_set_image_screen, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_image_screen, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_set_display_depth, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_get_display_depth, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_show, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_hide, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_object_visible, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_set_volume, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_get_volume, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_device_mute, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_device_unmute, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_set_format, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_audio_get_format, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_av_start_streaming_g729, ARG_LIST    )
OPENTV_F(RET_1, O_av_stop_streaming_g729, ARG_LIST    )
OPENTV_F(RET_1, O_av_set_g729_stream_info, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_xyman_get_nb_device, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_get_device_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_xyman_set_filter, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_set_cursor, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_dummy_1, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_dummy_2, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_dummy_3, ARG_LIST    )
OPENTV_F(RET_1, O_xyman_dummy_4, ARG_LIST    )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_AV_H__
#define __O_AV_H__

#ifndef __T_AV_H__
#define __T_AV_H__

#ifndef __O_MISC_H__
#define __O_MISC_H__
#define FALSE (0)
#define TRUE  (!FALSE)

#define BAD (-1)
#define GOOD (0)

#ifndef SUCCESS
#define SUCCESS         0
#endif
#ifndef FAILURE
#define FAILURE         (-1)
#endif

#include <stddef.h>
typedef unsigned long	bool;
typedef int ssize_t;		/* This is mostly a size_t, that can also be -1 */


typedef unsigned char	u_char;
typedef unsigned short	u_short;
typedef unsigned long	u_long;

typedef
struct
  {
    u_long high;
    u_long low;
  }
u_int64;

#define MAKEID(a,b,c,d)  				\
	(									\
			(	((long)(a)) << 24 )		\
		|	(	((long)(b)) << 16 )		\
		|	(	((long)(c)) <<  8 )		\
		|	(	((long)(d)) <<  0 )		\
	)

#define LIB

typedef unsigned long o_handle;
#define	ILLEGAL_HANDLE			((o_handle)0)

#endif /* __O_MISC_H__ */
#ifndef __T_PROG_H__
#define __T_PROG_H__

typedef enum
{
	MSG_TYPE_PROGRAM_ECONNECT = 0,
	MSG_TYPE_PROGRAM_CONNECT,
	MSG_TYPE_PROGRAM_DISCONNECT,
	MSG_TYPE_PROGRAM_INFO,
	MSG_TYPE_PROGRAM_STREAM_INFO,
	MSG_TYPE_PROGRAM_STREAMS_UPDATED,

    MSG_TYPE_PROGRAM_POSITION = 32,
	MSG_TYPE_PROGRAM_EOF = 33,
	MSG_TYPE_PROGRAM_SPEED = 34
} o_program_cond;

/* For o_handle. */

typedef o_handle o_program_handle;
typedef ssize_t  o_speed;

/*
 * ---------------------------------------------------------------------------
 *							PROGRAM message fields
 * ---------------------------------------------------------------------------
 */

#define	INFO_PROGRAM_HANDLE				info.l[0]
#define	INFO_PROGRAM_CODE				info.l[1]

/* these defines are no longer needed.  They are replaced by message_playback_position and message_playback_speed
#define INFO_PROGRAM_POSITION			info.l[1]
#define INFO_PROGRAM_SPEED				info.l[1]
*/

#define STREAM_INFO_TRACK_TYPE			info.c[0]
#define STREAM_INFO_TRACK_DEFAULT		info.c[1]
#define	STREAM_INFO_TRACK_PROGRAM		info.s[1]
#define STREAM_INFO_TRACK_TAG			info.l[1]


/* OpenTV stream types, returned as STREAM_INFO_TRACK_TYPE
   in a MSG_TYPE_PROGRAM_STREAM_INFO message. */

typedef enum
{
	UNDEF_T = 0, VIDEO_T, AUDIO_T, SUBTITLE_T, TELETEXT_T, MODULE_T, PURE_DATA_T
} o_stream_t;

typedef int o_bitmask_t;

typedef struct _o_track_info_t{
	unsigned long	tag;
	o_stream_t		type;
	unsigned char	isdefault;
}o_track_info_t;

/* return value from O_dvb_name_get_track_data_format(when type = VIDEO_T) */
enum 
{
	VIDEO_PTS_MODE = 1,
	VIDEO_VBV_DELAY_MODE,
	VIDEO_NONREAL_TIME_MODE,
	VIDEO_UNKNOWN_MODE,
	VIDEO_NONREAL_TIME_MODE_NO_DISPLAY,

	VIDEO_AVC_PTS_MODE = 0x11,
	VIDEO_AVC_VBV_DELAY_MODE,
	VIDEO_AVC_NONREAL_TIME_MODE,
	VIDEO_AVC_NONREAL_TIME_MODE_NO_DISPLAY
};

/* return value from O_dvb_name_get_track_data_format(when type = AUDIO_T) */
/* Note these values will also match that of o_audio_format */
enum 
{
	AUDIO_UNSPECIFIED_FORMAT = 0,
	AUDIO_PCM_FORMAT,
	AUDIO_PURE_MPEG1_FORMAT,
	AUDIO_MPEG_PACKET_FORMAT,
	AUDIO_AC2_FORMAT,
	AUDIO_AC3_FORMAT,
	AUDIO_G729_DATA_FORMAT,
	AUDIO_ENHANCED_AC3_FORMAT,
	AUDIO_AAC_FORMAT
};

#endif /* __T_PROG_H__ */
#ifndef __T_RECT_H__
#define __T_RECT_H__

typedef short o_coordinate;
typedef unsigned int o_pixel_size;

typedef struct  {
        o_coordinate left;
        o_coordinate top;
        o_coordinate right;
        o_coordinate bottom;
	} o_rect;

#endif /* __T_RECT_H__ */
#ifndef __T_OSD_H__
#define __T_OSD_H__

#define OSD_MODE_INTERLACED                        0x00000001
#define OSD_MODE_PALETTE_CAPABLE                   0x00000002
#define OSD_MODE_CURSOR_CAPABLE                    0x00000004
#define OSD_MODE_LIMITED_REGION                    0x00000008
#define OSD_MODE_VIDEO_DEPENDENT                   0x00000010
#define OSD_MODE_MULTIPLE_REGIONS_CAPABLE          0x00000020
#define OSD_MODE_MULTIPLE_DEPTHS_CAPABLE           0x00000040
#define OSD_MODE_MULTIPLE_PALETTES_CAPABLE         0x00000080
#define OSD_MODE_MULTIPLE_TRANSPARENCIES_CAPABLE   0x00000100

typedef struct _o_color_rgb {
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char alpha;
} o_color_rgb;

typedef struct _o_color_yuv {
	unsigned char y;
	unsigned char u;
	unsigned char v;
	unsigned char alpha;
} o_color_yuv;

typedef struct _o_color_def {
	unsigned char coef1;
	unsigned char coef2;
	unsigned char coef3;
	unsigned char alpha;
} o_color_def;
	
typedef o_color_def *o_palette;

typedef o_color_def o_palette4[4];
typedef o_color_def o_palette16[16];
typedef o_color_def o_palette256[256];

typedef unsigned long o_color;

typedef enum {
    TRANSPARENCY_NO_MODEL = 0,
    TRANSPARENCY_ENTRY_0_MODEL,
    TRANSPARENCY_GLOBAL_LEVEL_MODEL,
    TRANSPARENCY_INDIVIDUAL_LEVELS_MODEL,
    TRANSPARENCY_HYBRID_1_MODEL
} o_transparency_model;

#define TRANSPARENCY_NO_MODEL_MASK \
        (1 << TRANSPARENCY_NO_MODEL)
#define TRANSPARENCY_ENTRY_0_MODEL_MASK \
        (1 << TRANSPARENCY_ENTRY_0_MODEL)
#define TRANSPARENCY_GLOBAL_LEVEL_MODEL_MASK \
        (1 << TRANSPARENCY_GLOBAL_LEVEL_MODEL)
#define TRANSPARENCY_INDIVIDUAL_LEVELS_MODEL_MASK \
        (1 << TRANSPARENCY_INDIVIDUAL_LEVELS_MODEL)
#define TRANSPARENCY_HYBRID_1_MODEL_MASK \
        (1 << TRANSPARENCY_HYBRID_1_MODEL)

typedef struct _o_display_mode {
    unsigned char    depth;
    unsigned char    color_mode;
    unsigned char    transparency_levels;
    unsigned char    reserved_1;
    unsigned short   aspect_ratio;
    unsigned short   left;
    unsigned short   top;
    unsigned short   right;
    unsigned short   bottom;
    unsigned short   flags;
    unsigned long    reserved_2;
} o_display_mode;

#endif /* __T_OSD_H__ */



/* ---------------------------------------------------------------------------
 * Definitions
 * ------------------------------------------------------------------------ */
typedef enum {
	/* original AV service task commands */
	O_AV_CLOSE = 1,
	O_AV_PLAY_VIDEO,
	O_AV_PLAY_AUDIO,
	O_AV_PLAY_SYNC_AUDIO,
	O_AV_PLAY_SOUND,
	O_AV_BLANK_SCREEN,
	O_AV_UNBLANK_SCREEN,
	O_AV_MUTE_AUDIO,
	O_AV_UNMUTE_AUDIO,
	O_AV_STOP,
	O_AV_PAUSE,
	O_AV_RESUME,
	O_AV_REPORT_TIME_CODE,
	O_AV_FREEZE_FRAME_AT_TIME_CODE,
	O_AV_FEED_DATA,
	O_AV_MARK_DATA,
	O_AV_TURN_AUDIO_SYNC_OFF,
	O_AV_TURN_AUDIO_SYNC_ON,
	O_AV_FLUSH_DATA,

	/* video extensions */
	O_VIDEO_SET_WINDOW,
	O_VIDEO_SET_VERTICAL_SCALING,
	O_VIDEO_SET_HORIZONTAL_SCALING,
	O_VIDEO_SET_OFFSET_VECTOR,
	O_VIDEO_SET_AUTO_MODE,
	O_VIDEO_FILL,
	O_VIDEO_SET_BACKGROUND_COLOR,
	O_VIDEO_SET_BACKGROUND_TRANSPARENCY,
	O_IMAGE_SET_WINDOW,
	O_IMAGE_SET_VERTICAL_SCALING,
	O_IMAGE_SET_HORIZONTAL_SCALING,
	O_IMAGE_SET_OFFSET_VECTOR,
	O_IMAGE_SET_AUTO_MODE,
	O_IMAGE_SET_BACKGROUND_TRANSPARENCY,
	/* image extensions */
	O_IMAGE_SCREEN_NEW,
	O_IMAGE_SCREEN_NEW_FROM_STILL,
	O_IMAGE_SCREEN_DELETE,
	O_VIDEO_SET_SCREEN,
	O_IMAGE_SET_SCREEN,
	O_IMAGE_SET_SPLIT_SCREEN,
	O_IMAGE_SCREEN_PAINT_STILL,
	O_IMAGE_SCREEN_PAINT_OBJECT,
	O_IMAGE_SCREEN_SHOW_OBJECTS,
	O_IMAGE_SCREEN_HIDE_OBJECTS,
	O_IMAGE_SCREEN_FILL,
	O_IMAGE_SCREEN_COPY_RECT,
	O_OBJECT_NEW_FROM_STILL,
	O_OBJECT_NEW_FROM_SCREEN,
	O_OBJECT_DELETE,
	O_OBJECT_SET_XY,
	O_OBJECT_SET_IMAGE_SCREEN,
	O_OBJECT_SET_DISPLAY_DEPTH,
	O_OBJECT_SHOW,
	O_OBJECT_HIDE,
	/* audio extensions */
	O_AUDIO_SET_VOLUME,
	O_AUDIO_DEVICE_MUTE,
	O_AUDIO_DEVICE_UNMUTE,
	O_AUDIO_SET_FORMAT,

	/* Streaming G.729 Audio Commands */
	O_AV_START_STREAMING_G729,
	O_AV_STOP_STREAMING_G729,
} o_av_command_code;		/* These are the same as in av_command_code_t,
				   defined in avservx.h */

#define AV_BAD_STREAM			(-1)
#define AV_COMMAND_NOT_ACCEPTED		FAILURE		/* -1 */
#define AV_COMMAND_ACCEPTED		SUCCESS		/* 0 */

#define INFO_AV_COMMAND			info.l[0]
#define INFO_AV_STREAM			info.l[1]

typedef enum {
	MSG_TYPE_AV_COMMAND_SUCCESS,
	MSG_TYPE_AV_COMMAND_FAILURE,
	G729_UNABLE_TO_CREATE_SOCKET,
	G729_UNABLE_TO_ESTABLISH_CONNECTION,
	G729_UNABLE_TO_ALLOCATE_BUFFER,
	G729_PPP_LINK_UNAVAILABLE,
	G729_CONNECTION_TIMED_OUT,
	G729_CONNECTION_CLOSED,
	G729_DRIVER_ERROR,
	G729_ASKED_TO_STOP,
	G729_SUCCESSFULLY_COMPLETED
} o_av_message_type;

typedef int		o_av_stream;
typedef unsigned int	o_av_id;

typedef struct {
	unsigned char	hour;
	unsigned char	minute;
	unsigned char	second;
	unsigned char	frame;
} o_time_code;

typedef enum {
	UNSPECIFIED	= 0,
	PCM,
	PURE_MPEG,
	MPEG_PACKET,
	AC2,
	AC3,
	G729_DATA,
	ENHANCED_AC3,
	AAC

} o_audio_format;		/* audio formats supported by OpenTV */

typedef enum {
	HORIZONTAL_DIR = 0,
	VERTICAL_DIR
} o_direction;			/* Used for setting the scaling factor for the video and image
				   layers */

#define INFO_STATUS		info.l[0]
#define INFO_HANDLE		info.l[1]

typedef enum {
	VIDEO_MEMORY_FIRST = 0,
	VIDEO_MEMORY,
	SYSTEM_MEMORY
} o_memory;			/* Tells the O_object_new (and associated functions) whether to
				   cache object data in system memory or video memory */
typedef enum {
	MPEG_OBJECT = 0,
	JPEG_OBJECT = 4,
	JPEGx2_OBJECT,
	JPEGx05_OBJECT,
	AVC_OBJECT
} o_still_type;			/* Describes what type of still image is contained within (or
				   should be created from) a supplied buffer of compressed data */
typedef o_handle o_image;	/* Handle for an image screen */
typedef o_handle o_object;	/* Handle for a screen object */

#define NO_SCREEN		((o_image) 0)

#define AUTO_NONE		(0)
#define AUTO_SCALING		(1)
#define AUTO_OFFSET_VECTOR	(2)
#define AUTO_WINDOW		(4)
#define AUTO_ALL		(AUTO_SCALING|AUTO_OFFSET_VECTOR|AUTO_WINDOW)


/* G729 Stream Info Structure */
typedef struct
{
	unsigned long timeout;  /* Time that G.729 thread waits on socket before returning error */
	unsigned long filesize; /* Filesize that G.729 thread can expect from server.
	                           maybe zero to indicate that the stream is live.    */
} o_g729_stream_info_t;


#define BUFFER_PARMS		(1)
#define TIMEOUT_PARMS		(2)
#define BYTES_TO_PROCESS	(3)
#define CONFIG_PARMS		(4)
#define G729_PARAMS_VERSION	(5)

#define LOW_MARK		(0x1)
#define BUFFER_SIZE		(0x2)

#define CONNECTION_TIMEOUT	(0x1)
#define INITIAL_READ_TIMEOUT	(0x2)
#define READ_TIMEOUT		(0x4)

#define SOURCE_TCP_IP		(1)
#define SOURCE_UDP_IP		(2)

#define DEST_G729		(0x01)
#define DEST_MPEG_AUDIO		(0x10)
#define DEST_MPEG_VIDEO		(0x20)

#define G729_STREAM_PORT_NUMBER	(9729)

#define G729_STREAM_VERSION	(1)

typedef struct {
	unsigned char  bp_flags;
	unsigned char  low_mark;
	unsigned short buffer_size;
} o_stream_buffer_parms_t;

typedef struct {
	unsigned char tp_flags;
	unsigned int  connection_timeout;
	unsigned int  initial_read_timeout;
	unsigned int  read_timeout;
} o_stream_timeout_parms_t;

typedef struct {
	unsigned char flags;
	unsigned char source;
	unsigned char destination;
	unsigned int  port_number;
} o_stream_config_parms_t;
	
#endif /* __T_AV_H__ */


extern o_av_stream O_av_open(o_program_handle program, o_av_id av_id);
extern o_av_stream O_av_memory_open(void);
extern int O_av_close(o_av_stream av_stream);

extern int O_av_play_video(o_av_stream av_stream);
extern int O_av_play_audio(o_av_stream av_stream);
extern int O_av_play_sync_audio(o_av_stream a_stream, o_av_stream v_stream);
extern int O_av_play_sound(o_av_stream stream, o_audio_format format, void *buf, int size, int repeat_count);

extern int O_av_blank_screen(void);
extern int O_av_unblank_screen(void);
extern int O_av_mute_audio(void);
extern int O_av_unmute_audio(void);

extern int O_av_stop(o_av_stream av_stream);
extern int O_av_pause(o_av_stream av_stream);
extern int O_av_resume(o_av_stream av_stream);
extern int O_av_feed_data(o_av_stream stream, void *buf, int size);
extern int O_av_mark_data(o_av_stream stream);
extern int O_av_flush_data(o_av_stream av_stream);

extern int O_av_report_time_code(o_time_code time_code);
extern int O_av_cancel_time_code_freeze(void);
extern int O_av_get_time_code(o_time_code *time_code);
extern int O_av_freeze_frame_at_time_code(o_time_code time_code);

extern o_av_stream O_av_current_video_stream(void);
extern o_av_stream O_av_current_audio_stream(void);

extern int O_av_turn_audio_sync_on(o_av_stream av_stream);
extern int O_av_turn_audio_sync_off(o_av_stream av_stream);

extern int O_av_cancel_time_code_report(o_time_code time_code);


#endif /* __O_AV_H__ */

#ifndef _O_TLTXT_H__
#define _O_TLTXT_H__

/* message types for class OPTV_TLTXT_CLASS */
enum {
    MSG_TYPE_TLTXT_OPENED,              /* teletext service opened */
    MSG_TYPE_TLTXT_CLOSED,              /* teletext service down */
    MSG_TYPE_TLTXT_LACK_OF_RESOURCES,   /* no system resources */
    MSG_TYPE_TLTXT_BUF_TOO_SMALL,       /* application buffer too small */
    MSG_TYPE_TLTXT_SVC_BUSY,            /* Teletext service already opened */
    MSG_TYPE_TLTXT_DUPLICATE_TAG,       /* request already set */
    MSG_TYPE_TLTXT_BUFFER_FILLED,       /* request notified, data in */
    MSG_TYPE_TLTXT_TAG_NOT_VALID,       /* non existing tag (clear) */
    MSG_TYPE_TLTXT_REQUEST_SET,
    MSG_TYPE_TLTXT_REQUEST_CLEARED,
    MSG_TYPE_TLTXT_ALL_REQUESTS_CLEARED,
    MSG_TYPE_TLTXT_PLAYING,
    MSG_TYPE_TLTXT_STOPPED,    
    MSG_TYPE_VBI_TLTXT_OPENED,          /* VBI teletext service opened */
    MSG_TYPE_VBI_TLTXT_CLOSED,          /* VBI teletext service closed */
    MSG_TYPE_VBI_TLTXT_LACK_OF_RESOURCES, /* no system resources */
    MSG_TYPE_VBI_TLTXT_SVC_BUSY,        /* VBI tltxt service already opened */
    MSG_TYPE_VBI_TLTXT_PLAYING,
    MSG_TYPE_VBI_TLTXT_STOPPED,
    MSG_TYPE_TLTXT_PARTIAL_BUFFER_FILLED
};

#define SUBTITL (0)
#define TLTXT (1)

#define RAW (0)
#define ATF (1)

#define TLTXT_BAD_STREAM                  (-1)

/* return values for command functions */
#define TLTXT_COMMAND_NOT_ACCEPTED        (-1)
#define TLTXT_COMMAND_ACCEPTED            (0)

/* MACRO for access message info */
#define INFO_TLTXT_PACKET_NB              info.s[0]
#define INFO_TLTXT_TAG                    info.s[1]
#define INFO_TLTXT_STREAM                 info.l[1]

#define DEFAULT_MAGAZINE_NUMBER  (-1)
#define DEFAULT_PAGE_NUMBER      (-1)

/* request_flags */
#define SPECIFIED_MAGAZINE_NUMBER 0x01
#define SPECIFIED_PAGE_NUMBER     0x02
#define SPECIFIED_PAGE_SUBCODE    0x04
#define SINGLE_PACKET_REQUEST     0x08
#define PARTIAL_PAGE_NOTIFICATION 0x10 /*only for subtitling*/

/* coding scheme for line 1 to 25 */
#define CODING_7_BITS		 		0 	/*default*/
#define CODING_ALL_BITS				1	
#define CODING_TRIPLETS				2
#define CODING_HAMMING_8_4			3
#define CODING_MIXED_8_4_AND_7_BITS		4
#define CODING_CONTAINED_IN_FIRST_BYTE	        5

typedef int o_tltxt_stream;
typedef unsigned int o_tltxt_id;

typedef struct {
  unsigned int   request_tag;
  unsigned int   request_flags;
  int            magazine_number;
  int            page_number;
  int            page_subcode;
  unsigned int   packet_mask;
  unsigned int   raw_mask;
  unsigned int   line_1_to_25_expected_coding;
} o_tltxt_request;

/* buffer description */
typedef struct {

  unsigned int  magazine_number;
  unsigned int  line_1_to_25_coding;
  
  /*index corresponds to packet 0-31*/
  unsigned short packet_offset[32]; /*pointer on the first packet (might be several)
                                  offset is relative to the beginning of the page*/
  unsigned char  number_of_packets[32]; 
  unsigned char  raw_flag[32]; /* equals 1 if set, 0 if not set*/

} o_tltxt_buffer_desc_t;

/*plain packet*/
typedef unsigned char o_tltxt_line_t[40]; 	/*40 bytes*/

typedef struct {
  unsigned char bits_1_8;
  unsigned char bits_9_16;
  unsigned char bits_17_18;
  unsigned char padding;
} o_tltxt_triplet_t;

typedef struct {
  unsigned int first;
  o_tltxt_triplet_t triplet[13];
} o_tltxt_triplet_packet_t;

typedef union {
  o_tltxt_line_t			line;
  o_tltxt_triplet_packet_t	triplet_packet;
} o_tltxt_plain_packet_t;

/*header packet (packet X/0)*/
typedef struct {
  unsigned int page_number;		/*0x00 to 0xff*/
  unsigned int page_subcode;         	/*3F7F mask*/
  unsigned int control_flags;		/*C4-C14 are 10 lsb*/
  unsigned char header_data[32];	/*32 bytes of header raw data*/
} o_tltxt_header;

/*packet X/26*/
typedef struct {
  unsigned int designation_code;  /*4 lsb*/
  struct {
    unsigned char address;	/*6 lsb*/
    unsigned char mode; 	/*5 lsb*/
    unsigned char data; 	/*7 lsb*/
    unsigned char padding;
  } data[13];
} o_tltxt_packet26;


/*  packet X/27/0-3*/
typedef struct {
  struct {	
    unsigned int relative_magazine_number;	/*3 lsb*/
    unsigned int page_number;
    unsigned int page_subcode;	/*0x3F7F mask*/
  } page_link[6];
  unsigned int link_control;		/*4 lsb*/
} o_tltxt_editorial_link_t;

/*  packet X/27/4-5 format 1*/
typedef struct {
  struct {	
    unsigned int page_subcode_flags;      
    unsigned char relative_magazine_number;	/*3 lsb*/
    unsigned char page_number;
    unsigned char link_function;	/*2 lsb*/
    unsigned char page_validity; /*2 lsb*/
  } page_link[6];
} o_tltxt_compositional_link_1_t;

/*packet X/27*/
typedef struct {
  unsigned int designation_code;  /*4 lsb*/
  union {
    o_tltxt_editorial_link_t  editorial_link ; /*X/27/0-3*/
    o_tltxt_compositional_link_1_t  compositional_link; /*X/27/4-5*/
    o_tltxt_triplet_t triplet[13]; /*other*/
  } data;
} o_tltxt_packet27;


/*presentation data for X/28 or X/29*/
typedef struct {		
  struct {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char padding;
  } entry[8];
} o_tltxt_clut_t;

typedef struct {
  unsigned char character_set_designation[2];  /*7 lsb each*/
  unsigned char side_panel_flags; /*3 lsb*/
  unsigned char nb_columns_in_side_panel; /*4 lsb*/
  o_tltxt_clut_t clut[2];
  unsigned char default_screen_color;	 /*5 lsb*/
  unsigned char default_row_color; /*5 lsb*/
  unsigned char black_background_colour_substitution; /*1 lsb*/
  unsigned char colour_table_remapping;	/*3 lsb*/
} o_tltxt_presentation_data_t;

/*packet 28/1 or 29/1*/
typedef struct {
  unsigned char G0_table;	/*7 lsb*/
  unsigned char G1_table;  /*7 lsb*/
} o_tltxt_character_set_t;

/*packet X/28*/
typedef struct {
  unsigned int designation_code;  /*4 lsb*/
  union {
    /* X/28/0, X/28/3, X/28/4 */
    struct {
      unsigned char page_function;
      unsigned char page_coding;
      unsigned char padding[2];
      union {
	/* page_function = 0 */
	o_tltxt_presentation_data_t presentation;

	/* other page_function */
	struct {
	  unsigned int bits_8_18; /*11 lsb*/
	  o_tltxt_triplet_t triplet[12];  /*triplet 
					    2-13*/
	} other;
      } data;
     	
    } packet_28_0;

    /* X/28/1 */
    o_tltxt_character_set_t character_set;

    /* other packets */
    o_tltxt_triplet_t triplet[13]; 
  } data;
} o_tltxt_packet28;

/*packet X/29*/
typedef struct {
  unsigned int designation_code;  /*4 lsb*/
  union {
    /* X/29/0, X/29/4 */
    struct {
      unsigned int packet_coding;	/*7 lsb*/
      o_tltxt_presentation_data_t presentation_data; 
    } data;

    /* X/29/1 */
    o_tltxt_character_set_t character_set;

    /* other packets */
    o_tltxt_triplet_t  triplet[13];
  } data;
} o_tltxt_packet29;

/*packet 8/30 format 1 & 2*/
typedef struct {
  unsigned int network_id;  
  unsigned int time_offset_code; /*8 lsb*/
  unsigned int julian_date;  /*24 lsb*/
  unsigned int universal_time;  /*24 lsb*/
  unsigned int first_prog_label;
  unsigned int second_prog_label;
} o_tltxt_packet30_type1;

typedef struct {
  unsigned char data[12];
} o_tltxt_packet30_type2;

typedef struct {
  unsigned char designation_code;
  unsigned char magazine_number;
  unsigned char page_number;
  unsigned char padding;
  unsigned int page_subcode; /*0x3f7f mask*/
  union {
    o_tltxt_packet30_type1 type1;
    o_tltxt_packet30_type2 type2;
  } data;
  unsigned char display[20];
} o_tltxt_packet_30;


extern o_tltxt_stream O_tltxt_open(o_program_handle program,
                                   o_tltxt_id ttx_id, int type);
extern int O_tltxt_play(o_tltxt_stream ttx_stream, int mode);
extern int O_tltxt_set_request(o_tltxt_stream ttx_stream, o_tltxt_request *request, 
			       void *buf, int size);
extern int O_tltxt_clear_request(o_tltxt_stream ttx_stream, unsigned short request_tag);
extern int O_tltxt_stop(o_tltxt_stream ttx_stream);
extern int O_tltxt_close(o_tltxt_stream ttx_stream);

#endif /* _O_TLTXT_H__ */
#ifndef _O_VBI_TLTXT_H__
#define _O_VBI_TLTXT_H__

typedef unsigned int o_tltxt_vbi_id;

extern int O_tltxt_vbi_open(o_program_handle program,
                            o_tltxt_vbi_id ttx_id, int type);
extern int O_tltxt_vbi_play(void);
extern void O_tltxt_vbi_stop(void);
extern void O_tltxt_vbi_close(void);

#endif /* _O_VBI_TLTXT_H__ */
#ifndef __O_AVEXT_H__
#define __O_AVEXT_H__



extern int O_video_set_window(const zero o_rect *coords);
/* Sets the location and size of the video display window.  */

extern int O_video_get_window(o_rect *coords);
/* Returns the current location and size of the video display window. */

extern int O_video_set_scaling(o_direction direction, float scale_factor);
/* Sets the current horizontal or vertical scaling factor for the video display. */

extern float O_video_get_scaling(o_direction direction);
/* Returns the current horizontal or vertical scaling factor for the video display. */

extern int O_video_set_offset_vector(const int *pan, const int *scan);
/* Sets the offset vector for the visible portion of the image displayed in the video window. */

extern int O_video_get_offset_vector(int *pan, int *scan);
/* Returns the current offset vector for the visible portion of the image displayed in the video window.  */

extern int O_video_set_auto_mode(unsigned int mode);
/* Enables or disables the automatic modes of the video driver for the video display layer. */

extern unsigned int O_video_get_auto_mode(void);
/* Returns a descriptor indicating which of the video driver's automatic modes are currently enabled for the video display layer. */

extern int O_video_fill(const o_color_def *color, int model);
/* Fills the currently displayed video decode buffer with a user specified color. */

extern int O_video_set_background_color(const o_color_def *color, int model);
/* Sets the background color of the video display. */

extern int O_video_get_background_color(o_color_def *color, int model);
/* Returns the background color of the video display. */

extern int O_video_set_background_transparency(unsigned int mix);
/* Sets the transparency of the video display layer relative to the video background color. */

extern int O_video_get_background_transparency(void);
/* Returns the current transparency value of the video display layer relative to the video background color. */

extern int O_image_set_window(const zero o_rect *coords);
/* Sets the location and size of the image layer display window.  */

extern int O_image_get_window(o_rect *coords);
/* Returns the current location and size of the image display window. */

extern int O_image_set_scaling(o_direction direction, float scale_factor);
/* Sets the current horizontal or vertical scaling factor for the image display layer. */

extern float O_image_get_scaling(o_direction direction);
/* Returns the current horizontal or vertical scaling factor for the image display layer. */

extern int O_image_set_offset_vector(const int *pan, const int *scan);
/* Sets the offset vector for image screens assigned to the image layer display window.  */

extern int O_image_get_offset_vector(int *pan, int *scan);
/* Returns the current offset vector used for image screens assigned to the image layer display window. */

extern int O_image_set_auto_mode(unsigned int mode);
/* Enables or disables the automatic modes of the video driver for the image display layer. */

extern unsigned int O_image_get_auto_mode(void);
/* Returns a descriptor indicating which of the video driver's automatic modes are currently enabled for the image display layer. */

extern int O_image_set_background_transparency(unsigned int mix);
/* Sets the transparency of the image display layer relative to the video background color. */

extern int O_image_get_background_transparency(void);
/* Returns the current transparency value of the image display layer relative to the video background color. */


extern o_image O_image_screen_new(int width, int height);
/* Creates an empty (filled with black color) image screen using the given dimensions. */

extern o_image O_image_screen_new_from_still(o_still_type type, const void *data, int size, const zero o_rect *clip);
/* Creates a new image screen using an MPEG or JPEG still image. */

extern int O_image_screen_delete(o_image screen);
/* Deletes the specified image screen, and de-allocates all memory associated with it. */

extern int O_video_set_screen(o_image screen);
/* Displays an image screen on the video display layer. */

extern o_image O_video_get_screen(void);
/* Returns a handle for the image screen that is being shown on the video display layer */

extern int O_image_set_screen(o_image screen);
/* Displays an image screen on the image display layer. */

extern o_image O_image_get_screen(void);
/* Returns a handle for the image screen that is being shown on the image display layer */

extern int O_image_set_split_screen(o_image top_screen, o_image bottom_screen, int top_lines);
/* Displays portions of two identically sized image screens simultaneously on the image display layer. */

extern int O_image_screen_get_width(o_image screen);
/* Returns the width of an image screen in pixels. */

extern int O_image_screen_get_height(o_image screen);
/* Returns the height of an image screen in pixels. */

extern int O_image_screen_paint_still(o_image screen, zero o_rect *coords, o_still_type type, const void *data, int size, const zero o_rect *clip);
/* Decodes an MPEG or JPEG still image, and paints the resulting image into an image screen. */

extern int O_image_screen_paint_object(o_image screen, zero o_rect *coords, o_object object);
/* Paints the bitmap image of an object into an image screen. */

extern int O_image_screen_show_objects(o_image screen);
/* Changes the status of all objects assigned to a screen to visible. */

extern int O_image_screen_hide_objects(o_image screen);
/* Changes the status of all objects assigned to a screen to hidden. */

extern int O_image_screen_fill(o_image screen, o_color_def *color, int model, zero o_rect *coords);
/* Fills a rectangular region of an image screen with a user specified color. */

extern int O_image_screen_copy_rect(o_image source, zero o_rect *source_coords, o_image dest, zero o_rect *dest_coords);
/* Copies a rectangular region from one image screen to another. */

extern o_object O_object_new_from_still(o_still_type type, const void *data, int size, const zero o_rect *clip, o_memory memory);
/* Creates a new object using an MPEG or JPEG still image. */

extern o_object O_object_new_from_screen(o_image screen, zero o_rect *coords, o_memory memory);
/* Creates a new object from a rectangular portion of the contents of an image screen. */

extern int O_object_delete(o_object object);
/* Deletes the specified object, and de-allocates all memory associated with it. */

extern int O_object_set_xy(o_object object, int x, int y);
/* Changes the location of the object within its image screen. */

extern int O_object_get_x(o_object object);
/* Returns the horizontal component of the position of an object. */

extern int O_object_get_y(o_object object);
/* Returns the vertical component of the position of an object. */

extern int O_object_get_width(o_object object);
/* Returns the width of an object in pixels. */

extern int O_object_get_height(o_object object);
/* Returns the height of an object in pixels. */

extern int O_object_set_image_screen(o_object object, o_image screen);
/* Changes the image screen associated with an object. */

extern o_image O_object_get_image_screen(o_object object);
/* Returns a handle for the image screen to which the object is assigned. */

extern int O_object_set_display_depth(o_object object, int depth);
/* Sets the display depth (or display order) for the specified object. */

extern int O_object_get_display_depth(o_object object);
/* Returns the display depth value for an object. */

extern int O_object_show(o_object object);
/* Makes an object visible on its assigned image screen. */

extern int O_object_hide(o_object object);
/* Hides an object that was previously visible on an image screen. */

extern bool O_object_visible(o_object object);
/* Returns whether an object is visible or not. */


extern int O_audio_set_volume(o_av_stream stream, int volume);
/* Changes the audio volume level assigned to a particular stream. */

extern int O_audio_get_volume(o_av_stream stream);
/* Returns the audio volume level assigned to a particular stream. */

extern int O_audio_device_mute(o_audio_format format);
/* Mutes the device that handles the specified audio format. */

extern int O_audio_device_unmute(o_audio_format format);
/* Unmutes the device that handles the specified audio format. */

extern int O_audio_set_format(o_av_stream stream, o_audio_format format);
/* Sets the audio format for the indicated audio stream. */

extern o_audio_format O_audio_get_format(o_av_stream stream);
/* Returns the audio format of the indicated audio stream */

/* Wake up G.729 thread, and listen on socket */
extern int O_av_start_streaming_g729(void);

/* Tell G.729 thread to go to sleep */
extern int O_av_stop_streaming_g729(void);

/* Give the required parameters to the G.729 thread */
extern int O_av_set_g729_stream_info(o_g729_stream_info_t *info);

#endif /* __O_AVEXT_H__ */

#ifndef __O_XYMAN2_H__
#define __O_XYMAN2_H__

#ifndef __T_XYMAN_H__
#define __T_XYMAN_H__


typedef enum {
    NO_DEVICE,
    ABS_DEVICE,
    REL_DEVICE,
    BUTTON_ONLY_DEVICE
}  o_server_type_enum;

typedef struct {
	short	x;
	short	y;
	short	device;
	short	button;
} o_xy_but_state;

typedef struct {
    int                device_id;
    o_server_type_enum   type;
    char               subtype[20];
} o_xy_device_info;

/*
  Macro to set the button value.  The range of the button values is :  1 <= x <= 16
*/
#define XYMAN_BUTTON(x)  ( 1 << ((x)-1))

/*
  For a gamepad device, OpenTV predefines the
  following button id values:
  
            OpenTV       bit
*/
#define O_GAME_ACTION_1   0  
#define O_GAME_ACTION_2   1  
#define O_GAME_ACTION_3   2  
#define O_GAME_ACTION_4   3  

#define O_GAME_MOVEMENT_1 4  
#define O_GAME_MOVEMENT_2 5  
#define O_GAME_MOVEMENT_3 6  
#define O_GAME_MOVEMENT_4 7  

#define O_GAME_FRONT_1    8  
#define O_GAME_FRONT_2    9  
#define O_GAME_FRONT_3    10 
#define O_GAME_FRONT_4    11 

#define O_GAME_CENTER_1   12 
#define O_GAME_CENTER_2   13 
#define O_GAME_CENTER_3   14
#define O_GAME_EXIT       15

#endif /* __T_XYMAN_H__ */

extern  int O_xyman_get_nb_device(void);
extern  int O_xyman_get_device_info(int index, o_xy_device_info* dinfo);
extern  int O_xyman_set_filter(int device_id, unsigned short button_mask,
                               unsigned long  move_flag);
extern  int O_xyman_set_cursor(int device_id, unsigned long flag);

/*
  place holder for dummy functions.
*/
extern  int O_xyman_dummy_1(void);
extern  int O_xyman_dummy_2(void);
extern  int O_xyman_dummy_3(void);
extern  int O_xyman_dummy_4(void);

#endif /* __O_XYMAN2_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __AV_TB_H__ */

#ifndef __IO_TB_H__
#define __IO_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_0, O_module_download_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_module_download_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_producer, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_identifier, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_requirement, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_nb_module, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_handle, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_module_get_name_size, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_name, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_requirement, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_size, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_flags, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_load, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_module_stop_load, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_autoload_query, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_module_check, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_module_alloc, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_free, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_get_file_authorization, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_get_phone_authorization, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_create, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dir_change, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_remove, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_get_path, ARG_LIST  ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_dir_open, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_close, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_read, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_dir_tell, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_dir_seek, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_dir_rewind, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_file_open, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_remove, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_file_truncate, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_truncate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_chmod, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chmod, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_chlife, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chlife, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_get_stat, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_fh_get_length, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_seek, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_tell, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_is_eof, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_pattern_search, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_read, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_write, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_crypted_open, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_crypted_read, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_profile_open, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_profile_close, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_profile_read, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_profile_write, ARG_LIST  ARG_POINTER ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_program_connect, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_program_disconnect, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_control, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_current_program, ARG_LIST    )
OPENTV_F(RET_0, O_dont_kill_me, ARG_LIST    )
OPENTV_F(RET_1, O_program_get_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_socket_connect, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_bind, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_port, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_peer, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_create, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_accept, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_socket_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_offset, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_length, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_contiguous, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_move_offset, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_read, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_write, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_flush, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_create_msg, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_delete_msg, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_get_first, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_get_next, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_get_datablock, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_station_control, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_station_status, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_set_key_filter, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_get_key_filter, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_sys_recycle_garbage, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_sys_get_info, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(SU_RET_1, SU_file_sys_reclaim, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_fh_get_length_64, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_get_stat_64, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_fh_get_duration, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_sync, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chop, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chop_and_save, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(SU_RET_1, SU_file_sys_reclaim_fs, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_carousel_open, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_module_carousel_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_request_buffer, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_credential_register, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_module_credential_unregister, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_carousel_version, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_module_dummy0, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy1, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy2, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy3, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy4, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy5, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy6, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy7, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy8, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy9, ARG_LIST    )
OPENTV_F(RET_1, O_sc_answer_to_reset, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sc_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_detect_card_presence, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_get_comm_parameters, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sc_lock, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_rw, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_reset, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_set_comm_parameters, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sc_unlock, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_sc_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_9, ARG_LIST    )
OPENTV_F(RET_1, O_online_open_session, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_online_close_session, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_0, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_1, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_2, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_3, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_4, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_5, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_6, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_7, ARG_LIST    )
OPENTV_F(RET_1, O_station_get_current_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_station_query, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_station_set_msg_focus, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_station_get_msg_focus, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_osc_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_7, ARG_LIST    )
OPENTV_F(RET_1, O_program_set_speed, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_speed, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_set_position, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_position, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_connection_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_track_count, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_track_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 2, f##_token)

#define io_tb_number 2

OPENTV_F(RET_0, O_module_download_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_module_download_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_producer, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_identifier, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_requirement, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_directory_nb_module, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_handle, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_module_get_name_size, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_name, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_requirement, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_size, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_get_flags, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_load, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_module_stop_load, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_autoload_query, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_module_check, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_module_alloc, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_free, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_get_file_authorization, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_get_phone_authorization, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_create, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dir_change, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_remove, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_get_path, ARG_LIST  ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_dir_open, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_close, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dir_read, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_dir_tell, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_dir_seek, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_dir_rewind, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_file_open, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_remove, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_file_truncate, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_truncate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_chmod, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chmod, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_chlife, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chlife, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_get_stat, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_fh_get_length, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_seek, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_tell, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_is_eof, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_pattern_search, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_read, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_write, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_crypted_open, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_crypted_read, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_profile_open, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_profile_close, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_profile_read, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_profile_write, ARG_LIST  ARG_POINTER ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_program_connect, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_program_disconnect, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_control, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_current_program, ARG_LIST    )
OPENTV_F(RET_0, O_dont_kill_me, ARG_LIST    )
OPENTV_F(RET_1, O_program_get_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_socket_connect, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_bind, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_port, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_peer, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_create, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_accept, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_socket_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_offset, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_length, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_get_contiguous, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_move_offset, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_read, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_write, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_socket_flush, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_create_msg, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_delete_msg, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_get_first, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_get_next, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_sf_get_datablock, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_station_control, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_station_status, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_set_key_filter, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_get_key_filter, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_sys_recycle_garbage, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_sys_get_info, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(SU_RET_1, SU_file_sys_reclaim, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_fh_get_length_64, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_file_get_stat_64, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_fh_get_duration, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_sync, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chop, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_fh_chop_and_save, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(SU_RET_1, SU_file_sys_reclaim_fs, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_carousel_open, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_module_carousel_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_request_buffer, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_credential_register, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_module_credential_unregister, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_module_carousel_version, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_module_dummy0, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy1, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy2, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy3, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy4, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy5, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy6, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy7, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy8, ARG_LIST    )
OPENTV_F(RET_0, O_module_dummy9, ARG_LIST    )
OPENTV_F(RET_1, O_sc_answer_to_reset, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sc_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_detect_card_presence, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_get_comm_parameters, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sc_lock, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_rw, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_reset, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sc_set_comm_parameters, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sc_unlock, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_sc_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_sc_9, ARG_LIST    )
OPENTV_F(RET_1, O_online_open_session, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_online_close_session, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_0, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_1, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_2, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_3, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_4, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_5, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_6, ARG_LIST    )
OPENTV_F(RET_0, O_online_dummy_7, ARG_LIST    )
OPENTV_F(RET_1, O_station_get_current_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_station_query, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_station_set_msg_focus, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_station_get_msg_focus, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_osc_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_osc_7, ARG_LIST    )
OPENTV_F(RET_1, O_program_set_speed, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_speed, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_set_position, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_position, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_connection_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_track_count, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_program_get_track_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_MODULE_H__
#define __O_MODULE_H__

#ifndef	__O_DIRFLAGS_H__
#define	__O_DIRFLAGS_H__

/*
				Module flags for directory :

 ----- Automatic Loading wihout an application explicit request :

	AutoLoad		means the module should be loaded automatically, at the top
					or the bottom of the memory area allocated, depending on the
					flag BottomLoad, and the loading must be done in parallel 
					with the application or before the application starts, 
					depending on the flag PreLoad.

	PreLoad			means the application should not start before this module
					is loaded. PreLoad imply AutoLoad, but if the PreLoad flag 
					is not set, the data may become accessible only sometime 
					after the application starts.

	AutoRun			means the module is an OpenTv application and should 
					automatically be started (once loaded). AutoRun imply
					AutoLoad and PreLoad.

	RunMinimized	means that the application should be automatically started
					once loaded in a minimized state. RunMinimized imply
					AutoRun.

 ----- Postprocessing operations :

	AutoUnCompress	if there is a COMP section, this section should be 
					automatically decompressed after loading. This is done 
					before any other possible operation, except HashCheck or 
					SignatureCheck (see below). This flag also indicates that
					the module should be loaded at bottom of required memory
					to speed up decompression.

	AutoReloc		if there is a RELO section, do the relocation automatically
					(apply to DATA section) at the end of the loading.

 ----- Security checking :

	SignatureCheck	means that the module includes a SIGN section and that
					this signature must be checked when the module is loaded,
					before any postprocessing operation.

	HashCheck		means that the module has its signature hash value
					precomputed and stored into the module directory, and that
					this value must be checked when the module is loaded,
					before any postprocessing operation.
					HashCheck and SignatureCheck are exclusive.
*/

#define	MODULE_AUTOLOAD		0x00000001
#define	MODULE_PRELOAD		0x00000003
#define	MODULE_AUTORUN		0x00000007
#define MODULE_RUNMINI		0x0000000f

#define	MODULE_UNCOMPRESS	0x00000010
#define	MODULE_RELOCATE		0x00000020

#define	MODULE_HASHED		0x10000000
#define MODULE_SIGNED		0x20000000

/* 8 bits reserved for the application */

#define MODULE_USER1        0x00000100
#define MODULE_USER2        0x00000200
#define MODULE_USER3        0x00000400
#define MODULE_USER4        0x00000800
#define MODULE_USER5        0x00001000
#define MODULE_USER6        0x00002000
#define MODULE_USER7        0x00004000
#define MODULE_USER8        0x00008000

/* Some useful masks */

#define PRELOAD_MASK		(MODULE_PRELOAD & ~MODULE_AUTOLOAD)
#define RUN_MASK			(MODULE_AUTORUN & ~MODULE_PRELOAD)

#endif	/* __O_DIRFLAGS_H__ */

/* ----------------------------- end of dirflags.h -------------------------- */

/*
 * --------------------------------------------------------------------------
 *					message types for class OPTV_MODULE_CLASS
 * --------------------------------------------------------------------------
 */

typedef	enum
{
	MSG_TYPE_MODULE_DOWN		= 0,	/* service is no longer available */
	MSG_TYPE_MODULE_UP			= 1,	/* service is connected and ready */
	MSG_TYPE_MODULE_LOADED		= 2,	/* module successfully loaded */

	MSG_TYPE_DOWNLOAD_FAILED	= 8,	/* load failed due to bad version */
	MSG_TYPE_NEWER_VERSION_SEEN	= MSG_TYPE_DOWNLOAD_FAILED,	
	MSG_TYPE_MODULE_BAD_CRC		= 9,	/* load failed due to bad CRC */
	MSG_TYPE_POSTLOAD_FAILED	= 10,	/* load failed during post processing */
	MSG_TYPE_SECURITY_REJECT	= 11,	/* security checking failed */
	MSG_TYPE_LACK_OF_RESOURCES	= 12,	/* ran out of system resources */
	MSG_TYPE_MODULE_SVC_BUSY	= 13,	/* module is already downloading */
	MSG_TYPE_DOWNLOAD_ABORTED	= 14,	/* module download has been aborted */
	MSG_TYPE_NO_SUCH_DOWNLOAD	= 15,	/* request to stop an unknown download */
	MSG_TYPE_NEED_BUFFER		= 17,	/* no buffer provided for module load, size now known */
	MSG_TYPE_CAROUSEL_OPEN		= 18,	/* Carousel is now open */
										/* message 19 is skipped */
	MSG_TYPE_CAROUSEL_UPDATED	= 20,	/* Carousel is now open */
	MSG_TYPE_CAROUSEL_CLOSED	= 21,	/* Carousel is now closed */
	MSG_TYPE_NO_SUCH_CAROUSEL	= 22	/* Carousel is not found */

} o_module_type;

/*
 * ---------------------------------------------------------------------------
 *						module message fields
 * ---------------------------------------------------------------------------
 */

#define	INFO_MODULE_HANDLE			info.l[0]
#define	INFO_MODULE_LOAD			info.vfp[1]

/*
 * ---------------------------------------------------------------------------
 *						module handle and version types
 * ---------------------------------------------------------------------------
 */

typedef unsigned long			o_module_handle;
typedef unsigned long			o_module_version;

typedef unsigned long			o_application_id;
typedef unsigned long			o_producer_id;

typedef unsigned int			o_module_flag;


/*
 * ---------------------------------------------------------------------------
 *						module load info structure
 * --------------------------------------------------------------------------- */

typedef struct
{
	o_module_handle		handle;		/* must be filled by caller */
	o_module_version	version;	/* filled by caller, changed by loader */
	void				*data;		/* initialized by caller */
	size_t				size;		/* returned by loader */

} o_module_load_info;

/* autoload status may be */

#define	AUTOLOAD_SUCCEEDED		0
#define	AUTOLOAD_IN_PROGRESS	1
#define	AUTOLOAD_FAILED			2
#define	AUTOLOAD_NOT_REQUESTED	3

/*
 * ---------------------------------------------------------------------------
 *						some predefined identifiers
 * ---------------------------------------------------------------------------
 */

#define	MODULE_ANY_HANDLE				0xffffffff
#define	MODULE_ANY_VERSION				0xffffffff

#define	MODULE_ILLEGAL_HANDLE			ILLEGAL_HANDLE

#define	MODULE_GET_HANDLE( _pg, _me )	\
							( ( ( (o_module_handle) ( _pg ) ) << 16 ) | ( _me ) )
#define	MODULE_GET_PROGRAM_FROM_HANDLE( _h )	( ( _h ) >> 16 )
#define	MODULE_GET_ENTRY_FROM_HANDLE( _h )		( ( _h ) & 0xffff )

#define	MODULE_FLAG_NULL				0

/*
 * ---------------------------------------------------------------------------
 *						module service functions prototype
 * ---------------------------------------------------------------------------
 */

extern void			O_module_download_open( o_program_handle program, int track );
extern void			O_module_download_close( o_program_handle program );

extern o_producer_id	O_module_directory_producer( o_program_handle program );

extern o_application_id	O_module_directory_identifier( o_program_handle program );
extern size_t			O_module_directory_requirement( o_program_handle program );
extern int				O_module_directory_nb_module( o_program_handle program );

extern o_module_handle	O_module_get_handle( o_program_handle program, char * module_name );

extern size_t				O_module_get_name_size( o_module_handle module_entry );
extern bool				O_module_get_name( char * name_string, o_module_handle module_entry );
extern size_t				O_module_get_requirement( o_module_handle module_entry);

extern size_t				O_module_get_size( o_module_handle module_entry );
extern o_module_flag		O_module_get_flags( o_module_handle module_entry );

extern bool				O_module_load( o_module_load_info *request );
extern bool				O_module_stop_load( o_module_load_info *request );

extern int					O_autoload_query( o_module_handle module_entry,
											o_module_load_info *module_info );

extern bool				O_module_check( o_module_handle module_entry, void * data );

extern void *				O_module_alloc( o_module_handle module );
extern bool				O_module_free( o_module_handle module, void * module_data );


#endif /* __O_MODULE_H__ */

/* -------------------------------------------------------------------------- */
#ifndef __O_FILE_H__
#define __O_FILE_H__



#ifndef __T_CRYPTO_H__
#define __T_CRYPTO_H__

typedef enum
{
	BLOCK = 0,
	CHAIN = 1,
	ILLEGAL_CRYPT_MODE = 2
}crypt_mode_t;

typedef enum
{
	IN = 0,
	OUT = 1,
	ILLEGAL_CRYPT_DIRECTION = 2
}crypt_direction_t;

typedef o_handle o_crypted_session;
typedef o_handle o_crypted_stream;

typedef unsigned char o_crypt_chain_vector[8];

typedef struct
{
	char	 *signed_string;
	size_t 	 signed_string_size;	/* This info is useful if the signed 
									   string is encrypted, see O_sign_crypt
									*/
	void 	*signature;
	size_t	signature_size;

} o_signature_result;

#endif /* __T_CRYPTO_H__ */
#ifndef __T_TIMET_H__
#define __T_TIMET_H__

typedef	unsigned int	o_date;		/* actually the first o_time field */

typedef struct _o_time {
	long standard;
	unsigned long msec;
} o_time; /* OpenTV time */

typedef struct _o_time_in {
	long seconds;
	unsigned long msec;
} o_time_in;    /* Time intervel */

typedef struct _o_time_zone {
	long offset_from_gmt_standard;	
	long offset_from_gmt_daylight; 
	long 	current_offset;				 
} o_time_zone;	/* Time zone */	


typedef struct tm {
	short tm_msec;	/* milliseconds after second (NEW)
					   (0, 999) 
					*/
	short tm_sec;		
	                /* seconds after the minute (0, 59)
					   NOTE: no leap seconds
					*/

	short tm_min;	/* minutes after the hour	(0, 59)	*/
	short tm_hour;	/* hours since midnight		(0, 23)	*/
	short tm_mday;	/* day of the month			(1, 31) */
	short tm_mon;	/* months since Jan			(0, 11) */
	short tm_year;	/* years since 1900		  			*/
	short tm_wday;	/* days since Sunday		(0, 6)	*/
	short tm_yday;	/* days since Jan 1			(0, 365)*/

	short tm_isdt;	/* Daylight Saving Time Flag,
					   0 - no;
					   > 0 - yes;
					   < 0 - not-known
					*/

} o_tm;


#endif /* __T_TIMET_H__ */

 
#ifndef __T_SECURE_H__
#define __T_SECURE_H__

typedef unsigned int	o_uid;


#endif /* __T_SECURE_H__ */

/* some type definitions */

typedef	int				o_file;
typedef unsigned int	o_mode;
typedef ssize_t 		o_off;

#define		OTV_MAX_FILE_NAME_LENGTH			15

extern int	O_get_file_authorization( const char *file_name );

#define	OTV_ACCESS_DENIED						0
#define	OTV_ACCESS_GRANTED						1
#define	OTV_ACCESS_ONLY_CRYPTED					2


extern int	O_get_phone_authorization( const char *phone_number );

					/* file creation mode/permission */

#define		OTV_O_NO_CREATION_MODE				0

#define  OTV_O_STREAM    0x1000  /*  Create as a stream file.  */
#define  OTV_O_DEFERRED  0x2000  /*  Open with deferred writing.  */

#define		OTV_WORLD_CRYPTED_ONLY_READ			0x800
#define		OTV_WORLD_READ_WITH_USER_PERMISSION	0x400

#define		OTV_WORLD_READ_WRITE_PERMISSION		0x333
#define		OTV_WORLD_WRITE_PERMISSION			0x222
#define		OTV_WORLD_READ_PERMISSION			0x111

#define		OTV_GROUP_CRYPTED_ONLY_READ			0x880
#define		OTV_GROUP_READ_WITH_USER_PERMISSION	0x440

#define		OTV_GROUP_READ_WRITE_PERMISSION		0x033
#define		OTV_GROUP_WRITE_PERMISSION			0x022
#define		OTV_GROUP_READ_PERMISSION			0x011

#define		OTV_OWNER_CRYPTED_ONLY_READ			0x888
#define		OTV_OWNER_READ_WITH_USER_PERMISSION	0x444

#define		OTV_OWNER_READ_WRITE_PERMISSION		0x003
#define		OTV_OWNER_WRITE_PERMISSION			0x002
#define		OTV_OWNER_READ_PERMISSION			0x001

extern int		O_dir_create( const char *path, o_mode permission, o_date expiration );
extern int		O_dir_change( const char *path );
extern int		O_dir_remove( const char *path );

enum
file_system_type
  {
    REGULAR_FILE_SYSTEM = 1,
    STREAM_FILE_SYSTEM = 2,
    REGULAR_N_STREAM_FILE_SYSTEM = REGULAR_FILE_SYSTEM | STREAM_FILE_SYSTEM
  };

typedef struct
{
	o_off			d_off;
	unsigned short	d_reclen;					/* that's Posix ... */
	char			d_name[ OTV_MAX_FILE_NAME_LENGTH + 1 ];
} o_dirent;

typedef struct _o_dir	o_dir;

extern char *O_dir_get_path( zero char *buf, size_t size );

extern o_dir	*O_dir_open( const char *path );
extern int		O_dir_close( o_dir *dir );

extern o_dirent	*O_dir_read( o_dir *dir, o_dirent *datap );

extern long 	O_dir_tell( o_dir *dir );
extern void 	O_dir_seek( o_dir *dir, long loc );
extern void 	O_dir_rewind( o_dir *dir );

					/* file opening flags */

#define	OTV_O_RDONLY	0		/* Open for reading only. */
#define	OTV_O_WRONLY	1		/* Open for writing only. */
#define	OTV_O_RDWR		2		/* Open for reading and writing. */
#define OTV_O_APPEND	8		/* Appends when writing */

#define	OTV_O_CREAT		0x100	/* Open or create */
#define OTV_O_TRUNC		0x200	/* open with truncation */

extern o_file	O_file_open( const char *path, int oflag, o_mode permissions, o_date expiration );

#define		OTV_CREATE_MODE		( OTV_O_WRONLY | OTV_O_CREAT | OTV_O_TRUNC )

#define			O_file_create( _path, _permissions, _expiration )	\
	O_file_open( ( _path ), OTV_CREATE_MODE, ( _permissions ), ( _expiration ) )

extern int 		O_file_remove( const char *path );

extern int		O_file_truncate( const char *path, size_t length );
extern int		O_fh_truncate( o_file fildes, size_t length );

extern int		O_file_chmod( const char *path, o_mode mode );
extern int		O_fh_chmod( o_file fildes, o_mode mode );

extern int		O_file_chlife( const char *path, o_date expiration );
extern int		O_fh_chlife( o_file fildes, o_date expiration );

typedef struct
{
	o_uid		owner_id, group_id;
	o_date		expiration_date, creation_date, last_modified;
	size_t		file_length;
	o_mode		permissions;

} o_stat;

extern int		O_file_get_stat( const char *path, o_stat *buf);

#define	OTV_DIRECTORY_FLAG	0x8000		/* indicates a directory */
#define  STREAM_FLAG  0x4000		/*  It's a stream file.  */
#define	OTV_PERMISSION_MASK	0x0fff		/* mask to get permissions */

extern ssize_t	O_fh_get_length( o_file fildes );

					/* seek origin */

#define	OTV_SEEK_SET	0		/* seek from beginning */
#define	OTV_SEEK_CUR	1		/* seek from current */
#define	OTV_SEEK_END	2		/* seek from end */

extern o_off	O_fh_seek( o_file fildes, o_off offset, int whence);

#define	O_fh_rewind( _fh )	\
				O_fh_seek( (o_file)(_fh), (o_off)0, (int)OTV_SEEK_SET )

extern o_off	O_fh_tell( o_file fildes );
extern int		O_fh_is_eof( o_file fildes );

extern o_off	O_fh_pattern_search( o_file fildes, void *data, size_t len );

extern ssize_t	O_fh_read( o_file fildes, void *buf, size_t nbytes );
extern ssize_t	O_fh_write( o_file fildes, const void *buf, size_t nbytes );

extern o_file	O_file_crypted_open( const char *path, o_crypted_stream kstream);
extern ssize_t	O_fh_crypted_read( o_file fildes, void *buf, size_t nbytes );

extern int		O_fh_close( o_file fildes );

typedef	struct _o_profile	o_profile;

extern o_profile *O_profile_open( const char *path, o_mode permissions, o_date expiration );
extern int		O_profile_close( o_profile *profile );

extern ssize_t	O_profile_read( o_profile *profile, const char * key_name, char * key_string, size_t maxlen );
extern bool		O_profile_write( o_profile *profile, const char * key_name, zero const char * key_string );

#endif /* __O_FILE_H__ */
#ifndef __O_PROG_H__
#define __O_PROG_H__


/*	OTV_MAX_PROGRAM_NAME_LENGTH gives the maximum possible length
	for a program name, excluding the terminating 0. */

#define	OTV_MAX_PROGRAM_NAME_LENGTH			64

/*
 * --------------------------------------------------------------------------
 *							OpenTV function prototypes
 * --------------------------------------------------------------------------
 */

extern o_program_handle	O_program_connect( char *program_name );
extern void				O_program_disconnect( o_program_handle program_handle );
extern bool		O_program_control(o_program_handle program_handle, void *data);

extern o_program_handle O_current_program(void);
extern void 		O_dont_kill_me(void);
extern bool 		O_program_get_name( o_program_handle program, char *name );

#endif /* __O_PROG_H__ */

#ifndef __O_SOCKET_H__
#define __O_SOCKET_H__


/*
 * --------------------------------------------------------------------------
 *					message types for class OPTV_SOCKET_CLASS
 * --------------------------------------------------------------------------
 */

typedef enum
{
	MSG_TYPE_SOCKET_CONNECTED,
	MSG_TYPE_SOCKET_DISCONNECTED,
	MSG_TYPE_DATA_RECEIVED,
	MSG_TYPE_DATA_SENT,
	MSG_TYPE_SOCKET_OVERFLOW,
	MSG_TYPE_LINK_ERROR
} o_socket_msg_type;

typedef enum
{
			DELAYED = 0, BUFFERED, IMMEDIATE
} smode_t;

/*
 * --------------------------------------------------------------------------
 * 							OpenTV socket types
 * --------------------------------------------------------------------------
 */

typedef	unsigned long			o_socket_id;

/*
 * ---------------------------------------------------------------------------
 *							socket message fields
 * ---------------------------------------------------------------------------
 */

#define	INFO_SOCKET_HANDLE	info.l[0]

/*
 * --------------------------------------------------------------------------
 *							OpenTV socket interface
 * --------------------------------------------------------------------------
 */

#define	SOCKET_ILLEGAL_PORT_ID				0
#define	SOCKET_ANY_PORT_ID					0

#define	SOCKET_INPUT_DIRECTION				0
#define	SOCKET_OUTPUT_DIRECTION				1

/*
 * --------------------------------------------------------------------------
 *							OpenTV function prototypes
 * --------------------------------------------------------------------------
 */
 

extern int			O_socket_connect( o_handle socket, o_socket_id remote );

extern o_socket_id	O_socket_bind( o_handle socket, o_socket_id local );
extern o_socket_id	O_socket_get_port( o_handle socket );
extern o_socket_id	O_socket_get_peer( o_handle socket );

extern o_handle		O_socket_create( o_program_handle program, zero void * input_buffer, size_t input_length, zero void * output_buffer, size_t output_length );
extern o_handle		O_socket_accept( o_handle socket, zero void * input_buffer, size_t input_length, zero void * output_buffer, size_t output_length );
extern void			O_socket_close( o_handle socket );

extern ssize_t		O_socket_get_offset( o_handle socket, int direction );
extern ssize_t		O_socket_get_length( o_handle socket, int direction );
extern ssize_t		O_socket_get_contiguous( o_handle socket, int direction );

extern int			O_socket_move_offset( o_handle socket, int direction, smode_t immediate, size_t offset, size_t length_condition );

extern ssize_t		O_socket_read( o_handle socket, void * buf, size_t nbyte );
extern ssize_t		O_socket_write( o_handle socket, void * buf, size_t nbyte );

extern int			O_socket_flush( o_handle socket );

#endif /* __O_SOCKET_H__ */
#ifndef __O_STF_H__
#define __O_STF_H__

typedef long o_trxn_msg_id_t;

#define SF_UNABLE_TO_WRITE_IN_FILE		(-0x01)
#define SF_UNABLE_TO_READ_FILE			(-0x02)

#define SF_BUFFER_NOT_BIG_ENOUGH		(-0x03)
#define SF_MESSAGE_NOT_FOUND			(-0x04)
#define SF_MESSAGE_NOT_OWNER			(-0x05)

#define SF_APPLICATION_ID_DONT_CARE		0xFFFFFFFF

extern o_trxn_msg_id_t 	O_sf_create_msg( void *datablock, size_t datalen);
extern int 				O_sf_delete_msg( o_trxn_msg_id_t msg_id );
extern o_trxn_msg_id_t  O_sf_get_first( o_producer_id producer_id, 
									  o_application_id appid );
extern o_trxn_msg_id_t	O_sf_get_next( o_trxn_msg_id_t msg_id,
									  o_producer_id producer_id, 
									  o_application_id appid );
extern int				O_sf_get_datablock( o_trxn_msg_id_t msgid, void *buff, 
								   size_t bufflen);



#endif /*__O_STF_H__*/
#ifndef __O_STATION_H__
#define __O_STATION_H__

#ifndef __T_STATION_H__
#define __T_STATION_H__

#ifndef __T_PIPE_H__
#define __T_PIPE_H__


#define O_PIPE_ILLEGAL_HANDLE	ILLEGAL_HANDLE

/**
 * return codes
 */

#define O_PL_OK			SUCCESS
#define O_PL_ERROR		FAILURE
#define O_PL_UNKNOWN_PIPE	-2
#define O_PL_IN_USE		-3
#define O_PL_BAD_PARAM		-4

typedef o_handle o_pipeline_handle;

/**
 * This is used for the message sending
 */

#define	message_pipe_handle		info.s[0]
#define	message_pipe_cond		info.s[1]

#define MSG_TYPE_PIPE			21

typedef enum 
{
  O_PL_NOTIFY_UNREALIZING,
  O_PL_NOTIFY_UNREALIZED,
  O_PL_NOTIFY_REALIZED,
  O_PL_NOTIFY_UNDEFINED,
  O_PL_NOTIFY_DEFINED,
  O_PL_NOTIFY_DEFAULT_GAINED,
  O_PL_NOTIFY_DEFAULT_LOST,
  O_PL_NOTIFY_MASTERY_GAINED,
  O_PL_NOTIFY_MASTERY_LOST
} o_pipe_notify_action;

typedef enum
{
  O_PIPE_STATUS_DEFINED		= 0x1,
  O_PIPE_STATUS_REALIZED	= 0x2,
  O_PIPE_STATUS_MASTER		= 0x4,
  O_PIPE_STATUS_DEFAULT		= 0x8,
  O_PIPE_STATUS_SELECTED	= 0x10
} o_pipe_flags;

#endif /* __T_PIPE_H__ */

/*
	The action string gives the list of objects that must be turned
	on or off. The general format is :

	Action List = { tag, length, data[n] } *

	where * denotes 1 to n instances of { tag, length, data[n] }.

	The end of list is indicated by a command of tag C_END and length 0.
	A control list is a suite of commands, where tag may be (at the moment),

	For O_station_control:

	- C_PROGRAM_OFF,
	- C_PROGRAM_ON,
	- C_STREAM_OFF,
	- C_STREAM_ON,
	- C_END.

	For O_station_status:

	- C_PROGRAM_INQUIRE
	- C_PROGRAM_GOAL_INQUIRE
	- C_STREAM_INQUIRE
	- C_STREAM_GOAL_INQUIRE
	- C_END.

	Any other value of tag is just ignored, and the following data
	are skipped (as defined by length).

	The paramter length is the size of the following data array, 0 if
	there is no data. The maximum size is thus limited to 255.

*/

/* Command Tag Definition */

#define	C_PROGRAM_OFF			4
#define C_PROGRAM_ON			5
#define C_PROGRAM_INQUIRE		6
#define C_PROGRAM_ERROR			7

#define C_STREAM_OFF			8
#define C_STREAM_ON			9
#define C_STREAM_INQUIRE		10
#define C_STREAM_ERROR			11

#define C_PROGRAM_GOAL_OFF		20
#define C_PROGRAM_GOAL_ON		21
#define C_PROGRAM_GOAL_INQUIRE		22
#define C_PROGRAM_GOAL_ERROR		23

#define C_STREAM_GOAL_OFF		24
#define C_STREAM_GOAL_ON		25
#define C_STREAM_GOAL_INQUIRE		26
#define C_STREAM_GOAL_ERROR		27

#define C_PIPE                          12

/**
 *  C_RECORD, C_SPEED, and C_OFFSET are part of C_UTIL
 *  these values are masked with C_UTIL_MASK to get the
 *  correct value.
 *	tag & C_UTIL_MASK
 */
#define C_RECORD                        32
#define C_SPEED                         33
#define C_OFFSET                        34

#define	C_END				0

/*
	When a stream command is issued, the following data array contains
	a list of stream type and stream track. The general format is :

	Stream Data = { type, track tag } *

	where * denotes 1 to n instances of { type, track tag }.

*/

/* Stream Command Type definition */

#define	O_VIDEO				'V'
#define	O_AUDIO				'A'
#define	O_OPENTV			'O'
#define	O_SUBTITLE			'S'
#define	O_TELETEXT			'T'
#define	O_DATA				'D'
#define	O_NULL				' '

/*
	BEWARE !

	tracks are now identified by tags coded on 4 bytes and corresponding
	to whatever the stream checking function has returned. This is mainly
	intended for language descriptors according to the ISO format.

	Note that for compatibility we have kept tag 0 as default track, and tag
	0xffffffff is considered as illegal (can be used with O_station_status).

	A stream identification requires thus 5 bytes :

		1 byte type, 4 bytes tag.

	Warning: tags are *not* aligned on 32 bit boundaries.

*/

#define O_DEFAULT_TRACK         0x00000000
#define O_ILLEGAL_TAG           0xffffffff


#define O_TAG_2_BYTE(_idx, _tag)	((unsigned char)((_tag) >> (32 - ((_idx) * 8))))

#define O_TAG_2_1ST_BYTE(_tag)	(O_TAG_2_BYTE(1, (_tag)))
#define O_TAG_2_2ND_BYTE(_tag)	(O_TAG_2_BYTE(2, (_tag)))
#define O_TAG_2_3RD_BYTE(_tag)	(O_TAG_2_BYTE(3, (_tag)))
#define O_TAG_2_4TH_BYTE(_tag)	(O_TAG_2_BYTE(4, (_tag)))


/*
	Notifications are done through MSG_CLASS_CONTROL messages.

	class : MSG_CLASS_CONTROL
	type  : MSG_TYPE_STATION_CONTROL | MSG_TYPE_STATION_STATUS
	cond  : C_PROGRAM_ON | C_PROGRAM_OFF | C_PROGRAM_ERROR
			C_STREAM_ON | C_STREAM_OFF | C_STREAM_ERROR |
			C_PROGRAM_GOAL_ON | C_PROGRAM_GOAL_OFF | C_PROGRAM_GOAL_ERROR |
			C_STREAM_GOAL_ON  | C_STREAM_GOAL_OFF | C_STREAM_GOAL_ERROR

	union of 
		stream
			type   : O_VIDEO | O_AUDIO | O_OPENTV | O_SUBTITLE | O_TELETEXT
			handle : AV stream handle [ 0 - 65535 ] or 0.
			track  : stream tag [ 0 for default - 4294967295 ]

		program
			type   : 0
			handle : [ 1 - 65535 ]
			reason : [ 0 - 4294967295 ]
*/

#define	message_control_type		info.c[0]
#define	message_control_cond		info.c[1]

#define	message_control_handle		info.s[1]
#define	message_control_track		info.l[1]
#define message_control_reason		info.l[1]

#define message_record_handle           info.s[1]
#define message_record_condition        info.c[0]
#define message_record_stream           info.c[1]
#define message_record_xtra_status      info.l[1]

#define message_playback_tag		info.s[0]
#define message_playback_handle		info.s[1]
#define message_playback_cond		info.l[1]
#define message_playback_position	info.l[1]
#define message_playback_speed		info.l[1]

/**
 *  01/17/2001 - LC
 *  data structures for o_station_query
 */

#define MAX_CTL_LIST_LEN		512

/**
 *  02/27/2001 - LC 
 *  focus message groups
 *  this bit field is used to identify the focus message group
 */

#define STATION_STREAM_FOCUS_GROUP		0x00000001
#define STATION_PROGRAM_FOCUS_GROUP		0x00000002
#define STATION_RECORD_FOCUS_GROUP		0x00000004
#define STATION_PLAYBACK_FOCUS_GROUP		0x00000008
#define STATION_ALL_FOCUS_GROUP			0xFFFFFFFF

typedef enum
{
  O_CURRENT_PROGRAM_STATUS	= 0x00,
  O_CURRENT_STREAM_STATUS	= 0x01,
  O_PIPE_CURRENT_PROGRAM_STATUS	= 0x10,
  O_PIPE_CURRENT_STREAM_STATUS	= 0x11,
  O_LAST_MESSAGE_PROGRAM	= 0x20,
  O_LAST_MESSAGE_PIPE		= 0x21
} o_station_request;

/**
 *  current these are the same as osc_stream_states, but we want a duplicate so that these values are decoupled from each other
 */

typedef enum
{
  ST_CLOSED,
  ST_CLOSING,
  ST_OPENED,
  ST_RUNNING,
  ST_STOPPING,
  ST_STOPPED,
  ST_REOPENING,
  ST_RESTARTING  
} o_stream_state_t;

typedef enum
{
  CON_DISCONNECTED,
  CON_CONNECTING,
  CON_CONNECTED,
  CON_DISCONNECTING,
  /* recording states */
  CON_ADD_TRACKS,
  CON_REMOVE_TRACKS,
  CON_REC_STARTED
} o_connection_state_t;

typedef struct
{
  o_stream_state_t		stream_state;				/* stream state */
  unsigned int			stream_tag;				/* stream tag */
  o_stream_t			stream_type;				/* stream type */
} o_stream_status_t;

typedef struct
{
  o_connection_state_t		connection_state;			/* current program state */
  short				connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */
} o_current_program_status_t;

typedef struct
{
  o_connection_state_t		connection_state;			/* current program state */
  short				connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */
  int				stream_count;				/* number of streams to be connected */
  o_stream_status_t		stream_array[1];			/* this is a variable length array which is difined by stream_count, but need to define a size for the compiler */
} o_current_stream_status_t;

typedef struct
{
  o_pipeline_handle		pipe_handle;				/* current pipe handle */
  o_connection_state_t		connection_state;			/* current program state */
  short				connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */  
} o_pipe_current_program_status_t;

typedef struct
{
  o_pipeline_handle		pipe_handle;				/* current pipe handle */
  o_connection_state_t		connection_state;			/* current program state */
  short				connection_handle;			/* current program handle */
  char				connection_name[MAX_CTL_LIST_LEN+1];	/* current program name */  
  int				stream_count;				/* number of streams to be connected */
  o_stream_status_t		stream_array[1];			/* this is a variable length array which is difined by stream_count, but need to define a size for the compiler */
} o_pipe_current_stream_status_t;

typedef struct
{
  o_pipeline_handle		pipe_handle;
} o_last_message_pipe_t;

typedef struct
{
  o_program_handle      prog_handle;
} o_last_message_program_t;

#endif /* __T_STATION_H__ */

extern int O_station_control( unsigned char *actions );
extern int O_station_status( unsigned char *inquire );

#endif /* __O_STATION_H__ */

/* -------------------------------------------------------------------------- */
#ifndef __O_KEY_H__
#define __O_KEY_H__

#ifndef __T_KEYBOARD_H__
#define __T_KEYBOARD_H__


typedef unsigned long o_key_mask;

/* The following o_key_mask are defined */

#define USER_INFORMATION_SET	0x00000001
#define SCROLL_SET		0x00000002
#define NAVIGATION_SET		0x00000004
#define SELECTION_SET		0x00000008
#define VCR_CONTROL_SET		0x00000010
#define EDITION_SET		0x00000020
#define TELETEXT_SET		0x00000040
#define COLORS_SET		0x00000080
#define NUMERIC_SET		0x00000100
#define PUNCTUATION_SET		0x00000200
#define ALPHA_UPPER_SET		0x00000400
#define ALPHA_LOWER_SET		0x00000800
#define NETWORK_SET		0x00001000
#define MANUFACTURER_SET	0x00002000
#define RESERVED		0x00004000
#define EXTENDED		0x00008000

#define INPUT_SET		0x00010000
#define CLOCK_SET		0x00020000
#define SOUND_SET		0x00040000
#define PICTURE_SET		0x00080000
#define STATION_SET		0x00100000
#define SYSTEM_INFORMATION_SET	0x00200000
#define PAY_TV_SET		0x00400000
#define INTERACTIVE_SET		0x00800000
#define RESERVED_SET_1		0x01000000
#define RESERVED_SET_2		0x02000000
#define RESERVED_SET_3		0x04000000
#define RESERVED_SET_4		0x08000000
#define RESERVED_SET_5		0x10000000
#define RESERVED_SET_6		0x20000000
#define RESERVED_SET_7		0x40000000
#define OTHER_SET		0x80000000

/*

  The following key codes are defined in OpenTV :

 1. User key space.

*/

/* USER_INFORMATION_SET */

#define KEY_HELP_CODE             0x0001
#define KEY_INFO_CODE             0x0002

/* SCROLL_SET */

#define KEY_HOME_CODE             0x0004
#define KEY_PAGE_UP_CODE          0x0005
#define KEY_PAGE_DOWN_CODE        0x0006
#define KEY_END_CODE              0x0007

/* NAVIGATION_SET */

#define KEY_LEFT_ARROW_CODE       0x0008
#define KEY_RIGHT_ARROW_CODE      0x0009
#define KEY_DOWN_ARROW_CODE       0x000a
#define KEY_UP_ARROW_CODE         0x000b

/* SELECTION_SET */

#define KEY_CANCEL_CODE           0x000c
#define KEY_ENTER_CODE            0x000d
#define KEY_UNDO_CODE             0x000e

/* VCR_CONTROL_SET */

#define KEY_STOP_CODE             0x0010
#define KEY_PLAY_CODE             0x0011
#define KEY_PAUSE_CODE            0x0012
#define KEY_RESUME_CODE           0x0013
#define KEY_RECORD_CODE           0x0013

/* EDITION_SET */

#define KEY_CUT_CODE              0x0014
#define KEY_COPY_CODE             0x0015
#define KEY_PASTE_CODE            0x0016

/* TELETEXT_SET */

#define KEY_MIXING_CODE           0x0018
#define KEY_MAGNIFY_CODE          0x0019
#define KEY_CONTENT_CODE          0x001a
#define KEY_REVEAL_CODE           0x001b

/* COLOR_SET */

#define KEY_RED_CODE              0x001c
#define KEY_GREEN_CODE            0x001d
#define KEY_BLUE_CODE             0x001e
#define KEY_YELLOW_CODE           0x001f

/* RESERVED */

#define KEY_TAB_CODE		  0x0098
#define KEY_BACKSPACE_CODE        0x0099
#define OPTV_RETURN_CODE          0x009a

#define KEY_SINGLE_STEP_FORWARD_CODE 0x009c
#define KEY_SINGLE_STEP_REVERSE_CODE 0x009d
#define KEY_FAST_FORWARD_CODE        0x009e
#define KEY_FAST_REVERSE_CODE        0x009f

/*
   NUMERIC_SET      : 0 to 9 [ 0x0030 to 0x0039 ]
   PUNCTUATION_SET  : all non alphanumeric codes in [ 0x0020 to 0x007f ]
   ALPHA_UPPER_SET  : all alphabetic codes in [ 0x0041 to 0x005a ]
   ALPHA_LOWER_SET  : all alphabetic codes in [ 0x0061 to 0x007a ]
   NETWORK_SET      : all codes in [ 0x0080 t0 0x008f ]
   MANUFACTURER_SET : all codes in [ 0x0090 t0 0x0097 ]
   RESERVED         : all codes in [ 0x0098 t0 0x009f ]
   EXTENDED         : all ISO-LATIN codes in [ 0x00a0 t0 0x00ff ]
*/

/*

 2. system key space.

*/

/* INPUT_SET */

#define KEY_ON_OFF_CODE           0x0100
#define KEY_VCR_CODE              0x0101

#define KEY_SAT_CODE              0x0108
#define KEY_CABLE_CODE            0x0109
#define KEY_TERSTRL_CODE          0x010a

/* CLOCK_SET */

#define KEY_DISPLAY_CODE          0x0200
#define KEY_SET_TIME_CODE         0x0201

/* SOUND_SET */

#define KEY_VOLUME_DOWN_CODE      0x0300
#define KEY_VOLUME_UP_CODE        0x0301
#define KEY_MUTE_CODE             0x0302

/* PICTURE_SET */

#define KEY_COLOR_DOWN_CODE       0x0400
#define KEY_COLOR_UP_CODE         0x0401
#define KEY_BRIGHTNESS_DOWN_CODE  0x0402
#define KEY_BRIGHTNESS_UP_CODE    0x0403
#define KEY_CONTRAST_DOWN_CODE    0x0404
#define KEY_CONTRAST_UP_CODE      0x0405

/* SATION_SET */

#define KEY_CHANNEL_DOWN_CODE     0x0500
#define KEY_CHANNEL_UP_CODE       0x0501
#define KEY_PREVIOUS_CODE         0x0502

#define KEY_RADIO_CODE            0x0503
#define KEY_TV_CODE               0x0504

/* SYSTEM_INFORMATION_SET */

#define KEY_GUIDE_CODE            0x0600
#define KEY_PILOT_CODE            0x0601
#define KEY_MENU_CODE             0x0602
#define KEY_PREFERENCES_CODE      0x0603
#define KEY_PARENTAL_CONTROL_CODE 0x0604

/* PAY_TV_SET */

#define KEY_BOX_OFFICE_CODE       0x0700
#define KEY_PURCHASES_CODE        0x0701
#define KEY_SERVICES_CODE         0x0702

/* INTERACTIVE_SET */

#define KEY_ON_LINE_CODE          0x0800
#define KEY_EXIT_CODE             0x0801
#define KEY_INTERACTIVE_SERVICES_CODE 0x0802

/* all other codes in system key space are reserved */

/* keyboard device number */
#define KB_ALL                  (-1)
#define KB_FAKE                 0
#define KB_FRONT_PANEL       	1

#define KB_REMOTE_CONTROL   	2
#define KB_REMOTE_CONTROL_1	3
#define KB_REMOTE_CONTROL_2 	4
#define KB_REMOTE_CONTROL_3 	5

#define KB_REMOTE_CONTROL_EXT   10
#define KB_REMOTE_CONTROL_EXT_1 11
#define KB_REMOTE_CONTROL_EXT_2 12
#define KB_REMOTE_CONTROL_EXT_3	13

#endif /* __T_KEYBOARD_H__ */

#define SYSTEM_CODE_OFFSET			(0x100)

extern bool O_ui_set_key_filter( int device, o_key_mask mask );
extern o_key_mask O_ui_get_key_filter( int device );

#endif /* __O_KEY_H__ */

#ifndef __O_FILE2_H__
#define __O_FILE2_H__

/* code used in O_file_sys_get_info */
#define O_FILE_SYSTEM_NAME                      1
#define O_PHYSICAL_DISK_NAME                    2
#define O_FILE_SYSTEM_TOTAL_STORAGE             3
#define O_FILE_SYSTEM_FREE_STORAGE              4
#define O_FILE_SYSTEM_MINIMAL_GARBAGE_AMOUNT    5
#define O_FILE_SYSTEM_MAXIMAL_GARBAGE_AMOUNT    6
#define O_FILE_ALLOCATION_MODE                  7
#define O_FILE_MINI_ALLOC_SIZE                  8
#define O_DISK_TYPE                             9
#define O_DISK_ACCESS_TYPE                      10
#define O_DISK_STORAGE_TYPE                     11
#define O_FILE_SYSTEM_TYPE                      12
#define O_FILE_SYSTEM_TOTAL_STORAGE_64          13 
#define O_FILE_SYSTEM_FREE_STORAGE_64           14

/* for O_FILE_ALLOCATION_MODE code: */
#define O_FILE_ALLOCATION_MODE_VARIABLE_LENGTH  0
#define O_FILE_ALLOCATION_MODE_FIXED_LENGTH     1

/* for O_DISK_TYPE code: */
#define O_DISK_TYPE_RAM                         0
#define O_DISK_TYPE_EEPROM                      1
#define O_DISK_TYPE_FLASH                       2
#define O_DISK_TYPE_MAGNETIC                    3
#define O_DISK_TYPE_ROM                         4
#define O_DISK_TYPE_CD_ROM                      5

/* for O_DISK_ACCESS_TYPE code: */
#define	O_DISK_ACCESS_TYPE_HEAP                 0
#define O_DISK_ACCESS_TYPE_SECTOR               1

/* for O_DISK_STORAGE_TYPE code: */
#define O_DISK_STORAGE_TYPE_VOLATILE            0
#define O_DISK_STORAGE_TYPE_BACKUP              1
#define O_DISK_STORAGE_TYPE_PERMANENT           2
#define O_DISK_STORAGE_TYPE_READ_ONLY           3

/* level of garbage collection: */
#define O_GC_MINIMAL 0
#define O_GC_MAXIMAL 1

typedef struct
{
	o_uid		owner_id, group_id;
	o_date		expiration_date, creation_date, last_modified;
	u_int64		file_length;
	o_mode		permissions;

} o_stat64;

extern int O_file_sys_recycle_garbage( const char* path, int level );
extern size_t O_file_sys_get_info ( const char* path, int code,
                                    size_t length, void *buffer );
extern size_t SU_file_sys_reclaim( const char* path, size_t min_size, 
	o_date max_date );

extern  struct_return u_int64 O_fh_get_length_64(o_file fildes);
extern  int O_file_get_stat_64(const char* path, o_stat64* buf);
extern  int O_fh_get_duration(o_file fildes);
extern  int O_fh_sync(o_file fildes);

extern  int O_fh_chop(o_file fildes, int chop_position, int seek_direction);
extern  int O_fh_chop_and_save(o_file fildes, int chop_position, int seek_direction, char * name);


extern size_t SU_file_sys_reclaim_fs( const char* path, size_t min_size, 
	o_date max_date );

#endif /* __O_FILE2_H__ */
#ifndef __O_MODSHARE_H__
#define __O_MODSHARE_H__


typedef unsigned long			o_carousel_handle;
typedef unsigned long			o_credential_handle;

typedef struct
{
	o_producer_id		producer;
	o_application_id	application;

} o_carousel_id;



extern o_carousel_handle		O_module_carousel_open( o_carousel_id* carousel );
extern void						O_module_carousel_close( o_carousel_handle carousel );

extern bool						O_module_request_buffer(o_module_load_info* request, 
														void* module_buffer, size_t size);

extern o_credential_handle		O_module_credential_register(const void* credential);
extern void						O_module_credential_unregister(o_credential_handle credential);
extern o_module_version			O_module_carousel_version(o_carousel_handle carousel);

extern void						O_module_dummy0();
extern void						O_module_dummy1();
extern void						O_module_dummy2();
extern void						O_module_dummy3();
extern void						O_module_dummy4();
extern void						O_module_dummy5();
extern void						O_module_dummy6();
extern void						O_module_dummy7();
extern void						O_module_dummy8();
extern void						O_module_dummy9();

#endif /*__O_MODSHARE_H__*/
#ifndef __O_SMARTCRD_H__
#define __O_SMARTCRD_H__


#ifndef __T_SMARTCRD_H__
#define __T_SMARTCRD_H__

/* Mask for communication parameter setting */
#define CONVECTION_MASK         0x001
#define PROTOCOL_MASK           0x002
#define FI_MASK                 0x004
#define DI_MASK                 0x008
#define PI1_MASK                0x010
#define PI2_MASK                0x020
#define II_MASK                 0x040
#define N_MASK                  0x080
#define TIMEOUT_MASK            0x100
#define RETRY_MASK              0x200

/* Protocol type */
#define T_EQUAL_0	0
#define T_EQUAL_1	1

/* Smartcrd message type */
typedef enum
{
    MSG_TYPE_SMART_CARD_RW_COMPLETED = 256,
    MSG_TYPE_SMART_CARD_SETPARAM_COMPLETED = 257,
    MSG_TYPE_SMART_CARD_POWERDOWN_COMPLETED = 258,
    MSG_TYPE_SMART_CARD_INSERTED = 259,
    MSG_TYPE_SMART_CARD_REMOVED = 260,
    MSG_TYPE_SMART_CARD_ERROR = 261,
    MSG_TYPE_SMART_CARD_RESET = 262,
    MSG_TYPE_SMART_CARD_MUTE = 263
} scd_msg;

/* Smart Card Mode */
#define SC_OPEN_EXCLUSIVE 0
#define SC_OPEN_SHARED 1

/* Macro */
#define INFO_SMART_CARD_ID	info.l[0]

typedef unsigned char o_sc;

typedef struct {
    unsigned char convention;
    unsigned char protocol; 
    unsigned char FI;  /* clock rate conversion rate */ 
    unsigned char DI;  /* bit rate adjustment factor */ 
    unsigned char PI1; /* programming voltage factor */ 
    unsigned char PI2; /* programming voltage factor */ 
    unsigned char II;  /* maximum programming current factor */ 
    unsigned char N;   /* extra guardtime */ 
    unsigned char *historical; 
    unsigned char historical_length; 
    unsigned char retry; 
    unsigned short timeout; 
} o_comm_params;	/* same structure as native comm_params */


#endif 	/* __T_SMARTCRD_H__ */


extern int O_sc_answer_to_reset(o_sc sc, char *atr_buffer);
extern int O_sc_close(o_sc sc);
extern int O_sc_detect_card_presence(int sc_id);
extern int O_sc_get_comm_parameters(o_sc sc, o_comm_params *par);
extern int O_sc_lock(o_sc sc);
extern int O_sc_open(int sc_id, int mode);
extern int O_sc_rw(o_sc sc, char *out, unsigned int out_length, char *in, 
	unsigned int *in_length, bool direction);
extern int O_sc_reset(o_sc sc);
extern int O_sc_set_comm_parameters(o_sc sc, unsigned short mask, o_comm_params *par);
extern int O_sc_unlock(o_sc sc);

extern void O_dummy_sc_0(void);
extern void O_dummy_sc_1(void);
extern void O_dummy_sc_2(void);
extern void O_dummy_sc_3(void);
extern void O_dummy_sc_4(void);
extern void O_dummy_sc_5(void);
extern void O_dummy_sc_6(void);
extern void O_dummy_sc_7(void);
extern void O_dummy_sc_8(void);
extern void O_dummy_sc_9(void);

#endif /* __O_SMARTCRD_H_ */


#ifndef _O_SESSION_MGR_H_
#define _O_SESSION_MGR_H_

#ifndef _T_SESSION_MGR_H_
#define _T_SESSION_MGR_H_

#define PPP_TYPE					0x0001
#define CABLE_MODEM_TYPE				0x0002

#define OSM_ONLINE_LINK_MAX_LEN   			64
#define OSM_LINK_DATA_MAX_LEN				32

#define MSG_TYPE_ONLINE_SESSION_OPEN 			200
#define MSG_TYPE_ONLINE_SESSION_CLOSED			201

#define ONLINE_ERR_GENERIC 				-1

#define ONLINE_ERR_SESSION_IN_PROGRESS			150
#define ONLINE_ERR_NO_SESSION_IN_PROGRESS		151
#define ONLINE_ERR_LINK_DATA_TOO_LONG          		152
#define ONLINE_ERR_LINK_NAME_TOO_LONG			153
#define ONLINE_ERR_LINK_NOT_FOUND			154 

#define ONLINE_COND info.l[1]

#define O_SECURITY_MODULE_NAME_MAX_LEN            32

#define O_SESSION_SUCCESS                      0
#define O_SESSION_ERROR_GENERIC                -1
#define O_SESSION_ERROR_INVALID_HANDLE         -2
#define O_SESSION_ERROR_INVALID_NUMBER         -3

#define MSG_TYPE_SESSION_OPENED			200
#define MSG_TYPE_SESSION_CLOSED        		201

#define O_SESSION_CONDITION                     info.l[0]
#define O_SESSION_HANDLE                        info.l[1]

#define O_SECURITY_MODULE_NAME_MAX_LEN            32

typedef o_handle o_session_handle;
#endif /* _T_SESSION_MGR_H_ */


extern int	O_online_open_session(char* online_link, 
			zero char *link_data, int timeout);
extern int	O_online_close_session(void);


extern void O_online_dummy_0( void );
extern void O_online_dummy_1( void );
extern void O_online_dummy_2( void );
extern void O_online_dummy_3( void );
extern void O_online_dummy_4( void );
extern void O_online_dummy_5( void );
extern void O_online_dummy_6( void );
extern void O_online_dummy_7( void );


#endif _O_SESSION_MGR_H_
#ifndef __O_STATIONEXT_H__
#define __O_STATIONEXT_H__



extern int O_station_get_current_name(o_program_handle program_handle, char *connection_string, unsigned char *length);
extern int O_station_query(o_station_request request, void* data);

/* 02/27/2001 - LC set focus API */
extern long O_station_set_msg_focus (o_pipeline_handle pipe_h, unsigned long msg_group);
extern unsigned long O_station_get_msg_focus (o_pipeline_handle pipe_h);

extern void O_dummy_osc_0(void);
extern void O_dummy_osc_1(void);
extern void O_dummy_osc_2(void);
extern void O_dummy_osc_3(void);
extern void O_dummy_osc_4(void);
extern void O_dummy_osc_5(void);
extern void O_dummy_osc_6(void);
extern void O_dummy_osc_7(void);

#endif /* __O_STATIONEXT_H__ */

/* -------------------------------------------------------------------------- */

#ifndef __O_PROGEXT_H__
#define __O_PROGEXT_H__



#define O_PROGRAM_NORMAL_SPEED		100
#define O_PROGRAM_UNKNOWN_POSITION	-1

extern int O_program_set_speed(o_program_handle program_handle, o_speed speed);
extern o_speed O_program_get_speed(o_program_handle program_handle);

extern int O_program_set_position(o_program_handle program_handle, ssize_t offset, int origin);
extern ssize_t O_program_get_position(o_program_handle program_handle);

extern ssize_t O_program_get_connection_info(o_program_handle program_handle, char *buffer, size_t length);

extern ssize_t O_program_get_track_count( o_program_handle program_handle, o_bitmask_t mask);
extern int O_program_get_track_info( o_program_handle program_handle, o_bitmask_t *pmask, o_track_info_t *tracks, size_t length);


#endif /* __O_PROGEXT_H__ */

#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __IO_TB_H__ */

#ifndef __MAIN_TB_H__
#define __MAIN_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_malloc, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_free, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_realloc, ARG_LIST  ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_calloc, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_heap_biggest, ARG_LIST    )
OPENTV_F(RET_1, O_heap_available, ARG_LIST    )
OPENTV_F(RET_1, O_memchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_memcmp, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_memmove, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_memset, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_find, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_find_any, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_attach, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rm_detach, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_relocate, ARG_LIST  ARG_ZERO_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_section_find, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_exit, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_abort, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_link_code_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dl_unlink_code_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dl_find_function, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_get_ds, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_module_start_function, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_module_end_function, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_module_find_function, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_set_ds, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_strcat, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strncat, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strcpy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strncpy, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strstr, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strrchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strlen, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_strcmp, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strncmp, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strlwr, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_strup, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_strcspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strpbrk, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strdup, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_sys_info_query, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_system_time_get, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_system_time_zone_get, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_time_to_local_tm, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_time_to_gmt_tm, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_from_local_tm, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_tm_to_string, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_time_diff, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_plus_time_in, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_in_negate, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_time_in_add, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_in_to_ms, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_time_in_from_ms, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_get_date, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_error_soon, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_error_past, ARG_LIST    )
OPENTV_F(RET_1, O_crc_compute, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_data_is_compressed, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_data_compress_method, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_max_data_decompress_method_supported, ARG_LIST    )
OPENTV_F(RET_1, O_data_compress_size, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_data_decompress_requirement, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_data_decompress, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_sprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_1, O_dsprintf, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_0, O_debug, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_1, O_vsprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_setlocale, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_getlocale, ARG_LIST    )
OPENTV_F(RET_1, O_sys_control_set, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_sys_control_get, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_sys_control_get_id, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_sys_control_get_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sys_control_request_focus, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_sys_control_release_focus, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_process_message, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_get_suspended_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_am_i_pop_up, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_application_enter_critical_section, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_application_exit_critical_section, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_pop_up, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_application_run, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_application_pop_me_up_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_run_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_pop_up_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(SU_RET_0, SU_application_request_shutdown, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_application_cancel_shutdown, ARG_LIST    )
OPENTV_F(RET_0, O_app_restart, ARG_LIST    )
OPENTV_F(RET_1, O_pipe_realize, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_pipe_unrealize, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_pipe_get_status_by_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_pipe_make_master, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_pipe_get_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_pipe_get_default, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_pipe_get_handle_by_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_pipe_set_name_space, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_pipe_get_name_space, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_pl_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_9, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_9, ARG_LIST    )
OPENTV_F(RET_1, O_time_daylight_change, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_popup_return, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_ctl_post_message, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_dummy_am2_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_9, ARG_LIST    )
OPENTV_F(RET_0, O_trace, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(SU_RET_0, SU_printf, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(SU_RET_1, SU_debug_set_level, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_debug_get_level, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_9, ARG_LIST    )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 0, f##_token)

#define main_tb_number 0

OPENTV_F(RET_1, O_malloc, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_free, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_realloc, ARG_LIST  ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_calloc, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_heap_biggest, ARG_LIST    )
OPENTV_F(RET_1, O_heap_available, ARG_LIST    )
OPENTV_F(RET_1, O_memchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_memcmp, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_memmove, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_memset, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_find, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_find_any, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_attach, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rm_detach, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_relocate, ARG_LIST  ARG_ZERO_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_section_find, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_exit, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_abort, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_link_code_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dl_unlink_code_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_dl_find_function, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_get_ds, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_module_start_function, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_module_end_function, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_module_find_function, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dl_set_ds, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_strcat, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strncat, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strcpy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strncpy, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strstr, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strrchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strlen, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_strcmp, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strncmp, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_strlwr, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_strup, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_strcspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strpbrk, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_strdup, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_sys_info_query, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_system_time_get, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_system_time_zone_get, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_time_to_local_tm, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_time_to_gmt_tm, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_from_local_tm, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_tm_to_string, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_time_diff, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_plus_time_in, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_in_negate, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_time_in_add, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_time_in_to_ms, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_time_in_from_ms, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_get_date, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_error_soon, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_error_past, ARG_LIST    )
OPENTV_F(RET_1, O_crc_compute, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_data_is_compressed, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_data_compress_method, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_max_data_decompress_method_supported, ARG_LIST    )
OPENTV_F(RET_1, O_data_compress_size, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_data_decompress_requirement, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_data_decompress, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_sprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_1, O_dsprintf, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_0, O_debug, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_1, O_vsprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_setlocale, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_getlocale, ARG_LIST    )
OPENTV_F(RET_1, O_sys_control_set, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_sys_control_get, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_sys_control_get_id, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_sys_control_get_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_sys_control_request_focus, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_sys_control_release_focus, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_process_message, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_get_suspended_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_am_i_pop_up, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_application_enter_critical_section, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_application_exit_critical_section, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_pop_up, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_application_run, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_application_pop_me_up_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_run_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_pop_up_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(SU_RET_0, SU_application_request_shutdown, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_application_cancel_shutdown, ARG_LIST    )
OPENTV_F(RET_0, O_app_restart, ARG_LIST    )
OPENTV_F(RET_1, O_pipe_realize, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_pipe_unrealize, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_pipe_get_status_by_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_pipe_make_master, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_pipe_get_name, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_pipe_get_default, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_pipe_get_handle_by_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_pipe_set_name_space, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_pipe_get_name_space, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_pl_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_pl_9, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_rec_9, ARG_LIST    )
OPENTV_F(RET_1, O_time_daylight_change, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_popup_return, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_ctl_post_message, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_dummy_am2_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_am2_9, ARG_LIST    )
OPENTV_F(RET_0, O_trace, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(SU_RET_0, SU_printf, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(SU_RET_1, SU_debug_set_level, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_debug_get_level, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_8, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_printf2_9, ARG_LIST    )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_MALLOC_H__
#define __O_MALLOC_H__


extern void		*O_malloc( size_t size);
extern void		O_free( zero void *ptr);

extern void		*O_realloc( zero void *ptr, size_t size);
extern void		*O_calloc( size_t nitems, size_t size );

extern size_t O_heap_biggest(void);
extern size_t O_heap_available(void);

#endif /* __O_MALLOC_H__ */
#ifndef __O_MEMORY_H__
#define __O_MEMORY_H__


extern void * O_memchr(const void * str_a, int ch, size_t count);
extern int    O_memcmp(const void * str_a, const void * str_b, size_t count);
extern void * O_memmove(void * str_dest, const void * str_src, size_t count);
extern void * O_memset(void * str_a, int ch, size_t count);

/* say O_memcpy same as O_memmove : gcc might directly generate O_memcpy calls,
so this pragma is important */
/* Can't declare this guy as extern because then it will get a new
   primitive number.  Use LIB instead. */
LIB void * O_memcpy(void * str_dest, const void * str_src, size_t count);
#pragma system (O_memcpy, 0, O_memmove_token)

#endif /* __O_MEMORY_H__ */



#ifndef _O_RES_H_
#define _O_RES_H_
 
typedef void * o_resource_chunk; 

/* 
// In general, it is best to manipulate 32 bits values with Ocode,
// so make ID 32 bits. But, caution, resource IDs are actually 16 bits,
// so do not expect to have any result if you are searching 
// for resource 1,000,000 !!!
*/
typedef int ID;			 

extern void * 			O_rm_find( int type_id, int resource_id);
extern void * 			O_rm_find_any(int *type_id, int resource_id);

extern o_resource_chunk O_rm_attach(o_resource_chunk);
extern o_resource_chunk O_rm_detach(o_resource_chunk );

#endif /* _O_RES_H_ */
#ifndef __O_SECTION_H__
#define __O_SECTION_H__


extern int O_relocate(zero void * destination, const void * module);

#define INFO_SECTION_ID		MAKEID('I','N','F','O')
#define CODE_SECTION_ID		MAKEID('C','O','D','E')
#define DATA_SECTION_ID		MAKEID('D','A','T','A')
#define RELO_SECTION_ID		MAKEID('R','E','L','O')
#define SWAP_SECTION_ID		MAKEID('S','W','A','P')
#define LAST_SECTION_ID		MAKEID('L','A','S','T')
#define RSRC_SECTION_ID		MAKEID('R','S','R','C')

 
 

typedef unsigned int o_section_id;

typedef struct o_section_header {
	o_section_id	id;					/* id of the section */
	size_t		size;				/* size of the section including section header */
} o_section_header;

static inline void * O_section_content(const o_section_header * sec)
{
	return (void *)(sec+1);
}
 
static inline size_t O_section_content_size(const o_section_header * sec)
{
	return sec->size - sizeof(*sec);
}

extern o_section_header * O_section_find(const o_section_header * sections, o_section_id id);


#endif /* __O_SECTION_H__ */
 
#ifndef __O_RUN_H__
#define __O_RUN_H__

#define  GCCO_SAFE_DS __attribute__ ((export(-1)))

extern void		O_exit(void) GCC_NO_RETURN;
extern void		O_abort(void) GCC_NO_RETURN;

extern int		O_dl_link_code_module(void * module);
extern int		O_dl_unlink_code_module(void * module);
extern void *	O_dl_find_function(int function_number);
extern void *	O_dl_get_ds(int module_id);
extern void * 	O_dl_module_start_function(int module_id);
extern void * 	O_dl_module_end_function(int module_id);
extern void * 	O_dl_module_find_function(int module_id, int function_number);

extern void *	O_dl_set_ds(int module_id);
#endif /* __O_RUN_H__ */
#ifndef __O_STRING_H__
#define __O_STRING_H__


/* ANSI Interface */
extern char			*O_strcat(char *str_a, const char *str_b);
extern char			*O_strncat(char *str_a, const char *str_b, size_t len);
extern char			*O_strcpy(char *str_a, const char *str_b);
extern char			*O_strncpy(char *str_a, const char *str_b, size_t len);
extern char			*O_strstr(const char *str_a, const char *match);
extern char 		*O_strchr(const char *str_a, int match_ch);
extern char			*O_strrchr(const char *str_a, int match_ch);
extern size_t		O_strlen(const char *str_a);
extern int			O_strcmp(const char *str_a, const char *str_b);
extern int			O_strncmp(const char *str_a, const char *str_b, size_t len);

/* Extended Interface */
extern char			*O_strlwr(char *str_a);
extern char 		*O_strup(char *str_a);

extern size_t O_strcspn(const char * str_a, const char * str_b);
extern char * O_strpbrk(const char * str_a, const char * str_b);
extern size_t O_strspn(const char * str_a, const char * str_b);

extern char * O_strdup(const char * str_a); 

#endif /*!__O_STRING_H__*/
#ifndef __O_SYSQRY_H__ 
#define __O_SYSQRY_H__

#ifndef __T_SYSQRY_H__ 
#define __T_SYSQRY_H__

#ifndef	__T_EPG_H__
#define __T_EPG_H__

#ifndef	__T_MSG_H__
#define	__T_MSG_H__

/* ---------------------------------------------------------------------------
// 						Message Class enumeration
// -------------------------------------------------------------------------*/

typedef enum
{
	MSG_CLASS_NULL        = 0,			/* empty message (dummy) */
	MSG_CLASS_SOCKET      = 1,			/* Communication system */
	MSG_CLASS_UIMS        = 2,			/* User Interface System */
	MSG_CLASS_REDISPLAY   = 4,			/* Graphic Display System */
	MSG_CLASS_SYSTEM      = 8,			/* System messages, e.g., timer, pop up applications */
	MSG_CLASS_CALLBACK    = 16,			/* Gadget Callback */

	MSG_CLASS_SI          = 32,			/* Service Information */
	MSG_CLASS_VIDEO_AUDIO = 64,			/* Video/Audio Service */

 	MSG_CLASS_CONTROL     = 128,		/* Control class  */
 	MSG_CLASS_USER        = 256,		/* User Defined */

 	MSG_CLASS_PROGRAM     = 512,		/* Program Connection */
	MSG_CLASS_MODULE      = 1024,		/* Module download Service */
	MSG_CLASS_CA	      = 2048,		/* Conditional Access */

	MSG_CLASS_TLTXT       = 4096,
	MSG_CLASS_RESERVED_1  = 8192,		
	MSG_CLASS_RESERVED_0  = 16384,

	MSG_CLASS_EXTERNAL    = 32768		/* Implementation defined class */
}  o_message_class;

#define MSG_CLASS_COMM  MSG_CLASS_PROGRAM
#define MSG_CLASS_HTTP	MSG_CLASS_PROGRAM
#define MSG_CLASS_TIMER MSG_CLASS_SYSTEM

#define MSG_CLASS_SMART_CARD	MSG_CLASS_RESERVED_1

#define MSG_CLASS_CI 			MSG_CLASS_RESERVED_1
/* range of message types reserved for CI messages */
#define CI_BASE_EVENT   0x200
#define CI_LAST_EVENT   0x2FF


typedef struct
{
	unsigned short		msg_class; /* Better name would be 'class' but C++ does not like it */
	unsigned short		type;
	union
	{
		char	c[8];
		short	s[4];
		long	l[2];
		void *	vfp[2];
	} info;

} o_message; 



#endif	/* __T_MSG_H__ */


#define		 MAX_DVB_NAME		32

#define      MSG_CLASS_DVB		MSG_CLASS_SI


typedef	  	 o_handle			o_dvb_handle;
typedef		 unsigned short		o_dvb_object_id;
typedef		 unsigned int		o_dvb_tag;

#define		 INFO_DVB_HANDLE	info.l[1]
#define		 INFO_TAG			info.l[0]

/* DVB service types */

#define DVB_ALL_SVC         0   /* illegal in DVB used as a wild card */
#define DVB_DTV_SVC         1   /* MPEG-2 SD digital television */
#define DVB_DRD_SVC         2   /* digital radio */
#define DVB_TLTXT_SVC       3   /* teletext service */
#define DVB_NVOD_REF_SVC    4   /* NVOD reference service */
#define DVB_NVOD_SHT_SVC    5   /* NVOD time shifted service */
#define DVB_MOSAIC_SVC      6   /* Mosaic service */
#define DVB_PAL_COD_SVC     7   /* PAL coded analog signal */
#define DVB_SECAM_COD_SVC   8   /* SECAM coded analog signal */
#define DVB_DD2_MAC_COD_SVC 9	/* D/D2 MAC */
#define DVB_FMRD_COD_SVC    10  /* FM analog Radio */
#define DVB_NTSC_COD_SVC    11  /* NTSC coded analog signal */
#define	DVB_DATA_SVC        12  /* Data broadcast service */

#define DVB_MHP_SVC			 16
#define DVB_MPEG2_HD_SVC	 17	/* MPEG-2 HD digital television service */
#define DVB_MPEG2_HD_TS_SVC	 18	/* MPEG-2 HD time shifted service */
#define DVB_MPEG2_HD_REF_SVC 19	/* MPEG-2 HD reference service */
#define DVB_AAC_SVC			 20	/* AAC audio service */
#define DVB_AAC_V2_SVC		 21	/* AAC audio service */
#define DVB_AVC_SD_SVC	     22	/* AVC SD digital television service */
#define DVB_AVC_SD_TS_SVC	 23	/* AVC SD time shifted service */
#define DVB_AVC_SD_REF_SVC   24	/* AVC SD reference service */
#define DVB_AVC_HD_SVC	     25	/* AVC HD digital television service */
#define DVB_AVC_HD_TS_SVC	 26	/* AVC HD time shifted service */
#define DVB_AVC_HD_REF_SVC   27	/* AVC HD reference service */

typedef enum {
    O_DVB_ILLEGAL = -1,
    
    O_DVB_NETWORK = 4,
    O_DVB_TRANSPORT_STREAM = 5,

    O_DVB_BOUQUET=6,

    O_DVB_SERVICE=7,

    O_DVB_EVENT=9,

    O_DVB_BOUQUET_TRANSPORT_STREAM=10,    
    O_DVB_SDT=11,    
    
    O_DVB_SERVICE_LIST = 12
} o_dvb_handle_type;

typedef enum
{
    O_DVB_BAD_HANDLE_TYPE = -5,
    O_DVB_OBJECT_NON_AVAILABLE = -4,    
    O_DVB_OUT_OF_HANDLE = -3,    
    O_DVB_OUT_OF_MEMORY = -2,
    O_DVB_OBJECT_BAD_HANDLE = -1,
 
    O_DVB_OBJECT_FIND_RETRY_NOW = 0,
    O_DVB_OBJECT_TRANSITION = 2,
    O_DVB_OBJECT_NEW_VERSION = 3,
    O_DVB_OBJECT_AVAILABLE = 4,

    /* for service list only */
    O_DVB_OBJECT_NOT_FOUND,
    O_DVB_OBJECT_NOT_ACCESSIBLE,
    O_DVB_OBJECT_OUT_OF_BOUNDS,
    O_DVB_HANDLE_ADDED,
    O_DVB_HANDLE_REMOVED,

    O_DVB_ACTUAL_NIT_CHANGED = 100,
    O_DVB_ACTUAL_SDT_CHANGED = 101
} o_dvb_handle_state;

/*
 * This two masks  apply to the service_flags field of o_dvb_service_info.
 */
#define SCHEDULE_EVENTS 0X20
#define PRESENT_EVENTS 0X10

/*
 * These  masks  apply to the service_flags field of o_dvb_service_info
 * typedef and  the event_flags field of event_timing typedef
 */
#define RUNNING_SVC		8
#define PAUSE_SVC		6
#define EVENT_SOON_SVC	4
#define UNAVAILABLE_SVC	2
#define SCRAMBLED_SVC	1

typedef struct
{
    o_dvb_object_id		original_network_id, transport_stream_id,
                        service_id;
    unsigned char		service_type;
    unsigned char		service_flags;
    char				service_name[ MAX_DVB_NAME + 1 ];
    char				provider_name[ MAX_DVB_NAME + 1 ];
} o_dvb_service_info;

#define EVENT_RUNNING_STATUS(event_flags) ((event_flags) >> 1) & 7
#define EVENT_FREE_CA_MODE(event_flags)   ((event_flags)&1)

typedef struct _event_timing {
    o_time         event_start_time;
    o_time_in      event_duration;
    unsigned char  event_flags;
} o_event_timing;

typedef struct _o_dvb_event_info
{
    o_dvb_object_id     original_network_id, transport_stream_id,
                        service_id, event_id;
    o_event_timing      timing;
} o_dvb_event_info;

typedef	struct
{
	o_dvb_handle_type   object_type;
	o_dvb_object_id     object_id;
	char                object_name[ MAX_DVB_NAME + 1 ];
} o_dvb_object_info;

/*
 * For transport stream list library
 */

typedef struct _o_dvb_satellite_desc
{
    unsigned int     frequency;
    unsigned int     symbol_rate;    
    unsigned short   orbital_position;

    /*
     * From MSB to LSB:
     * unused: 4 bits for DVB S, else these 4 selector bits are used as follows:
     *  scrambling_sequence_selector: 1 bit indicating index = 0,
     *  multiple_input_stream_flag: 1 bit,
     *  backward_compatibility_indicator: 1 bit,
     *  unused: 1 bit.
     * west_east_flag: 1 bits
     * polarization: 2 bits
     * modulation: 5 bits [4..0] which map to bits [9..5] in the w_e_pol_mod_fec 16 bit field 
     *   These 5 bits are mapped as follows:
     *   - bit 4,3  = rolloff (0=.35, 1=.25, 2=.2, 3 = reserved)
     *   - bit 2    = 0 selects DVB S, 1 selects DVB S2
     *   - bit 1,0 = Modulation (0 = auto, 1 =qpsk, 2=8psk, 3=16qam).
     *  DVB S2 modulation:  1 bit flag to indicate DVB S2 (0 = DVB S)
     *  roll-off:  2 bits (for DVB S2 only)
     * fec inner: 4 bits 
     */
    unsigned short   w_e_pol_mod_fec; 
} o_dvb_satellite_desc;

typedef struct _o_dvb_cable_desc
{
	unsigned int	frequency;
	unsigned int	symbol_rate;
    unsigned char	modulation;

    /*
     * From MSB to LSB
     * fec inner: 4 bits
     * fec outer: 4 bits
     */
	unsigned char	fec;
} o_dvb_cable_desc;

typedef struct _o_dvb_terrestrial_desc
{
	unsigned int	frequency;
    /*
     * From MSB to LSB
     * unused : 13 bits
     * bandwidth: 3 bits
     */
    unsigned short	bandwidth;
    /*
     * From MSB to LSB
     * constellation:         2 bits
     * hierarchy information: 3 bits
     * code_rate-HP_stream:   3 bits
     * code_rate-LP_stream:   3 bits
     * guard interval:        2 bits
     * transmission_mode:     2 bits
     * other_frequency_flag:  1 bit
     */
    unsigned short	fcodes;
} o_dvb_terrestrial_desc;

typedef struct _o_atsc_tuner_desc
{
	unsigned int	frequency;
	unsigned char	mode;
} o_atsc_tuner_desc;

typedef struct _o_iptv_desc
{
   unsigned short   svcid_port;
   unsigned short   tsid_ipaddr;
   unsigned short   onid_ipaddr;
} o_iptv_desc;

/*
	Values for the 'type' field below.
*/

#define SATELLITE_DEMOD   		0x100
#define DVB_S2_SATELLITE_DEMOD 	0x110
#define CABLE_DEMOD       		0x200
#define TERRESTRIAL_DEMOD 		0x300

typedef struct _o_tuner_delivery
{
   unsigned int type;
   unsigned int demodulator_flags;
   
   union
   {
      o_dvb_cable_desc		  cable;
      o_dvb_satellite_desc	  satellite;
		o_dvb_terrestrial_desc terrestrial;
      o_atsc_tuner_desc      atsc;
	o_iptv_desc             	iptv;
   }  delivery;
}  o_tuner_delivery;

/* For backward compatibility */
#define o_dvb_delivery o_tuner_delivery 

typedef struct _ts_desc_t {
    unsigned short onid, tsid;
    unsigned int   flags;
    o_tuner_delivery delivery;
} o_ts_desc_t;

typedef  struct _o_dvb_object_id_t {
    o_dvb_handle_type type;  
    unsigned short ids[4];  /*
                      * For Network ids[0] is network id (nid).
                      * For Bouquet ids[0] is bouquet id (bid).
                      * For TS, BTS, SDT ids[0,1] is onid,tsid.
                      * For service ids[0,1,2] is onid, tsid, svid.
                      * For event ids[0,1,2,3] is onid, tsid, svid, evid.
                      */
} o_dvb_object_id_t ;


/*
 * For transport stream list library
 */



typedef struct {
	unsigned short	onid;
	unsigned short	tsid;
	o_tuner_delivery	delivery;
} o_dvb_delivery_info;



#endif
	




/***********************************/
/* DRIVER NAMES AND REQUEST VALUES */
/***********************************/
#define MAX_DRIVER_NAME_LENGTH	32

#define PANEL_DISPLAY_DRIVER	"panel_display"
#define PANEL_LEDS_DRIVER	"panel_leds"
#define VIDEO_ENCODER_DRIVER	"video_encoder"
#define RF_MODULATOR_DRIVER	"rf_modulator"
#define AUDIO_ENCODER_DRIVER	"audio_encoder"
#define SERIAL_DRIVER		"serial"
#define DEMODULATOR_DRIVER	"demodulator"
#define SMART_CARD_DRIVER	"smart_card"
#define AV_DRIVER		"av"
#define REMOTE_INPUT_DRIVER     "remote_input"
#define SPIN_LED_DRIVER "spin_leds"
#define HD_OUT_DRIVER	"hd_out"
#define AUDIO_DELAY_DRIVER	"audio_delay"

#define PANEL_DISPLAY_SYS_INFO	PANEL_DISPLAY_DRIVER
#define PANEL_LEDS_SYS_INFO	PANEL_LEDS_DRIVER
#define VIDEO_ENCODER_SYS_INFO	VIDEO_ENCODER_DRIVER
#define RF_MODULATOR_SYS_INFO	RF_MODULATOR_DRIVER
#define AUDIO_ENCODER_SYS_INFO	AUDIO_ENCODER_DRIVER
#define SERIAL_SYS_INFO		SERIAL_DRIVER
#define DEMODULATOR_SYS_INFO	DEMODULATOR_DRIVER
#define SMART_CARD_SYS_INFO	SMART_CARD_DRIVER
#define AV_SYS_INFO		AV_DRIVER
#define SPIN_LED_SYS_INFO SPIN_LED_DRIVER
#define HD_OUT_SYS_INFO	HD_OUT_DRIVER
#define AUDIO_DELAY_SYS_INFO AUDIO_DELAY_DRIVER

#define FONT_SYS_INFO		"font"
#define BOX_SYS_INFO		"box"
#define OSD_SYS_INFO		"osd"

#define VIDEO_SYS_INFO		"video"
#define IMAGE_SYS_INFO		"image"
#define AUDIO_SYS_INFO		"audio"
#define JPEG_SYS_INFO		"jpeg"

#define G729_STREAMING_INFO	"g729 streaming"

#define NO_REQUEST			0x00
#define MODE_DATA			0x01
#define STATE_DATA			0x02
#define STRING_DATA			0x03
#define ATTRIBUTES_DATA		0x04
#define FORMAT_DATA			0x05
#define ASPECT_DATA			0x06
#define VOLUME_DATA			0x07
#define OUTPUT_DATA			0x08
#define CONNECT_DATA		0x09
#define TYPE_DATA			0x0A
#define LNB_DATA			0x0B
#define SCAN_MODE_DATA		0x0C
#define SCAN_REQUEST_DATA	0x0D
#define UNLOCK_REQUEST		0x0E
#define ABORT_REQUEST		0x0F
#define DEVICE_DATA         0x10
#define CEC_REQUEST_DATA	0x11
#define RESOLUTION_DATA		0x12

#define APPLICATION_FOCUS       0x3E
#define APPLICATION_EXIT        0x3F


/****************************************************/
/* FRONT PANEL CHARACTER DISPLAY DRIVER DEFINITIONS */
/****************************************************/
typedef struct { 
        unsigned char   type;
        unsigned char   blink_capability;
        unsigned char   intensity_levels; 
        unsigned char   columns;
        unsigned char   rows; 
} o_panel_display_sys_desc;

#define DISPLAY_NONE            0
#define DISPLAY_NUM             1
#define DISPLAY_7HEX            2
#define DISPLAY_7ALPHA          3
#define DISPLAY_FULL            4

#define BLINKING_NONE           0 
#define BLINKING_PANEL          1 
#define BLINKING_ROW            2
#define BLINKING_CHAR           3

typedef struct {
        unsigned char   mode;
} o_panel_display_mode;

#define DISPLAY_SYSTEM          0
#define DISPLAY_APPLICATION     1 

typedef struct { 
        unsigned char   *string; 
        unsigned char   *attributes; 
        unsigned char   column; 
        unsigned char   row; 
} o_panel_display_string;

#define CHAR_DISPLAY            0x01
#define CHAR_BLINK              0x02
#define DP_TOP_LEFT             0x10
#define DP_TOP_RIGHT            0x20
#define DP_BOTTOM_LEFT          0x40
#define DP_BOTTOM_RIGHT         0x80

typedef struct { 
        unsigned long   blinking_period;
        unsigned char   intensity;
        unsigned char   blinking_ratio;
} o_panel_display_attributes;  

#define MAX_INTENSITY           255 
#define MAX_BLINK_RATIO         255 


/**************************************/
/* FRONT PANEL LEDS DRIVER DEFINTIONS */
/**************************************/
#define POWER_LED               0
#define MESSAGE_LED             1
#define ON_LINE_LED             2
#define ON_LINE_MESSAGE_LED     3 
#define PLAY_LED                4
#define RECORD_LED              5 

typedef struct { 
        unsigned long   leds_mask;
        unsigned long   blink_mask;
        unsigned char   intensity_levels;
} o_panel_leds_sys_desc; 

#define POWER_LED_MASK                  (1<<POWER_LED) 
#define MESSAGE_LED_MASK                (1<<MESSAGE_LED) 
#define ON_LINE_LED_MASK                (1<<ON_LINE_LED) 
#define ON_LINE_MESSAGE_LED_MASK        (1<<ON_LINE_MESSAGE_LED)
#define PLAY_LED_MASK                   (1<<PLAY_LED)
#define RECORD_LED_MASK                 (1<<RECORD_LED)

typedef struct { 
        unsigned char   led;
        unsigned char   state;
} o_panel_leds_state;

#define LED_OFF                 0 
#define LED_ON                  1 
#define LED_BLINK               2

typedef struct { 
        unsigned long   blinking_period;
        unsigned char   intensity;
        unsigned char   blinking_ratio;
} o_panel_leds_attributes;  


/*********************************/
/* AV CONTROL DRIVER DEFINITIONS */
/*********************************/
typedef struct {
	long		memory_support;
	long		time_code_sync_support;
} o_av_sys_desc;

typedef struct { 
        unsigned char   aspect_ratio;
        unsigned char   aspect_mode;
} o_av_attributes; 

#define ASPECT_4_3              0
#define ASPECT_16_9             1

#define USE_PAN_SCAN            0
#define USE_LETTERBOX           1
#define IGNORE_ASPECT           2

typedef struct {
        unsigned char   memory_mode;
} o_av_mode;

#define DECODE_MEM_OPTIMIZE	0
#define DECODE_MEM_NORMAL	1
#define DECODE_MEM_MAXIMUM	2

#define ASPECT_4_3_ON_16_9_LETTERBOX	2
#define ASPECT_4_3_ON_16_9_PAN_SCAN	3
#define ASPECT_16_9_ON_4_3_LETTERBOX	4
#define ASPECT_16_9_ON_4_3_PAN_SCAN	5
#define ASPECT_4_3_USER			6
#define ASPECT_16_9_USER		7

#define O_CHANGE_OF_VIDEO_FORMAT	1

typedef enum
{
	VIDEO_FORMAT_576I,
	VIDEO_FORMAT_576P,
	VIDEO_FORMAT_720P,
	VIDEO_FORMAT_1080I
} av_video_format_t;

typedef struct
{
	av_video_format_t format;
} o_av_resolution_data;

/************************************/
/* VIDEO ENCODER DRIVER DEFINITIONS */
/************************************/
typedef struct { 
        unsigned char   aspects_mask; 
        unsigned char   formats_mask; 
        unsigned char   signals_mask; 
        unsigned char   color_levels; 
        unsigned char   brightness_levels; 
        unsigned char   contrast_levels; 
} o_video_encoder_sys_desc; 

#define ASPECT_4_3_MASK         (1<<ASPECT_4_3) 
#define ASPECT_16_9_MASK        (1<<ASPECT_16_9) 

#define FORMAT_PAL_MASK         (1<<FORMAT_PAL)
#define FORMAT_SECAM_MASK       (1<<FORMAT_SECAM)
#define FORMAT_NTSC_MASK        (1<<FORMAT_NTSC)

#define VIDEO_SIGNAL_CVBS	1
#define VIDEO_SIGNAL_YC		2
#define VIDEO_SIGNAL_RGB	4

typedef struct {
        unsigned char   format;
} o_video_encoder_format;  

#define FORMAT_PAL              0
#define FORMAT_SECAM            1
#define FORMAT_NTSC             2

typedef struct {
        unsigned char   aspect;
} o_video_encoder_aspect; 

typedef struct {
        unsigned char   type;
        unsigned char   color;
        unsigned char   brightness;
        unsigned char   contrast;
} o_video_encoder_attributes;  

#define MAX_COLOR               255
#define MAX_BRIGHTNESS          255 
#define MAX_CONTRAST            255 


/***********************************/
/* RF MODULATOR DRIVER DEFINITIONS */
/***********************************/
typedef struct { 
        unsigned long   standards_mask; 
        unsigned char   channel_min; 
        unsigned char   channel_max; 
} o_rf_modulator_sys_desc; 

#define MODULATION_BG_MASK      (1<<MODULATION_BG) 
#define MODULATION_DK_MASK      (1<<MODULATION_DK) 
#define MODULATION_H_MASK       (1<<MODULATION_H) 
#define MODULATION_I_MASK       (1<<MODULATION_I) 
#define MODULATION_K_MASK       (1<<MODULATION_K) 
#define MODULATION_L_MASK       (1<<MODULATION_L) 
#define MODULATION_M_MASK       (1<<MODULATION_M) 
#define MODULATION_N_MASK       (1<<MODULATION_N) 

typedef struct {
        unsigned char   channel;
        unsigned char   standard;
} o_rf_modulator_attributes;  

#define MODULATION_BG           0
#define MODULATION_DK           1
#define MODULATION_H            2
#define MODULATION_I            3
#define MODULATION_K            4
#define MODULATION_L            5
#define MODULATION_M            6
#define MODULATION_N            7


/************************************/
/* AUDIO ENCODER DRIVER DEFINITIONS */
/************************************/
typedef struct { 
        unsigned char   modes_mask;
        unsigned char   volume_levels;
        unsigned char   balance_levels;
        unsigned char   equalizer_levels;
        unsigned char   nr_capability;
} o_audio_encoder_sys_desc; 

#define MONO_SOUND_MASK         (1<<MONO_SOUND)
#define STEREO_SOUND_MASK       (1<<STEREO_SOUND)
#define SURROUND_SOUND_MASK     (1<<SURROUND_SOUND)

#define NO_NOISE_REDUCTION      0 
#define NOISE_REDUCTION         1 

typedef struct { 
        unsigned char   mode;
} o_audio_encoder_mode; 

#define MONO_SOUND              0 
#define STEREO_SOUND            1 
#define SURROUND_SOUND          2 

typedef struct { 
        unsigned char   volume;
} o_audio_encoder_volume; 

#define MAX_VOLUME              255 

typedef struct { 
        unsigned char   nr_mode;
        signed char     balance;
        signed char     bass;
        signed char     mid;
        signed char     treble;
} o_audio_encoder_attributes;

#define MAX_BALANCE             127
#define MAX_EQUALIZATION        127 


/************************************************/
/* SERIAL PORT CONFIGURATION DRIVER DEFINITIONS */
/************************************************/
typedef struct { 
        unsigned char   ports;
} o_serial_sys_desc; 

typedef struct { 
        unsigned char   port;
        unsigned char   data_bits;
        unsigned char   stop_bits;
        unsigned char   parity;
        unsigned long   rate;
        unsigned char   flow_control;
} o_serial_attributes; 

#define STOP_BITS_ONE           0
#define STOP_BITS_ONE_PT_FIVE   1
#define STOP_BITS_TWO           2

#define NO_PARITY               0
#define ODD_PARITY              1
#define EVEN_PARITY             2

#define NO_FC                   0 
#define XON_XOFF_FC             1
#define HARDWARE_FC             2


/******************************************/
/* DEMODULATOR CONTROL DRIVER DEFINITIONS */
/******************************************/
typedef struct {
	long		number_of_demodulators;
} o_demodulator_sys_desc;

typedef struct {
	unsigned long	index;
	unsigned long	demodulator;
} o_demodulator_type;

/*
 * Demodulator type are defined in the t_epg.h file so 
 * we don't need these definitions anymore.
 */
#if 0
#define SATELLITE_DEMOD		0x0100		/* 0x0100 to 0x01FF */
#define CABLE_DEMOD		0x0200		/* 0x0200 to 0x02FF */
#define TERRESTRIAL_DEMOD	0x0300		/* 0x0300 to 0x03FF */
#endif

typedef struct {
	unsigned long	low_freq;
	unsigned long	high_freq;
	unsigned long	switch_freq;
} o_demodulator_lnb;

typedef struct {
	unsigned long	demodulator;
	unsigned long	symbol_rates[16];
	unsigned long	modulations_mask;
	unsigned long	convolutions_mask;
	unsigned long	polarization_mask;
	unsigned char	analog_search;
	unsigned char	afc_disabled;
} o_demodulator_scan_mode;

#define MODULATION_QPSK		1
#define MODULATION_16QAM	2
#define MODULATION_32QAM	4
#define MODULATION_64QAM	8
#define MODULATION_128QAM	16
#define MODULATION_256QAM	32
#define MODULATION_COFDM	64
#define MODULATION_8PSK     128
#define MODULATION_AUTO     256
#define MODULATION_RESERVED_3	512
#define MODULATION_AM_AUDIO	1024
#define MODULATION_FM_AUDIO	2048
#define MODULATION_MAC_VIDEO	4096
#define MODULATION_NTSC_VIDEO	8192
#define MODULATION_PAL_VIDEO	16384
#define MODULATION_SECAM_VIDEO	32768

/* DVB S2 roll off masks */
#define ROLL_OFF_DVB_S2_POINT_35	((u_int32) 0x00000000)
#define ROLL_OFF_DVB_S2_POINT_25	((u_int32) 0x40000000)
#define ROLL_OFF_DVB_S2_POINT_20	((u_int32) 0x80000000)


#define CONVOLUTION_1_OVER_2	1
#define CONVOLUTION_2_OVER_3	2
#define CONVOLUTION_3_OVER_4	4
#define CONVOLUTION_5_OVER_6	16
#define CONVOLUTION_7_OVER_8	32
#define CONVOLUTION_8_OVER_9	64
#define CONVOLUTION_3_OVER_5	128
#define CONVOLUTION_4_OVER_5	256
#define CONVOLUTION_9_OVER_10	512

#define POLARIZATION_HORIZONTAL	1
#define POLARIZATION_VERTICAL	2
#define POLARIZATION_LEFT	4
#define POLARIZATION_RIGHT	8

typedef struct {
	o_dvb_delivery_info	descriptor;
	unsigned long		hop_frequency;
	signed char		direction;
} o_demodulator_scan_request;


#define LOCATE_PREVIOUS		-1
#define LOCATE_EXACT		0
#define LOCATE_NEXT		1

#define NOTIFY_DEMOD_LOCKED		1
#define NOTIFY_DEMOD_END_OF_RANGE	2
#define NOTIFY_DEMOD_OUT_OF_BOUNDS	3
#define NOTIFY_DEMOD_UNLOCKED		4
#define NOTIFY_DEMOD_ABORTED		5
#define NOTIFY_DEMOD_LOCK_FAILED	6

typedef struct o_demodulator_signal_tag 
{
    unsigned char signal_strength;
    unsigned char signal_quality;
    unsigned char signal_lock;
}o_demodulator_signal;


#define MAX_STRENGTH                   255
#define MAX_QAUALITY                   255
#define MAX_SIGNAL_STRENGTH            255
#define MAX_SIGNAL_QUALITY             255


/*********************************/
/* FONT SYSTEM QUERY DEFINITIONS */
/*********************************/
typedef struct {
	long		number_of_fonts;
} o_font_sys_desc;


/********************************/
/* BOX SYSTEM QUERY DEFINITIONS */
/********************************/
typedef struct {
	char		opentv_version[8];
	char		manufacturer[12];
	char		manufacturer_version[8];
} o_box_sys_desc;


/********************************/
/* OSD SYSTEM QUERY DEFINITIONS */
/********************************/
/* this one is the basic OSD system descriptor */
typedef struct {
	long		number_of_modes;
} o_osd_sys_desc;

/* for the "osd" ATTRIBUTES_DATA query */
typedef struct {
    unsigned short   number_of_devices;      /* output values */
} o_osd_attributes;

/* for the "osd" DEVICE_DATA query */
typedef struct {
    unsigned short device_number;     /* those are input values for the get */
    unsigned short number_of_modes;   /* those are output values */
} o_osd_device;
    
/* for the "osd" MODE_DATA query */
typedef struct {
    unsigned short   device_number;   /* those are input values for the get */
    unsigned short   mode_number;
    unsigned char    supported_depth; /* those are output values */
    unsigned char    color_model;
    unsigned char    transparency_levels;
    unsigned char    transparency_model;
    unsigned short   aspect_ratio;
    unsigned short   flags;
    unsigned short   left;
    unsigned short   top;
    unsigned short   right;
    unsigned short   bottom;
} o_osd_mode;


/*****************************************/
/* VIDEO DISPLAY LAYER QUERY DEFINITIONS */
/*****************************************/
typedef struct {
	unsigned char	depth;
	unsigned char	color_model;
	unsigned char	color_format;
	unsigned char	transparency_levels;
	unsigned short	width;
	unsigned short	height;
	unsigned short	horizontal_res;
	unsigned short	vertical_res;
	unsigned long	reserved;
} o_video_sys_desc;


/*****************************************/
/* IMAGE DISPLAY LAYER QUERY DEFINITIONS */
/*****************************************/
typedef struct {
	unsigned char	depth;
	unsigned char	color_model;
	unsigned char	color_format;
	unsigned char	transparency_levels;
	unsigned short	width;
	unsigned short	height;
	unsigned short	horizontal_res;
	unsigned short	vertical_res;
	unsigned long	reserved;
} o_image_sys_desc;


/**********************************/
/* JPEG DECODER QUERY DEFINITIONS */
/**********************************/
typedef struct {
	char		name[12];
	char		version[8];
	unsigned char	type;
} o_jpeg_sys_desc;

#define UNKNOWN_JPEG_DECODER	0
#define SOFTWARE_JPEG_DECODER	1 
#define HARDWARE_JPEG_DECODER	2
#define HYBRID_JPEG_DECODER	3


/******************************************/
/* AUDIO DECODER DEVICE QUERY DEFINITIONS */
/******************************************/
typedef struct {
	unsigned long	audio_formats;
} o_audio_sys_desc;

#define PCM_MASK		(1<<(PCM-1))
#define PURE_MPEG_MASK		(1<<(PURE_MPEG-1))
#define MPEG_PACKET_MASK	(1<<(MPEG_PACKET-1))
#define AC2_MASK		(1<<(AC2-1)) 
#define AC3_MASK		(1<<(AC3-1))
#define G729_DATA_MASK		(1<<(G729_DATA-1))
#define ENHANCED_AC3_MASK	(1<<(ENHANCED_AC3-1))
#define AAC_MASK			(1<<(AAC-1))


/***********************************************/
/* SMART-CARD CONFIGURATION DRIVER DEFINITIONS */
/***********************************************/
typedef struct {
        unsigned char   slots;
} o_smart_card_sys_desc; 

typedef struct { 
        unsigned char   slot;
        unsigned char   voltage;
} o_smart_card_attributes; 

typedef struct {
        unsigned char   slot;
        unsigned char   error;
        unsigned short  extended_error;
} o_smart_card_state;

#define SMART_NO_ERROR                  0
#define SMART_NOT_INSERTED              1
#define SMART_CARD_INVALID              2
#define SMART_WRONG_TS_CHAR             3
#define SMART_OVERRUN_ERROR             4
#define SMART_PARITY_ERROR              5
#define SMART_FRAME_ERROR               6
#define SMART_NO_ANSWER                 7
#define SMART_NOT_RESET                 8
#define SMART_CHECKSUM_ERROR            9
#define SMART_DEVICE_TDA8006_ERROR      32

/**************************************/
/* REMOTE INPUT DRIVER DEFINTIONS */
/**************************************/
typedef struct {
    unsigned long max_external_devices;
} o_rmt_input_sys_desc ;

typedef struct {
    unsigned long interface;
    unsigned long device_id;
    unsigned long device_state;
} o_remote_input_state;

typedef enum {
    O_NO_INPUT=0,
    O_KEYBOARD_INPUT,
    O_XY_INPUT
} o_remote_input_type;

#define O_RMT_INPUT_CONNECTED      1
#define O_RMT_INPUT_LOW_BATTERY    2

#define O_UNINITIALIZED_DEVICE     1

/**************************************/
/* SPIN LEDS DRIVER DEFINTIONS */
/**************************************/

#define SPIN_LED_PLAYBACK_1     0 /* Playback  0.. 7 */
#define SPIN_LED_RECORD_1       8 /* Record    8..15 */

#define SPIN_LED_PLAYBACK_1_MASK    (1<<SPIN_LED_PLAYBACK_1) 
#define SPIN_LED_RECORD_1_MASK      (1<<SPIN_LED_RECORD_1) 

typedef struct { 
        unsigned long  spin_led_mask;
} o_spin_led_sys_desc; 

#define SPIN_LED_DISABLE    0
#define SPIN_LED_ENABLE     1
#define SPIN_LED_DEMO_MODE  2

typedef struct { 
        unsigned long  spin_led;
        unsigned long  spin_mode;
} o_spin_led_mode;

#define SPIN_LED_FORWARD_DIR  0
#define SPIN_LED_REVERSE_DIR  1

#define SPIN_LED_PAUSE        0
#define SPIN_LED_SLOW         1
#define SPIN_LED_NORMAL       2
#define SPIN_LED_FAST         3

typedef struct {
        unsigned long  spin_led;
        unsigned long  spin_direction; /* SPIN_LED_FORWARD_DIR, SPIN_LED_REVERSE_DIR */
        unsigned long  spin_speed;     /* SPIN_LED_PAUSE, SPIN_LED_SLOW, SPIN_LED_NORMAL, SPIN_LED_FAST */
} o_spin_led_state;  

#define SPIN_LED_PAUSE_MASK   (1<<SPIN_LED_PAUSE)
#define SPIN_LED_SLOW_MASK    (1<<SPIN_LED_SLOW)
#define SPIN_LED_NORMAL_MASK  (1<<SPIN_LED_NORMAL)
#define SPIN_LED_FAST_MASK    (1<<SPIN_LED_FAST)

typedef struct {
        unsigned long spin_led;
        unsigned long speeds_mask;
        unsigned long reverse_capable;    /* Supports reverse speeds */
        unsigned long demo_mode_capable;  /* Supports demo mode */
} o_spin_led_attributes;

/******************************/
/* HD OUTPUT DEFINITIONS	  */
/******************************/

typedef enum
{
	FORMAT_PASS_THRU,
	FORMAT_576I,
	FORMAT_576P,
	FORMAT_720P,
	FORMAT_1080I
} hd_out_format_t;

#define FORMAT_576I_MASK		(1 << FORMAT_576I)
#define FORMAT_576P_MASK		(1 << FORMAT_576P)
#define FORMAT_720P_MASK		(1 << FORMAT_720P)
#define FORMAT_1080I_MASK		(1 << FORMAT_1080I)

#define HD_FORMAT_DEVICE_ADDED				0x00
#define HD_FORMAT_DEVICE_REMOVED			0x01
#define HD_FORMAT_DEVICE_CHANGED			0x02

typedef struct
{
	unsigned char	connected;
	unsigned int	supported_screen_format;
} o_hd_out_sys_desc;

typedef struct
{
	hd_out_format_t preferred_format;
} o_hd_out_format_data;

/* CEC related */
typedef enum
{
	CEC_ONE_TOUCH_PLAY,
	CEC_DEVICE_OSD_NAME
} cec_cmd_t;

typedef struct
{
	unsigned int cec_cmd;
	void* cec_cmd_data;	
} o_hd_out_cec_request_data;

/******************************/
/* AUDIO DELAY DEFINITIONS	  */
/******************************/

typedef struct
{
	unsigned char delay_units_ms;
	unsigned int delay_range_ms;
} o_audio_delay_sys_desc;

typedef struct
{
	int delay;
} o_audio_delay_state;


/******************************/
/* OTHER REQUIRED DEFINITIONS */
/******************************/
#define INFO_SYS_DRIVER_REQUEST	info.l[0]
#define INFO_SYS_DRIVER_ID	info.l[1]


/***********************************/
/* OPENTV 1.1 "LEGACY" DEFINITIONS */
/***********************************/
#define GRAPHIC_CAP_SYS_INFO            "graphic"
#define MEDIUM_SYS_INFO        		"medium"
#define FAST_DATA_PORT_SYS_INFO         "fd"
#define INPUT_DEVICES_SYS_INFO          "inputs"
#define REAL_TIME_CLOCK_SYS_INFO        "rtc"
#define OPENTV_VERSION_SYS_INFO		"opentv"
#define TTX_SYS_INFO                    "teletext"


typedef struct {
    short	pixmap_support_flag;
    short	reserved;
} o_graphic_cap_sys_desc;

typedef struct {
	int		number_of_medium;
} o_medium_sys_desc;

typedef struct {
	int number_of_keyboards;
	int number_of_remote_controls;
	int number_of_xy_devices;		/* internal xy pointing device */
	int number_of_external_devices;		/* such as serial ports */
} o_input_devices_sys_desc;


#endif /* __T_SYSQRY_H__ */ 

#ifndef __T_SYSQRY_CUSTOM_H__ 
#define __T_SYSQRY_CUSTOM_H__


/***********************************/
/* DRIVER NAMES AND REQUEST VALUES */
/***********************************/
#define OUTPUT_SWITCH_DRIVER	"output_switch"
#define MODEM_DRIVER		"modem"
#define POWER_CONTROL_DRIVER	"power_control"
#define IR_BLASTER_DRIVER	"ir_blaster"
#define SCART_DRIVER		"scart"
#define BEEP_DRIVER		"beep"
#define AC3_DECODER_DRIVER	"ac3_decoder"

#define DEMODULATOR_1_DRIVER	"demodulator_1"
#define DEMODULATOR_2_DRIVER	"demodulator_2"
#define DEMODULATOR_3_DRIVER	"demodulator_3"
#define DEMODULATOR_4_DRIVER	"demodulator_4"
#define HDD_DRIVER		"hdd"

#define OUTPUT_SWITCH_SYS_INFO	OUTPUT_SWITCH_DRIVER
#define MODEM_SYS_INFO		MODEM_DRIVER
#define POWER_CONTROL_SYS_INFO	POWER_CONTROL_DRIVER
#define IR_BLASTER_SYS_INFO	IR_BLASTER_DRIVER
#define SCART_SYS_INFO		SCART_DRIVER
#define BEEP_SYS_INFO		BEEP_DRIVER
#define AC3_DECODER_SYS_INFO	AC3_DECODER_DRIVER

#define DEMODULATOR_1_SYS_INFO	DEMODULATOR_1_DRIVER
#define DEMODULATOR_2_SYS_INFO	DEMODULATOR_2_DRIVER
#define DEMODULATOR_3_SYS_INFO	DEMODULATOR_3_DRIVER
#define DEMODULATOR_4_SYS_INFO	DEMODULATOR_4_DRIVER
#define HDD_SYS_INFO		HDD_DRIVER

#define ID_DATA			0x40		/* define customer specific stuff starting at 0x40 */
#define NUMBER_DATA		0x41
#define BUILD_DATA		0x42
#define STATUS_DATA		0x43
#define SIGNAL_DATA		0x44
#define CONTENTS_DATA		0x45


/***************************************/
/* OUTPUT SWITCHING DRIVER DEFINITIONS */
/***************************************/
typedef struct { 
        unsigned char   scarts_mask;
} o_output_switch_sys_desc;

#define TV_SCART_MASK           (1<<TV_SCART)
#define VCR_SCART_MASK          (1<<VCR_SCART)
#define AUX_SCART_MASK          (1<<AUX_SCART)

typedef struct {
        unsigned char   mode;
} o_output_switch_mode; 

#define SWITCH_STANDBY          0
#define SWITCH_INTERNAL         1
#define SWITCH_TV               2
#define SWITCH_VCR              3
#define SWITCH_AUX              4

typedef struct {
        unsigned char   scart;
        unsigned char   function;
} o_output_switch_state;

#define SCART_FUNCTION_LOW	0
#define SCART_FUNCTION_MID	1
#define SCART_FUNCTION_HIGH	2

typedef struct {
        unsigned char   scart;
        unsigned char   signal_type;
	unsigned char   audio_mode;
} o_output_switch_attributes; 

#define TV_SCART                0
#define VCR_SCART               1
#define AUX_SCART               2

#define UNKNOWN_TYPE            0 
#define RGB_VIDEO               1
#define YC_VIDEO                2 
#define CVBS_VIDEO              3

#define NOTIFY_VCR_SCART_FUNCTION	1
#define NOTIFY_AUX_SCART_FUNCTION	2


/************************************/
/* SCART CONTROL DRIVER DEFINITIONS */
/************************************/
typedef struct { 
        unsigned char   scarts_mask;
} o_scart_sys_desc;

/* These are already defined for the Output Switching driver */
/* #define TV_SCART_MASK           (1<<TV_SCART) */
/* #define VCR_SCART_MASK          (1<<VCR_SCART) */
/* #define AUX_SCART_MASK          (1<<AUX_SCART) */

typedef struct {
        unsigned char   mode;
} o_scart_mode; 

#define SCARTS_OFF		0
#define SCARTS_ON		1
#define SCARTS_STANDBY		2

typedef struct {
        unsigned char   scart;
        unsigned char   pin8_state;
        unsigned char   pin16_state;
} o_scart_state;

/* These are already defined for the Output Switching driver */
/* #define TV_SCART                0 */
/* #define VCR_SCART               1 */
/* #define AUX_SCART               2 */

#define SCART_PIN_DISABLED	0
#define SCART_PIN_ENABLED	1

typedef struct {
        unsigned char   scart;
        unsigned char   pin8_enabled_voltage;
	unsigned char   pin16_enabled_voltage;
} o_scart_attributes; 

#define SCART_PIN_VOLTAGE_LOW	0
#define SCART_PIN_VOLTAGE_MID	1
#define SCART_PIN_VOLTAGE_HIGH	2


/******************************************/
/* MODEM CONFIGURATION DRIVER DEFINITIONS */
/******************************************/
typedef struct { 
        unsigned char   init_status;
} o_modem_sys_desc; 

#define MODEM_NEVER_INITIALIZED         0
#define MODEM_INITIALIZED               1

typedef struct {
        unsigned long   rate;
        unsigned char   status;
} o_modem_status;

#define MODEM_LINE_NOT_CONNECTED	0
#define MODEM_NOT_CONNECTED		1
#define MODEM_CONNECTED			2 
#define MODEM_CONNECTING		3 
#define MODEM_DISCONNECTING		4
#define MODEM_LINE_BUSY			5

#define MAX_PREFIX_CHARACTERS   16 

typedef struct { 
        unsigned char   all_prefix[MAX_PREFIX_CHARACTERS + 1];
        unsigned char   use_external_modem;
        unsigned char   exchange_type;
} o_modem_attributes;  

#define TONE_DIALING		0 
#define PULSE_DIALING		1 
#define DIGITAL_CONNECTION	2 

typedef struct { 
        unsigned long   voice_timeout;
} o_modem_connect;

typedef struct { 
	unsigned char	internal_port;
	unsigned char	external_port;
} o_modem_output;

/************************************/
/* POWER CONTROL DRIVER DEFINITIONS */
/************************************/
typedef struct {
        unsigned long   devices_mask;
        unsigned long   devices_states;
} o_power_control_sys_desc;

#define EC_DEVICE_POWER_MASK    (1<<EC_DEVICE_POWER) 
#define IR_DEVICE_POWER_MASK    (1<<IR_DEVICE_POWER)
#define LNB_POWER_MASK          (1<<LNB_POWER)

typedef struct { 
        unsigned char   device;
        unsigned char   status;
} o_power_control_mode; 

#define EC_DEVICE_POWER         0 
#define IR_DEVICE_POWER         1
#define LNB_POWER               2

#define DEVICE_POWER_OFF        0 
#define DEVICE_POWER_ON         1


/***************************************************/
/* STB SYSTEM INFORMATION CONTROL DRIVER ADDITIONS */
/***************************************************/
typedef struct {
	unsigned long	hardware_error_flags;
} o_box_status;

#define CPU_ERROR_FLAG		0x01
#define AV_ERROR_FLAG		0x02
#define CA_ERROR_FLAG		0x04

typedef struct { 
	unsigned char	signal_strength;
	unsigned char	signal_quality;
	unsigned char	signal_lock;
} o_box_signal;

#define MAX_STRENGTH		255
#define MAX_QUALITY		255


/********************************/
/* IR BLASTER DRIVER DEFINTIONS */
/********************************/
typedef struct {
	unsigned short	vcr_id;
	unsigned char	record_sequence_id;
	unsigned char	stop_sequence_id;
} o_ir_blaster_attributes;

typedef struct {
	unsigned short	vcr_id;
	unsigned char	number_of_records;
	unsigned char	number_of_stops;
} o_ir_blaster_number;

typedef struct {
	unsigned char	command;
} o_ir_blaster_output;

#define IR_SEND_STOP		0
#define IR_SEND_RECORD		1


/***************************/
/* BEEP DRIVER DEFINITIONS */
/***************************/
typedef struct {
	unsigned long	beeps_mask;
} o_beep_sys_desc;

#define BEEP_CLICK		0
#define BEEP_YES		1
#define BEEP_NO			2
#define BEEP_OKAY		3
#define BEEP_ERROR		4
#define BEEP_ATTENTION		5
#define BEEP_MAIL		6

#define BEEP_CLICK_MASK		(1<<BEEP_CLICK)
#define BEEP_YES_MASK		(1<<BEEP_YES)
#define BEEP_NO_MASK		(1<<BEEP_NO)
#define BEEP_OKAY_MASK		(1<<BEEP_OKAY)
#define BEEP_ERROR_MASK		(1<<BEEP_ERROR)
#define BEEP_ATTENTION_MASK	(1<<BEEP_ATTENTION)
#define BEEP_MAIL_MASK		(1<<BEEP_MAIL)

typedef struct {
	unsigned char	name;
	unsigned char	volume;
	unsigned short	duration;
} o_beep_attributes;

typedef struct {
	unsigned char	name;
	unsigned char	state;
} o_beep_state;

#define BEEP_SOUND_OFF		0
#define BEEP_SOUND_ON		1
#define BEEP_SOUND_PULSE	2


/**********************************/
/* AC3 DECODER DRIVER DEFINITIONS */
/**********************************/
typedef struct {
	unsigned long	spdif_mask;
	unsigned long	output_mask;
} o_ac3_decoder_sys_desc;

#define AC3_DECODER_SPDIF_AC3			0
#define AC3_DECODER_SPDIF_PCM			1
#define AC3_DECODER_SPDIF_BOTH			2
#define AC3_DECODER_SPDIF_NONE			3

#define AC3_DECODER_SPDIF_AC3_MASK	(1<<AC3_DECODER_SPDIF_AC3)
#define AC3_DECODER_SPDIF_PCM_MASK	(1<<AC3_DECODER_SPDIF_PCM)
#define AC3_DECODER_SPDIF_BOTH_MASK	(1<<AC3_DECODER_SPDIF_BOTH)
#define AC3_DECODER_SPDIF_NONE_MASK	(1<<AC3_DECODER_SPDIF_NONE)

#define AC3_DECODER_OUTPUT_LINE			0
#define AC3_DECODER_OUTPUT_COMPRESSED		1

#define AC3_DECODER_OUTPUT_LINE_MASK		(1<<AC3_DECODER_OUTPUT_LINE)
#define AC3_DECODER_OUTPUT_COMPRESSED_MASK	(1<<AC3_DECODER_OUTPUT_COMPRESSED)

typedef struct {
	long			spdif_mode;
} o_ac3_decoder_mode;

typedef struct {
	long			ac3_output;
} o_ac3_decoder_output;


/****************************************/
/******** HDD DRIVER DEFINITIONS*********/
/****************************************/

/* hard disk attributes struct */
typedef struct{
	unsigned long		relocated_sector_count;
	unsigned long 		device_power_cycle_count;
	signed long		temperature;
	signed long 		hdd_condition;
	signed long 		is_hdd_known;
}o_hdd_atributes;

#define HDD_CONDITION_OK			 0
#define HDD_CONDITION_IMMIMENT_FAILURE		-2
#define HDD_CONDITION_FAILURE			-4

/* Request values for SQ&C */ 
#define HDD_ATTRIBUTES_DATA			0x04
#define HDD_TEST_DATA				0x05 /* needs approval */

/* Test Data Struct */
typedef struct{
	unsigned long		result;		
} o_hdd_test_data; 

/* Test Data Values */
#define HDD_TEST_NO_ERROR		0x0
#define HDD_TEST_MINOR_ERRORS		0x1
#define HDD_TEST_MAJOR_ERRORS		0x2
#define HDD_TEST_FAT_ERRORS		0x3
#define HDD_TEST_FAILED_RUN		0x4

/* hdd system description */
#define HDD_MAX_NAME_LENGTH  	16
#define HDD_MAX_MODEL_LENGTH 	16

typedef struct{
	unsigned char	hdd_name[HDD_MAX_NAME_LENGTH];
	unsigned char	hdd_model[HDD_MAX_MODEL_LENGTH];
}o_hdd_sys_desc_t;

#endif /* __T_SYSQRY_CUSTOM_H__ */ 



/******************************/
/* O-CODE FUNCTION PROTOTYPES */
/******************************/

extern bool O_sys_info_query(const char *name, zero void *desc);

#endif /* __O_SYSQRY_H__ */ 

#ifndef __O_TIME_H__
#define __O_TIME_H__


#define	UNDEFINED_DATE				0xffffffff

extern void O_system_time_get(o_time * time);
extern void O_system_time_zone_get(o_time_zone * tz);

extern void O_time_to_local_tm(const o_time * , o_tm * lc_time);
extern void O_time_to_gmt_tm(const o_time * , o_tm * gmt_time);
extern int 	O_time_from_local_tm(o_time * otv_time, o_tm * lc_time);
extern size_t  O_tm_to_string(const o_tm * tp, char * result, int smax, const char * fmt);
extern int  O_time_diff(o_time_in * result, const o_time * time0, const o_time * time1);
extern int  O_time_plus_time_in(o_time * time, const o_time_in * interval);
extern int  O_time_in_negate(o_time_in *interval);
extern int  O_time_in_add(o_time_in *result, const o_time_in * interval0, const o_time_in *interval1);
extern int  O_time_in_to_ms(const o_time_in * interval, zero char *error_status);
extern void O_time_in_from_ms(o_time_in *interval, int o_time_ms);
 

extern	o_date	O_get_date( void );

#endif /* __O_TIME_H__ */

 
#ifndef __O_ERROR_H__
#define __O_ERROR_H__


extern void SU_error_soon (void);
extern void SU_error_past (void);

#endif /*!__O_ERROR_H__*/
#ifndef __O_CRC_H__
#define __O_CRC_H__

extern int O_crc_compute(const void *, size_t len);

#endif /* __O_CRC_H__ */
#ifndef	__O_DECOMP_H__
#define	__O_DECOMP_H__


/* Prototypes for decompression library functions exported to OCOD */

extern bool O_data_is_compressed (const void *);
extern int  O_data_compress_method (const void *);
extern int  O_max_data_decompress_method_supported(void);
extern int  O_data_compress_size(const void *);
extern int  O_data_decompress_requirement(const void *);
extern int	O_data_decompress(void * dest, const void * source);

#endif	/* __O_DECOMP_H__ */
#ifndef __O_PRINTF_H__
#define __O_PRINTF_H__

extern int 		O_sprintf(char * buffer, const char * format,...);
extern char *	O_dsprintf(const char * format,...);
extern void 	O_debug(const char * format,...);
extern int 		O_vsprintf(char * s, const char * format, void * arg);

#endif /* __O_PRINTF_H__ */
#ifndef __O_LOCALE_H__
#define __O_LOCALE_H__

/* 
 * The following locale-related functions are for setting and retrieving 
 * country/locale specific data of a particular OpenTV build.
 */
extern int			O_setlocale(int country_code);
extern int			O_getlocale(void);

#endif /* __O_LOCALE_H__ */
#ifndef __O_SYSCTL_H__ 
#define __O_SYSCTL_H__



/******************************/
/* O-CODE FUNCTION PROTOTYPES */
/******************************/

extern int O_sys_control_set(const char *name, int request, zero void *data);
extern int O_sys_control_get(const char *name, int request, zero void *data);
extern int O_sys_control_get_id(const char *name);
extern int O_sys_control_get_name(int driver_id, char *buffer);
extern int O_sys_control_request_focus(const char *name);
extern int O_sys_control_release_focus(const char *name);

#endif /* __O_SYSCTL_H__ */ 

#ifndef __O_APPMAN_H__
#define __O_APPMAN_H__

#ifndef __T_POPUP_H__
#define __T_POPUP_H__



typedef unsigned long o_pop_up_attr;

/* The following o_pop_up_attr are defined */
#define OSD_STATE_PRESERVED		1
#define UIMS_STATE_PRESERVED		2
#define RESOURCE_STATE_PRESERVED	4
#define LINKED_MODULES_PRESERVED	8
#define MESSAGE_QUEUE_PRESERVED	        16
#define PRIVATE_DL_MODULE_LIST          32
#define O_KEY_MASK_PRESERVED		64
#define ALL_STATES_PRESERVED		0x0FFFFFFF

typedef bool o_app_state;

#endif /* __T_POPUP_H__ */

/*----------------------------------------------------------------------+
|    MSG_TYPE 's.    
+-----------------------------------------------------------------------+
|    Different message types for MSG_CLASS_SYSTEM for pop up apps.
+----------------------------------------------------------------------*/
#define MSG_TYPE_ENTER_POP_UP		2
#define MSG_TYPE_EXIT_POP_UP		3

/* Macro for accessing pop up time */
#define POP_UP_TIME			info.l[0]

/*----------------------------------------------------------------------+
|    control task functions.    
+-----------------------------------------------------------------------+
|    Defined as addendum to g_appman.c.
+----------------------------------------------------------------------*/
#define OPTV_STANDBY_STATUS  33 /* used by SKY specific EPG to inform CT of standby status */
#define message_standby_status info.c[5]	   /* SSP standby */

extern int O_application_process_message( o_message *msg );
extern bool O_application_get_suspended_name( char *name );
extern bool O_application_am_i_pop_up( void );
extern o_app_state SU_application_enter_critical_section( void );
extern void SU_application_exit_critical_section( o_app_state state );
extern bool O_application_pop_up(char *name, o_pop_up_attr att, int argc, char **argv);
extern bool O_application_run(char *name, int argc, char **argv);
extern bool O_application_pop_me_up_at( char *mod_name, o_date date, o_pop_up_attr att );
extern bool O_application_run_at( char *mod_name, o_date date );
extern bool O_application_pop_up_at( char *mod_name, o_date date, o_pop_up_attr att );
extern void SU_application_request_shutdown( void );
extern int SU_application_cancel_shutdown( void );
extern void O_app_restart( void );

#endif /* __O_APPMAN_H__ */
#ifndef __O_PIPE_H__
#define __O_PIPE_H__


extern int O_pipe_realize (const char* pipe_name, zero o_pipeline_handle *pipe_h);

extern int O_pipe_unrealize (o_pipeline_handle pipe_h);

extern o_pipe_flags O_pipe_get_status_by_name (const char* pipe_name);

extern int O_pipe_make_master (o_pipeline_handle pipe_h, bool state);

extern int O_pipe_get_name (o_pipeline_handle pipe_h, char* pipe_name);

extern int O_pipe_get_default (char* pipe_name);

extern o_pipeline_handle O_pipe_get_handle_by_name (const char* pipe_name);

extern int O_pipe_set_name_space (o_pipeline_handle pipe_h, const zero char* name_space);

extern int O_pipe_get_name_space (o_pipeline_handle pipe_h, char* name_space, size_t length);

extern void O_dummy_pl_0(void);
extern void O_dummy_pl_1(void);
extern void O_dummy_pl_2(void);
extern void O_dummy_pl_3(void);
extern void O_dummy_pl_4(void);
extern void O_dummy_pl_5(void);
extern void O_dummy_pl_6(void);
extern void O_dummy_pl_7(void);
extern void O_dummy_pl_8(void);
extern void O_dummy_pl_9(void);

#endif /* __O_PIPE_H__ */

#ifndef __O_RECORD_H__
#define __O_RECORD_H__

#ifndef __T_RECORD_H__
#define __T_RECORD_H__


typedef o_handle o_record_handle;

typedef enum {
        O_REC_COND_FAILED,                                /* open or start failed */
        O_REC_COND_READY,                                 /* open succeeded */
        O_REC_COND_STARTED,                               /* start succeeded */
        O_REC_COND_STOPPED,                               /* stop succeeded or was forced */
        O_REC_COND_CLOSED,                                /* close succeeded */
        O_REC_COND_TRACK_ADDED,
        O_REC_COND_TRACK_NOT_ADDED,
        O_REC_COND_TRACK_REMOVED,
        O_REC_COND_TRACK_NOT_REMOVED,
        O_REC_COND_STATUS
} o_rec_cond;

typedef enum {
        O_REC_REASON_AS_REQUESTED,                /* default "success" reason */
        O_REC_REASON_OUT_OF_SPACE,                /* stop reason */
        O_REC_REASON_END_OF_FILE,                 
        O_REC_REASON_INVALID_HANDLE,
        O_REC_REASON_INVALID_COMMAND,
        O_REC_REASON_NO_ACCESS,
        O_REC_REASON_REACH_MAX_TRACK,
        O_REC_REASON_NO_TRACKS,
        O_REC_REASON_NO_VIRT_PMT,
        O_REC_REASON_DISCONNECTED,
        O_REC_REASON_COULD_NOT_OPEN,
        O_REC_REASON_CRITICAL_FAILURE,
        O_REC_REASON_NOT_SUPPORTED,              
        O_REC_REASON_DRIVER_FAILED
} o_rec_reason;

typedef enum {
        O_REC_INFO_SPACE_WARNING,
        O_REC_INFO_REACH_LIMIT,
        O_REC_INFO_BUFFER_WRAP
} o_rec_info;

#endif /* __T_RECORD_H__ */

extern void O_dummy_rec_0(void);
extern void O_dummy_rec_1(void);
extern void O_dummy_rec_2(void);
extern void O_dummy_rec_3(void);
extern void O_dummy_rec_4(void);
extern void O_dummy_rec_5(void);
extern void O_dummy_rec_6(void);
extern void O_dummy_rec_7(void);
extern void O_dummy_rec_8(void);
extern void O_dummy_rec_9(void);

#endif /* __O_RECORD_H__ */

#ifndef __O_TIME_EXT_H__
#define __O_TIME_EXT_H__


extern int O_time_daylight_change (o_time* daylight_change_time,
                                   long*   local_offset,
                                   long*   next_offset);

#endif /* __O_TIME_EXT_H__ */
#ifndef __O_APPMAN2_H__
#define __O_APPMAN2_H__

extern void O_popup_return(int return_value);

/* PR# 2018281 - LC export O-code function to post message to control task */
extern int O_ctl_post_message ( o_message *msg );

extern void O_dummy_am2_1(void);
extern void O_dummy_am2_2(void);
extern void O_dummy_am2_3(void);
extern void O_dummy_am2_4(void);
extern void O_dummy_am2_5(void);
extern void O_dummy_am2_6(void);
extern void O_dummy_am2_7(void);
extern void O_dummy_am2_8(void);
extern void O_dummy_am2_9(void);

#endif /* __O_APPMAN2_H__ */
#ifndef __O_PRINTF2_H__
#define __O_PRINTF2_H__

#ifndef __T_PRINTF2_H__
#define __T_PRINTF2_H__
	
/* some constants for leveled debug trace, O_trace() */
#define DEBUG_PRNT_LEVEL_MAX 		(0x000000FF)  	/* used to set debug trace to turn on all 
												O_trace() & O_debug(), regardless of the level */
#define DEBUG_PRNT_LEVEL_NONE 		(0x00000000)	   	/* used to turn off all debug trace for O_trace() & O_debug() */
#define DEBUG_PRNT_LEVEL_O_DEBUG 	(0x0000000A)	/* used as the constant print level of O_debug() which means O_debug() 
												goes to output if the current level is larger than this */

#endif /* __T_PRINTF2_H__ */


extern void 		O_trace(unsigned int level, const char * format,...);
extern void 		SU_printf(const char * format,...);
extern int 			SU_debug_set_level(unsigned int level);
extern unsigned int O_debug_get_level(void);

extern void O_dummy_printf2_0(void);
extern void O_dummy_printf2_1(void);
extern void O_dummy_printf2_2(void);
extern void O_dummy_printf2_3(void);
extern void O_dummy_printf2_4(void);
extern void O_dummy_printf2_5(void);
extern void O_dummy_printf2_6(void);
extern void O_dummy_printf2_7(void);
extern void O_dummy_printf2_8(void);
extern void O_dummy_printf2_9(void);

#endif /* __O_PRINTF2_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __MAIN_TB_H__ */

#ifndef __SEC_TB_H__
#define __SEC_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_security_key_get_state, ARG_LIST    )
OPENTV_F(RET_1, O_security_key_get_size, ARG_LIST    )
OPENTV_F(RET_1, O_security_key_get, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_security_key_get_readable, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_crypted_session_envelope_size, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_crypted_session_new, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_crypted_session_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_crypted_stream_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_crypted_stream_crypt, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_crypted_stream_decrypt, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_crypted_stream_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sign, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_sign_crypt, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_security_key_lock, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_security_key_unlock, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_security_key_delete, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_security_key_new, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(SU_RET_1, SU_security_key_create, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_security_key_new_abort, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_box_get_authorization_mask, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_box_set_authorization_mask, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_file_authorization_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_phone_authorization_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_application_get_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_application_get_producer_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_get_id, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_producer_id, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_authorization_flags, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_expiration_date, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_remaining_storage_size, ARG_LIST    )
OPENTV_F(RET_1, O_application_declare_residence, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_wake_me_up_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(SU_RET_0, SU_file_authorize, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_0, SU_phone_authorize, ARG_LIST  ARG_POINTER )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 4, f##_token)

#define sec_tb_number 4

OPENTV_F(RET_1, O_security_key_get_state, ARG_LIST    )
OPENTV_F(RET_1, O_security_key_get_size, ARG_LIST    )
OPENTV_F(RET_1, O_security_key_get, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_security_key_get_readable, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_crypted_session_envelope_size, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_crypted_session_new, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_crypted_session_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_crypted_stream_open, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_crypted_stream_crypt, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_crypted_stream_decrypt, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_crypted_stream_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_sign, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_sign_crypt, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_security_key_lock, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_security_key_unlock, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_security_key_delete, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_security_key_new, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(SU_RET_1, SU_security_key_create, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_security_key_new_abort, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_box_get_authorization_mask, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_box_set_authorization_mask, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_file_authorization_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_phone_authorization_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_application_get_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_application_get_producer_name, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_application_get_id, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_producer_id, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_authorization_flags, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_expiration_date, ARG_LIST    )
OPENTV_F(RET_1, O_application_get_remaining_storage_size, ARG_LIST    )
OPENTV_F(RET_1, O_application_declare_residence, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_application_wake_me_up_at, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(SU_RET_0, SU_file_authorize, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_0, SU_phone_authorize, ARG_LIST  ARG_POINTER )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_CRYPTO_H__
#define __O_CRYPTO_H__



#define STORED_KEYS_OK			 0
#define STORED_KEYS_LOCKED 	    -1
#define NO_STORED_KEYS			-2
#define OPERATION_FAILED		-6

#define ILLEGAL_CRYPTED_STREAM  ILLEGAL_HANDLE
#define ILLEGAL_CRYPTED_SESSION ILLEGAL_HANDLE

extern int		O_security_key_get_state(void);
extern size_t	O_security_key_get_size(void);
extern int		O_security_key_get(void *buffer_big_enough);
extern int 		O_security_key_get_readable(void * buf_21_chars);


extern size_t			O_crypted_session_envelope_size(void *server_certificate);

extern o_crypted_session O_crypted_session_new(void *server_certificate, void *envelope);
extern void				O_crypted_session_delete(o_crypted_session session);

extern o_crypted_stream	O_crypted_stream_open(o_crypted_session session, crypt_mode_t mode, crypt_direction_t direction, zero o_crypt_chain_vector *ivec);
extern int 				O_crypted_stream_crypt(o_crypted_stream stream, void *data, size_t size);
extern int				O_crypted_stream_decrypt(o_crypted_stream stream, void *data, size_t size);
extern void				O_crypted_stream_close(o_crypted_stream stream);


extern int O_sign( const char *string_to_sign, o_signature_result *sign_res );
extern int O_sign_crypt( const char *string_to_sign, o_signature_result *sign_res, o_crypted_stream stream );



extern int		SU_security_key_lock(const char * digit_password);
extern int		SU_security_key_unlock(const char * digit_password);
extern int		SU_security_key_delete(void);
extern int		SU_security_key_new(void *p, void *q, void *e);
extern int		SU_security_key_create(void);
extern int		SU_security_key_new_abort(void);

extern unsigned int SU_box_get_authorization_mask(void);
extern int 		SU_box_set_authorization_mask(unsigned int changing_bit_mask, unsigned int new_bits);

#endif /* __O_CRYPTO_H__ */
#ifndef __O_SECURE_H__
#define __O_SECURE_H__


extern void			O_file_authorization_delete( const char *file_name );
extern void			O_phone_authorization_delete( const char *phone_number );

extern void			O_application_get_name( char *name );
extern void			O_application_get_producer_name( char *name );

extern o_uid		O_application_get_id( void );
extern o_uid		O_application_get_producer_id( void );

extern unsigned int	O_application_get_authorization_flags( void );

extern o_date		O_application_get_expiration_date( void );
extern size_t		O_application_get_remaining_storage_size( void );

extern bool			O_application_declare_residence( const char *mod_name, void *code, size_t size );
extern bool			O_application_wake_me_up_at( const char *mod_name, o_date date );

extern void			SU_file_authorize( const char *file_name );
extern void			SU_phone_authorize( const char *phone_number );

#define		OTV_MAX_UNAME_LENGTH			16

#define	ILLEGAL_USER_ID				0	/* illegal group/user id */
#define	SUPER_GROUP_ID				1	/* super-user group id */

/* authorization flags  */

#define	BROADCAST_DOWNLOAD			0x00000001
#define	LOCAL_DOWNLOAD				0x00000002
#define	REMOTE_DOWNLOAD				0x00000004
#define	ALL_DOWNLOAD				0x00000007
#define	BROADCAST_CONTROL			0x00000008

#define	BROADCAST_CONNECTION		0x00000010
#define	LOCAL_CONNECTION			0x00000020
#define	REMOTE_CONNECTION			0x00000040
#define	ALL_CONNECTION				0x00000070
#define	EXTERNAL_DEVICES_CONTROL	0x00000080

#define	ALLOW_UNCHECKED_MODULES		0x00000100
#define ALLOW_APPLICATION_STORAGE	0x00000200		/* store applications in flash */
#define SVL_CREATE                  0x00000400      /* creating a service list */
#define SVL_USE                     0x00000800      /* using a service list */

#define	SIGNATURE_GRANTED			0x00001000
#define	USER_AUTHORIZATION			0x00002000
#define	DEBUG_AUTHORIZATION			0x00004000
#define DEFAULT_SETTING				0x00008000		/* change default settings */

#define	MANUFACTURER_RESERVED		0x0f000000
#define	NETWORK_RESERVED			0xf0000000
#define NETWORK_CHANNEL_UP_DOWN			0x10000000 /* this is SKY specific (CR102)
                                                            which allows app with this flag
                                                            to receive channel up/down keys.*/

#define	NETWORK_CA_Related			0x20000000		/* indicates if an application handle CA related messages */

#define NETWORK_MS_ENABLED          0x40000000     /* indicates an application can handle mass storage keys. It is used in 1.3 
														and replicated here for app compatibility reasons */

#define NETWORK_NOTIFY_ALLOW		0x80000000 		/* this is SKY specific flag indicating applications with 
														this flag can receive broadcast notifications*/

#endif /* __O_SECURE_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __SEC_TB_H__ */

#ifndef __UIMS_TB_H__
#define __UIMS_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_fill_replace_table_new, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_fill_replace_table_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_fill_replace_table_set, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_fill_replace_table_get, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_cursor_show, ARG_LIST    )
OPENTV_F(RET_0, O_cursor_hide, ARG_LIST    )
OPENTV_F(RET_0, O_cursor_set_xy, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_cursor_get_xy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_cursor_new, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_cursor_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_cursor_set, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_cursor_get, ARG_LIST    )
OPENTV_F(RET_1, O_palette_set, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_palette_translate_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_palette_set_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_palette_get_transparency, ARG_LIST    )
OPENTV_F(RET_0, O_display_enable, ARG_LIST    )
OPENTV_F(RET_0, O_display_disable, ARG_LIST    )
OPENTV_F(RET_1, O_display_enabled, ARG_LIST    )
OPENTV_F(RET_1, O_display_set_mode, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_display_get_mode, ARG_LIST    )
OPENTV_F(RET_1, O_palette_get, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_osd_checksum, ARG_LIST    )
OPENTV_F(RET_1, O_display_get_mode_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_smart_set, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_smart_get, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_smart_touch, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_smart_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_gadget_smart_on, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_get_smart, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_ui_set_auto_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_get_auto_update, ARG_LIST    )
OPENTV_F(RET_0, O_ui_update, ARG_LIST    )
OPENTV_F(RET_0, O_ui_partial_update, ARG_LIST    )
OPENTV_F(RET_1, O_ui_get_event, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_get_event_filtered, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_any_event, ARG_LIST    )
OPENTV_F(RET_1, O_ui_any_event_filtered, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_ui_get_event_wait, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_callback, ARG_LIST  ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_ui_set_root, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_ui_get_root, ARG_LIST    )
OPENTV_F(RET_0, O_ui_update_rectangle_now, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_set_kb_focus, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_get_kb_focus, ARG_LIST    )
OPENTV_F(RET_1, O_gadget_class_new, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_gadget_class_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_new_msg, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_ZERO_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_new_from_resource_msg, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_gadget_delete_one, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_deactivate_msg, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_gadget_activate_msg, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_active, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_set_focus_msg, ARG_LIST  ARG_ZERO_POINTER ARG_ZERO_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_focused, ARG_LIST    )
OPENTV_F(RET_0, O_gadget_auto_draw, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_get_shape_list, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_shapes_hide, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_shapes_show, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_shapes_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_class, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_id, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_set_mouse_rect, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_get_mouse_rect, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_set_mouse_grabber, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_get_mouse_grabber, ARG_LIST    )
OPENTV_F(RET_1, O_gadget_mouse_which, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_father, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_first_child, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_last_child, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_nth_child, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_left_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_right_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_left_brother_circular, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_right_brother_circular, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_first_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_last_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_search_from, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_search, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_gadget_attach, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_gadget_attach_first, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_gadget_detach, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_next_node, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_gadget_first_node_depth_first, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_next_node_depth_first, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_gadget_message_handler, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_send_message, ARG_LIST  ARG_ZERO_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_shape_new, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_shape_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_shape_class, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_show, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_hide, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_shape_visible, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_xy, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_shape_relative_move, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_shape_get_bound, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_shape_get_x, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_shape_get_y, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_align_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_align_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_color, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_width, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_width, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_height, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_height, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_fill_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_fill_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_fill_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_fill_color, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pattern, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pattern_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pattern, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_replace_table, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_replace_table, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_attributes, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_box_shape_set_size, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_box_shape_set_width, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_box_shape_set_height, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_box_shape_set_rect, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_box_shape_get_width, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_box_shape_get_height, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_round_box_shape_set_round, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_text, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_text_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_text_static, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_txt_shape_get_text, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_txt_shape_get_font, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_font_spacing, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_spacing, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_size, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_size, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_ratio, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_ratio, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_angle, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_angle, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_line_spacing, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_line_spacing, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_icon_shape_set_pixmap, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_icon_shape_get_pixmap, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_icon_shape_set_pixmap_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_icon_shape_get_pixmap_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_icon_shape_set_pixmap_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_coordinates, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_vx, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_vy, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_vector, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_line_shape_get_vx, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_line_shape_get_vy, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_poly_shape_set_polygon, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_poly_shape_set_polygon_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_poly_shape_get_polygon, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_background_fill, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_background_off, ARG_LIST    )
OPENTV_F(RET_0, O_background_pixmap, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_xyman_rel_move, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_xyman_abs_move, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_xyman_set_button, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_attach_cursor, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_get_type, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_get_subtype, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_position, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_palette_set_from_resource, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_attach_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_rm_detach_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_user_get_profile, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_user_set_profile, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_rect_width, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rect_height, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_rect_change_size, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_rect_set, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_rect_move, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_rect_move_rel, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_rect_area, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rect_do_intersect, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_equal, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_is_empty, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rect_intersection, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_union, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_sub, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_rect_copy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_rect_copy_order, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_post_message, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_timer_new, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_timer_start, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_timer_stop, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_timer_del, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_message_get_timer, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_who_number_of_users, ARG_LIST    )
OPENTV_F(RET_1, O_who_status_set, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_who_is_watching, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_display_set_region, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_display_get_region, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_txt_shape_get_font_bg_transparency, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_bg_transparency, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_font_mapping_table_new, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_font_mapping_table_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_font_mapping_table_set, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_font_mapping_table_get, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_font_mapping_table, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_mapping_table, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_palette_create_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_palette_compute_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_region_new, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_show, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_mirror, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_background_fill, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_background_off, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_background_pixmap, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_region_set_palette, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_palette, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_transparency, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_auto_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_count, ARG_LIST    )
OPENTV_F(RET_1, O_region_get_handle, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_get_origin, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_region_get_root, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_hide, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_partial_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_auto_update, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_origin, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_root, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_region_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_update_rectangle_now, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_region_set_device_target, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_device_target, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_gadget_search, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_palette_create_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_region_palette_compute_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_ui_get_extended_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 1, f##_token)

#define uims_tb_number 1

OPENTV_F(RET_1, O_fill_replace_table_new, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_fill_replace_table_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_fill_replace_table_set, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_fill_replace_table_get, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_cursor_show, ARG_LIST    )
OPENTV_F(RET_0, O_cursor_hide, ARG_LIST    )
OPENTV_F(RET_0, O_cursor_set_xy, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_cursor_get_xy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_cursor_new, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_cursor_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_cursor_set, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_cursor_get, ARG_LIST    )
OPENTV_F(RET_1, O_palette_set, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_palette_translate_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_palette_set_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_palette_get_transparency, ARG_LIST    )
OPENTV_F(RET_0, O_display_enable, ARG_LIST    )
OPENTV_F(RET_0, O_display_disable, ARG_LIST    )
OPENTV_F(RET_1, O_display_enabled, ARG_LIST    )
OPENTV_F(RET_1, O_display_set_mode, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_display_get_mode, ARG_LIST    )
OPENTV_F(RET_1, O_palette_get, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_osd_checksum, ARG_LIST    )
OPENTV_F(RET_1, O_display_get_mode_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_smart_set, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_smart_get, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_smart_touch, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_smart_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_gadget_smart_on, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_get_smart, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_ui_set_auto_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_get_auto_update, ARG_LIST    )
OPENTV_F(RET_0, O_ui_update, ARG_LIST    )
OPENTV_F(RET_0, O_ui_partial_update, ARG_LIST    )
OPENTV_F(RET_1, O_ui_get_event, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_get_event_filtered, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_any_event, ARG_LIST    )
OPENTV_F(RET_1, O_ui_any_event_filtered, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_ui_get_event_wait, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_callback, ARG_LIST  ARG_ZERO_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_ui_set_root, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_ui_get_root, ARG_LIST    )
OPENTV_F(RET_0, O_ui_update_rectangle_now, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_ui_set_kb_focus, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_ui_get_kb_focus, ARG_LIST    )
OPENTV_F(RET_1, O_gadget_class_new, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_gadget_class_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_new_msg, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_ZERO_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_new_from_resource_msg, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_gadget_delete_one, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_deactivate_msg, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_gadget_activate_msg, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_active, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_set_focus_msg, ARG_LIST  ARG_ZERO_POINTER ARG_ZERO_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_focused, ARG_LIST    )
OPENTV_F(RET_0, O_gadget_auto_draw, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_get_shape_list, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_shapes_hide, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_shapes_show, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_shapes_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_class, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_id, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_set_mouse_rect, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_get_mouse_rect, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_set_mouse_grabber, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_get_mouse_grabber, ARG_LIST    )
OPENTV_F(RET_1, O_gadget_mouse_which, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_father, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_first_child, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_last_child, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_nth_child, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_left_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_right_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_left_brother_circular, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_right_brother_circular, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_first_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_last_brother, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_search_from, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_gadget_search, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_gadget_attach, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_gadget_attach_first, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_gadget_detach, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_gadget_next_node, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_gadget_first_node_depth_first, ARG_LIST  ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_gadget_next_node_depth_first, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_gadget_message_handler, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_gadget_send_message, ARG_LIST  ARG_ZERO_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_shape_new, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_shape_delete, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_shape_class, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_show, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_hide, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_shape_visible, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_xy, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_shape_relative_move, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_shape_get_bound, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_shape_get_x, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_shape_get_y, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_align_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_align_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_color, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_width, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_width, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pen_height, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pen_height, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_fill_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_fill_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_fill_color, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_fill_color, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pattern, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_pattern_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_pattern, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_replace_table, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_shape_get_replace_table, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_shape_set_attributes, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_box_shape_set_size, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_box_shape_set_width, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_box_shape_set_height, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_box_shape_set_rect, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_box_shape_get_width, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_box_shape_get_height, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_round_box_shape_set_round, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_text, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_text_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_text_static, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_txt_shape_get_text, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_txt_shape_get_font, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_font_spacing, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_spacing, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_size, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_size, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_ratio, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_ratio, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_angle, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_angle, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_line_spacing, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_line_spacing, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_icon_shape_set_pixmap, ARG_LIST  ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_icon_shape_get_pixmap, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_icon_shape_set_pixmap_mode, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_icon_shape_get_pixmap_mode, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_icon_shape_set_pixmap_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_coordinates, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_vx, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_vy, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_line_shape_set_vector, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_line_shape_get_vx, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_line_shape_get_vy, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_poly_shape_set_polygon, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_poly_shape_set_polygon_from_resource, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_poly_shape_get_polygon, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_background_fill, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_background_off, ARG_LIST    )
OPENTV_F(RET_0, O_background_pixmap, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_xyman_rel_move, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_xyman_abs_move, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_xyman_set_button, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_attach_cursor, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_get_type, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_get_subtype, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xyman_position, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_palette_set_from_resource, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_rm_attach_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_rm_detach_module, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_user_get_profile, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_user_set_profile, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_rect_width, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rect_height, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_rect_change_size, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_rect_set, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_rect_move, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_rect_move_rel, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_rect_area, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rect_do_intersect, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_equal, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_is_empty, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_rect_intersection, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_union, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_rect_sub, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_rect_copy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_rect_copy_order, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_post_message, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_timer_new, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_timer_start, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_timer_stop, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_timer_del, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_message_get_timer, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_who_number_of_users, ARG_LIST    )
OPENTV_F(RET_1, O_who_status_set, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_who_is_watching, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_display_set_region, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_display_get_region, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_txt_shape_get_font_bg_transparency, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_txt_shape_set_font_bg_transparency, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_font_mapping_table_new, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_font_mapping_table_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_font_mapping_table_set, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_font_mapping_table_get, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_txt_shape_set_font_mapping_table, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_txt_shape_get_font_mapping_table, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_palette_create_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_palette_compute_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_region_new, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_show, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_mirror, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_background_fill, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_background_off, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_background_pixmap, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_region_set_palette, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_palette, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_transparency, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_transparency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_delete, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_auto_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_count, ARG_LIST    )
OPENTV_F(RET_1, O_region_get_handle, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_get_origin, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_region_get_root, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_hide, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_partial_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_auto_update, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_origin, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_set_root, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_0, O_region_update, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_region_update_rectangle_now, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_region_set_device_target, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_get_device_target, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_gadget_search, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_region_palette_create_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_region_palette_compute_intermediate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_ui_get_extended_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_CURSOR_H__
#define __O_CURSOR_H__

#ifndef	__O_GRAF_H__
#define	__O_GRAF_H__

#ifndef	__T_GRAF_H__
#define	__T_GRAF_H__

#ifndef __O_RES_ID_H__
#define __O_RES_ID_H__

/* The built-in fonts */
#define o_font0_ID 0
#define o_font1_ID 1
#define o_font2_ID 2
#define o_font3_ID 3

/* BSKyB Project specific built-in fonts */
#define o_SKY_font0_ID	4       /* zurich.condensed.anti.18 */
#define o_SKY_font1_ID	5       /* zurich.normal.anti.18 */
#define o_SKY_font2_ID	6       /* zurich.extended.anti.18 */
#define o_SKY_font3_ID	7       /* zurich.extended.anti.20 */

/* Additional BSkYB and BiB fonts*/
#define	o_SKY_font4_ID  8       /* zurich.normal.anti.22 */
#define	o_SKY_font5_ID	9       /* zurich.extended.anti.12 */
#define	o_BIB_font0_ID	10      /* zurich.normal.bmap.20 */
#define	o_BIB_font1_ID	11      /* zurich.normal.bmap.24 */
#define	o_BIB_font2_ID	12      /* zurich.condensed.bmap.24 */

typedef short o_short_array[];
typedef char  o_char_array[];
typedef int   o_int_array[];

#define o_font_ID			1
#define o_pixmap_ID			2
#define o_palette_ID		3
#define o_polygon_list_ID	4
#define o_char_array_ID		5
#define o_palette_info_ID	6

#endif /* __O_RES_ID_H__ */
 


/* ---------------------------------------------------------------------------
//                         Polygons. 
// -------------------------------------------------------------------------*/

typedef short o_polygon_element;
typedef o_polygon_element o_polygon_list [];

/* ---------------------------------------------------------------------------
//                         DRAWING AND FILLING MODES. 
// -------------------------------------------------------------------------*/

typedef enum {PEN_NONE, PEN_COPY, PEN_NOT}	o_pen_mode;
typedef enum {PIXMAP_COPY, PIXMAP_TRANSPARENT} o_pixmap_mode;

typedef enum {FILL_NONE, FILL_COPY, FILL_REPLACE, FILL_NOT, FILL_PATTERN_COPY, FILL_PATTERN_TRANSPARENT, FILL_PATTERN_XOR} o_fill_mode;

/* ---------------------------------------------------------------------------
//                         PIXMAPS 
// -------------------------------------------------------------------------*/

/* resource bitmap type IDs */
#define o_pixmap_rl_ID 		o_pixmap_ID
#define o_pixmap_raw_ro_ID	o_pixmap_ID

typedef struct _o_pixmap_rl {
	unsigned int		type;
	unsigned char		depth;
	unsigned char		pad[3];
	char   				*data;
	unsigned short		left;
	unsigned short		top;
	unsigned short 		right;
	unsigned short 		bottom;
	unsigned short 		*offsets;
} o_pixmap_rl;

typedef struct _o_pixmap_raw_ro {
	unsigned int		type;
	unsigned char		depth;
	unsigned char		pad[3];
	char   				*data;
	unsigned short		left;
	unsigned short		top;
	unsigned short 		right;
	unsigned short 		bottom;
	unsigned short 		bytes_per_line;
	char				more_pad[2];
} o_pixmap_raw_ro;


typedef void o_pixmap;

/* ---------------------------------------------------------------------------
//                         Replace Table Manipulation
// -------------------------------------------------------------------------*/

typedef struct {
	o_color from; 
	o_color to;
} o_replace_mapping;

typedef o_handle  o_fill_replace_table; 

/* ---------------------------------------------------------------------------
//                              Font stuff
// -------------------------------------------------------------------------*/

/* resource font IDs */

#define o_font_bitmap_ID 	o_font_ID
#define o_font_scalable_ID	o_font_ID

typedef struct o_font_bitmap {
	unsigned long		type;           /* font type (BMAP or FAT4) */
	unsigned char	*	data;           /* must be in the same bank as the structure */
	unsigned short	*	offsets;	/* must be in the same bank as the structure */
	unsigned short		ascent;
	unsigned short		descent;
	unsigned char		first;
	unsigned char		last;
} o_font_bitmap;


typedef struct o_font_scalable {
	unsigned long		type;           /* font type (BEZR) */
	unsigned short	*	width_offset;
	unsigned char	*	data;
	unsigned short		descent;
	unsigned char		first;
	unsigned char		last;
} o_font_scalable ; 

#define FONT_TYPE_BITMAP 	MAKEID('B','M','A','P')
#define FONT_TYPE_FAT2 		MAKEID('F','A','T','2')
#define FONT_TYPE_FAT4 		MAKEID('F','A','T','4')
#define FONT_TYPE_BEZIER	MAKEID('B','E','Z','R')

#define FONT_TYPE_CLR2          MAKEID('C','L','R','2')
#define FONT_TYPE_CLR4          MAKEID('C','L','R','4')
#define FONT_TYPE_CLR8          MAKEID('C','L','R','8')

#define	PIXMAP_RL			MAKEID('B','M','R','L')
#define	PIXMAP_RAW_RO		MAKEID('R','A','W','R')


typedef void o_font;
typedef struct _o_font_info {
    unsigned long type;
    unsigned char ascent;
    unsigned char descent;
    unsigned char first;
    unsigned char last;
    unsigned char flags;
    unsigned char reserved_1;
    unsigned short reserved_2;
} o_font_info;

#define BOLD 0x01
#define ITALIC 0x02
#define OUTLINED 0x04 
#define UNDERLINED 0x08
#define HAS_SERIFS 0x10
#define PROPORTIONAL 0x20

#endif	/* __T_GRAF_H__ */


/* ---------------------------------------------------------------------------
//                         Replace Table Manipulation
// -------------------------------------------------------------------------*/

extern o_fill_replace_table O_fill_replace_table_new(size_t n, const o_replace_mapping * list);
extern void 				O_fill_replace_table_delete(o_fill_replace_table tbl);
extern void 				O_fill_replace_table_set(o_fill_replace_table tbl, size_t n, const o_replace_mapping * list);
extern o_color 				O_fill_replace_table_get(o_fill_replace_table tbl, o_color from);

/* ---------------------------------------------------------------------------
//                              Font stuff
// -------------------------------------------------------------------------*/

/* resource font IDs */


#define MOVE_TO 1
#define HLINE_TO 2
#define VLINE_TO 3
#define LINE_TO 4
#define BEZ_2 5
#define BSPL_3 6
#define MOVE_TO_16 7
#define HLINE_TO_16 8
#define VLINE_TO_16 9
#define LINE_TO_16 10
#define BEZ_2_16 11
#define BSPL_3_16 12
#define BEZ_3  13
#define BEZ_3_16 14
#define END_CHARS 15

#endif	/* __O_GRAF_H__ */


extern void O_cursor_show(void);
extern void O_cursor_hide(void);

extern void O_cursor_set_xy(int x, int y);
extern void O_cursor_get_xy(int *x, int *y);

typedef o_handle o_cursor;

extern o_cursor O_cursor_new(const o_pixmap *, int dx, int dy);

extern int O_cursor_delete(o_cursor cursor);

extern void O_cursor_set(o_cursor cursor);
extern o_cursor  O_cursor_get(void);

#endif /* __O_CURSOR_H__ */
#ifndef __O_OSD_H__
#define __O_OSD_H__


#define    o_palette4_ID        o_palette_ID
#define    o_palette16_ID       o_palette_ID
#define    o_palette256_ID      o_palette_ID

#define PALETTE_RGB_MODEL       1
#define PALETTE_YUV_MODEL       2
#define MAX_TRANSPARENCY        0xFF
#define INTERLACED              0x00000001
#define PALETTE_CAPABLE         0x00000002
#define CURSOR_CAPABLE          0x00000004
#define LIMITED_REGION          0x00000008
#define VIDEO_DEPENDENT         0x00000010

extern bool             O_palette_set(const o_color_def *palette, 
                                     int model, int first, int nb);
extern bool             O_palette_translate_color( o_color_def *color, 
                                                   int from, int to);
extern void             O_palette_set_transparency(unsigned int level );
extern unsigned int     O_palette_get_transparency(void);
extern void             O_display_enable(void);
extern void             O_display_disable(void);
extern bool             O_display_enabled(void);
extern bool             O_display_set_mode(unsigned int mode);
extern unsigned int     O_display_get_mode(void);
extern bool             O_palette_get(o_color_def *palette, int model, int first, int nb);

extern int              SU_osd_checksum (void);

extern bool             O_display_get_mode_info(int mode, 
                                                o_display_mode *mode_info);

#endif /* __O_OSD_H__ */

#ifndef __O_SMART_H__
#define __O_SMART_H__

#ifndef __T_UIMS_H__
#define __T_UIMS_H__


typedef void 			o_gadget; 

typedef o_handle		o_shape; 

typedef o_shape			o_box_shape; 
typedef o_shape			o_ellipse_shape; 
typedef o_shape			o_round_box_shape; 
typedef o_shape			o_txt_shape; 
typedef o_shape			o_icon_shape; 
typedef o_shape			o_line_shape; 
typedef o_shape			o_poly_shape; 


typedef void (*o_message_handler)(o_gadget *, o_message *);

typedef enum {
	MSG_TYPE_NONE = 0,
	
	MSG_TYPE_NEW,
	MSG_TYPE_DELETE,

	MSG_TYPE_LOST_FOCUS,
	MSG_TYPE_GOT_FOCUS,
	
	MSG_TYPE_ACTIVATE,
	MSG_TYPE_DEACTIVATE,
	
	MSG_TYPE_KEY_DOWN,
	MSG_TYPE_KEY_UP,
	MSG_TYPE_KEY_REPEAT,
	MSG_TYPE_SMART_CHANGE,
	
	MSG_TYPE_XY_MOVE,
	MSG_TYPE_XY_IN,
	MSG_TYPE_XY_OUT,

	MSG_TYPE_BUTTON_CHANGE	
} o_uims_msg_type;

#endif /* __T_UIMS_H__ */

typedef int o_smart_id;
typedef int o_smart_value;

extern void				O_smart_set(o_smart_id id, o_smart_value value);
extern o_smart_value	O_smart_get(o_smart_id id);
extern void				O_smart_touch(o_smart_id id);
extern void 			O_smart_delete(o_smart_id id);
extern void 			O_gadget_smart_on(o_gadget *, o_smart_id id);
extern o_smart_id		O_gadget_get_smart(o_gadget *);

#define SMART_ALL	(-1)

#endif /* __O_SMART_H__ */
#ifndef __O_UIMS_H__
#define __O_UIMS_H__





/* ---------------------------------------------------------------------------
// 							UI
// -------------------------------------------------------------------------*/

extern void				O_ui_set_auto_update(bool);
extern bool				O_ui_get_auto_update(void);
extern void				O_ui_update(void);
extern void				O_ui_partial_update(void);
extern int				O_ui_get_event(o_message *msg);
extern int				O_ui_get_event_filtered(o_message *msg, unsigned int class_filter);
extern bool				O_ui_any_event(void);
extern bool				O_ui_any_event_filtered(unsigned int class_filter);
extern void				O_ui_get_event_wait(o_message *msg);
extern int				O_ui_callback(zero o_gadget *g, unsigned short clbck);
extern void				O_ui_set_root(zero o_gadget *g);
extern o_gadget *		O_ui_get_root(void);
extern void				O_ui_update_rectangle_now(const o_rect *r);

extern bool				O_ui_set_kb_focus(bool focus);
extern bool				O_ui_get_kb_focus( void );

/* ---------------------------------------------------------------------------
// 							UI access to message fields
// -------------------------------------------------------------------------*/

#define O_ui_msg_previous_focused_gadget(_msg)  ((o_gadget *)((_msg)->INFO_FOCUS_PREVIOUS))
#define O_ui_msg_next_focused_gadget(_msg)      ((o_gadget *)((_msg)->INFO_FOCUS_NEXT))
#define O_ui_msg_key(_msg)						((_msg)->INFO_KEY)
#define O_ui_msg_resource(_msg)					((_msg)->INFO_RESOURCE)
#define O_ui_msg_used(_msg)						((_msg)->msg_class = MSG_CLASS_NULL)
#define O_ui_msg_has_been_used(_msg)			((_msg)->msg_class == MSG_CLASS_NULL)

/* ---------------------------------------------------------------------------
// 							GADGETS
// -------------------------------------------------------------------------*/

extern int		 		O_gadget_class_new(int class_id, int size, o_message_handler handler);
extern void 			O_gadget_class_delete(int class_id);
extern o_gadget * 		O_gadget_new_msg(int class_id, int gadget_id, zero void * desc, zero o_message *msg);
extern o_gadget * 		O_gadget_new_from_resource_msg(int resource_id, zero o_message *msg);
extern void				O_gadget_delete_one(o_gadget *g);
extern void 			O_gadget_deactivate_msg(o_gadget *g, zero o_message *msg);
extern void 			O_gadget_activate_msg(o_gadget *g, zero o_message *msg);
extern bool				O_gadget_active(o_gadget *g);

extern void				O_gadget_set_focus_msg(zero o_gadget *g, zero o_message * lost, zero o_message * got);
extern o_gadget *		O_gadget_focused(void);

extern void 			O_gadget_auto_draw(o_gadget *g, zero o_shape *shp);
extern o_shape * 		O_gadget_get_shape_list(o_gadget * node);
extern void				O_gadget_shapes_hide(o_gadget *g);
extern void				O_gadget_shapes_show(o_gadget *g);
extern void				O_gadget_shapes_delete(o_gadget *g);

extern int 				O_gadget_class(const o_gadget *g);
extern int 				O_gadget_id(const o_gadget *g);

/* ---------------------------------------------------------------------------
// 							Pointing device uims stuff
// -------------------------------------------------------------------------*/

extern void 		O_gadget_set_mouse_rect(o_gadget *g, zero o_rect * r);
extern o_rect	*  	O_gadget_get_mouse_rect(o_gadget *g);
extern o_gadget *	O_gadget_set_mouse_grabber(zero o_gadget * g);
extern o_gadget *	O_gadget_get_mouse_grabber(void);
extern o_gadget *	O_gadget_mouse_which(int x, int y);

/* ---------------------------------------------------------------------------
// 							GADGET's TREE MANIPULATION
// -------------------------------------------------------------------------*/

extern o_gadget *		O_gadget_father(const o_gadget *g);
extern o_gadget *		O_gadget_first_child(const o_gadget *g);
extern o_gadget *		O_gadget_last_child(const o_gadget *g);
extern o_gadget *		O_gadget_nth_child(const o_gadget *g, int n);
extern o_gadget *		O_gadget_left_brother(const o_gadget *g);
extern o_gadget *		O_gadget_right_brother(const o_gadget *g);
extern o_gadget *		O_gadget_left_brother_circular(const o_gadget *g);
extern o_gadget *		O_gadget_right_brother_circular(const o_gadget *g);
extern o_gadget *		O_gadget_first_brother(const o_gadget *g);
extern o_gadget *		O_gadget_last_brother(const o_gadget *g);

extern o_gadget *		O_gadget_search_from(const o_gadget * from, int what);
extern o_gadget *		O_gadget_search(int what);
extern void				O_gadget_attach(o_gadget * new_parent, o_gadget * new_child);
extern void				O_gadget_attach_first(o_gadget * new_parent, o_gadget * new_child);
extern void		 		O_gadget_detach(o_gadget *g);



#define O_gadget_first_node(_root)	(_root)
extern o_gadget *	O_gadget_next_node(const o_gadget * node, const o_gadget * root);

extern o_gadget *	O_gadget_first_node_depth_first(zero o_gadget * root);
extern o_gadget *	O_gadget_next_node_depth_first(const o_gadget * node, const o_gadget * root);


/* 
// special IDs used by gadget search... 
// Do not used these IDs for anything else 
*/
#define	SELF_ID			   (-1)
#define	RIGHT_BROS_ID	   (-2)
#define	LEFT_BROS_ID	   (-3)
#define	FIRST_BROS_ID	   (-4)
#define	LAST_BROS_ID	   (-5)
#define	DAD_ID			   (-6)
#define	LAST_KID_ID		   (-7)
#define	FIRST_KID_ID	   (-8)
#define	FOCUSED_ID		   (-9)
#define	ROOT_ID			   (-10)
#define	LEFT_BROS_CIRC_ID  (-11)
#define	RIGHT_BROS_CIRC_ID (-12)


/* ---------------------------------------------------------------------------
// 						Send messages to gadgets
// -------------------------------------------------------------------------*/

extern o_message_handler O_gadget_message_handler(const o_gadget *g);

extern void O_gadget_send_message(zero o_gadget *g, o_message *msg);


/* ---------------------------------------------------------------------------
// 								GENERIC SHAPES
// -------------------------------------------------------------------------*/


/* ---------------------------------------------------------------------------
// 								shape_new
// -------------------------------------------------------------------------*/

#define BOX_SHAPE			0
#define TEXT_SHAPE			1
#define ELLIPSE_SHAPE		2
#define ICON_SHAPE			3
#define LINE_SHAPE			4
#define POLYGON_SHAPE		5
#define ROUND_BOX_SHAPE		6

extern o_shape			O_shape_new(int type); 
extern void 			O_shape_delete(o_shape shp); 
extern int 				O_shape_class(o_shape shp);

/* ---------------------------------------------------------------------------
// 								shape visible 
// -------------------------------------------------------------------------*/

extern void				O_shape_show(o_shape shp);
extern void				O_shape_hide(o_shape shp);
extern bool				O_shape_visible(o_shape shp);

/* ---------------------------------------------------------------------------
// 								shape position 
// -------------------------------------------------------------------------*/

extern void				O_shape_set_xy(o_shape shp, int x, int y);
extern void				O_shape_relative_move(o_shape shp, int dx, int dy);
extern void				O_shape_get_bound(o_shape shp, o_rect *rect);
extern int				O_shape_get_x(o_shape shp);
extern int				O_shape_get_y(o_shape shp);

/* ---------------------------------------------------------------------------
//                			shape_set_align_mode 
// -------------------------------------------------------------------------*/

extern void 		O_shape_set_align_mode(o_shape shp, int align_mode);
extern int 			O_shape_get_align_mode(o_shape shp);
	
#define NO_ALIGN				0

#define LEFT_ALIGN				1
#define RIGHT_ALIGN				2
#define X_CENTER_ALIGN			3

#define TOP_ALIGN				4
#define BOTTOM_ALIGN			8
#define Y_CENTER_ALIGN			12

#define TOP_LEFT_ALIGN			(TOP_ALIGN      | LEFT_ALIGN)
#define TOP_CENTER_ALIGN		(TOP_ALIGN      | X_CENTER_ALIGN)
#define TOP_RIGHT_ALIGN			(TOP_ALIGN      | RIGHT_ALIGN)
#define LEFT_CENTER_ALIGN		(Y_CENTER_ALIGN | LEFT_ALIGN)
#define CENTER_ALIGN			(Y_CENTER_ALIGN | X_CENTER_ALIGN)
#define RIGHT_CENTER_ALIGN		(Y_CENTER_ALIGN | RIGHT_ALIGN)
#define BOTTOM_LEFT_ALIGN		(BOTTOM_ALIGN   | LEFT_ALIGN)
#define BOTTOM_CENTER_ALIGN		(BOTTOM_ALIGN   | X_CENTER_ALIGN)
#define BOTTOM_RIGHT_ALIGN		(BOTTOM_ALIGN   | RIGHT_ALIGN)

/* ---------------------------------------------------------------------------
// 								shape pen 
// -------------------------------------------------------------------------*/

extern void 			O_shape_set_pen_mode(o_shape shp, o_pen_mode mode); 
extern o_pen_mode		O_shape_get_pen_mode(o_shape shp);

extern void 			O_shape_set_pen_color(o_shape shp, o_color color); 
extern o_color 			O_shape_get_pen_color(o_shape shp);

extern void 			O_shape_set_pen_width(o_shape shp, o_pixel_size width); 
extern o_pixel_size 	O_shape_get_pen_width(o_shape shp);

extern void 			O_shape_set_pen_height(o_shape shp, o_pixel_size height); 
extern o_pixel_size 	O_shape_get_pen_height(o_shape shp);


/* ---------------------------------------------------------------------------
// 								shape filling 
// -------------------------------------------------------------------------*/

extern void 			O_shape_set_fill_mode(o_shape shp, o_fill_mode fill); 
extern o_fill_mode		O_shape_get_fill_mode(o_shape shp);

extern void 			O_shape_set_fill_color(o_shape shp, o_color color); 
extern o_color 			O_shape_get_fill_color(o_shape shp);

extern void				O_shape_set_pattern(o_shape shp, const o_pixmap *pxmp);
extern void				O_shape_set_pattern_from_resource(o_shape shp, int bitmap_id);
extern o_pixmap * 		O_shape_get_pattern(o_shape shp);

extern void				O_shape_set_replace_table(o_shape shp, o_fill_replace_table tbl);
extern o_fill_replace_table	O_shape_get_replace_table(o_shape shp);

/* ---------------------------------------------------------------------------
// 								shape attributes 
// -------------------------------------------------------------------------*/

#define SHAPE_END_TOKEN				0
#define SHAPE_HIDE_TOKEN			1
#define SHAPE_SHOW_TOKEN			2
#define SHAPE_PEN_COLOR_TOKEN		3
#define SHAPE_PEN_MODE_TOKEN		4
#define SHAPE_PEN_WIDTH_TOKEN		5
#define SHAPE_PEN_HEIGHT_TOKEN		6
#define SHAPE_FILL_COLOR_TOKEN		7
#define SHAPE_FILL_MODE_TOKEN		8
#define SHAPE_XY_TOKEN				9
#define SHAPE_FONT_SPACING_TOKEN		10
#define SHAPE_FONT_SIZE_TOKEN			11
#define SHAPE_FONT_LINE_SPACING_TOKEN	12
#define SHAPE_FONT_TOKEN				13
#define SHAPE_LINE_VECTOR_TOKEN			14
#define SHAPE_ROUND_TOKEN				15
#define SHAPE_SIZE_TOKEN				16
#define SHAPE_ALIGN_MODE_TOKEN			17
#define SHAPE_PATTERN_TOKEN				18
#define SHAPE_PIXMAP_TOKEN				19
#define SHAPE_PIXMAP_MODE_TOKEN			20
#define SHAPE_POLY_TOKEN				21
#define SHAPE_TEXT_TOKEN				22
#define SHAPE_FONT_ANGLE_TOKEN           23
#define SHAPE_FONT_RATIO_TOKEN           24
#define SHAPE_FONT_BG_TRANSPARENCY_TOKEN 25

#define SHORT_TO_CHAR(_n)			((unsigned)(_n)/256),((_n) % 256)
#define LONG_TO_CHAR(_l)            ((unsigned long)(_l)/16777216), (((unsigned long)(_l)/65536)%256), (((unsigned long)(_l)/256)%256), ((unsigned long)(_l)%256)
#define FLOAT_TO_CHAR(_f)           LONG_TO_CHAR((unsigned long)((_f) * 1000.0))

#define SHAPE_END 					SHAPE_END_TOKEN
#define SHAPE_HIDE 					SHAPE_HIDE_TOKEN
#define SHAPE_SHOW 					SHAPE_SHOW_TOKEN

#define SHAPE_PEN_COLOR(_b)			SHAPE_PEN_COLOR_TOKEN,  (_b)
#define SHAPE_PEN_MODE(_b)			SHAPE_PEN_MODE_TOKEN,  (_b)
#define SHAPE_PEN_WIDTH(_b)			SHAPE_PEN_WIDTH_TOKEN,  (_b)
#define SHAPE_PEN_HEIGHT(_b)		SHAPE_PEN_HEIGHT_TOKEN, (_b)
#define SHAPE_FILL_COLOR(_b)		SHAPE_FILL_COLOR_TOKEN, (_b)
#define SHAPE_FILL_MODE(_b)			SHAPE_FILL_MODE_TOKEN,  (_b)

#define SHAPE_XY(_x,_y)				SHAPE_XY_TOKEN,SHORT_TO_CHAR(_x),SHORT_TO_CHAR(_y)

#define SHAPE_FONT_SPACING(_b)		SHAPE_FONT_SPACING_TOKEN,		(_b)
#define SHAPE_FONT_SIZE(_s)			SHAPE_FONT_SIZE_TOKEN, SHORT_TO_CHAR(_s)
#define SHAPE_FONT_LINE_SPACING(_b)	SHAPE_FONT_LINE_SPACING_TOKEN,	(_b)
#define SHAPE_FONT_ANGLE(_f)        SHAPE_FONT_ANGLE_TOKEN, FLOAT_TO_CHAR(_f)
#define SHAPE_FONT_RATIO(_f)        SHAPE_FONT_RATIO_TOKEN, FLOAT_TO_CHAR(_f)
#define SHAPE_FONT_BG_TRANSPARENCY(_b) SHAPE_FONT_BG_TRANSPARENCY_TOKEN, (_b)
#define SHAPE_FONT(_id)				SHAPE_FONT_TOKEN,	SHORT_TO_CHAR(_id)

#define SHAPE_LINE_VECTOR(_vx,_vy)	SHAPE_LINE_VECTOR_TOKEN,SHORT_TO_CHAR(_vx),SHORT_TO_CHAR(_vy)
#define SHAPE_ROUND(_h,_v)			SHAPE_ROUND_TOKEN,SHORT_TO_CHAR(_h),SHORT_TO_CHAR(_v)
#define SHAPE_SIZE(_w,_h)			SHAPE_SIZE_TOKEN,SHORT_TO_CHAR(_w),SHORT_TO_CHAR(_h)

#define SHAPE_ALIGN_MODE(_b)		SHAPE_ALIGN_MODE_TOKEN,  (_b)
#define SHAPE_PATTERN(_id)			SHAPE_PATTERN_TOKEN,  SHORT_TO_CHAR(_id)
#define SHAPE_PIXMAP(_id)			SHAPE_PIXMAP_TOKEN,  SHORT_TO_CHAR(_id)
#define SHAPE_PIXMAP_MODE(_b)		SHAPE_PIXMAP_MODE_TOKEN,  (_b)
#define SHAPE_POLY(_id)				SHAPE_POLY_TOKEN,	SHORT_TO_CHAR(_id)
#define SHAPE_TEXT(_id)				SHAPE_TEXT_TOKEN,	SHORT_TO_CHAR(_id)

extern void 			O_shape_set_attributes(o_shape shp, const char * attributes);

/* ---------------------------------------------------------------------------
// 								BOX SHAPES
// -------------------------------------------------------------------------*/


extern void O_box_shape_set_size(o_box_shape bs, o_pixel_size width, o_pixel_size height);
extern void O_box_shape_set_width(o_box_shape bs, o_pixel_size width);
extern void O_box_shape_set_height(o_box_shape bs, o_pixel_size height);

extern void O_box_shape_set_rect(o_box_shape bs, const o_rect *rect);

extern int O_box_shape_get_width(o_box_shape bs);
extern int O_box_shape_get_height(o_box_shape bs);

/* ---------------------------------------------------------------------------
// 								ROUND BOX SHAPES
// -------------------------------------------------------------------------*/

extern void O_round_box_shape_set_round(o_round_box_shape rbs, o_pixel_size round_width, o_pixel_size round_height);

/* ---------------------------------------------------------------------------
// 								TEXT SHAPES
// -------------------------------------------------------------------------*/

extern void 		O_txt_shape_set_text(o_txt_shape ts, zero const char *txt);
extern void 		O_txt_shape_set_text_from_resource(o_txt_shape ts, int id); 	
extern void 		O_txt_shape_set_text_static(o_txt_shape ts, zero const char * static_text); 	
extern char * 		O_txt_shape_get_text(o_txt_shape ts);

extern void 		O_txt_shape_set_font(o_txt_shape ts, const o_font *fnt); 		
extern o_font * 	O_txt_shape_get_font(o_txt_shape ts);
extern void 		O_txt_shape_set_font_from_resource(o_txt_shape ts, int id); 	

extern void 		O_txt_shape_set_font_spacing(o_txt_shape ts, o_pixel_size spacing);
extern o_pixel_size O_txt_shape_get_font_spacing(o_txt_shape ts); 

extern void 		O_txt_shape_set_font_size(o_txt_shape ts, o_pixel_size size);
extern o_pixel_size O_txt_shape_get_font_size(o_txt_shape ts); 

extern void			O_txt_shape_set_font_ratio(o_txt_shape ts, float ratio);
extern float		O_txt_shape_get_font_ratio(o_txt_shape ts);

extern void 		O_txt_shape_set_font_angle(o_txt_shape ts, float angle);
extern float		O_txt_shape_get_font_angle(o_txt_shape ts);


extern void 		O_txt_shape_set_font_line_spacing(o_txt_shape ts, o_pixel_size spacing);
extern o_pixel_size	O_txt_shape_get_font_line_spacing(o_txt_shape ts);



/* ---------------------------------------------------------------------------
// 								ICON SHAPES
// -------------------------------------------------------------------------*/

extern void 			O_icon_shape_set_pixmap(o_icon_shape is, zero const o_pixmap *pxmp);
extern o_pixmap *		O_icon_shape_get_pixmap(o_icon_shape is);
extern void				O_icon_shape_set_pixmap_mode(o_icon_shape is, o_pixmap_mode mode);
extern o_pixmap_mode	O_icon_shape_get_pixmap_mode(o_icon_shape is);
extern void				O_icon_shape_set_pixmap_from_resource(o_icon_shape is, int id);


/* ---------------------------------------------------------------------------
// 								LINE SHAPES
// -------------------------------------------------------------------------*/


extern void	O_line_shape_set_coordinates(o_line_shape ls, int x0, int y0, int x1, int y1);
extern void O_line_shape_set_vx(o_line_shape ls, int vx);
extern void O_line_shape_set_vy(o_line_shape ls, int vy);
extern void O_line_shape_set_vector(o_line_shape ls, int vx, int vy);

extern int	O_line_shape_get_vx(o_line_shape ls);
extern int	O_line_shape_get_vy(o_line_shape ls);

/* ---------------------------------------------------------------------------
// 								polygon shapes for uims
// -------------------------------------------------------------------------*/

extern void	O_poly_shape_set_polygon(o_poly_shape ps, o_polygon_element *plgn);
extern void O_poly_shape_set_polygon_from_resource(o_poly_shape ps, int id);
extern o_polygon_element * O_poly_shape_get_polygon(o_poly_shape ps);

/* ---------------------------------------------------------------------------
// 								OSD
// -------------------------------------------------------------------------*/

extern void				O_background_fill(int color);
extern void				O_background_off(void);
extern void				O_background_pixmap(const o_pixmap *pxmp);

LIB o_gadget *	O_gadget_new_from_resource(int resource_id);
LIB o_gadget *	O_gadget_new(int class_id, int gadget_id, void * desc);
LIB void 		O_gadget_delete(o_gadget * root);
LIB void 		O_gadget_activate(o_gadget * root);
LIB void 		O_gadget_deactivate(o_gadget * root);
LIB void 		O_gadget_set_focus(o_gadget * next);
LIB void		O_key_dispatch(o_message * msg);
LIB void		O_smart_broadcast(o_message * msg);
LIB void		O_xy_interactive_dispatch(o_message * msg);
LIB void		O_ui_interactive_dispatch(o_message * msg);

#endif /* __O_UIMS_H__ */
#ifndef __O_XYMAN_H__
#define __O_XYMAN_H__


/*
  O_xyman_rel_move, O_xyman_abs_move, and O_xyman_set_button functions
  only work for the device id =0, i.e., XYMAN_FAKE device.
*/
extern void O_xyman_rel_move (int dx, int  dy);
extern void O_xyman_abs_move (int x, int y);
extern void O_xyman_set_button(int button_info);

/*
  O_xyman_attach_cursor is deprecated, replaced by O_xyman_set_cursor.
*/
extern int  O_xyman_attach_cursor(bool att);

extern int  O_xyman_get_type(int device);
extern char* O_xyman_get_subtype(int device);
extern int  O_xyman_position (o_xy_but_state *xyp);

#endif /* __O_XYMAN_H__ */
#ifndef __O_TOOLBOX_H__
#define __O_TOOLBOX_H__


typedef struct {
	o_palette		colors;
	unsigned short	first_color;
	unsigned short	nb_colors;
	int				color_model;
} o_palette_info;

extern bool O_palette_set_from_resource(ID id);
extern o_resource_chunk O_rm_attach_module(void *module);
extern void O_rm_detach_module(void *module);

#endif /* __O_TOOLBOX_H__ */
 
#ifndef __O_USRPRF_H__
#define __O_USRPRF_H__

extern int O_user_get_profile (int user_number, const char *property_name, char *buffer, int buf_size);
extern int SU_user_set_profile (int user_number, const char *property_name, const zero char *value);

#endif /* __O_USRPRF_H__ */
#ifndef __O_RECT_H__
#define __O_RECT_H__


extern int O_rect_width(const o_rect *);
extern int O_rect_height(const o_rect *);
extern void O_rect_change_size(o_rect * , o_pixel_size width, o_pixel_size height);
extern void O_rect_set( o_rect * , int x0, int y0, int x1, int y1);
extern void O_rect_move( o_rect *, int x, int y);
extern void O_rect_move_rel( o_rect *, int dx, int dy);
extern unsigned int  O_rect_area(const o_rect *);
extern bool O_rect_do_intersect(const o_rect *, const o_rect *);
extern bool O_rect_equal(const o_rect * , const o_rect * );
extern bool O_rect_is_empty(const o_rect *);

extern bool O_rect_intersection(o_rect * dest, const o_rect * , const o_rect * );
extern bool O_rect_union(o_rect * dest, const o_rect * , const o_rect * );
extern bool O_rect_sub(o_rect * dest, const o_rect * , const o_rect * );

extern void O_rect_copy(o_rect * dest, const o_rect * source );
extern void O_rect_copy_order(o_rect * dest, const o_rect * source );

#endif /* __O_RECT_H__ */
#ifndef __O_CTLMSG_H__
#define __O_CTLMSG_H__

typedef enum
{
	MSG_TYPE_QUIT	= 3,			/* Ask applications to quit */

	MSG_TYPE_KEYGEN_DONE = 9,		/* Key Generation Done */
	MSG_TYPE_KEYGEN_FAIL,			/* Key Generation Failed */
	MSG_TYPE_KEYGEN_CALLBACK,		/* Key Generation Callback */

	MSG_TYPE_MAXIMIZE,				/* Application can take focus now */
	MSG_TYPE_DIRECTORY_AVAILABLE,	/* Application can load data */


	MSG_TYPE_STATION_CONTROL = 18,	/* Station Control Report */
	MSG_TYPE_STATION_STATUS	= 19,	/* Station Status Report */

	MSG_TYPE_STARTUP = 32,		/* Startup Application Report */

	MSG_TYPE_STATION_RECORD	= 100,	/* record message type */
	MSG_TYPE_STATION_PROGRAM_SPEED = 101,		/* playback speed message type */
	MSG_TYPE_STATION_PROGRAM_POSITION = 102,	/* playback position */
	MSG_TYPE_STATION_PROGRAM_EOF = 103,		/* playback reached end of file */

	MSG_TYPE_HDCP_STATE = 200
} o_ctl_msg_type;

/* CA status constants */
#define CLEAR_AND_RUNNING 0
#define SCRAMBLED_AND_RUNNING 1
#define CLEAR_AND_NOT_RUNNING 2
#define SCRAMBLED_AND_NOT_RUNNING 3
#define C_C_STREAM_RUNNING 40
#define C_S_STREAM_RUNNING 41
#define C_C_STREAM_WAITING 42
#define C_S_STREAM_WAITING 43

#define INFO_QUIT_REASON	info.l[0]
 
typedef enum {
	NEW_APPLICATION_QUIT_REASON = 1,
	BATCH_SCHEDULED_QUIT_REASON = 2,
	USER_REQUEST_QUIT_REASON    = 3,
	SYSTEM_REQUEST_QUIT_REASON	= 4
} o_quit_reason;

/* For start-up application: */

#define SUA_STATUS              info.l[0]

typedef enum { 
        SUA_FAILURE = 0,
        SUA_SUCCESS = 1,
        SUA_SUCCESS_BUT_REBOOT = 2
} o_sua_status;


#endif /* __O_CTLMSG_H__ */
#ifndef	__O_MSG_H__
#define	__O_MSG_H__




#define O_msg_class(_msg) ((_msg)->msg_class)
#define O_msg_type(_msg)  ((_msg)->type)


/* With key down,up and repeat messages */
#define INFO_KEY			info.l[0]
#define INFO_DEVICE			info.l[1]

/* With NEW messages */
#define INFO_RESOURCE		info.vfp[0]


/* With smart change messages */
#define INFO_SMART_ID		info.l[0]
#define INFO_SMART_VALUE	info.l[1]

/* With get and lost focus messages */
#define INFO_FOCUS_NEXT		info.vfp[1]
#define INFO_FOCUS_PREVIOUS	info.vfp[0]


/* XY pointing device related */
#define INFO_X				info.s[0]
#define INFO_Y				info.s[1]
#define INFO_XY_DEVICE		info.s[2]
#define INFO_BUTTON			info.s[3]


/* with CALLBACK messages */
#define INFO_CALLBACK_GADGET info.vfp[0]
#define INFO_CALLBACK 	type



extern int			O_post_message(const o_message *);




#endif	/* __O_MSG_H__ */
#ifndef	__O_TIMER_H__
#define	__O_TIMER_H__

/*
	the time out message :

class	 : MSG_CLASS_TIMER
type 	 : MSG_TYPE_TIMER_OUT
contents : INFO_TIMER_TAG = timer tag.

*/

/* --------------------------------------------------------------------------
 *					message types for class MSG_CLASS_TIMER
 * --------------------------------------------------------------------------
 */

#define MSG_TYPE_TIME_OUT			1

#define	OPTV_TIMER_OUT				MSG_TYPE_TIME_OUT

/* ---------------------------------------------------------------------------
 *							timer message fields
 * ---------------------------------------------------------------------------
 */

typedef o_handle      o_timer;
 
#define	INFO_TIMER_TAG	info.l[1]

extern o_timer			O_timer_new( int tag );
extern int				O_timer_start( o_timer timer, unsigned int time );
extern int				O_timer_stop( o_timer timer );
extern int 				O_timer_del( o_timer timer );

extern o_timer			O_message_get_timer( const o_message * );

/*----------------------------------------------------------------------------*/

#endif /* __O_TIMER_H__ */
#ifndef __O_WHO_H__
#define __O_WHO_H__

typedef enum {
	DONT_KNOW_USER,
	PROBABLE_USER,
	PROVED_USER
} o_who_status;

typedef int o_who;

extern size_t 			O_who_number_of_users(void);
extern o_who_status		O_who_status_set(o_who_status st);
extern o_who_status		O_who_is_watching(o_who *who, o_who_status status_goal);


#endif /* __O_WHO_H__ */
#ifndef __O_NEWOSD_H__
#define __O_NEWOSD_H__


extern bool             O_display_set_region(o_rect *bounds);
extern void             O_display_get_region(o_rect *bounds);

#endif /* __O_NEWOSD_H__ */
#ifndef __O_ANTIALIAS_H__
#define __O_ANTIALIAS_H__



#ifndef __T_ANTIALIAS_H__
#define __T_ANTIALIAS_H__


typedef o_handle o_font_mapping_table;

#endif /* __T_ANTIALIAS_H__ */

/*-----------------------------------------------------------------------------
 *                                 txt_shape anti-aliased functions.
 *-----------------------------------------------------------------------------*/

extern bool             O_txt_shape_get_font_bg_transparency(o_txt_shape);
extern void             O_txt_shape_set_font_bg_transparency(o_txt_shape, bool transparency);

extern o_font_mapping_table O_font_mapping_table_new(size_t n, const o_color *list);
extern void             O_font_mapping_table_delete(o_font_mapping_table tbl);
extern void             O_font_mapping_table_set(o_font_mapping_table tbl, size_t n, const o_color *list);
extern o_color          O_font_mapping_table_get(o_font_mapping_table tbl, o_color from);

extern void             O_txt_shape_set_font_mapping_table(o_txt_shape shape, o_font_mapping_table tbl);
extern o_font_mapping_table O_txt_shape_get_font_mapping_table(o_txt_shape shape);

extern bool             O_palette_create_intermediate(o_color bg, o_color fg, int nb, o_color *index);

extern bool             O_palette_compute_intermediate(o_color bg, o_color fg, int nb, o_color *index);

#endif /* __O_ANTIALIAS_H__ */
#ifndef __O_REGION_H__
#define __O_REGION_H__
 
#ifndef __T_REGION_H__
#define __T_REGION_H__

/* typedefs for the regions */
typedef int     o_region;

typedef enum {
    OSD_SYSTEM_REGION,
    OSD_DEVICE_REGION,
    OSD_MIRROR_REGION
} o_region_location_type;

/* error codes for the regions */
#define ERROR_REGION_OUT_OF_RANGE            -1
#define ERROR_REGION_CANNOT_SHOW             -2
#define ERROR_REGION_INVALID_TARGET          -3
#define ERROR_REGION_OUT_OF_SYSTEM_RESOURCES -4
#define ERROR_REGION_OUT_OF_DEVICE_RESOURCES -5
#define ERROR_REGION_INVALID_ARGUMENTS       -6
#define ERROR_REGION_INVALID_HANDLE          -7

#endif /* __T_REGION_H__ */

extern o_region O_region_new (int device, int group, o_rect *region, int depth,
                       o_region_location_type);
extern int O_region_show (o_region);
extern void O_region_mirror (o_region);

extern void O_region_background_fill (o_region, o_color color);
extern void O_region_background_off (o_region);
extern void O_region_background_pixmap (o_region, const o_pixmap *);

extern bool O_region_set_palette(o_region, const o_color_def *palette,
                                 int model, int first, int nb);
extern bool O_region_get_palette(o_region, o_color_def *palette, int model,
                                 int first, int nb);
extern void O_region_set_transparency(o_region, unsigned int level );
extern unsigned int O_region_get_transparency(o_region);

extern void O_region_delete (o_region);
extern bool O_region_get_auto_update (o_region);
extern int O_region_get_count(void);
extern o_region O_region_get_handle (int);
extern void O_region_get_origin (o_region, short *x, short *y);
extern o_gadget *O_region_get_root (o_region);
extern void O_region_hide (o_region);
extern void O_region_partial_update (o_region);
extern void O_region_set_auto_update (o_region, bool value);
extern void O_region_set_origin (o_region, int x, int y);
extern void O_region_set_root (o_region, zero o_gadget *);
extern void O_region_update (o_region);
extern void O_region_update_rectangle_now (o_region, const o_rect *);
extern void O_region_set_device_target (o_region, o_region);
extern o_region O_region_get_device_target (o_region);
extern o_gadget *O_region_gadget_search(o_region, int what);

extern bool O_region_palette_create_intermediate (o_region,
                                                  o_color bg, o_color fg,
                                                  int nb, o_color *index);
extern bool O_region_palette_compute_intermediate (o_region,
                                                   o_color bg, o_color fg,
                                                   int nb, o_color *index);

#endif /* __O_REGION_H__ */
#ifndef __O_EXTMSG_H__
#define __O_EXTMSG_H__

/* ---------------------------------------------------------------------------
// 							Extended Message
// -------------------------------------------------------------------------*/

extern int O_ui_get_extended_event(unsigned short index, unsigned char *ext_msg, unsigned short *ext_msg_size);

#define MSG_TYPE_EXTENDED_MESSAGE 65535

#endif /* __O_EXTMSG_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __UIMS_TB_H__ */

#ifndef __APPSTR_TB_H__
#define __APPSTR_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_locate_module_in_flash, ARG_LIST  ARG_POINTER ARG_POINTER )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 5, f##_token)

#define appstr_tb_number 5

OPENTV_F(RET_1, O_locate_module_in_flash, ARG_LIST  ARG_POINTER ARG_POINTER )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_APPSTR_H__
#define __O_APPSTR_H__

extern void *O_locate_module_in_flash (char *appl_name, char *module_name);

#endif /* __O_APPSTR_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __APPSTR_TB_H__ */

#ifndef __UNICODE_TB_H__
#define __UNICODE_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_0, O_unitxt_shape_set_text, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_unitxt_shape_get_text, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_text_static, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_unitxt_shape_set_text_from_resource, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_font, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_font_spacing, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_unitxt_shape_get_font_spacing, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_font_line_spacing, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_unitxt_shape_get_font_line_spacing, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrcat, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrncat, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrcpy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrncpy, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrstr, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrrchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrlen, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_unistrcmp, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrncmp, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrcspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrpbrk, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrdup, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_unitxt_shape_set_text_direction, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_unisprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_1, O_univsprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unidsprintf, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 6, f##_token)

#define unicode_tb_number 6

OPENTV_F(RET_0, O_unitxt_shape_set_text, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_unitxt_shape_get_text, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_text_static, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_unitxt_shape_set_text_from_resource, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_font, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_font_spacing, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_unitxt_shape_get_font_spacing, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_unitxt_shape_set_font_line_spacing, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_unitxt_shape_get_font_line_spacing, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrcat, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrncat, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrcpy, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrncpy, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrstr, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrrchr, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrlen, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_unistrcmp, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrncmp, ARG_LIST  ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_unistrcspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrpbrk, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrspn, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unistrdup, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_unitxt_shape_set_text_direction, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_unisprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_ELLIPSIS )
OPENTV_F(RET_1, O_univsprintf, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_unidsprintf, ARG_LIST  ARG_POINTER ARG_ELLIPSIS )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef	__O_UNITXT_H__
#define	__O_UNITXT_H__

/* WARNING: this definition must match that in unistr/unistringx.h
 */
typedef unsigned short	o_unichar;

/* FIXME: the following definition should be put in
 * o_res_id.h
 */
typedef o_unichar o_unichar_array[];
#define o_unichar_array_ID  7

/* The following O_unitxt_shape_*() routines are for setting/getting
 * the text, etc. in Unicode text shape gadgets.  See uims/utxt_shp.c.
 */
typedef unsigned long	o_unitxt_shape; 

extern void 		O_unitxt_shape_set_text(o_unitxt_shape, o_unichar *);
extern o_unichar   *O_unitxt_shape_get_text(o_unitxt_shape);

extern void 		O_unitxt_shape_set_text_static(o_unitxt_shape, o_unichar *);
extern void 		O_unitxt_shape_set_text_from_resource(o_unitxt_shape, int);

extern void 		O_unitxt_shape_set_font(o_unitxt_shape, int);
extern void 		O_unitxt_shape_set_font_spacing(o_unitxt_shape, int);
extern o_pixel_size	O_unitxt_shape_get_font_spacing(o_unitxt_shape);

extern void 		O_unitxt_shape_set_font_line_spacing(o_unitxt_shape, int);
extern int	 		O_unitxt_shape_get_font_line_spacing(o_unitxt_shape);


/* The following O_unistr*() routines are for manipulating
 * Unicode text strings.  See unistr/unistring.c.
 */

/* ANSI Interface */
extern o_unichar	*O_unistrcat(o_unichar *str_a, const o_unichar *str_b);
extern o_unichar	*O_unistrncat(o_unichar *str_a, const o_unichar *str_b, size_t len);
extern o_unichar	*O_unistrcpy(o_unichar *str_a, const o_unichar *str_b);
extern o_unichar	*O_unistrncpy(o_unichar *str_a, const o_unichar *str_b, size_t len);
extern o_unichar	*O_unistrstr(const o_unichar *str_a, const o_unichar *match);
extern o_unichar 	*O_unistrchr(const o_unichar *str_a, int match_ch);
extern o_unichar	*O_unistrrchr(const o_unichar *str_a, int match_ch);
extern size_t		O_unistrlen(const o_unichar *str_a);

extern int			O_unistrcmp(const o_unichar *str_a, const o_unichar *str_b);
extern int			O_unistrncmp(const o_unichar *str_a, const o_unichar *str_b, size_t len);

/* Extended Interface */
extern size_t		O_unistrcspn(const o_unichar * str_a, const o_unichar * str_b);
extern o_unichar	*O_unistrpbrk(const o_unichar * str_a, const o_unichar * str_b);
extern size_t 		O_unistrspn(const o_unichar * str_a, const o_unichar * str_b);
extern o_unichar	*O_unistrdup(const o_unichar * str_a); 

extern void 		O_unitxt_shape_set_text_direction(o_unitxt_shape, int direction);
extern int 			O_unisprintf(o_unichar * buffer, const char * format,...);
extern int 			O_univsprintf(o_unichar * s, const char * format, void * arg);
extern o_unichar *	O_unidsprintf(const char * format,...);

#endif	/* __O_UNITXT_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __UNICODE_TB_H__ */


#ifndef __DVB_SI_TB_H__
#define __DVB_SI_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_current_service_get_ids, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_bouquet_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_network_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_service_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_event_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_transport_get_delivery_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_num_items, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_item, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_find_from_ids, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_num_descs, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_descriptor, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_dvb_handle_free, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_object_get_state, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_object_get_type, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_tsl_add_entry, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_tsl_remove_entry, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tsl_get_num_entries, ARG_LIST    )
OPENTV_F(RET_1, O_tsl_get_transport_stream, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_tsl_search_by_ids, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_allocate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_enter_transition, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_exit_transition, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_find_channel, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_find_ids, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_channel, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_flags, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_handle, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_ids, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_num_services, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_service_info, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_insert_entry, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_reallocate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_remove_entry, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_search, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_store, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_list_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_list_data, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_control, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_svl_manage, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_retrieve_by_id, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_retrieve_by_name, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_update_entry, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_name_free_svl, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_get_svl_id, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_use_svl, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_set_default_language, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_dvb_get_actual_sdt_ids, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_dvb_notify_actual_nit_changes, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_dvb_notify_actual_sdt_changes, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_ids, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_network_check_against_tsl, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_name_get_default_language, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_get_track_nbs, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_get_tracks, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_set_preferred_audio_format, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_get_preferred_audio_format, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_get_track_data_format, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_stub4, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_stub5, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_stub6, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_stub7, ARG_LIST    )
OPENTV_F(RET_0, O_si_use_pipe, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_si_get_pipe, ARG_LIST    )
OPENTV_F(RET_1, O_svl_update_flags, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_extended_search, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_sort, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_svl_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_8, ARG_LIST    )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 7, f##_token)

#define dvb_si_tb_number 7

OPENTV_F(RET_1, O_current_service_get_ids, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_bouquet_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_network_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_service_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_event_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_transport_get_delivery_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_num_items, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_item, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_find_from_ids, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_num_descs, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_descriptor, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_dvb_handle_free, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_object_get_state, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_object_get_type, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(SU_RET_1, SU_tsl_add_entry, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_tsl_remove_entry, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_tsl_get_num_entries, ARG_LIST    )
OPENTV_F(RET_1, O_tsl_get_transport_stream, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_tsl_search_by_ids, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_allocate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_enter_transition, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_exit_transition, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_find_channel, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_find_ids, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_channel, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_flags, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_handle, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_ids, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_num_services, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_service_info, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_insert_entry, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_reallocate, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_remove_entry, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_search, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_store, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_list_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_get_list_data, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_svl_control, ARG_LIST  ARG_DONT_CARE ARG_ZERO_POINTER )
OPENTV_F(RET_1, O_svl_manage, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_retrieve_by_id, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_retrieve_by_name, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_update_entry, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_name_free_svl, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_get_svl_id, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_use_svl, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_set_default_language, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_dvb_get_actual_sdt_ids, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_dvb_notify_actual_nit_changes, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_dvb_notify_actual_sdt_changes, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_dvb_object_get_ids, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_network_check_against_tsl, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_dvb_name_get_default_language, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_get_track_nbs, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_get_tracks, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_set_preferred_audio_format, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_get_preferred_audio_format, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_get_track_data_format, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_1, O_dvb_name_stub4, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_stub5, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_stub6, ARG_LIST    )
OPENTV_F(RET_1, O_dvb_name_stub7, ARG_LIST    )
OPENTV_F(RET_0, O_si_use_pipe, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_si_get_pipe, ARG_LIST    )
OPENTV_F(RET_1, O_svl_update_flags, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_svl_extended_search, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_svl_sort, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_0, O_dummy_svl_0, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_1, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_2, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_3, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_4, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_5, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_6, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_7, ARG_LIST    )
OPENTV_F(RET_0, O_dummy_svl_8, ARG_LIST    )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef	__O_EPG_H__
#define	__O_EPG_H__




/*----------------------------------------------------------------------------
  Handles from the current program
----------------------------------------------------------------------------*/
extern int O_current_service_get_ids(unsigned short *onid,
                                     unsigned short *tsid,
                                     unsigned short *sid);

extern
o_dvb_handle_state	O_bouquet_get_info( o_dvb_handle bhandle, 
									   o_dvb_object_info * pinfo);



extern
o_dvb_handle_state O_network_get_info( o_dvb_handle nhandle, 
									  o_dvb_object_info * pinfo);


/*--------------------------------------------------------------------------
  traversal from service handle 
----------------------------------------------------------------------------*/


extern
o_dvb_handle_state  O_service_get_info( o_dvb_handle svc_handle,
									  o_dvb_service_info * pinfo);


extern 
o_dvb_handle_state	O_event_get_info( o_dvb_handle evt_handle,
									 o_dvb_event_info *pinfo);

extern
o_dvb_handle_state O_dvb_transport_get_delivery_info(o_dvb_handle ts_handle,
                                                     o_ts_desc_t *info );

/*---------------------------------------------------------------------------
  general functions for all objects
----------------------------------------------------------------------------*/


/*
 * These can be used to derive a:
 * -transport stream handle from a NIT handle
 * -bouquet transport stream handle from a BAT handle
 * -service handle from a SDT handle
 * -present/following event handle from a service handle (index 0 = present
 *    1 = following)
 */
extern
o_dvb_handle_state O_dvb_object_get_num_items(o_dvb_handle parent,
                                             o_dvb_handle_type object_type,
                                             size_t *nbelmts );
extern
o_dvb_handle_state O_dvb_object_get_item(o_dvb_handle parent,
                                        o_dvb_tag object_private,
                                        o_dvb_handle_type object_type,
                                        int index,
                                        o_dvb_handle *handle);

/*
 * This can be used to get a handle on a NIT, BAT, SDT, NIT transport stream,
 * service, or event present/following based on its ids.
 */
extern
o_dvb_handle_state O_dvb_object_find_from_ids(o_dvb_tag object_private,
                                o_dvb_object_id_t *object,
                                o_dvb_handle *handle);

/*
 * This function is used to get at descriptors of a
 * NIT, BAT, SDT, NIT transport stream, bouquet transport stream,
 * service, or event present/following.
 */
extern	
o_dvb_handle_state O_dvb_object_get_num_descs( o_dvb_handle handle,
                                              unsigned char tag,
                                              int *dnum);

extern
o_dvb_handle_state O_dvb_object_get_descriptor(o_dvb_handle handle, 
                                               unsigned char tag,
                                               unsigned char **pdest_ptr,
                                               int *plen);

extern void O_dvb_handle_free(o_dvb_handle	handle );

extern o_dvb_handle_state O_dvb_object_get_state( o_dvb_handle	handle );

extern o_dvb_handle_type O_dvb_object_get_type( o_dvb_handle handle);

/*---------------------------------------------------------------------------
  Transport stream library
----------------------------------------------------------------------------*/

extern int SU_tsl_add_entry(o_ts_desc_t *new);
extern int SU_tsl_remove_entry(unsigned short onid, unsigned short tsid);
extern int O_tsl_get_num_entries(void);
extern int O_tsl_get_transport_stream(int ts_index, o_ts_desc_t *ts_desc);
extern int O_tsl_search_by_ids(unsigned short onid, unsigned short tsid);

#endif /* __O_EPG_H__ */



#ifndef __O_SVL_H__
#define __O_SVL_H__

#define MSG_CLASS_SVL					MSG_CLASS_SI
#define O_DVB_OBJECT_SEARCH_RETRY_NOW	O_DVB_OBJECT_FIND_RETRY_NOW

typedef o_handle o_svl_handle;

typedef unsigned int o_svl_tag;
 
typedef enum  {
    O_SVL_NOT_OWNER = -2,
    O_SVL_NON_EXISTENT = -1,
    O_SVL_TRANSITION_SUCCESS
}  o_svl_transition_status;
 
typedef enum  {
    O_SVL_SEARCH_FOR_FIRST,
    O_SVL_SEARCH_FOR_PREVIOUS,
    O_SVL_SEARCH_FOR_NEXT,
    O_SVL_SEARCH_FOR_LAST
}  o_svl_search_direction;
 
typedef enum  {
    O_SVL_ENTRY_CANNOT_INSERT = -5,
    O_SVL_BAD_ARGUMENT = -4,
    O_SVL_ENTRY_NOT_FOUND = -3,
    O_SVL_ENTRY_NON_AVAILABLE = -2,
    O_SVL_ENTRY_NOT_ACCESSIBLE = -1,
    O_SVL_ENTRY_FOUND = 0
}  o_svl_error_cond;

typedef struct  {
    int svc_index;
    o_svl_error_cond cond;
}  o_svl_search_svc_info;
 
typedef struct  {
    unsigned long svl_service_flags;
    size_t data_length;
    void *private_data;
    unsigned short service_id;
    unsigned short transport_stream_id;
    unsigned short original_network_id;
    unsigned short channel_key;
}  o_svl_service_info;

typedef struct {
    o_handle handle;
    o_dvb_handle_state state;
}  o_dvb_handle_info;

typedef struct  {
    size_t max_nb_entries;
    o_date expiration;
    o_mode permissions;
    unsigned short list_id;
    char name[OTV_MAX_FILE_NAME_LENGTH+1];
}  o_svl_info;
 
extern o_svl_handle O_svl_allocate(size_t max_nb_entries,
    size_t max_private_data_length, unsigned short list_id, o_svl_tag tag,
    char *name, o_mode permissions, o_date expiration);
 
extern o_svl_transition_status O_svl_enter_transition(o_svl_handle svl_handle);
 
extern o_svl_transition_status O_svl_exit_transition(o_svl_handle svl_handle);
 
extern o_dvb_handle_state O_svl_find_channel(o_svl_handle svl_handle,
    unsigned short ch_key, int *svc_index );
 
extern o_dvb_handle_state O_svl_find_ids(o_svl_handle svl_handle,
    unsigned short service_id, unsigned short transport_stream_id,
    unsigned short original_network_id, int *svc_index);
 
extern o_dvb_handle_state O_svl_get_channel(o_svl_handle svl_handle, int svc_index,
    unsigned short *ch_key, o_svl_error_cond *error);
 
extern o_dvb_handle_state O_svl_get_flags(o_svl_handle svl_handle, int svc_index,
    unsigned long *flags, o_svl_error_cond *error);
 
extern o_dvb_handle_state O_svl_get_handle(o_svl_handle svl_handle, int svc_index,
    o_dvb_tag tag, o_dvb_handle_info *svc_handle_info);
 
extern o_dvb_handle_state O_svl_get_ids(o_svl_handle svl_handle, int svc_index,
    unsigned short *svid, unsigned short *tsid, unsigned short *onid,
    o_svl_error_cond *error);
 
extern o_dvb_handle_state O_svl_get_num_services(o_svl_handle svl_handle,
    int *nb_services);
 
extern o_dvb_handle_state O_svl_get_service_info(o_svl_handle svl_handle,
    int svc_index, o_svl_service_info *svc_info, o_svl_error_cond *error);
 
extern o_dvb_handle_state O_svl_insert_entry(o_svl_handle svl_handle,
    o_svl_service_info *service_info, int svc_index, o_svl_error_cond *error);
 
extern o_dvb_handle_state O_svl_reallocate(o_svl_handle svl_handle,
    size_t max_nb_entries);
 
extern o_dvb_handle_state O_svl_remove_entry(o_svl_handle svl_handle, int svc_index,
    o_svl_error_cond *error );
 
extern o_dvb_handle_state O_svl_search(o_svl_handle svl_handle,
    int current_svc_index, o_svl_search_direction direction,
    unsigned long svc_flags, char *fcn_name,  void *filter,
    o_svl_search_svc_info *info);
 
extern int O_svl_store(o_svl_handle svl_handle, size_t buffer_size, void *buffer);
 
extern o_dvb_handle_state O_svl_get_list_info(o_svl_handle svl_handle, 
    size_t *max_pd_length, o_uid *prod_id, o_uid *app_id, o_svl_info *info );
 
extern int O_svl_get_list_data( char *service_list_filename, size_t max_length,
     void *buffer);

/* ffr  06-06-2001  Allow for NULL in parameter 'args'. */
extern o_dvb_handle_state O_svl_control(o_svl_handle svl_handle, zero void *args);
 
extern o_svl_handle O_svl_manage(o_svl_info *info, char *manager_name, 
    void *creation_args, o_svl_tag tag);
 
extern o_svl_handle O_svl_retrieve_by_id(unsigned short list_id, o_svl_tag tag,
    o_mode permissions, o_date expiration);

extern o_svl_handle O_svl_retrieve_by_name(char *name, o_svl_tag tag,
    o_mode permissions, o_date expiration);

extern o_dvb_handle_state O_svl_update_entry(o_svl_handle svl_handle, 
    o_svl_service_info *service_info, int svc_index, o_svl_error_cond *error);

#endif /*__O_SVL_H__ */
#ifndef __O_MANAGER_H__
#define __O_MANAGER_H__

#define DVBSI_SVL_ID			1
#define ASTRA_SDT_SVL_ID		5

typedef struct {
    unsigned char dvb_svc_type;
    char service_name[MAX_DVB_NAME + 1];
}  astra_sdt_private_t;

#endif  /* __O_MANAGER_H__ */
#ifndef __O_PRGINFO_H__
#define __O_PRGINFO_H__

#ifndef __T_PRGINFO_H__
#define __T_PRGINFO_H__


/*
 * Error Code for the DVB name server
 */
#define O_NMSRV_OK				(0)	  	/* Function executed successfully */

#define SVL_FAILURE				(-1)	/* This value is returned by the service list library */
#define	NAME_SERVER_BUSY		(-2)	/* The name server is not UNUSED, a connection is on */
#define	SVL_ALREADY_SELECTED	(-3)	/* A service list has been selected and not freed */
#define ILLEGAL_SVL_ID			(-4)	/* The service list id is 0 (illegal value) */


#define O_NMSRV_NOT_INUSE		(-10) 	/* The name server must be connected to a program */
#define O_NMSRV_NOT_DVB			(-20) 	/* The program doesn't refer to the DVB name server */
#define O_NMSRV_OUT_OF_MEMORY	(-30) 	/* The function has been aborted for lack of memory */
#define O_NMSRV_NO_RIGHTS		(-40) 	/* The application doesn't have the authorization 
										   to change the name server setup */

#endif /* __T_PRGINFO_H__ */



/*
 * --------------------------------------------------------------------------
 *							OpenTV function prototypes
 * --------------------------------------------------------------------------
 */

extern int	O_dvb_name_free_svl( void );
extern int	O_dvb_name_get_svl_id( void );
extern int 	O_dvb_name_use_svl(u_short svl_id);
extern int	O_dvb_name_set_default_language(unsigned long default_language_code);

#endif /* __O_PRGINFO_H__ */

#ifndef __O_EPGEXT_H__
#define __O_EPGEXT_H__


extern void O_dvb_get_actual_sdt_ids( int *tsid, int *onid );
extern void O_dvb_notify_actual_nit_changes(
   bool enabled, int *nid );
extern void O_dvb_notify_actual_sdt_changes(
   bool enabled, int *onid, int *tsid );
extern o_dvb_handle_state O_dvb_object_get_ids(
   o_dvb_handle handle, o_dvb_object_id_t *info );
extern o_dvb_handle_state O_dvb_network_check_against_tsl( o_dvb_handle nit_handle, 
    bool *success);

#endif  /* __O_EPG_H__ */
#ifndef __O_STRMINFO_H__
#define __O_STRMINFO_H__



/*
 * --------------------------------------------------------------------------
 *							OpenTV function prototypes
 * --------------------------------------------------------------------------
 */

extern unsigned long O_dvb_name_get_default_language(void);
extern int 	O_dvb_name_get_track_nbs(o_program_handle program, o_bitmask_t what);
extern int 	O_dvb_name_get_tracks(o_program_handle program, o_bitmask_t *what, 
						  o_track_info_t *buffer, int nb_tracks);


#endif /* __O_STRMINFO_H__ */

#ifndef __O_STRMINFOEXT_H__
#define __O_STRMINFOEXT_H__



/*
 * --------------------------------------------------------------------------
 *							OpenTV function prototypes
 * --------------------------------------------------------------------------
 */
/* SB_AC3_CHANGES */
/*
extern int 	O_dvb_name_stub1(void);
extern int 	O_dvb_name_stub2(void);
extern int 	O_dvb_name_stub3(void);
*/
/* END SB_AC3_CHANGES */

/* SB_AC3_CHANGES */
extern int O_dvb_name_set_preferred_audio_format(o_audio_format format);
extern o_audio_format O_dvb_name_get_preferred_audio_format(void);
extern int O_dvb_name_get_track_data_format(o_program_handle program, o_stream_t type,
                                            unsigned long tag);
/* END SB_AC3_CHANGES */

extern int 	O_dvb_name_stub4(void);
extern int 	O_dvb_name_stub5(void);
extern int 	O_dvb_name_stub6(void);
extern int 	O_dvb_name_stub7(void);

#endif /* __O_STRMINFOEXT_H__ */

#ifndef __O_DEMUX_MNGR_H__
#define __O_DEMUX_MNGR_H__


extern void O_si_use_pipe (o_pipeline_handle pipe_handle);
extern o_pipeline_handle O_si_get_pipe (void);


#endif

#ifndef __O_SVL_EXT_H__
#define __O_SVL_EXT_H__

 
typedef enum
{
    SORT_UNKNOWN = -1,
    SORT_BY_SERVICE_NAME         = 0,
    SORT_BY_SERVICE_NAME_ASCEND  = 0,
    SORT_BY_SERVICE_NAME_DESCEND = 1
}  sort_criterion;

extern o_dvb_handle_state O_svl_update_flags(o_svl_handle svl_handle, int svc_index,
    unsigned long *flags, o_svl_error_cond *error);
 
extern o_dvb_handle_state O_svl_extended_search(o_svl_handle svl_handle,
    int current_svc_index, o_svl_search_direction direction,
    unsigned long svc_flags, char *fcn_name,  void *filter,
    o_svl_search_svc_info *info, unsigned long svc_match_flags);

extern int O_svl_sort(o_svl_handle svl_handle,
    unsigned short    list_id,
    char              *list_name,
    sort_criterion    sort_by);

extern void O_dummy_svl_0(void);
extern void O_dummy_svl_1(void);
extern void O_dummy_svl_2(void);
extern void O_dummy_svl_3(void);
extern void O_dummy_svl_4(void);
extern void O_dummy_svl_5(void);
extern void O_dummy_svl_6(void);
extern void O_dummy_svl_7(void);
extern void O_dummy_svl_8(void);

#endif /*__O_SVL_EXT_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __DVB_SI_TB_H__ */

#ifndef __HTTP_TB_H__
#define __HTTP_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_http_req_open, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_http_req_get_header, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_req_get_data, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_req_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_hdr_create, ARG_LIST    )
OPENTV_F(RET_1, O_http_hdr_add_field, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_http_hdr_set_value, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_http_hdr_get_value, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_http_hdr_destroy, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_hdr_get_data_len, ARG_LIST  ARG_DONT_CARE )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 32, f##_token)

#define http_tb_number 32

OPENTV_F(RET_1, O_http_req_open, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_http_req_get_header, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_req_get_data, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_req_close, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_hdr_create, ARG_LIST    )
OPENTV_F(RET_1, O_http_hdr_add_field, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_http_hdr_set_value, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_http_hdr_get_value, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_http_hdr_destroy, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_http_hdr_get_data_len, ARG_LIST  ARG_DONT_CARE )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_HTTP_H__
#define __O_HTTP_H__

#ifndef __T_HTTP_H__
#define __T_HTTP_H__

typedef int o_http_request_handle;
typedef unsigned int o_http_hdr;

typedef enum 
{ 
	GET = 0, 
	POST
} o_http_method;

#define    MSG_TYPE_HTTP_REQ_RESOLVING_NAME			101
#define    MSG_TYPE_HTTP_REQ_NAME_RESOLVED			102
#define    MSG_TYPE_HTTP_REQ_CONNECTING_TO_SERVER		103
#define    MSG_TYPE_HTTP_REQ_CONNECTED_TO_SERVER		104
#define    MSG_TYPE_HTTP_REQ_SENDING_REQUEST			105
#define    MSG_TYPE_HTTP_REQ_REQUEST_SENT			106
#define    MSG_TYPE_HTTP_REQ_CLOSING_REQUEST			108
#define    MSG_TYPE_HTTP_REQ_REQUEST_CLOSED			109
#define    MSG_TYPE_HTTP_REQ_RECEIVED_HEADER			110
#define    MSG_TYPE_HTTP_REQ_RECEIVED_DATA			111

#define MSG_COND_HTTP_NO_COND				0
#define MSG_COND_HTTP_ERR_GENERIC			-1
#define HTTP_ERR_GENERIC				-1

#define MSG_COND_HTTP_REQ_ERR_USER_ABORT     		-2    
#define MSG_COND_HTTP_REQ_ERR_TCP_ERROR          	-3
#define MSG_COND_HTTP_REQ_ERR_PROTO_ERROR          	-4
#define MSG_COND_HTTP_REQ_ERR_OUT_OF_MEMORY  		-5

#define HTTP_REQ_ERR_OUT_OF_MEMORY			-5
#define HTTP_REQ_ERR_INVALID_URL			-6
#define HTTP_REQ_ERR_NO_MORE_CONNECTIONS		-7
#define HTTP_REQ_ERR_NO_DATA				-8
#define HTTP_REQ_ERR_INVALID_HANDLE			-9
#define MSG_COND_HTTP_REQ_ERR_SERV_STATUS		-10

#define HTTP_HANDLE	info.c[0]
#define HTTP_COND	info.c[1]
#define HTTP_LEN	info.s[1]
#define HTTP_TAG	info.l[1]
#define HTTP_SERV_STATUS	info.s[1]

#define O_HTTP_HDR_BAD_HDR		0

#endif

extern int O_http_req_open(o_http_hdr hdr, char *url, o_http_method method, 
			   char *form, int form_len, unsigned int flags, void *tag,
			   o_http_request_handle *request_handle);

extern o_http_hdr		O_http_req_get_header(o_http_request_handle http_request_handle);

extern int 			O_http_req_get_data(o_http_request_handle http_request_handle,
						    unsigned int offset,
						    char *buf,
						    unsigned int buf_len);

extern int			O_http_req_close(o_http_request_handle http_request_handle);

extern o_http_hdr O_http_hdr_create(void);
extern int O_http_hdr_add_field(o_http_hdr hdr, char *attribute, char *value);
extern int O_http_hdr_set_value(o_http_hdr hdr, char *attribute, char *value);
extern char *O_http_hdr_get_value(o_http_hdr hdr, char *attribute);
extern void O_http_hdr_destroy(o_http_hdr hdr);
extern int O_http_hdr_get_data_len(o_http_hdr hdr);

#endif
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __HTTP_TB_H__ */

#ifndef __BIB_TB_H__
#define __BIB_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_BIB_http_open_session, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_BIB_http_close_session, ARG_LIST    )
OPENTV_F(RET_1, O_BIB_commq_query, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_BIB_authurl_set, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_BIB_authurl_get, ARG_LIST    )
OPENTV_F(RET_1, O_BIB_voice_open_session, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_BIB_voice_close_session, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_get_nb_partitions, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_get_partitions, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_SKY_get_serialization_info, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_BIB_http_session_leave_open, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_BIB_http_open_free_session, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_BIB_http_proceed_with_session, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_online_pin_get_state, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_online_pin_set_state, ARG_LIST  ARG_DONT_CARE )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 14, f##_token)

#define bib_tb_number 14

OPENTV_F(RET_1, O_BIB_http_open_session, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_BIB_http_close_session, ARG_LIST    )
OPENTV_F(RET_1, O_BIB_commq_query, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_BIB_authurl_set, ARG_LIST  ARG_POINTER )
OPENTV_F(SU_RET_1, SU_BIB_authurl_get, ARG_LIST    )
OPENTV_F(RET_1, O_BIB_voice_open_session, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_BIB_voice_close_session, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_get_nb_partitions, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_get_partitions, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_SKY_get_serialization_info, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_BIB_http_session_leave_open, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_BIB_http_open_free_session, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_BIB_http_proceed_with_session, ARG_LIST    )
OPENTV_F(SU_RET_1, SU_online_pin_get_state, ARG_LIST    )
OPENTV_F(SU_RET_0, SU_online_pin_set_state, ARG_LIST  ARG_DONT_CARE )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_BIB_HTTP_H__
#define __O_BIB_HTTP_H__

#ifndef __T_BIB_HTTP_H__
#define __T_BIB_HTTP_H__

#define    MSG_TYPE_BIB_HTTP_SESSION_OPEN			200
#define    MSG_TYPE_BIB_HTTP_SESSION_CLOSED			201

#define MSG_COND_BIB_HTTP_TIMED_OUT				-100
#define MSG_COND_BIB_HTTP_ERR_SOCK_SETUP_FAILED			-101
#define MSG_COND_BIB_HTTP_ERR_MODEM_ERROR			-102
#define MSG_COND_BIB_HTTP_ERR_MODEM_BUSY			-103
#define MSG_COND_BIB_HTTP_ERR_MODEM_NO_DIAL_TONE		-104
#define MSG_COND_BIB_HTTP_ERR_MODEM_NO_ANSWER			-105
#define MSG_COND_BIB_HTTP_ERR_MODEM_CARRIER_LOST		-106
#define MSG_COND_BIB_HTTP_ERR_PPP_BRINGUP_FAILED		-107
#define MSG_COND_BIB_HTTP_ERR_CHAP_FAILED			-108
#define MSG_COND_BIB_HTTP_ERR_BILAT_AUTH_FAILED			-109
#define MSG_COND_BIB_HTTP_ERR_PPP_LINK_FAILED			-110
#define MSG_COND_BIB_HTTP_REQ_ERR_DECRYPT_RESPONSE_FAILED	-111
#define MSG_COND_BIB_HTTP_REQ_ERR_CHECK_SIGNATURE_FAILED	-112
#define MSG_COND_BIB_HTTP_ERR_MODEM_UNINITIALIZED		-113

#define BIB_HTTP_ERR_AUTH_URL_LEN_ERR		-170
#define BIB_HTTP_ERR_AUS_DOM_LEN_ERR		-171

#define BIB_HTTP_ERR_SESSION_IN_PROGRESS		-150
#define BIB_HTTP_ERR_NO_SESSION_IN_PROGRESS		-151

#define BIB_ENABLE_RESPONSE_SIGNATURE		0x00000001
#define BIB_ENABLE_ENCRYPT_REQUEST			0x00000002
#define BIB_ENABLE_RESPONSE_DECRYPT			0x00000004

#define BIB_HTTP_PHONE_NO_MAX_LEN		32
#define BIB_HTTP_AUTH_URL_MAX_LEN		128
#define BIB_HTTP_AUS_DOM_MAX_LEN			32

#endif




/* The Range [-299, -200] are the possible return values from O_BIB_http_open_session() and has 
 * been reserved for 3rd parties use. These values are not used by OpenTV.
 */
extern int	O_BIB_http_open_session(char *phone_number, char *auth_url, char *aus_domain, int timeout);
extern int	O_BIB_http_close_session(void);


#endif
#ifndef __O_BIB_COMMQ_H__
#define __O_BIB_COMMQ_H__

#ifndef __T_BIB_COMMQ_H__
#define __T_BIB_COMMQ_H__


#define BIB_COMMQ_MODEM_NOT_IN_USE		100
#define BIB_COMMQ_MODEM_IN_USE			101
#define BIB_COMMQ_LINE_CONNECTED_IN_USE		102
#define BIB_COMMQ_LINE_CONNECTED_NOT_IN_USE	103

typedef struct {
    long ip_addr;
    int comm_status;
    char phone_number[BIB_HTTP_PHONE_NO_MAX_LEN+1];
} bib_commq_info_t;

#endif

extern int O_BIB_commq_query(bib_commq_info_t *info);

#endif
#ifndef _O_BIB_AUTH_URL_H_
#define _O_BIB_AUTH_URL_H_

#ifndef _T_BIB_AUTHURL_H_
#define _T_BIB_AUTHURL_H_

#define BIB_AUTHURL_ERR_GENERIC				-1
#define BIB_AUTHURL_ERR_FILESYS_FAILED		-2

#endif

extern int SU_BIB_authurl_set(char *auth_url);
extern char *SU_BIB_authurl_get(void);

#endif
#ifndef __O_BIB_VOICE_H__
#define __O_BIB_VOICE_H__

#ifndef __T_BIB_VOICE_H__
#define __T_BIB_VOICE_H__

#define O_BIB_VOICE_ERR_GENERIC		-1

#endif

/* PR #2021189 (dpatel) -- The O code voice call api had the timeout parameter missing. 
   This caused the middleware to report invalid / incorrect timeout for voice call functionality.
*/
extern int O_BIB_voice_open_session(char *addr, unsigned int timeout);
extern int O_BIB_voice_close_session(void);

#endif
#ifndef __O_BGLOAD_H__
#define __O_BGLOAD_H__

#ifndef __T_BGLOAD_H__
#define __T_BGLOAD_H__

typedef struct {
    int status;
    int application_id; /*= model_type if OS BOOT */
    int producer_id;    /*= manufacturer_id if OS BOOT */
    int version;
    int sub_version;    /*valid only for OS BOOT*/
    int size;
    int num_blocks;
} o_partition;

typedef struct {
    int CA_identification_number;
    int manufacturer_id;
    int model_type;
    int hardware_version;
} o_serialization_info;

#endif /* __T_BGLOAD_H__ */


#define UNUSED_PARTITION        0x80000000
#define NATIVE_CODE_PARTITION   0x40000000
#define RESIDENT_APP_PARTITION  0x20000000
#define FILE_SYSTEM_PARTITION   0x10000000
#define BOOTABLE_PARTITION      0x00000002
#define VALIDATED_PARTITION     0x00000001

#define TYPE_MASK_PARTITION     0xffff0000

extern int O_SKY_get_nb_partitions (int flash_id);
extern int O_SKY_get_partitions (int flash_id, int offset, int nb,
                                 o_partition *buffer);
extern void O_SKY_get_serialization_info (o_serialization_info* info);

#endif /* __O_BGLOAD_H__ */

#ifndef _BIB_PERS_H_
#define _BIB_PERS_H_

extern int O_BIB_http_session_leave_open( o_carousel_id	*carousel );

#endif
#ifndef __O_BIB_HTTP2_H__
#define __O_BIB_HTTP2_H__


extern int	O_BIB_http_open_free_session(char *phone_number, char *auth_url, char *aus_domain, int timeout);
extern int	O_BIB_http_proceed_with_session(void);
extern bool SU_online_pin_get_state(void);
extern void SU_online_pin_set_state(bool new_state);


#endif
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __BIB_TB_H__ */

#ifndef __XSI_TB_H__
#define __XSI_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_SKY_set_current_currency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_set_country_code, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_set_bouquet_id, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_set_sub_bouquet_id, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_get_event_ref, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_event_handle, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_service_request_event, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_service_request_next_prev_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_service_get_info, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_service_get_replacement_svc, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_SKY_SKEST_inform, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_event_get_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_index_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_get_by_time, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_index_by_time, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_promo_get_event_info, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_promo_nvod_get_ts, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_linked_get_event_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_NVOD_cache_ref, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_NVOD_uncache_ref, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_NVOD_get_time_shifted_event, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_NVOD_get_ref_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_event_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_get_extended_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_object_get_state, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_object_get_type, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_event_get_num_descs, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_get_descriptor, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_set_essential_data, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_add_to_cache, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_remove_from_cache, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_SKY_empty_cache, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_build_svl_from_astra, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_build_svls_from_full_scan, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_SKY_is_tsl_correct, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_get_default_svc, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_EPG_data_svc, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_barker_svc, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_SKY_object_free_handle, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_get_num_events, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_mel_get_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_find_event, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_remove_event, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_add_event, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_reallocate, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_allocate, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_SKY_full_scan_abort, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_mel_find_event_by_tag, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_remove_event_by_tag, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_get_updated_event_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_get_updated_event_info_by_tag, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_xsi_use_pipe, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xsi_get_pipe, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_event_genre_get_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_genre_get_by_time, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_genre_filter_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_genre_filter_by_time, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_SKY_delete_astra_svl, ARG_LIST  ARG_DONT_CARE )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 12, f##_token)

#define xsi_tb_number 12

OPENTV_F(RET_1, O_SKY_set_current_currency, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_set_country_code, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_set_bouquet_id, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_set_sub_bouquet_id, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_get_event_ref, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_event_handle, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_service_request_event, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_service_request_next_prev_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_service_get_info, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_service_get_replacement_svc, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_0, O_SKY_SKEST_inform, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_event_get_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_index_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_get_by_time, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_index_by_time, ARG_LIST  ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_promo_get_event_info, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_promo_nvod_get_ts, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_linked_get_event_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_NVOD_cache_ref, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_NVOD_uncache_ref, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_NVOD_get_time_shifted_event, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_NVOD_get_ref_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_event_get_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_get_extended_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_object_get_state, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_object_get_type, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_event_get_num_descs, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_get_descriptor, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_set_essential_data, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_add_to_cache, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_remove_from_cache, ARG_LIST  ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_SKY_empty_cache, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_build_svl_from_astra, ARG_LIST  ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_build_svls_from_full_scan, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_DONT_CARE ARG_DONT_CARE ARG_DONT_CARE )
OPENTV_F(RET_0, O_SKY_is_tsl_correct, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_get_default_svc, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_EPG_data_svc, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_get_barker_svc, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_SKY_object_free_handle, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_get_num_events, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_mel_get_event, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_find_event, ARG_LIST  ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_remove_event, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_add_event, ARG_LIST  ARG_POINTER ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_reallocate, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_allocate, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_0, O_SKY_full_scan_abort, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_mel_find_event_by_tag, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_remove_event_by_tag, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_SKY_mel_get_updated_event_info, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_1, O_SKY_mel_get_updated_event_info_by_tag, ARG_LIST  ARG_DONT_CARE ARG_POINTER )
OPENTV_F(RET_0, O_xsi_use_pipe, ARG_LIST  ARG_DONT_CARE )
OPENTV_F(RET_1, O_xsi_get_pipe, ARG_LIST    )
OPENTV_F(RET_1, O_SKY_event_genre_get_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_genre_get_by_time, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_genre_filter_by_alphabet, ARG_LIST  ARG_DONT_CARE ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_1, O_SKY_event_genre_filter_by_time, ARG_LIST  ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER ARG_POINTER )
OPENTV_F(RET_0, O_SKY_delete_astra_svl, ARG_LIST  ARG_DONT_CARE )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_XSI_H__
#define __O_XSI_H__

#ifndef __T_XSI_H__
#define __T_XSI_H__


#define MAX_DVB_TEXT 40
#define MAX_TEXT_NAME 256

#define ILLEGAL_GENRE 	0
#define	ALL_GENRES	0xff /* CR2019970 */
#define	NO_GENRES	0xfe /* CR2019970 */

/*****************************************************************************************
**************************** Service Related Functions ***********************************
BY_ALL_GENRES_AND_SVC_TYPE
	This is a custom search function to search by main genre, secondary genre, and
	service type.  If the filter's main_genre is set to "0xff", the function will
	filter on secondary genre and service type.  If the filter's secondary_genre is
	set to "0xfe", the function will filter on main genre and service type only if
	there is no other_genre in the descriptor. If the filter's service type is set
	to "0xffff", the function will just filter on the genres.
	
BY_LOG_CH_NUM_AND_SVC_TYPE
	This is a custom search function to search by logical channel number and
	service type.
	
BY_NEXT_LOG_CH_NUM_AND_SVC_TYPE
	Search for the lowest possible channel number and service type.

BY_GENRE_AND_SVC_TYPE 		
	This is a custom search function to search by main genre, secondary genre, and
	service type.  If the filter's main_genre is set to "0", the function will just
	filter on secondary genre and service type.  If the filter's secondary_genre is
	set to "0", the function will just filter on main genre and service type. If the
	filter's service type is set to 0xffff, the function will just filter on the genres.
*******************************************************************************************/

/* service list ids */
#define ASTRA_SVL_ID 			2
#define OTHER_SVL_ID 			3
#define FULL_SCAN_NON_EPG_SVL_ID	4

/* Event Flags */
#define MONAURAL_SND            0x01
#define SIMPLE_STEREO           0x02
#define SURROUND_SND            0x04
#define DIGITAL_SURROUND        0x08
#define LANG_SUBTITLE           0x10
#define CLOSED_CAPTION          0x20
#define WIDE_SCREEN             0x40
#define LETTERBOX               0x80
#define COPY_PROTECT	        0x100
#define CRITICS_CHOICE_SKEVT    0x200
#define PPV_EVENT               0x400
#define LINKED_EVENT            0x800
#define REF_EVENT               0x1000
#define VIDEO_INSET             0x2000
#define VISUAL_INFO             0x4000
#define SKEVTA_FLAG             0x8000
#define CA_RELATED_FLAG         0x10000
#define PARENT_EVENT_FLAG       0x20000
#define CHILD_EVENT_FLAG        0x40000

/* Extended Event Flags */
#define VIDEO_PLUS      0x01
#define SPECIAL_MSG     0x02
#define SERIES_LINK     0x04

/* CA flags */
#define IPPV_FLAG 0x01
#define OPPV_FLAG 0x02

/* service types */
#define SVC_TYPE_ALL            0xffff
#define DIGITAL_TV_SVC          0x01
#define DIGITAL_RADIO_SVC       0x02
#define TELETEXT_SVC            0x04
#define NVOD_REF_SVC            0x08
#define NVOD_TIME_SHIFTED_SVC   0x10
#define VIDEO_INSET_SVC         0x20
#define INTERACTIVE_SVC         0x40
#define IEPG_DATA_SVC           0x80
#define DATA_CAROUSEL_SVC       0x100
#define MOSAIC_SVC              0x200  /* DVB mosaic 0x06 */
#define GENERIC_INTERACTIVE_SVC 0x400
#define HD_NVOD_REF_SVC         0x800  /* CR2019924 */
#define HD_NVOD_TIME_SHIFTED_SVC    0x1000  /* CR2019924 */
#define HD_VIDEO_SVC                0x2000  /* CR2019924 */
#define HD_GENERIC_INTERACTIVE_SVC  0X4000  /* CR2020299 */


/* grid flags */
#define SURF		0x01
#define NOSURF		0x02
#define SEARCHSCAN	0x04
#define NOSEARCHSCAN	0x08
#define LIST		0x10
#define NOLIST		0x20
#define LOCKABLE	0x40
#define NOTLOCKABLE	0x80

/* object types used in messaging */
#define SKEVT_M_SUBTABLE	1	/* Sky event */
#define SKEVT_A_SUBTABLE	2	/* Sky extended event */
#define PROMO_SUBTABLE		3
#define SKEST_SUBTABLE		4

/* category flags */
#define PPV_SKEST               0x01
#define NO_PPV_SKEST            0x02
#define CRITICS_CHOICE_SKEST    0x04
#define NO_CRITICS_CHOICE_SKEST 0x08
#define NEW_SHOW_SKEST          0x10
#define NO_NEW_SHOW_SKEST       0x20
#define EVENT_SKEST             0x40
#define NO_EVENT_SKEST          0x80

/* alphabet */
#define BEFORE_A 	0
#define AFTER_Z 	27

/* msg.info.s[0] for o_sky_is_tsl_correct */
#define TSL_NOT_CORRECT 0
#define TSL_CORRECT 1

typedef unsigned int o_sky_tag;

typedef struct  {
    unsigned short channel_key;
    unsigned short event_id;
}  event_ref_t;

typedef struct  {
    unsigned short svc_type;
    unsigned short logical_channel_id;
    unsigned short service_key;
    unsigned char grid_flags;
    unsigned char service_flags;
    unsigned char SKEVT_depth_6h;
    unsigned char main_genre;
    unsigned char owning_CMS;
    unsigned char sub_upgradable;
    char service_name[MAX_DVB_NAME + 1];
    char provider_name[MAX_DVB_NAME + 1];
    char extended_svc_info[MAX_TEXT_NAME + 0];  /* CR2019970  Changed from "+ 1" to "+ 0" so we */
    unsigned char other_genre;	/* CR2019970                  could add the "char other_genre"  */ 
}  sky_dvb_svc_info_t;

typedef struct  {
    unsigned short o_n_id;
    unsigned short ts_id;
    unsigned short svc_id;
}  svc_ref_t;

typedef enum  
{
    FIRST,
    PREVIOUS,
    NEXT,
    LAST, 
    PREVIOUS_24, 
    NEXT_24
}  direction;

typedef struct  
{
    o_time time;
    o_time_in duration;
    unsigned short flags;
    unsigned char genre;
    unsigned char ratings;
    char short_name[MAX_DVB_NAME + 1];
}  sky_linked_event_info_t;

typedef struct  {
    unsigned short svc_type;
    unsigned char main_genre;
    unsigned char secondary_genre;
}  genres_and_svc_type_t;

typedef struct  {
    unsigned short lchid;
    unsigned short svc_type;
}  lchid_and_svc_type_t;

typedef struct  {
    unsigned short log_ch_nb;
    unsigned short nvod_ref_svc_key;
    unsigned char svc_type;
#ifdef SKY_SERVICE_NAME
    char service_name[MAX_DVB_NAME + 1];
#endif
} sky_bat_private_t;

typedef struct  {
    unsigned char dvb_svc_type;
    char service_name[MAX_DVB_NAME + 1];
} sky_sdt_private_t;

typedef enum
{
    O_SKY_BAD_HANDLE_TYPE = 995,
    O_SKY_OBJECT_NON_AVAILABLE = 996,
    O_SKY_OUT_OF_HANDLE = 997,
    O_SKY_OUT_OF_MEMORY = 998,
    O_SKY_OBJECT_BAD_HANDLE = 999,

    O_SKY_OBJECT_FIND_RETRY_NOW = 1000,

    O_SKY_OBJECT_TRANSITION = 1002,
    O_SKY_OBJECT_NEW_VERSION,
    O_SKY_OBJECT_AVAILABLE,

    /* for service list only */
    O_SKY_OBJECT_NOT_FOUND,
    O_SKY_OBJECT_NOT_ACCESSIBLE,
    O_SKY_OBJECT_OUT_OF_BOUNDS,
    O_SKY_HANDLE_ADDED,
    O_SKY_HANDLE_REMOVED,

    O_SKY_MEL_APPEAR,
    O_SKY_MEL_CHANGE,
    O_SKY_MEL_DISAPPEAR,

    O_SKY_TSL_IS_CORRECT,
    O_SKY_TSL_IS_NOT_CORRECT,

    O_SKY_FULL_SCAN_ABORTED

} o_sky_handle_state;

typedef struct  {
    o_sky_handle_state state;
    o_handle handle;
}  o_sky_handle_info;

typedef struct
{
    event_ref_t event_ref;  /* channel key & event ID */
    o_time      start_time;	
} full_event_ref_t;

typedef struct  
{
    o_time start_time;
    o_time_in duration;
    o_time_in buying_window_start;
    o_time_in buying_window_end;
    unsigned long flags;
    unsigned short dth_window_price;
    unsigned short telephone_code;
    unsigned short fecm_bundle_id;
    unsigned short video_inset_svc_key;
    unsigned char genre;
    unsigned char parental_rating;
    unsigned char ca_flags;
    char short_event_name[MAX_DVB_TEXT + 1];
    char visual_information_name[MAX_TEXT_NAME + 1];
    full_event_ref_t parent_event_ref;
    full_event_ref_t child_event_ref[MAX_TEXT_NAME/8]; /* Max 32 child events per descriptor */
}  sky_event_info_t;

typedef struct  {
    unsigned char flags;
    char video_plus_code[MAX_DVB_TEXT + 1];
    char special_msg[MAX_TEXT_NAME + 1];
    char extended_event_description[MAX_TEXT_NAME + 1];
    unsigned long series_id[MAX_TEXT_NAME/2]; /* Max possible 128 links per descriptor */
}  sky_extended_event_info_t;

typedef struct  {
    int idx;
    o_time start_time;
}  cache_list_t;

/* ffr  09-25-2000  PR:2007151  Added duration to MEL entry structure */
typedef struct  {
   o_time    event_time;
   o_time_in duration;
   
   unsigned short svl_id;
   unsigned short event_id;
   unsigned short channel_key;
}  mel_entry_t;

typedef enum  {
    MEL_OUT_OF_MEMORY = -2,
    MEL_SPACE_ALREADY_ALLOCATED = -1,
    MEL_ALLOCATION_SUCCESS = 0
}  mel_error_cond;

typedef struct  {
    unsigned short ts_service_key;
    unsigned short ts_event_id;
    o_time start_time;
}  ts_event_ref_t;

typedef struct  {
    ts_event_ref_t      ts_event_ref;
    unsigned short      fecm_bundle_id;
    unsigned char       ca_flags;
}  ts_event_info_t;

typedef struct {
    int              index;
    direction        dir;
    unsigned char    genre_flags;
    unsigned char    category_flags;
} o_sky_skest_data_t;

typedef struct {
    int              index;
    direction        dir;
    unsigned char    genre_flags;
    unsigned char    category_flags;
    unsigned long    subgenre_mask;
    unsigned long    reserved;
} o_sky_skest_filter_t;		/* PR2019986 jb 04/14/2005 */

#endif /* __T_XSI_H__ */



#define INFO_SKY_TAG(msg) 	((msg).info.l[0])
#define INFO_SKY_HANDLE(msg) 	((msg).info.s[2])
#define INFO_SKY_OBJ_TYPE(msg) 	(((msg).info.s[3] & 0x000f))
#define INFO_SKEST_TIDX(msg) 	((((msg).info.s[3] & 0xfff0) >> 4))


extern int O_SKY_set_current_currency (unsigned short currency_code);
extern int O_SKY_set_country_code (unsigned long country_code);
extern int O_SKY_set_bouquet_id (unsigned short bouquet_id);
extern int O_SKY_set_sub_bouquet_id (unsigned short sub_bouquet_id);

extern int O_SKY_get_event_ref(o_handle event_handle, event_ref_t *event_ref);
extern o_dvb_handle_state O_SKY_get_event_handle(o_handle svl_handle,
    event_ref_t *event_ref, o_time *start_time, o_sky_handle_info 
    *event_handle, o_sky_tag tag);
extern o_dvb_handle_state O_SKY_service_request_event(o_handle svl_handle,
    int index, o_time_in *interval, o_time *time, bool next, 
    o_sky_handle_info *ehinfo, o_sky_tag tag);
extern o_sky_handle_state O_SKY_service_request_next_prev_event(
    o_handle current_event_handle, o_time_in *interval, direction dir, 
    o_sky_handle_info *ehinfo, o_sky_tag tag);

extern o_dvb_handle_state O_SKY_service_get_info (o_svl_handle svl_handle, 
    int idx, sky_dvb_svc_info_t  *sinfo, o_svl_error_cond *error);
extern int O_SKY_service_get_replacement_svc (svc_ref_t *replacement_svc);

extern void O_SKY_SKEST_inform(bool inform);
extern int O_SKY_event_get_by_alphabet(unsigned char letter, int index, 
    direction dir, unsigned char genre_flags, unsigned char category_flags, 
    event_ref_t *new_event, int *new_index, o_time *new_time);
extern int O_SKY_get_index_by_alphabet(unsigned char letter, event_ref_t 
    *event);
extern int O_SKY_event_get_by_time(o_time *time, int index, direction dir,
    unsigned char genre_flags, unsigned char category_flags, event_ref_t 
    *new_event, int *new_index, o_time *new_time);
extern int O_SKY_get_index_by_time(o_time *time, event_ref_t *event);

extern int O_SKY_promo_get_event_info(unsigned short promo_id, 
    unsigned short service_key, sky_event_info_t *einfo, 
    sky_extended_event_info_t *eeinfo, event_ref_t *event, 
    o_sky_handle_info *phinfo, o_sky_tag tag);
extern o_sky_handle_state O_SKY_promo_nvod_get_ts(o_handle promo_handle, 
    ts_event_ref_t *curr_ts_ref, direction dir, ts_event_info_t *new_ts_info);

extern o_dvb_handle_state O_SKY_linked_get_event_info (o_handle 
    eitpf_event_handle, sky_linked_event_info_t *einfo, event_ref_t 
    *linked_event);

extern o_sky_handle_state O_SKY_NVOD_cache_ref(o_handle event_ref_handle);
extern o_sky_handle_state O_SKY_NVOD_uncache_ref(o_handle event_ref_handle);
extern o_sky_handle_state O_SKY_NVOD_get_time_shifted_event(o_handle 
    ref_event_handle, o_handle current_event_handle, direction dir, 
    o_sky_handle_info *event, o_sky_tag tag);
extern o_sky_handle_state O_SKY_NVOD_get_ref_event(o_handle event_handle,
    o_sky_handle_info *ref_event, o_sky_tag tag);

extern o_sky_handle_state O_SKY_event_get_info (o_handle event_handle, 
    sky_event_info_t *einfo);
extern o_sky_handle_state O_SKY_event_get_extended_info(o_handle event_handle, 
    sky_extended_event_info_t *eeinfo, o_sky_handle_info *eehinfo, 
    o_sky_tag tag);

extern o_sky_handle_state O_SKY_object_get_state(o_handle sky_handle);
extern int O_SKY_object_get_type(o_handle sky_handle);
extern o_sky_handle_state O_SKY_event_get_num_descs(o_handle event_handle, 
    unsigned char tag, int *ndescs);
extern o_sky_handle_state O_SKY_event_get_descriptor(o_handle event_handle, 
    unsigned char tag, unsigned char **desc_ptr, size_t *len);

extern int O_SKY_set_essential_data(unsigned short hours);
extern int O_SKY_add_to_cache(o_svl_handle svl_handle, int num_elements, 
    cache_list_t *list);
extern int O_SKY_remove_from_cache(o_svl_handle svl_handle, int num_elements, 
    cache_list_t *list);
extern void O_SKY_empty_cache();

extern int O_SKY_build_svl_from_astra(o_svl_info *svl_info, 
    unsigned char timeout, o_svl_tag tag,  o_dvb_handle_info *svlhinfo);
extern int O_SKY_build_svls_from_full_scan( o_svl_tag epg_tag, 
    o_dvb_handle_info *non_epg_svl_hinfo, o_svl_tag non_epg_tag,
    unsigned char timeout, bool tsl_correct);
extern void O_SKY_is_tsl_correct(void);
extern o_dvb_handle_state O_SKY_get_default_svc (o_handle svl_handle, int *index);
extern o_dvb_handle_state O_SKY_get_EPG_data_svc (o_handle svl_handle, int *index);
extern o_dvb_handle_state O_SKY_get_barker_svc (o_handle svl_handle, int *index);

extern void O_SKY_object_free_handle(o_handle sky_handle);

extern int O_SKY_mel_get_num_events(void);
extern int O_SKY_mel_get_event(int index, mel_entry_t *entry);
extern int O_SKY_mel_find_event(event_ref_t *event_ref );
extern int O_SKY_mel_remove_event(int index);
extern int O_SKY_mel_add_event(mel_entry_t *entry, o_sky_tag event_tag);
extern int O_SKY_mel_reallocate(size_t max_nb_entries);
extern int O_SKY_mel_allocate(size_t max_nb_entries);

extern void O_SKY_full_scan_abort(void);
extern int O_SKY_mel_find_event_by_tag(o_sky_tag tag, mel_entry_t *entry);
extern int O_SKY_mel_remove_event_by_tag(o_sky_tag tag);

extern int O_SKY_mel_get_updated_event_info (int          index,
                                             mel_entry_t* entry);
extern int O_SKY_mel_get_updated_event_info_by_tag (o_sky_tag    tag,
                                                    mel_entry_t* entry);

extern void O_xsi_use_pipe (o_pipeline_handle pipe_handle);
extern o_pipeline_handle O_xsi_get_pipe (void);

extern int O_SKY_event_genre_get_by_alphabet(unsigned char letter, o_sky_skest_data_t *skest_data, 
    event_ref_t *new_event, int *new_index, o_time *new_time, unsigned char *new_genre);
extern int O_SKY_event_genre_get_by_time(o_time *time, o_sky_skest_data_t *skest_data, event_ref_t 
    *new_event, int *new_index, o_time *new_time, unsigned char *new_genre);

extern int O_SKY_event_genre_filter_by_alphabet(unsigned char letter, o_sky_skest_filter_t *skest_filter_data,
    event_ref_t *new_event, int *new_index, o_time *new_time, unsigned char *new_genre);
extern int O_SKY_event_genre_filter_by_time(o_time *time, o_sky_skest_filter_t *skest_filter_data,
    event_ref_t *new_event, int *new_index, o_time *new_time, unsigned char * new_genre);

extern void O_SKY_delete_astra_svl(o_svl_handle astra_svl_handle);

#endif  /* __O_XSI_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __XSI_TB_H__ */

#ifndef __HDCP_TB_H__
#define __HDCP_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_hdcp_user_ack, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_get_state, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_is_HD, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_stub1, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_stub2, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_stub3, ARG_LIST    )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 50, f##_token)

#define hdcp_tb_number 50

OPENTV_F(RET_1, O_hdcp_user_ack, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_get_state, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_is_HD, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_stub1, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_stub2, ARG_LIST    )
OPENTV_F(RET_1, O_hdcp_stub3, ARG_LIST    )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef	__O_HDCP_H__
#define	__O_HDCP_H__


/* System HDCP state to the EPG */
enum
{
    HDCP_STATE_HDCP_UNAVAILABLE,    /* no installed HDCP */
    HDCP_STATE_NOT_REQUIRED,        /* HDCP5 - enable video on all outputs */
    HDCP_STATE_REQUIRED_NOT_CONNECTED,  /* HDCP4 - disable video on HDMI outputs */
    HDCP_STATE_REQUIRED_RUNNING,    /* HDCP3 - enable video on all outputs */
    HDCP_STATE_REQUIRED_REVOKED,    /* HDCP2 - disable video on HDMI outputs after USER_ACK */
    HDCP_STATE_REQUIRED_FAILED      /* HDCP1 - disable video on HDMI outputs */
};                                  


extern int O_hdcp_user_ack(void);
extern int O_hdcp_get_state(void);
extern int O_hdcp_is_HD(void);

extern int O_hdcp_stub1(void);
extern int O_hdcp_stub2(void);
extern int O_hdcp_stub3(void);

#endif /* __O_HDCP_H__ */
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __HDCP_TB_H__ */


#ifndef __IPTV_TB_H__
#define __IPTV_TB_H__
 
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
 
#ifdef __GNUC__
#define  GCC_NO_RETURN __attribute__ ((noreturn))
#else
#define  GCC_NO_RETURN
#endif
 
#ifndef PROTOMAK
#define zero
#define struct_return
 
#define OPENTV_F(r,f,a) f##_token,
 
enum {
OPENTV_F(RET_1, O_dummy_iptv_0, ARG_LIST    )
OPENTV_F(RET_1, O_dummy_iptv_1, ARG_LIST    )
OPENTV_F(RET_1, O_dummy_iptv_2, ARG_LIST    )
};
#undef OPENTV_F
 
#define PRAGMA #pragma
#define OPENTV_F(r,f,a) PRAGMA system(f, 53, f##_token)

#define iptv_tb_number 53

OPENTV_F(RET_1, O_dummy_iptv_0, ARG_LIST    )
OPENTV_F(RET_1, O_dummy_iptv_1, ARG_LIST    )
OPENTV_F(RET_1, O_dummy_iptv_2, ARG_LIST    )
 
#undef OPENTV_F
 
#endif /* PROTOMAK */
#ifndef __O_IPTV_H__
#define __O_IPTV_H__

#ifndef __T_IPTV_H__
#define __T_IPTV_H__

#ifndef _IPTVQRY_H_
#define _IPTVQRY_H_

#ifndef __EXTNCOMMQRY_H__
#define __EXTNCOMMQRY_H__

#ifndef __EXTENSION_SQ_C__
#define __EXTENSION_SQ_C__

/* NEW GET/SET OPERATIONS FOR EXTENSIONS */
#define PRNT_CTRL_LEVEL_DATA    0x12


/*******************************/
/* EXTENSION VERSION DEFINITIONS  */
/*******************************/

/* The structure below is to be used along with a sys_info_query()
 * call
 */

typedef struct o_extension_info_struct_tag
{
    char                  str_ver[32];
    unsigned long         hex_ver;
    unsigned int          max_print_ctrl_level;
} o_extension_info_struct;

/* The structure below is to be used with sys_get() and sys_set()
 * calls with the PRNT_CTRL_LEVEL_DATA query
 */

typedef struct o_extension_print_struct_tag
{
        unsigned int      print_ctrl_level;
} o_extension_print_struct;

#endif /* __EXTENSION_SQ_C__ */

#endif /* __EXTNCOMMQRY_H__ */

#define IPTV_QRY_NAME              "iptv_extension"
#define IPTV_DEMODULATOR_DRV       IPTV_QRY_NAME
#define IPTV_DEMOD                 0x0500

#define O_IPTV_DEBUG_LEVEL_0         0
#define O_IPTV_DEBUG_LEVEL_1         1
#define O_IPTV_DEBUG_LEVEL_2         2
#define O_IPTV_DEBUG_LEVEL_3         3

#define O_IPTV_STATS_ON              1
#define O_IPTV_STATS_OFF             2
#define O_IPTV_STATS_RESET           3

#define O_IPTV_SCAN_REQUEST       0x40
#define O_IPTV_LINK_STATS         0x41
#define O_IPTV_TRACK_LINK_STATS   0x42
#define O_IPTV_LINK_STATUS        0x43

/* This data type is used to setup the address/port to establish a connection */
#ifndef _O_IPTV_IPV4_ADDRESS_T_
#define _O_IPTV_IPV4_ADDRESS_T_
typedef struct _o_iptv_ipv4_address_t
    {
        unsigned int   ip_address;
        unsigned short port_number;
    } o_iptv_ipv4_address_t;
#endif

/* This data type is used for collecting the driver statistics */
typedef struct _o_iptv_stats_t
    {
        unsigned long   pipe_tag;
        unsigned long   n_pkts_rcvd;
        unsigned long   n_bytes_rcvd;
        unsigned long   n_bytes_dropd;
        unsigned long   n_errors;
    } o_iptv_stats_t;

typedef struct _o_iptv_stats_track_t
    {
       unsigned long    pipe_tag;
       unsigned int	    track_status;
    } o_iptv_stats_track_t;

/* This data type is used for starting and stopping the collection of statistics */
typedef struct _o_iptv_link_status_t
    {
        unsigned long   pipe_tag;
        unsigned char   locked;
    } o_iptv_link_status_t;


/* SQ&C definitions of the Default IPDD Manager provided by OpenTV */
/* Those Definitions are used by the default IPDD Manager using the OpenTV DVB-IPI parsing functions */
/* This SQ&C driver name and those commands can be reused by an external IPDD Manager*/ 

#define IPTV_IPDDMGR_DRV   			"ipddmgr"

typedef enum { 
	IPDD_SET_NID, 
	IPDD_GET_NID, 
	IPDD_LOAD_TABLE, 
	IPDD_STORE_TABLE
} iptv_IPDD_mgr_sqc_command;


#endif

#endif

extern int O_dummy_iptv_0 ( void );
extern int O_dummy_iptv_1 ( void );
extern int O_dummy_iptv_2 ( void );

#endif
#ifdef __cplusplus
}
#endif /* __cplusplus */
 
#endif /* __IPTV_TB_H__ */


#ifndef __O_CSTKNFY_H__
#define __O_CSTKNFY_H__

/*--------------------------------------------------------------------------+
| defines								|
+--------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------+
|
| the different notify types
|
+--------------------------------------------------------------------------*/

#define NOTIFY_TYPE_START	0

#define ADDRESS_CONNECTED	(NOTIFY_TYPE_START+1)
#define ADDRESS_DISCONNECTED	(NOTIFY_TYPE_START+2)
#define ADDRESS_INFO		(NOTIFY_TYPE_START+3)

/*--------------------------------------------------------------------------+
| for cmodule 
+--------------------------------------------------------------------------*/

#define CMODULE_INFO				(NOTIFY_TYPE_START+4)


/*--------------------------------------------------------------------------+
|
| the different notify's
|
+--------------------------------------------------------------------------*/

#define NOTIFY_START		0

/*
	all conditions between 0 and 255 are reserved for OpenTV usage
*/

#define	CONNECT_REQUESTED		(NOTIFY_START)
#define	DISCONNECT_REQUESTED		(NOTIFY_START+1)
#define ADDRESS_IN_USE			(NOTIFY_START+2)
#define	CSTACK_DOWN			(NOTIFY_START+3)
#define	STATION_NOTIFY_START	(NOTIFY_START+8)

/*
 * required by station_control.
 */

#define	STATION_NOTIFY_START	(NOTIFY_START+8)

#define	COND_NOT_USED			(STATION_NOTIFY_START)
#define ILLEGAL_HANDLE_ERROR	(STATION_NOTIFY_START+1)
#define	CONNECTION_ABORTED		(STATION_NOTIFY_START+2)
#define	SAME_CONNECTION			(STATION_NOTIFY_START+3)
#define	NO_RIGHTS				(STATION_NOTIFY_START+4)
/* 11/20/00 - LC - PR# 2007511 new error condition when station control cannot find a pipe associated with the current request */
#define PIPE_UNKNOWN			(STATION_NOTIFY_START+5)

/*--------------------------------------------------------------------------+
| for broadcast cstack 
+--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------+
| 						(Detected by name server)
+--------------------------------------------------------------------------*/

#define BROADCAST_NOTIFY_START	(NOTIFY_START+256)

#define ALREADY_IN_USE			(BROADCAST_NOTIFY_START + 1)
#define	LACK_OF_RESOURCES		(BROADCAST_NOTIFY_START + 2)
#define NETWORK_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 3)
#define BOUQUET_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 4)
#define SERVICE_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 7)
#define TRANSPORT_STREAM_NON_AVAILABLE	(BROADCAST_NOTIFY_START + 8)
#define NAME_SERVER_ABORTED		(BROADCAST_NOTIFY_START + 9)
#define NAME_SERVER_NOT_SET		(BROADCAST_NOTIFY_START + 10)
#define TSL_TRANSPORT_MISSING	(BROADCAST_NOTIFY_START + 11)
#define SVL_SERVICE_MISSING		(BROADCAST_NOTIFY_START + 12)
#define SVL_NON_AVAILABLE		(BROADCAST_NOTIFY_START + 13)
#define BAD_DEMODULATOR_TYPE	(BROADCAST_NOTIFY_START + 14)
#define TRANSPONDER_NOT_AVAILABLE	(BROADCAST_NOTIFY_START + 15)
#define TUNER_NOT_AVAILABLE         (BROADCAST_NOTIFY_START + 16)
#define TUNER_HAS_BEEN_DISCONNECTED (BROADCAST_NOTIFY_START + 17)

/*--------------------------------------------------------------------------+
| 						(Detected by the demodulator)
+--------------------------------------------------------------------------*/

#define DEMODULATOR_NOTIFY_START	(BROADCAST_NOTIFY_START+128)

#define	DEMOD_BUSY				(DEMODULATOR_NOTIFY_START + 1)
#define DEMOD_FREE				(DEMODULATOR_NOTIFY_START + 2)
#define DEMOD_LOST_SIGNAL		(DEMODULATOR_NOTIFY_START + 3)
#define DEMOD_OUT_OF_RANGE		(DEMODULATOR_NOTIFY_START + 4)
#define DEMOD_BAD_VALUES		(DEMODULATOR_NOTIFY_START + 5)
#define DEMOD_NOT_WORKING		(DEMODULATOR_NOTIFY_START + 6)


/*--------------------------------------------------------------------------+
| for cmodule modem driver
+--------------------------------------------------------------------------*/

#define CMODULE_MODEM_ADDRESS_NOTIFY_START	(NOTIFY_START+256*3)

/*
for ADDRESS_CONNECTED
*/

#define MODEM_COND_CONNECTED			(CMODULE_MODEM_ADDRESS_NOTIFY_START+1)
#define MODEM_COND_CONNECTED_75_1200			(CMODULE_MODEM_ADDRESS_NOTIFY_START+2)
#define MODEM_COND_CONNECTED_1200_75		(CMODULE_MODEM_ADDRESS_NOTIFY_START+3)

/*
for ADDRESS_DISCONNECTED
*/

#define MODEM_COND_ON_HOOK			(CMODULE_MODEM_ADDRESS_NOTIFY_START+4)
#define MODEM_COND_ERROR_BUSY				(CMODULE_MODEM_ADDRESS_NOTIFY_START+5)
#define MODEM_COND_ERROR			(CMODULE_MODEM_ADDRESS_NOTIFY_START+6)
#define MODEM_COND_ERROR_CARRIER_LOSS		(CMODULE_MODEM_ADDRESS_NOTIFY_START+7)
#define MODEM_COND_ERROR_NO_DIALTONE		(CMODULE_MODEM_ADDRESS_NOTIFY_START+8)
#define MODEM_COND_ERROR_NO_ANSWER		(CMODULE_MODEM_ADDRESS_NOTIFY_START+9)
#define MODEM_COND_ERROR_UNINITIALIZED		(CMODULE_MODEM_ADDRESS_NOTIFY_START+12)

/*
for ADDRESS_INFO
*/

#define MODEM_COND_CONTROL_FINISHED			(CMODULE_MODEM_ADDRESS_NOTIFY_START+10)
#define MODEM_COND_CONNECTED_VOICE			(CMODULE_MODEM_ADDRESS_NOTIFY_START+11)

/*--------------------------------------------------------------------------+
| for cmodule serial driver
+--------------------------------------------------------------------------*/

#define CMODULE_SERIAL_ADDRESS_NOTIFY_START	(NOTIFY_START+256*4)

/*
for ADDRESS_CONNECTED
*/

#define SERIAL_COND_CONNECTED			(CMODULE_SERIAL_ADDRESS_NOTIFY_START+1)

/*
for ADDRESS_DISCONNECTED
*/

#define SERIAL_COND_ERROR			(CMODULE_SERIAL_ADDRESS_NOTIFY_START+2
#define SERIAL_COND_DISCONNECTED		(CMODULE_SERIAL_ADDRESS_NOTIFY_START+3)

/*
for ADDRESS_INFO
*/

#define SERIAL_COND_CONTROL_FINISHED		(CMODULE_SERIAL_ADDRESS_NOTIFY_START+4)


#endif

#define NEW_PRAGMA
#endif /* __OPENTV_H__ */
