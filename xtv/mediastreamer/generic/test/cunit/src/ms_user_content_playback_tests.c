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
#define VIDEO_AUDIO_DEFAULT_FILE "http://avery/user-content/House_S07E04_HDTV_XviD-LOL.avi"
#define VIDEO_AUDIO_DEFAULT_DURATION (((42*60) + 51) * 1000) /* milliseconds */

#define AV_AND_SUBS_DEFAULT_FILE "http://avery/user-content/127.Hours.2010.avi"
#define AV_AND_SUBS_DEFAULT_DURATION (((92*60) + 49) * 1000) /* milliseconds */

#define AUDIO_ONLY_DEFAULT_FILE "http://avery/user-content/audio_only.mp3"
#define AUDIO_ONLY_DEFAULT_DURATION (((3*60) + 35) * 1000) /* milliseconds */

#define PCM_DEFAULT_FILE "http://avery/user-content/B_LPCM_4.pcm?X_NDS_PVR_CONTENT_FORMAT=audio/L16;rate=44100;channels=2"
#define PCM_DEFAULT_DURATION (((3*60) + 25) * 1000)

#define NEW_FILE_FOR_TESTING "http://avery/user-content/B-MP2PS_P-11.mpg"
#define NEW_FILE_FOR_TESTING_DURATION (((25*60) + 3) *1000)

static char *g_url = 0;
static int  g_duration = 0;
static MS_TEST_SESSION g_user_content_test_session=MS_TEST_SESSION_ILLEGAL;

/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void ms_user_content_playback_set_content_av_default(void);
void ms_user_content_playback_set_content_av_and_subtitles_default(void);
void ms_user_content_playback_set_content_audio_only(void);
void ms_user_content_playback_set_default_content(void);
void ms_user_content_playback_set_default_pcm_content(void);

void ms_user_content_playback_start_paused(void);
void ms_user_content_playback_start_paused_in_middle_of_file(void);
void ms_user_content_playback_do_normal(void);
void ms_user_content_playback_do_smooth_tm(void);
void ms_user_content_playback_do_non_smooth_ff(void);
void ms_user_content_playback_do_jump_to_close_to_EOF(void);
void ms_user_content_playback_do_rewind(void);
void ms_user_content_playback_do_rewind_2000(void);
void ms_user_content_playback_do_rewind_speed_2000_for_25_seconds(void);
void ms_user_content_playback_do_pause(void);
void ms_user_content_playback_do_set_position(void);

void ms_user_content_playback_wait_EOF_10_seconds(void);
void ms_user_content_playback_wait_EOF_40_seconds(void);
void ms_user_content_playback_wait_BOF_0_seconds(void);
void ms_user_content_playback_wait_BOF_5_seconds(void);
void ms_user_content_playback_wait_BOF_10_seconds(void);


void ms_user_content_playback_do_normal_0_seconds(void);
void ms_user_content_playback_do_normal_2000_seconds(void);
void ms_user_content_playback_do_smooth_tm_0_seconds(void);
void ms_user_content_playback_do_non_smooth_ff_0_seconds(void);
void ms_user_content_playback_do_jump_to_close_to_EOF_0_seconds(void);
void ms_user_content_playback_do_rewind_0_seconds(void);
void ms_user_content_playback_do_rewind_2000_0_seconds(void);
void ms_user_content_playback_set_position_close_to_EOF(void);


void ms_user_content_playback_select_only_video(void);
void ms_user_content_playback_add_audio_to_selection(void);
void ms_user_content_playback_add_audio_to_selection_with_offset(void);
void ms_user_content_playback_remove_audio_from_selection(void);
void ms_user_content_playback_add_subtitles_to_selection(void);
void ms_user_content_playback_add_subtitles_to_selection_with_offset(void);
void ms_user_content_playback_remove_subtitles_from_selection(void);

void ms_user_content_playback_set_position_after_EOF(void);
void ms_user_content_playback_set_position_before_BOF(void);
void ms_user_content_playback_do_normal_30_minutes(void);

void ms_user_content_close_connection(void);


/*****************************************************************************\
\Tests - Choose content
\*****************************************************************************/

