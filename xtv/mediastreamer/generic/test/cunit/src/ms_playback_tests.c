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

/** @addtogroup ms_playback_tests ms_playback_tests
 * @{
 */
/**
 * 
 * @file   ms_playback_tests.c
 * @author Gal Moshitch
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit playback tests for MS regression.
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


/*****************************************************************************\
\Prototypes
\*****************************************************************************/

void ms_playback_mpeg2_clear_10_seconds(void);
void ms_playback_mpeg2_scrambled_10_seconds(void);
void ms_playback_mpeg4_scrambled_10_seconds(void);
void ms_playback_mpeg2_scrambled_reach_eof(void);
void ms_playback_mpeg2_clear_speed_1000_reach_eof(void);
void ms_playback_mpeg4_scrambled_speed_1000_reach_eof(void);
void ms_playback_mpeg2_clear_speed_12000_reach_eof(void);
void ms_playback_mpeg2_scrambled_speed_12000_reach_eof(void);
void ms_playback_mpeg4_scramlbed_speed_12000_reach_eof(void);
void ms_playback_mpeg4_clear_append_2_minutes_speed_12000_reach_eof(void);
void ms_playback_mpeg4_clear_append_2_minutes_speed_4000_reach_eof(void);
void ms_playback_mpeg2_clear_speed_RW4000_reach_bof(void);
void ms_playback_mpeg2_scrambled_speed_RW4000_reach_bof(void);
void ms_playback_mpeg4_scrambled_speed_RW4000_reach_bof(void);
void ms_playback_mpeg2_clear_speed_RW30000_reach_bof(void);
void ms_playback_mpeg2_scrambled_speed_RW30000_reach_bof(void);
void ms_playback_mpeg4_scrambled_speed_RW30000_reach_bof(void);
void ms_playback_mpeg2_clear_speed_1000_2000_1000(void);
void ms_playback_mpeg2_scrambled_speed_1000_2000_1000(void);
void ms_playback_mpeg4_scrambled_speed_1000_2000_1000(void);
void ms_playback_mpeg2_clear_speed_1000_6000_1000(void);
void ms_playback_mpeg2_scrambled_speed_1000_6000_1000(void);
void ms_playback_mpeg4_scrambled_speed_1000_6000_1000(void);
void ms_playback_mpeg2_clear_speed_1000_12000_1000(void);
void ms_playback_mpeg2_scrambled_speed_1000_12000_1000(void);
void ms_playback_mpeg4_scrambled_speed_1000_12000_1000(void);
void ms_playback_mpeg2_scrambled_append_same_polarity(void);
void ms_playback_mpeg4_scrambled_append_same_polarity(void);
void ms_playback_mpeg2_clear_seek_at_speed_1000(void);
void ms_playback_mpeg2_scrambled_seek_at_speed_1000(void);
void ms_playback_mpeg4_scrambled_seek_at_speed_1000(void);
void ms_playback_mpeg2_clear_seek_at_speed_6000(void);
void ms_playback_mpeg2_scrambled_seek_at_speed_6000(void);
void ms_playback_mpeg4_scrambled_seek_at_speed_6000(void);
void ms_playback_mpeg2_clear_jump_from_current_at_speed_1000(void);
void ms_playback_mpeg2_scrambled_jump_from_current_at_speed_1000(void);
void ms_playback_mpeg4_scrambled_jump_from_current_at_speed_1000(void);
void ms_playback_mpeg2_clear_jump_from_current_at_speed_6000(void);
void ms_playback_mpeg2_scrambled_jump_from_current_at_speed_6000(void);
void ms_playback_mpeg4_scrambled_jump_from_current_at_speed_6000(void);
void ms_playback_scrambled_audio_only_10_seconds(void);
void ms_playback_scrambled_audio_only_reach_eof(void);
void ms_playback_scrambled_audio_only_append_same_polarity(void);
void ms_playback_mpeg2_set_position_after_eof_reached_and_speed_0(void); 


/*****************************************************************************\
\Tests
\*****************************************************************************/

void ms_playback_mpeg2_clear_10_seconds(void)
{
    ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str");
}

void ms_playback_mpeg2_scrambled_10_seconds(void)
{
    ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str");
}

void ms_playback_mpeg4_scrambled_10_seconds(void)
{
    ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str");
}

void ms_playback_mpeg2_clear_speed_1000_reach_eof(void)
{
    ms_playback_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str");
}

void ms_playback_mpeg2_scrambled_reach_eof(void)
{
    ms_playback_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str");
}

void ms_playback_mpeg4_scrambled_speed_1000_reach_eof(void)
{
    ms_playback_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str");
}

void ms_playback_mpeg2_clear_speed_12000_reach_eof(void)
{
    ms_playback_speed_12000_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str");
}

void ms_playback_mpeg2_scrambled_speed_12000_reach_eof(void)
{
    ms_playback_speed_12000_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str");
}

void ms_playback_mpeg4_scramlbed_speed_12000_reach_eof(void)
{
    ms_playback_speed_12000_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str");
}

void ms_playback_mpeg4_clear_append_2_minutes_speed_12000_reach_eof(void)
{
    ms_playback_speed_12000_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4ca_2\\str.str");
}

void ms_playback_mpeg4_clear_append_2_minutes_speed_4000_reach_eof(void)
{
    ms_playback_speed_4000_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4ca_2\\str.str");
}

