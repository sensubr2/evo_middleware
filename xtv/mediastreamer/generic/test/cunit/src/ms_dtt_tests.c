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

/** @addtogroup ms_dtt_tests ms_dtt_tests
 * @{
 */
/**
 * 
 * @file   ms_dtt_tests.c
 * @author Haggai Maron
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit dtt tests for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* @hack - need to get that from the makefile  */
/* #define MS_DTT_TEST */

/* system include files */							    
#include "ms.h"
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h"
#ifdef MS_DTT_TEST
#include "dtt_simulator.hpp"
#endif
/* project include files */						    
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */
#include <stdint.h>
/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/
#define GROUP_ADDRESS "233.10.47.12"
#define BIND_PORT 8090
#define MULTICAST_PORT "8090"
#define VIDEO_PID 69
#define AUDIO_PID 68
#define DUMMY_REC_FILE "dtt1\\str.str"


/*****************************************************************************\
\Globals
\*****************************************************************************/
IP_ADDRESS_INFO group_address;
static int 	g_ms_stream_server_is_open = 0;
/*****************************************************************************\
\Prototypes
\*****************************************************************************/

void ms_dtt_test_live_20_seconds_big_chunks(void);
void ms_dtt_test_live_120_seconds_big_chunks(void);
void ms_dtt_test_live_60_seconds_big_chunks(void);
void ms_dtt_test_live_20_seconds_small_chunks(void);
void ms_dtt_test_live_120_seconds_small_chunks(void);

void ms_start_dtt_test(IP_ADDRESS_INFO *group_address,
		       uint32_t            bind_port,
		       uint32_t	           chunk_size);

void ms_end_dtt_test(void);
void ms_dtt_test_live_x_seconds_validate_frames(int num_seconds,uint32_t chunk_size);
void ms_dtt_test_live_x_seconds_check_avg_frame_progression(int num_seconds,uint32_t chunklist_size);
/*****************************************************************************\
\Tests
\*****************************************************************************/
void ms_start_dtt_test(  IP_ADDRESS_INFO  *cur_group_address,
		         uint32_t                bind_port,
		         uint32_t 	         chunk_size)
{
#ifdef MS_DTT_TEST
    if(g_ms_stream_server_is_open != 1)
    {
	printf("MS_TEST starting VLC on remote computer\n");
	ms_start_stream_server(GROUP_ADDRESS,MULTICAST_PORT);
	printf("MS_TEST sleeping for 10 sec in order to let the UDP server run\n");
	sleep(10);
	g_ms_stream_server_is_open = 1;
    }
    memset(cur_group_address,0,sizeof(IP_ADDRESS_INFO));
    memcpy(cur_group_address->ip,GROUP_ADDRESS,strlen(GROUP_ADDRESS));
    DTT_SIMULATOR_Init(cur_group_address,bind_port,chunk_size);
    DTT_SIMULATOR_Start();
#endif
}

void ms_end_dtt_test(void)
{
#ifdef MS_DTT_TEST
   DTT_SIMULATOR_Stop();
   DTT_SIMULATOR_Term();
#endif
}

void ms_dtt_test_live_20_seconds_big_chunks(void)
{
    ms_dtt_test_live_x_seconds_validate_frames(20,32*1316);
}

void ms_dtt_test_live_120_seconds_big_chunks(void)
{
    ms_dtt_test_live_x_seconds_validate_frames(120,32*1316);
}

void ms_dtt_test_live_20_seconds_small_chunks(void)
{
    ms_dtt_test_live_x_seconds_validate_frames(20,6*1316);
}
void ms_dtt_test_live_120_seconds_small_chunks(void)
{
    ms_dtt_test_live_x_seconds_validate_frames(120,6*1316);
}

void ms_dtt_test_live_60_seconds_big_chunks(void)
{
    ms_dtt_test_live_x_seconds_check_avg_frame_progression(60,32*1316);
    ms_stop_stream_server(GROUP_ADDRESS,MULTICAST_PORT);
    g_ms_stream_server_is_open = 0;
}

void ms_dtt_test_live_x_seconds_validate_frames(int num_seconds,uint32_t chunklist_size)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_dtt_enable_override_playback(1, VIDEO_PID, AUDIO_PID);
    ms_start_dtt_test(&group_address,BIND_PORT,chunklist_size);
    ms_playback_X_seconds_validate_frames(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
					  DUMMY_REC_FILE,
					  1000,
					  MS_TEST_SEEK_START,
					  0,
					  num_seconds);
    ms_dtt_disable_override_playback();
    ms_end_dtt_test();
}

void ms_dtt_test_live_x_seconds_check_avg_frame_progression(int num_seconds,uint32_t chunklist_size)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_dtt_enable_override_playback(1, VIDEO_PID, AUDIO_PID);
    ms_start_dtt_test(&group_address,BIND_PORT,chunklist_size);
    ms_playback_X_seconds_check_avg_frame_progression(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
						      DUMMY_REC_FILE,
						      1000,
						      MS_TEST_SEEK_START,
						      0,
						      num_seconds);
    ms_dtt_disable_override_playback();
    ms_end_dtt_test();
}