void ms_user_content_playback_set_content_av_default(void)
{
    g_url = VIDEO_AUDIO_DEFAULT_FILE;
    g_duration = VIDEO_AUDIO_DEFAULT_DURATION; 
#ifdef SELECTION
    MS_TEST_SetUserContentSubtitlesSelection(XFALSE);
#endif    
}

void ms_user_content_playback_set_content_av_and_subtitles_default(void)
{
/*    g_url = NEW_FILE_FOR_TESTING;
    g_duration = NEW_FILE_FOR_TESTING_DURATION;
*/
    g_url = AV_AND_SUBS_DEFAULT_FILE;
    g_duration = AV_AND_SUBS_DEFAULT_DURATION; 

#ifdef SELECTION
    MS_TEST_SetUserContentSubtitlesSelection(XTRUE);
#endif
}

void ms_user_content_playback_set_content_audio_only(void)
{
    g_url = AUDIO_ONLY_DEFAULT_FILE;
    g_duration = AUDIO_ONLY_DEFAULT_DURATION;
}

void ms_user_content_playback_set_default_pcm_content(void)
{
    g_url = PCM_DEFAULT_FILE;
    g_duration = PCM_DEFAULT_DURATION;
}

void ms_user_content_playback_set_default_content(void)
{
    if (g_url == 0)
    {
	g_url = AV_AND_SUBS_DEFAULT_FILE;
	g_duration = AV_AND_SUBS_DEFAULT_DURATION; 
#ifdef SELECTION
	MS_TEST_SetUserContentSubtitlesSelection(XTRUE);
#endif
    }
}


/*****************************************************************************\
\Tests - Run user content tests on Chosen content
\*****************************************************************************/

void ms_user_content_playback_start_paused(void)
{
    MS_TEST_STATUS stat = MS_TEST_OK;
    
    stat = ms_playback_begin(MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK, 
			     g_url,
			     0,
			     MS_TEST_SEEK_START,
			     0,
			     &g_user_content_test_session);

    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_user_content_playback_start_paused",
		    "ms_playback_begin failed");

}

void ms_user_content_playback_start_paused_in_middle_of_file(void)
{
    MS_TEST_STATUS stat = MS_TEST_OK;

    stat = ms_playback_begin(MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK, 
			     g_url,
			     0, /* paused */
			     MS_TEST_SEEK_START,
			     g_duration/2,
			     &g_user_content_test_session);

    MS_CUNIT_ASSERT(stat == 0,
		    "ms_user_content_playback_start_paused_in_middle_of_file",
		    "Failed to begin playback.");

}

void ms_user_content_playback_do_normal(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_NORMAL,
					   10, /* 10 seconds */
					   0  /* position - irrelevant */);
}

void ms_user_content_playback_do_smooth_tm(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_SMOOTH_TM,
                                           10, /* 10 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_non_smooth_ff(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_NON_SMOOTH_FF,
                                           10, /* 10 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_jump_to_close_to_EOF(void)
{
    ms_user_content_playback_set_custom_speed(g_user_content_test_session,
					      20, /* 20 seconds */
					      g_duration/20);  /* custeom speed */ 
}
void ms_user_content_playback_do_rewind(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_REWIND,
                                           10, /* 10 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_rewind_2000(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_REWIND_2000,
                                           10, /* 10 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_normal_0_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_NORMAL,
					   0, /* 0 seconds */
					   0   /* position - irrelevant */);
}

void ms_user_content_playback_do_normal_2000_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_NORMAL,
					   2000, /* 0 seconds */
					   0   /* position - irrelevant */);

}

void ms_user_content_playback_do_smooth_tm_0_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_SMOOTH_TM,
                                           0, /* 0 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_non_smooth_ff_0_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_NON_SMOOTH_FF,
                                           0, /* 0 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_jump_to_close_to_EOF_0_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_SET_POSITION,
                                           1, /* 10 seconds */
                                           g_duration-5000);
}
void ms_user_content_playback_do_rewind_0_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_REWIND,
                                           0, /* 0 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_rewind_2000_0_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_REWIND_2000,
                                           0, /* 0 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_rewind_speed_2000_for_25_seconds(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_REWIND_2000,
                                           25, /* 10 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_pause(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_PAUSE,
                                           10, /* 10 seconds */
                                           0   /* position - irrelevant */ );
}

