/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_udp_client_tests ms_udp_client_tests
 * @{
 */
/**
 * 
 * @file   ms_udp_client_tests.c
 * @author Gal Moshitch
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit udp_client tests for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include "ms.h"
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h"


/* project include files */						    
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */

/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/
#define MULTICAST_ADDRESS "multicast://233.10.47.12:8090"
/* VLC default output PIDs */
#define VIDEO_PID 69 
#define AUDIO_PID 68
#define VIDEO_ENC MS_COMPONENT_ENC_VIDEO_MPEG2
#define AUDIO_ENC MS_COMPONENT_ENC_AUDIO_MPEG_ISO
#define DUMMY_REC_FILE "udp1\\str.str"

#define IPVOD_PORT "8091"
#define IPVOD_ADDRESS "udp://:8091"
#define MULTICAST_PORT "8090"
#define MULTICAST_PORT_SHORT 8090
#define IPTV_MULTICAST_ADDRESS "udp://:0"
#define IPTV_MULTICAST_ADDRESS_WITH_PORT "udp://:8090"


#define MULTICAST_SPEED_TO_HIJACK 2001

#define MULTICAST_GROUP_1 "233.10.47.12"
#define MULTICAST_GROUP_2 "233.10.47.13"
#define MULTICAST_GROUP_NO_STREAM "233.10.47.14" /* no stream to this group */


/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void ms_udp_client_udp_multicast_with_av(void);
void ms_udp_client_udp_multicast_si_only(void);
void ms_udp_client_IP_VOD(void);
void ms_udp_client_IPTV_Multicast(void);
void ms_udp_client_IPTV_Multicast_Join_Remove(void);

/*****************************************************************************\
\Tests - Choose content
\*****************************************************************************/

void ms_udp_client_udp_multicast_with_av(void)
{
    ms_start_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_udp_client_enable_override_playback(MULTICAST_ADDRESS, 1, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, DUMMY_REC_FILE);
    ms_udp_client_disable_override_playback();
    ms_stop_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
}
#if 0
void ms_udp_client_IP_VOD(void)
{
    ms_start_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_udp_client_enable_override_playback(MULTICAST_ADDRESS, 1, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);

    ms_playback_X_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
			  DUMMY_REC_FILE,
			  1000,
			  MS_TEST_SEEK_START,
			  0,
			  90);

    /* ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, DUMMY_REC_FILE); */
    ms_udp_client_disable_override_playback();
    ms_stop_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
}
#endif

void ms_udp_client_udp_multicast_si_only(void)
{
    ms_start_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_udp_client_enable_override_playback(MULTICAST_ADDRESS, 0, -1, -1, -1, -1);
    ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, DUMMY_REC_FILE);
    ms_udp_client_disable_override_playback();
    ms_stop_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
}


void ms_udp_client_IP_VOD(void)
{
    ms_start_unicast_stream_server(IPVOD_PORT);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_udp_client_enable_override_playback(IPVOD_ADDRESS, 1 , VIDEO_PID, AUDIO_PID, -1, -1);

    ms_playback_X_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
			  DUMMY_REC_FILE,
			  1000,
			  MS_TEST_SEEK_START,
			  0,
			  20);

    /* ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, DUMMY_REC_FILE); */
    ms_udp_client_disable_override_playback();
    ms_stop_unicast_stream_server(IPVOD_PORT);
}

void ms_udp_client_IPTV_Multicast(void)
{
    ms_start_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_udp_multicast_enable_override_playback(IPTV_MULTICAST_ADDRESS, 1 , VIDEO_PID, AUDIO_PID);
    ms_udp_client_enable_override_set_speed(MULTICAST_SPEED_TO_HIJACK,
					    MS_COMPONENT_OPERATION_ADD,
					    MULTICAST_GROUP_1,
					    1,
					    MULTICAST_PORT_SHORT);
    ms_playback_X_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, 
			  DUMMY_REC_FILE,
			  MULTICAST_SPEED_TO_HIJACK,
			  MS_TEST_SEEK_START,
			  0,10);
    ms_udp_client_disable_override_set_speed();
    ms_udp_multicast_disable_override_playback();
    ms_stop_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
}


void ms_udp_client_IPTV_Multicast_Join_Remove(void)
{
    MS_TEST_SESSION test_session;
    ms_start_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_start_stream_server(MULTICAST_GROUP_2,MULTICAST_PORT);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_udp_multicast_enable_override_playback(IPTV_MULTICAST_ADDRESS_WITH_PORT, 1 , VIDEO_PID, AUDIO_PID);
    ms_udp_client_enable_override_set_speed(MULTICAST_SPEED_TO_HIJACK,
					    MS_COMPONENT_OPERATION_ADD,
					    MULTICAST_GROUP_1,
					    1,
					    MULTICAST_PORT_SHORT);
    /* add multicast group 1 */
    ms_playback_begin(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, 
		      DUMMY_REC_FILE,
		      MULTICAST_SPEED_TO_HIJACK,
		      MS_TEST_SEEK_START,
		      0,
		      &test_session);    
    
    /* check contant injected to demux */
    ms_set_sleep_check_InjectedContentToDemux(10,1);

    /* add multicast group with no stream */
    ms_udp_client_update_multicast_via_set_speed(MULTICAST_SPEED_TO_HIJACK,
						 MS_COMPONENT_OPERATION_ADD,
						 MULTICAST_GROUP_2,
						 1,
						 MULTICAST_PORT_SHORT,
						 test_session);

    /* remove multicast group 1 */
    ms_udp_client_update_multicast_via_set_speed(MULTICAST_SPEED_TO_HIJACK,
						 MS_COMPONENT_OPERATION_REMOVE,
						 MULTICAST_GROUP_1,
						 1,
						 MULTICAST_PORT_SHORT,
						 test_session);

    /* check contant NOT injected to demux */
    ms_set_sleep_check_InjectedContentToDemux(10,1);

    /* add multicast group 1 */
    ms_udp_client_update_multicast_via_set_speed(MULTICAST_SPEED_TO_HIJACK,
						 MS_COMPONENT_OPERATION_ADD,
						 MULTICAST_GROUP_1,
						 1,
						 MULTICAST_PORT_SHORT,
						 test_session);

    /* check contant injected to demux */
    ms_set_sleep_check_InjectedContentToDemux(10,1);
    
    ms_playback_end(test_session);

    ms_udp_client_disable_override_set_speed();
    ms_udp_multicast_disable_override_playback();
    ms_stop_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_stop_stream_server(MULTICAST_GROUP_2,MULTICAST_PORT);
}
