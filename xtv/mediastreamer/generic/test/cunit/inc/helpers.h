/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	XtvLite High level Interface

 	Created by Shlomi Rosenberg Jul 2003
    Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/
#ifndef _MS_TEST_HELPERS_H_
#define _MS_TEST_HELPERS_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */
    
#include "ms_test.h"
#include "ms.h"
#include <stdio.h>

    
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MS_CU_FAIL(msg) if (! helper_should_ignore_cu_error() )   	\
    { 						\
	CU_FAIL(msg);				\
    } 						\
    else 					\
    { 						\
	printf(MS_TEST_PRINT_HEADER "Ignoring Failure: %s\n", msg); 	\
    }

#define MS_CUNIT_ASSERT(condition, func, msg) if (!(condition)) \
    {								\
	printf(MS_TEST_PRINT_HEADER "x %s %s\n", func, msg);	\
	MS_CU_FAIL(func msg);					\
    }

#define MS_CUNIT_XERR_GO(exp) if (!(exp))				\
    {									\
	printf(MS_TEST_PRINT_HEADER "x failed in file: %s, in line:%d \n",__FILE__,__LINE__);     \
	MS_CU_FAIL("failed");						\
	goto MS_UNIT_EXIT_POINT ;					\
    }

    typedef enum _TRANSITION_TYPE
    {
	E_TRANSITION_TYPE_UNDEF = 0,
	E_TRANSITION_TYPE_GO_NORMAL,
	E_TRANSITION_TYPE_GO_SMOOTH_TM,
	E_TRANSITION_TYPE_GO_NON_SMOOTH_FF,
	E_TRANSITION_TYPE_GO_REWIND,
	E_TRANSITION_TYPE_GO_REWIND_2000,
	E_TRANSITION_TYPE_GO_PAUSE,
	E_TRANSITION_TYPE_GO_SET_POSITION
    } TRANSITION_TYPE;
   
    void helpers_init(void);
    void set_root(char* root);

   
/* live helpers */
    MS_TEST_STATUS ms_live_begin(MS_TEST_CHANNEL_TYPE channel_type, MS_TEST_SESSION *p_ms_test_session);
    MS_TEST_STATUS ms_live_end(MS_TEST_SESSION ms_test_session);
    MS_TEST_STATUS ms_live_X_seconds(MS_TEST_CHANNEL_TYPE channel_type, int num_seconds);    

/* record helpers */
    MS_TEST_STATUS ms_record_begin(MS_TEST_CHANNEL_TYPE channel_type, char *file_name, XBOOL is_append, MS_TEST_SESSION *p_ms_test_session);
    MS_TEST_STATUS ms_record_end(MS_TEST_SESSION ms_test_session);
    MS_TEST_STATUS ms_record_X_seconds(MS_TEST_CHANNEL_TYPE channel_type, char *file_name, int num_seconds, XBOOL is_append);

    MS_TEST_STATUS ms_playback_set_position_after_eof_reached_and_speed_0(MS_TEST_SESSION_TYPE session_type, char *file_name); 

/* playback basic helpers */  

    MS_TEST_STATUS ms_playback_begin(MS_TEST_SESSION_TYPE session_type,
				     char *file_name, 
				     int speed, 
				     MS_TEST_SEEK_MODE seek_mode, 
				     int position, 
				     MS_TEST_SESSION *p_ms_test_session);

    MS_TEST_STATUS ms_playback_end(MS_TEST_SESSION ms_test_session);

    MS_TEST_STATUS ms_playback_X_seconds(MS_TEST_SESSION_TYPE session_type, 
					 char *file_name, 
					 int speed, 
					 MS_TEST_SEEK_MODE seek_mode, 
					 int position, 
					 int num_seconds);
    /*checks frame proggression every second  */
    MS_TEST_STATUS ms_playback_X_seconds_validate_frames(MS_TEST_SESSION_TYPE session_type,
							 char *file_name,
							 int speed,
							 MS_TEST_SEEK_MODE seek_mode,
							 int position,
							 int num_seconds);
    /*check avg frame proggerssion  -  num_seconds must be > 4
 */
    MS_TEST_STATUS ms_playback_X_seconds_check_avg_frame_progression(MS_TEST_SESSION_TYPE session_type,
								     char *file_name,
								     int speed,
								     MS_TEST_SEEK_MODE seek_mode,
								     int position,
								     int num_seconds);
    

    void ms_playback_check_position_diff(MS_TEST_SESSION ms_test_session, int sleep_time, int expected_time_diff, int tollerance, XBOOL reduce_debug_level);

    MS_TEST_STATUS ms_playback_seek_and_test(MS_TEST_SESSION ms_test_session, MS_TEST_SEEK_MODE seek_mode, int position);

    void ms_playback_test_seek_at_speed(char *file_name, int speed, MS_TEST_SEEK_MODE seek_mode, int position);

    MS_TEST_STATUS ms_playback_set_speed(MS_TEST_SESSION ms_test_session, int speed);