void ms_user_content_playback_do_set_position(void)
{
    MS_CUNIT_ASSERT(g_duration != 0,
		    "ms_user_content_playback_do_set_position",
		    "g_duration not initialized");
		    
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_SET_POSITION,
                                           10, /* 10 seconds */
                                           (g_duration / 2)-19000);
}

void ms_user_content_playback_wait_EOF_10_seconds(void)
{
    ms_wait_eof(g_user_content_test_session, XTRUE, 10000, XFALSE);
}

void ms_user_content_playback_wait_EOF_40_seconds(void)
{
    ms_wait_eof(g_user_content_test_session, XTRUE, 50000, XFALSE);
}

void ms_user_content_playback_wait_BOF_0_seconds(void)
{
    ms_wait_eof(g_user_content_test_session, XFALSE, 0, XFALSE);
}

void ms_user_content_playback_wait_BOF_5_seconds(void)
{
    ms_wait_eof(g_user_content_test_session, XFALSE, 5000, XFALSE);
}

void ms_user_content_playback_wait_BOF_10_seconds(void)
{
    ms_wait_eof(g_user_content_test_session, XFALSE, 10000, XFALSE);
}

void ms_user_content_playback_set_position_close_to_EOF(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_SET_POSITION,
                                           1, /* 1 seconds */
                                           g_duration -28000);

}

void ms_user_content_playback_select_only_video(void)
{
#ifdef SELECTION
    MS_TEST_SetUserContentVideoSelection(XTRUE);
    MS_TEST_SetUserContentAudioSelection(XFALSE);
    MS_TEST_SetUserContentSubtitlesSelection(XFALSE);
    MS_TEST_UserContentUpdateSelection();
#endif
}

void ms_user_content_playback_add_audio_to_selection(void)
{
#ifdef SELECTION
    MS_TEST_SetUserContentAudioSelection(XTRUE);
    MS_TEST_UserContentUpdateSelection();
#endif
}

void ms_user_content_playback_add_audio_to_selection_with_offset(void)
{
#ifdef SELECTION
    MS_TEST_SetUserContentAudioSelection(XTRUE);
    ms_user_content_playback_set_audio_offset(1000);
    MS_TEST_UserContentUpdateSelection();
#endif
}

void ms_user_content_playback_remove_audio_from_selection(void)
{
#ifdef SELECTION
    MS_TEST_SetUserContentAudioSelection(XFALSE);
    MS_TEST_UserContentUpdateSelection();
#endif
}

void ms_user_content_playback_add_subtitles_to_selection(void)
{
#ifdef SELECTION
    MS_TEST_SetUserContentSubtitlesSelection(XTRUE);
    MS_TEST_UserContentUpdateSelection();
#endif
}

void ms_user_content_playback_add_subtitles_to_selection_with_offset(void)
{
#ifdef SELECTION
    MS_TEST_SetUserContentSubtitlesSelection(XTRUE);
    ms_user_content_playback_set_subs_offset(1000);
    MS_TEST_UserContentUpdateSelection();
#endif
}

void ms_user_content_playback_remove_subtitles_from_selection(void)
{
#ifdef SELECTION
    MS_TEST_SetUserContentSubtitlesSelection(XFALSE);
    MS_TEST_UserContentUpdateSelection();
#endif
}


void ms_user_content_playback_set_position_before_BOF(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_SET_POSITION,
                                           1, /* 1 seconds */
                                           -5);
}

void ms_user_content_playback_do_normal_30_minutes(void)
{
    ms_user_content_playback_do_transition(g_user_content_test_session,
					   E_TRANSITION_TYPE_GO_NORMAL,
					   30*60, /* 0 seconds */
					   0   /* position - irrelevant */);
}

void ms_user_content_close_connection(void)
{
    ms_playback_end(g_user_content_test_session);
}
 

