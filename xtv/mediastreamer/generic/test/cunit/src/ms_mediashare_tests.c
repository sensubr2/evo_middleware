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
 * @brief  CUnit mediashare tests for MS regression.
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
/*Tversity is installed on the ms-lab PC  */
#define SERVER_ADDRESS "http://10.45.5.171:42200/getres/436/_f_.ts"
#define VIDEO_PID 256
#define AUDIO_PID 257
#define VIDEO_ENC MS_COMPONENT_ENC_VIDEO_MPEG2
#define AUDIO_ENC MS_COMPONENT_ENC_AUDIO_MPEG_ISO
#define DUMMY_REC_FILE "mshare\\str.str"


/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void ms_mediashare_playback_30_seconds(void);
void ms_mediashare_playback_40_seconds_at_speed_4000(void);
void ms_mediashare_playback_20_seconds_at_speed_8000(void);
void ms_mediashare_playback_to_eof_at_speed_1000(void);
void ms_mediashare_playback_to_eof_at_speed_8000(void);
void ms_mediashare_playback_40_sec_and_playback_to_bof_at_speed_RW1000(void);
void ms_mediashare_playback_40_sec_and_playback_to_bof_at_speed_RW8000(void);
void ms_mediashare_playback_to_eof_multiple_speeds(void);
/*****************************************************************************\
\Tests - Choose content
\*****************************************************************************/

void ms_mediashare_playback_30_seconds(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_X_seconds_at_speed_X(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
						DUMMY_REC_FILE,
						1000,
						MS_TEST_SEEK_START,
						0,
						30,
						1000);
    
    ms_mediashare_disable_override_playback();
}



void ms_mediashare_playback_40_seconds_at_speed_4000(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_X_seconds_at_speed_X(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
						DUMMY_REC_FILE,
						1000,
						MS_TEST_SEEK_START,
						0,
						40,
						4000);
    
    ms_mediashare_disable_override_playback();
}


void ms_mediashare_playback_20_seconds_at_speed_8000(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_X_seconds_at_speed_X(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
						DUMMY_REC_FILE,
						1000,
						MS_TEST_SEEK_START,
						0,
						20,
						8000);
    
    ms_mediashare_disable_override_playback();
}

void ms_mediashare_playback_to_eof_at_speed_1000(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_to_eof_at_speed_X(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
					     DUMMY_REC_FILE,
					     1000,
					     MS_TEST_SEEK_START,
					     0,
					     1000);
    
    ms_mediashare_disable_override_playback();
}
void ms_mediashare_playback_to_eof_at_speed_8000(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_to_eof_at_speed_X(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
					     DUMMY_REC_FILE,
					     1000,
					     MS_TEST_SEEK_START,
					     0,
					     8000);
    
    ms_mediashare_disable_override_playback();
}



void ms_mediashare_playback_40_sec_and_playback_to_bof_at_speed_RW1000(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_40_seconds_and_rewind_to_bof_at_speed_X(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
								   DUMMY_REC_FILE,
								   1000,
								   MS_TEST_SEEK_START,
								   0,
								   -1000);
    
    ms_mediashare_disable_override_playback();
}
void ms_mediashare_playback_40_sec_and_playback_to_bof_at_speed_RW8000(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_40_seconds_and_rewind_to_bof_at_speed_X(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
								   DUMMY_REC_FILE,
								   1000,
								   MS_TEST_SEEK_START,
								   0,
								   -8000);
    ms_mediashare_disable_override_playback();
}

void ms_mediashare_playback_to_eof_multiple_speeds(void)
{
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, DUMMY_REC_FILE, 2, XFALSE);
    ms_mediashare_enable_override_playback(SERVER_ADDRESS, VIDEO_PID, AUDIO_PID, VIDEO_ENC, AUDIO_ENC);
    ms_mediashare_playback_to_eof_at_multiple_speeds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
						      DUMMY_REC_FILE,
						      1000,
						      MS_TEST_SEEK_START,
						      0);
     ms_mediashare_disable_override_playback();
}