/* playback test block helpers*/
    void ms_playback_10_seconds(MS_TEST_SESSION_TYPE session_type, char *file_name);
    void ms_playback_10_seconds_at_speed(MS_TEST_SESSION_TYPE session_type, char *file_name,int speed);
    void ms_playback_reach_eof(MS_TEST_SESSION_TYPE session_type, char *file_name); /* TBD - timeout ?*/
    void ms_playback_speed_12000_reach_eof(MS_TEST_SESSION_TYPE session_type, char *file_name);
    void ms_playback_speed_4000_reach_eof(MS_TEST_SESSION_TYPE session_type, char *file_name);
    void ms_playback_speed_RW4000_reach_bof(MS_TEST_SESSION_TYPE session_type, char *file_name);
    void ms_playback_speed_RW30000_reach_bof(MS_TEST_SESSION_TYPE session_type, char *file_name);
    void ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE session_type, char *file_name, int speed);
    void ms_playback_append_same_polarity(MS_TEST_SESSION_TYPE session_type, char *file_name);
    void ms_playback_reach_both_edges(MS_TEST_SESSION_TYPE session_type, char *url, int timeout, int speed);

/* review buffer helpers */
    void ms_rb_live_pause(MS_TEST_CHANNEL_TYPE channe_type, int time_shift, int time_to_play_in_shift, XBOOL should_catchup, int catchup_speed);
    void ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE channe_type, int rewind_speed, int time_to_rewind, XBOOL should_catchup, int catchup_speed);

