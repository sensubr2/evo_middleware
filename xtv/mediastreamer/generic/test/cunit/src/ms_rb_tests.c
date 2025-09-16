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

/** @addtogroup ms_rb_tests ms_rb_tests
 * @{
 */
/**
 * 
 * @file   ms_rb_tests.c
 * @author Gal Moshitch
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit rb tests for MS regression.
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

void ms_rb_test_live_pause_mpeg2_clear(void);
void ms_rb_test_live_pause_mpeg2_scrambled(void);
void ms_rb_test_live_pause_mpeg4_scrambled(void);

void ms_rb_test_live_pause_and_cathup_smooth_mpeg2_clear(void);
void ms_rb_test_live_pause_and_cathup_smooth_mpeg2_scrambled(void);
void ms_rb_test_live_pause_and_cathup_smooth_mpeg4_scrambled(void);

void ms_rb_test_live_pause_and_cathup_i_frames_mpeg2_clear(void);
void ms_rb_test_live_pause_and_cathup_i_frames_mpeg2_scrambled(void);
void ms_rb_test_live_pause_and_cathup_i_frames_mpeg4_scrambled(void);

void ms_rb_test_rewind_into_rb_mpeg2_clear(void);
void ms_rb_test_rewind_into_rb_mpeg2_scrambled(void);
void ms_rb_test_rewind_into_rb_mpeg4_srambled(void);

void ms_rb_test_rewind_into_rb_and_catchup_up_mpeg2_clear(void);
void ms_rb_test_rewind_into_rb_and_catchup_up_mpeg2_scrambled(void);
void ms_rb_test_rewind_into_rb_and_catchup_up_mpeg4_scrambled(void);

/*****************************************************************************\
\Tests
\*****************************************************************************/

void ms_rb_test_live_pause_mpeg2_clear(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 
			  2000 /* time_shift */, 
			  10000 /* time_to_play_in_shift */,
			  XFALSE /* should_catchup */,
			  -1 /* catchup_speed */);				   
				  
}

void ms_rb_test_live_pause_mpeg2_scrambled(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, 
			  2000 /* time_shift */, 
			  10000 /* time_to_play_in_shift */,
			  XFALSE /* should_catchup */,
			  -1 /* catchup_speed */);				   
				  
}

void ms_rb_test_live_pause_mpeg4_scrambled(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED,
			  2000 /* time_shift */, 
			  10000 /* time_to_play_in_shift */,
			  XFALSE /* should_catchup */,
			  -1 /* catchup_speed */);				   				  
}


void ms_rb_test_live_pause_and_cathup_smooth_mpeg2_clear(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 
			  10000 /* time_shift */, 
			  1000 /* time_to_play_in_shift */,
			  XTRUE /* should_catchup */,
			  2000 /* catchup_speed */);				   
}

void ms_rb_test_live_pause_and_cathup_smooth_mpeg2_scrambled(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, 
			  10000 /* time_shift */, 
			  1000 /* time_to_play_in_shift */,
			  XTRUE /* should_catchup */,
			  2000 /* catchup_speed */);				   
}

void ms_rb_test_live_pause_and_cathup_smooth_mpeg4_scrambled(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, 
			  10000 /* time_shift */, 
			  1000 /* time_to_play_in_shift */,
			  XTRUE /* should_catchup */,
			  2000 /* catchup_speed */);				   
}


void ms_rb_test_live_pause_and_cathup_i_frames_mpeg2_clear(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 
			  18000 /* time_shift */, 
			  1000 /* time_to_play_in_shift */,
			  XTRUE /* should_catchup */,
			  6000 /* catchup_speed */);				   
}

void ms_rb_test_live_pause_and_cathup_i_frames_mpeg2_scrambled(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, 
			  18000 /* time_shift */, 
			  1000 /* time_to_play_in_shift */,
			  XTRUE /* should_catchup */,
			  6000 /* catchup_speed */);				   
}

void ms_rb_test_live_pause_and_cathup_i_frames_mpeg4_scrambled(void)
{
    ms_rb_live_pause(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, 
			  18000 /* time_shift */, 
			  1000 /* time_to_play_in_shift */,
			  XTRUE /* should_catchup */,
			  6000 /* catchup_speed */);				   
}


void ms_rb_test_rewind_into_rb_mpeg2_clear(void)
{
    ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 
			  -2000 /* rewind_speed */, 
			  5000 /* time_to_rewind */,
			  XFALSE /* should_catchup */,
			  -1 /* catchup_speed */);				   
}

void ms_rb_test_rewind_into_rb_mpeg2_scrambled(void)
{
    ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, 
			  -2000 /* rewind_speed */, 
			  5000 /* time_to_rewind */,
			  XFALSE /* should_catchup */,
			  -1 /* catchup_speed */);				   
}

void ms_rb_test_rewind_into_rb_mpeg4_srambled(void)
{
    ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, 
			  -2000 /* rewind_speed */, 
			  5000 /* time_to_rewind */,
			  XFALSE /* should_catchup */,
			  -1 /* catchup_speed */);				   
}


void ms_rb_test_rewind_into_rb_and_catchup_up_mpeg2_clear(void)
{
    ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 
			  -2000 /* rewind_speed */, 
			  5000 /* time_to_rewind */,
			  XTRUE /* should_catchup */,
			  2000 /* catchup_speed */);				   
}

void ms_rb_test_rewind_into_rb_and_catchup_up_mpeg2_scrambled(void)
{
    ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, 
			  -2000 /* rewind_speed */, 
			  5000 /* time_to_rewind */,
			  XTRUE /* should_catchup */,
			  2000 /* catchup_speed */);				   
}

void ms_rb_test_rewind_into_rb_and_catchup_up_mpeg4_scrambled(void)
{
    ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, 
			  -2000 /* rewind_speed */, 
			  5000 /* time_to_rewind */,
			  XTRUE /* should_catchup */,
			  2000 /* catchup_speed */);				   
}

