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
#define MULTICAST_ADDRESS "multicast://233.10.47.11:8090"
#define VIDEO_PID 69
#define AUDIO_PID 68
#define VIDEO_ENC MS_COMPONENT_ENC_VIDEO_MPEG2
#define AUDIO_ENC MS_COMPONENT_ENC_AUDIO_MPEG_ISO
#define DUMMY_REC_FILE "iptv\\str.str"
#define MULTICAST_GROUP_1 "233.10.47.12"
#define MULTICAST_GROUP_EMPTY ""
#define MULTICAST_PORT "8090"


/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void ms_iptv_fusion_local_live(int num_seconds);
void ms_local_iptv_test_live_60_seconds(void);
/*****************************************************************************\
\Tests - Choose content
\*****************************************************************************/


void ms_local_iptv_test_live_60_seconds(void)
{
    ms_iptv_fusion_local_live(60);
}

void ms_iptv_fusion_local_live(int num_seconds)
{
    ms_start_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_udp_set_multicasr_group_addr(MULTICAST_GROUP_1);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_local_iptv_enable_override_playback(MULTICAST_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_playback_X_seconds_check_avg_frame_progression(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
                                                      DUMMY_REC_FILE,
                                                      2001,
                                                      MS_TEST_SEEK_START,
                                                      0,
                                                      num_seconds);
    
    ms_local_iptv_disable_override_playback();
    ms_stop_stream_server(MULTICAST_GROUP_1,MULTICAST_PORT);
    ms_udp_set_multicasr_group_addr(MULTICAST_GROUP_EMPTY);
}