/* pdl helpers */
    void ms_pdl_download(XCONNECTION xcon, 
			 char *url, 
			 int download_offset, 
			 int download_length, 
			 int expected_download_time, 
			 XBOOL is_stream,
			 char *file_name);
    
    
    /* user content specific helpers */
    MS_TEST_STATUS ms_user_content_playback_update_selection(XBOOL change_video, 
							     XBOOL change_audio,
							     XBOOL change_subtitles, 
							     int new_audio_offset, 
							     int new_subs_offset);

    void ms_user_content_playback_do_transition(MS_TEST_SESSION        session,
						TRANSITION_TYPE        transition_type,
						int                    transition_duration,
						int                    position);
    
    
    void ms_user_content_playback_set_custom_speed(MS_TEST_SESSION      session,
						   int 			time, 
						   int 			new_speed);


    /* abr helpers */
    MS_TEST_STATUS ms_abr_streaming_begin(
	char 				*url, 
	int 			 	 video_pid,
	int 			 	 audio_pid,
	MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
	MS_COMPONENT_ENCODING_TYPE 	 audio_encoding,
	int                              is_abr_vod,
	int                              record_duration_seconds,
	MS_TEST_SESSION             	*p_session);

    MS_TEST_STATUS ms_abr_vod_set_and_get_pos(
	XLONG           	 position_to_set,
	MS_TEST_SESSION      session);
    

    MS_TEST_STATUS ms_abr_streaming_end(MS_TEST_SESSION session);
    
    /* vertical home network system helpers */
    MS_TEST_STATUS ms_load_slaves(int *p_num_clients_connected);

    MS_TEST_STATUS ms_check_connection_to_client(int client_id);
    
    int ms_get_my_ip_address(char *p_address_buf, int buf_len);

    MS_TEST_STATUS ms_vertical_hn_live_on_client_begin_with_DRM_sim(
	int 			 client_id,
	int 			 cm_id, 
	int 			 uri_tag,
	MS_TEST_CHANNEL_TYPE 	 channel_type, 
	MS_TEST_SESSION          *p_session,
	int                      drm_sim_num_op);

    MS_TEST_STATUS ms_vertical_hn_live_on_client_begin(
	int 			 client_id,
	int 			 cm_id, 
	int 			 uri_tag,
	MS_TEST_CHANNEL_TYPE 	 channel_type, 
	MS_TEST_SESSION 	*p_session);
    
    MS_TEST_STATUS ms_vertical_hn_live_on_client_end(
	int 		client_id, 
	MS_TEST_SESSION session);

    MS_TEST_STATUS ms_vertical_hn_playback_on_client_begin(
	int                      client_id, 
	int 			 cm_id, 
	char                    *file_name,
	MS_TEST_CHANNEL_TYPE 	 channel_type, 
	MS_TEST_SESSION 	*p_session);

    MS_TEST_STATUS ms_vertical_hn_playback_on_client_begin_with_DRM_sim(
	int                       client_id,
	int                       cm_id,
	char                     *file_name,
	MS_TEST_CHANNEL_TYPE      channel_type,
	MS_TEST_SESSION          *p_session,
	int                      drm_sim_num_op);

    MS_TEST_STATUS ms_vertical_hn_playback_on_client_end(
	int 		client_id, 
	MS_TEST_SESSION session);
    

    /* helpers for remote control on clients */
    MS_TEST_STATUS ms_soap_stream_from_net_begin(
	char *p_ip, 
	MS_TEST_CHANNEL_TYPE channel_type, 
	int cm_id, 
	int drm_sim_num_op);
    
    MS_TEST_STATUS ms_soap_stream_from_net_end(
	char *p_ip);    
	

    /* helpers for live to net (server side) */
    MS_TEST_STATUS ms_live_to_net_begin(
	char 			*url,   
	int 			 cm_id, 
	int 			 uri_tag,
	MS_TEST_CHANNEL_TYPE 	 channel_type,
	MS_TEST_SESSION 	*p_session);

    MS_TEST_STATUS ms_live_to_net_end(
	MS_TEST_SESSION session);

    /* helpers for play to net (server side) */
    MS_TEST_STATUS ms_play_to_net_begin(
	char 			*url,   
	int 		 	 cm_id, 
	char                    *file_name,
	MS_TEST_CHANNEL_TYPE     channel_type,	
	MS_TEST_SESSION 	*p_session);

    MS_TEST_STATUS ms_play_to_net_end(
	MS_TEST_SESSION session);

    /* helpers to for stream from net (on client side) */
    MS_TEST_STATUS ms_stream_from_net_begin(
	char 				*url,   
	int 			 	 cm_id,
	MS_TEST_CHANNEL_TYPE 	 	 channel_type,
	int 			 	 should_override_pids,
	int 			 	 video_pid, 
	int 			 	 audio_pid,
	MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
	MS_COMPONENT_ENCODING_TYPE 	 audio_encoding,
	MS_TEST_SESSION 		*p_session,
	int                             drm_sim_num_op);
    
    MS_TEST_STATUS ms_stream_from_net_end(
	MS_TEST_SESSION session);	

    /* udp client helpers */
    void ms_udp_client_enable_override_playback(char 				*url, 
						int 				 enable_av, 
						int 				 video_pid, 
						int 				 audio_pid,
						MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
						MS_COMPONENT_ENCODING_TYPE 	 audio_encoding);

    void ms_udp_multicast_enable_override_playback(char *url,
						   int enable_av,
						   int video_pid,
						   int audio_pid);
    void ms_udp_client_disable_override_playback(void);
    void ms_udp_multicast_disable_override_playback(void);

    void ms_udp_set_multicasr_group_addr(char* multicast_group_addr);

    void ms_udp_client_enable_override_set_speed(int                   speed,
						 MS_MULTICAST_ACTION   action,
						 char *                addr_array,
						 unsigned int          addr_array_size,
						 unsigned short        port);
    void ms_udp_client_disable_override_set_speed(void);

    /*mediashare  */
    void ms_mediashare_enable_override_playback(char 			*url,       
						int 			 video_pid, 
						int 			 audio_pid, 
						MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
						MS_COMPONENT_ENCODING_TYPE 	 audio_encoding);
    
    void ms_mediashare_disable_override_playback(void);

        
    MS_TEST_STATUS ms_mediashare_playback_X_seconds_at_speed_X(MS_TEST_SESSION_TYPE session_type,
							       char *file_name,
							       int speed,
							       MS_TEST_SEEK_MODE seek_mode,
							       int position,
							       int num_seconds,
							       int next_speed);

    MS_TEST_STATUS ms_mediashare_playback_to_eof_at_speed_X(MS_TEST_SESSION_TYPE session_type,
							    char *file_name,
							    int speed,
							    MS_TEST_SEEK_MODE seek_mode,
							    int position,
							    int next_speed);
    
    MS_TEST_STATUS ms_mediashare_playback_40_seconds_and_rewind_to_bof_at_speed_X(MS_TEST_SESSION_TYPE session_type,
										  char *file_name,
										  int speed,
										  MS_TEST_SEEK_MODE seek_mode,
										  int position,
										  int next_speed);
    
    MS_TEST_STATUS ms_mediashare_playback_to_eof_at_multiple_speeds(MS_TEST_SESSION_TYPE session_type,
								    char *file_name,
								    int speed,
								    MS_TEST_SEEK_MODE seek_mode,
								    int position);
	

    /* dtt client helpers */
    void ms_dtt_enable_override_playback(int enable_av,
					 int video_pid, 
					 int audio_pid);
    void ms_dtt_disable_override_playback(void);

    /* local iptv helpers  */
    void ms_local_iptv_enable_override_playback(char 				*url,       
						int 			 	 video_pid, 
						int 			 	 audio_pid, 
						MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
						MS_COMPONENT_ENCODING_TYPE 	 audio_encoding);

    void ms_local_iptv_disable_override_playback(void);
	