void ms_playback_mpeg2_clear_speed_RW4000_reach_bof(void)
{
    ms_playback_speed_RW4000_reach_bof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str");
}

void ms_playback_mpeg2_scrambled_speed_RW4000_reach_bof(void)
{
    ms_playback_speed_RW4000_reach_bof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str");
}

void ms_playback_mpeg4_scrambled_speed_RW4000_reach_bof(void)
{
    ms_playback_speed_RW4000_reach_bof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str");
}

void ms_playback_mpeg2_clear_speed_RW30000_reach_bof(void)
{
    ms_playback_speed_RW30000_reach_bof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str");
}

void ms_playback_mpeg2_scrambled_speed_RW30000_reach_bof(void)
{
    ms_playback_speed_RW30000_reach_bof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str");
}

void ms_playback_mpeg4_scrambled_speed_RW30000_reach_bof(void)
{
    ms_playback_speed_RW30000_reach_bof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str");
}

void ms_playback_mpeg2_clear_speed_1000_2000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str", 2000);
}

void ms_playback_mpeg2_scrambled_speed_1000_2000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str", 2000);
}

void ms_playback_mpeg4_scrambled_speed_1000_2000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str", 2000);
}

void ms_playback_mpeg2_clear_speed_1000_6000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str", 6000);
}

void ms_playback_mpeg2_scrambled_speed_1000_6000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str", 6000);
}

void ms_playback_mpeg4_scrambled_speed_1000_6000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str", 6000);
}

void ms_playback_mpeg2_clear_speed_1000_12000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str", 12000);
}

void ms_playback_mpeg2_scrambled_speed_1000_12000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2\\str.str", 12000);
}

void ms_playback_mpeg4_scrambled_speed_1000_12000_1000()
{
    ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2\\str.str", 12000);
}

void ms_playback_mpeg2_scrambled_append_same_polarity()
{
    ms_playback_append_same_polarity(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2s_2as\\str.str");
}

void ms_playback_mpeg4_scrambled_append_same_polarity()
{
    ms_playback_append_same_polarity(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp4s_2as\\str.str");
}

void ms_playback_mpeg2_clear_seek_at_speed_1000()
{
    ms_playback_test_seek_at_speed("mp2c_2\\str.str", 1000, MS_TEST_SEEK_START, 60000);
}

void ms_playback_mpeg2_scrambled_seek_at_speed_1000()
{
    ms_playback_test_seek_at_speed("mp2s_2\\str.str", 1000, MS_TEST_SEEK_START, 60000);
}

void ms_playback_mpeg4_scrambled_seek_at_speed_1000()
{
    ms_playback_test_seek_at_speed("mp4s_2\\str.str", 1000, MS_TEST_SEEK_START, 60000);
}

void ms_playback_mpeg2_clear_seek_at_speed_6000()
{
    ms_playback_test_seek_at_speed("mp2c_2\\str.str", 6000, MS_TEST_SEEK_START, 60000);
}

void ms_playback_mpeg2_scrambled_seek_at_speed_6000()
{
    ms_playback_test_seek_at_speed("mp2s_2\\str.str", 6000, MS_TEST_SEEK_START, 60000);
}

void ms_playback_mpeg4_scrambled_seek_at_speed_6000()
{
    ms_playback_test_seek_at_speed("mp4s_2\\str.str", 6000, MS_TEST_SEEK_START, 60000);
}

void ms_playback_mpeg2_clear_jump_from_current_at_speed_1000()
{
    ms_playback_test_seek_at_speed("mp2c_2\\str.str", 1000, MS_TEST_SEEK_CURRENT, 60000);
}

void ms_playback_mpeg2_scrambled_jump_from_current_at_speed_1000()
{
    ms_playback_test_seek_at_speed("mp2s_2\\str.str", 1000, MS_TEST_SEEK_CURRENT, 60000);
}

void ms_playback_mpeg4_scrambled_jump_from_current_at_speed_1000()
{
    ms_playback_test_seek_at_speed("mp4s_2\\str.str", 1000, MS_TEST_SEEK_CURRENT, 60000);
}

void ms_playback_mpeg2_clear_jump_from_current_at_speed_6000()
{
    ms_playback_test_seek_at_speed("mp2c_2\\str.str", 6000, MS_TEST_SEEK_CURRENT, 60000);
}

void ms_playback_mpeg2_scrambled_jump_from_current_at_speed_6000()
{
    ms_playback_test_seek_at_speed("mp2s_2\\str.str", 6000, MS_TEST_SEEK_CURRENT, 60000);
}

void ms_playback_mpeg4_scrambled_jump_from_current_at_speed_6000()
{
    ms_playback_test_seek_at_speed("mp4s_2\\str.str", 6000, MS_TEST_SEEK_CURRENT, 60000);
}

void ms_playback_scrambled_audio_only_10_seconds()
{
    ms_playback_10_seconds(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2sa_2\\str.str");
}

void ms_playback_scrambled_audio_only_reach_eof(void)
{
    ms_playback_reach_eof(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2sa_2\\str.str");
}

void ms_playback_scrambled_audio_only_append_same_polarity()
{
    ms_playback_append_same_polarity(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2sa_2\\str.str");
}

void ms_playback_mpeg2_set_position_after_eof_reached_and_speed_0(void)
{
    ms_playback_set_position_after_eof_reached_and_speed_0(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "mp2c_2\\str.str"); 
}