/* other helpers */
    int get_time_in_milli(void);
    void ms_clear_eof(void);
    void ms_wait_eof(MS_TEST_SESSION test_session, XBOOL is_eof, int timeout, XBOOL reduce_debug_level);
    void ms_check_no_eof(int time, XBOOL reduce_debug_level);

    void ms_force_no_drm(void);
    void ms_cancel_force_no_drm(void);
    /* Once this function is called, cu errors are not reported to CUNIT. 
       Instead a "printf" is made and no further action done. 
       This holds until "helper_cancel_ignore_cu_error()" is called
    */
    void  helper_ignore_cu_error(void);
    
    /* cancels helper_ignore_cu_error() */
    void helper_cancel_ignore_cu_error(void);

    /* query whether errors should be ignored (TRUE - ignore; FALSE - do not ignore) */
    XBOOL helper_should_ignore_cu_error(void);

    
    /** 
     * @brief will initiate the script that will start UDP stream to the given IP and PORT. 
     *        the script will send a command to TCP_Worker that is running on MS_LAB PC.   
     * 
     * @param ip the ip to start streaming to.
     * @param port the given port
     * 
     * @temporal synchronous, immediate 
     */
    void ms_start_stream_server(char *ip,char* port);

    /** 
     * @brief will initiate the script that will stop the UDP stream to the given IP and PORT.
     *        the script will send a command to TCP_Worker that is running on MS_LAB PC.
     * @pre 
     * 
     * @param ip the ip to stop streaming to.
     * @param port the given port
     * 
     * @temporal synchronous, immediate
     */
    void ms_stop_stream_server(char *ip,char* port);

    /** 
     * @brief same as ms_start_stream_server function but use this box IP.
     * 
     * @param port 
     * 
     * @temporal synchronous, immediate
     */
    void ms_start_unicast_stream_server(char* port);

    /** 
     * @brief same as ms_stop_stream_server function but use this box IP.
     * 
     * @param port 
     * 
     * @temporal synchronous, immediate
     */
    void ms_stop_unicast_stream_server(char* port);
    
    /** 
     * @brief will set the InjectedContentToDemux to 0.
     *        sleep for the given sleep time.
     *        then, compare the InjectedContentToDemux to the given expected_value.
     * 
     * @param sleep_time the time to sleep
     * @param expected_value the InjectedContentToDemux expected value
     * 
     * @temporal synchronous, immediate
     */
    void ms_set_sleep_check_InjectedContentToDemux(int sleep_time,int expected_value);
    /** 
     * @brief will enable_override_set_speed with the given parameters and call ms_playback_set_speed
     *        to initiate the hijack
     * 
     * @param speed the speed to hijack
     * @param action the update multicast action to do (ADD,REMOVE,REMOVE_ALL)
     * @param addr_array the multicast group 
     * @param addr_array_size the multicast group array length
     * @param port the local port to bind to.
     * @param ms_test_session the ms_test_session
     * 
     * @temporal synchronous, immediate
     */
    void ms_udp_client_update_multicast_via_set_speed(int speed,
						      MS_MULTICAST_ACTION   action,
						      char*                 addr_array,
						      unsigned int          addr_array_size,
						      unsigned short        port,
						      MS_TEST_SESSION       ms_test_session);

    int ms_get_my_ip_address(char *buff,int buff_len);

#ifdef MS_DRM_VIDEOGUARD_SIM
    void ms_set_DRM_sim_param(int mode,
			      uint32_t alignment,
			      uint32_t chunk_min_size,
			      uint32_t chunk_max_size,
			      uint32_t granuality,
			      int num_op,
			      int inplace,
			      XBOOL useIV);
    
    void ms_set_DRM_sim_param_on_client(int mode,
					uint32_t alignment,
					uint32_t chunk_min_size,
					uint32_t chunk_max_size,
					uint32_t granuality,
					int num_op,
					int inplace,
					XBOOL useIV);
#endif   
    
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
    

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _MS_TEST_HELPERS_H_ */
