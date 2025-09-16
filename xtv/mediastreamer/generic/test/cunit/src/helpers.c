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

/** @addtogroup helpers 
 * @{
 */
/**
 * 
 * @file   helpers.c
 * @author Gal Moshitch
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit helper funcitons for ms for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include "ms.h"
#include "ms_utils.hpp"
#include "ms_test.h"
#include "ms_test_hooks.h"
#include "helpers.h"
#include "mscunit.h"
#include "CUnit.h"
#include "xtvfsapi.h"
/* project include files */			
#include <stdbool.h>
#include <string.h> /* for strcpy */
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */
#include <stdint.h> 
#include <assert.h>
#include <stdlib.h>

/* includes to get eth0 address */
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <sched.h>
#include <pthread.h>

/* soap stuff */
#include "interactive/msl/soapStub.h"
/* #include "soapH.h" */
/* #include "msl.nsmap" */

#ifdef MS_DRM_VIDEOGUARD_SIM
#include "drm_vgc_sim/inc/drm_sim_control.hpp"
#endif /* MS_DRM_VIDEOGUARD_SIM */


#define ERROR_MSG_SIZE 400
#define MS_MAX_DEBUG_LINE     254
/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/

#define HLP_ABS(x) ((x >0)? x : -1*x)
#define TOLLERANCE_FACTOR (4)
#define FRAME_PROGRESSION_TOLLERANCEIN_MSEC 10
#define DUMMY_REC_FILE "dummy\\str.str"

#define MAX_SLAVES 8
#define MAX_IP 16 /* xxx.xxx.xxx.xxx\0 */
#define SLAVES_FILE "/NDS/bin/slaves_ips.cfg" /* copied by run_target script */
#define MAX_URL_LEN 256
#define MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE 7777
typedef struct _StreamFromNetCallRequest {
    int client_id;
    MS_TEST_CHANNEL_TYPE channel_type;
    int cm_id;
    MS_TEST_STATUS status;    
    int is_valid;
    int drm_sim_num_op;
} StreamFromNetCallRequest;

/* used to pass info to the frame validation thread  */
typedef struct _FrameValidationRequest{
    int frames_per_second;
    int tolerance;
}FrameValidationRequest;

/*****************************************************************************\
\Variables		      					    
\*****************************************************************************/
static XBOOL IgnoreFailure = XFALSE;

static XBOOL EofReached;
static XBOOL IsEof;
static MS_TEST_SESSION EofSession;

static int DecoderEventsSupported=0;
static int TpidMonitoringSupported=1;
static int HijackPlaybackConnection;
static int HijackRecordConnection;
static int DisableGetPosition=0;
static int XconTypeToHijack;
static char* Url;
static int CMID;
static int EnableAV;
static int ShouldOverridePids;
static int VideoPid;
static int AudioPid;
static int VideoEncoding;
static int AudioEncoding; 
static int IsABRVoD;
static int InjectedContentToDemux;
static char HTTPServerPath[100];
static int HTTPServerPort;
static int ForceNoDRM=0;
/*for frame validation  */
static char* DecoderProcfsPath = NULL;;
static int BadFrameProgressionCount = 0;
static XBOOL FrameTestInProgress = XFALSE;
/*for average frame rate test */
static uint32_t time_stamp_for_frame_count = 0u;
static int frame_count = 0u;

static int g_user_content_current_speed = 0;
static char SlaveIPAddresses[MAX_SLAVES][MAX_IP];
static int  SlavesCount = 0;
 
static int                   HijackSetSpeed = 0;
static int                   SpeedToHijack  = 0;
static MS_MULTICAST_ACTION   MulticastAction = MS_COMPONENT_OPERATION_INVALID;
static char *                MulticastAddrArray = "";
static unsigned int          MulticastAddrArraySize = 0;
static unsigned short        MulticastPort = 0;

static char                 Root[50];
/*****************************************************************************\
\private functions prototypes
\*****************************************************************************/

/* int get_file_size(char *file_name); */

char* VarToString(MS_TEST_HOOKS_VAR_NAME var_name);

static void helpers_ms_test_nfy(MS_TEST_SESSION  test_session, XBOOL isEof);

static int helpers_assert_position(MS_TEST_SESSION 	test_session,
				   int         	expected_position, 
				   int         	tollerance);

/* creates a new thread that checks the frame progression every second   */
void helpers_start_validate_frame_count(int frames_per_second,
					int tollerance);
/* destroys the frame validation thread and checks for bad frame progression */
void helpers_stop_validate_frame_count(void);
/* takes a time stamp and a frame count  - to be used for frame rate progression  */
void helpers_update_frame_count_and_time_stamp(void);
/* checks the average frame progression */
void helpers_check_frame_progression(int fps, int allowed_deviation_percentage);
/* a function that will be executed by the frame validation thread */
void* FrameValidationThread(void *p_arg);
/* returns the current frame count as received from the procfs  */
int   helpers_get_frame_count(void);

void* StreamFromNetCallerThread(void *p_arg);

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
/*****************************************************************************\
\Function Implementation
\*****************************************************************************/
void helpers_init(void)
{
    MS_TEST_Init();
    MS_TEST_RegisterEofNfyCb(helpers_ms_test_nfy);
}

void set_root(char* root_name)
{
    strcpy(Root,root_name);
    printf("helpers root=%s\n",Root);
}
/*****************************************************************************\
\Live helpers
\*****************************************************************************/

MS_TEST_STATUS ms_live_begin(MS_TEST_CHANNEL_TYPE channel_type, MS_TEST_SESSION *p_ms_test_session)
{  
    return MS_TEST_LiveBegin(channel_type, p_ms_test_session);
}

MS_TEST_STATUS ms_live_end(MS_TEST_SESSION ms_test_session)
{
    return MS_TEST_LiveEnd(ms_test_session);
}

MS_TEST_STATUS ms_live_X_seconds(MS_TEST_CHANNEL_TYPE channel_type, int num_seconds)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_live_begin(channel_type, &test_session);   

    MS_CUNIT_ASSERT(status == 0,
		    "ms_live_X_seconds",
		    "ms_live_begin failed");

    if (status == 0)
    {
	sleep(num_seconds); 
	status = ms_live_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_live_X_seconds",
			"ms_live_end failed");
    }
    
    return status;
}

/*****************************************************************************\
\Record helpers
\*****************************************************************************/

MS_TEST_STATUS ms_record_begin(MS_TEST_CHANNEL_TYPE channel_type, char *file_name, XBOOL is_append, MS_TEST_SESSION *p_ms_test_session)
{
    return MS_TEST_RecordBegin(channel_type, file_name, is_append, p_ms_test_session);
}

MS_TEST_STATUS ms_record_end(MS_TEST_SESSION ms_test_session)
{
    return MS_TEST_RecordEnd(ms_test_session);
}

MS_TEST_STATUS ms_record_X_seconds(MS_TEST_CHANNEL_TYPE channel_type, char *file_name, int num_seconds, XBOOL is_append)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_record_begin(channel_type, file_name, is_append, &test_session);   

    MS_CUNIT_ASSERT(status == 0,
		    "ms_record_X_seconds",
		    "ms_record_begin failed");

    if (status == 0)
    {
	sleep(num_seconds); 
	status = ms_record_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_record_X_seconds",
			"ms_record_end failed");
    }
    
    return status;
}


/*****************************************************************************\
\Playback helpers
\*****************************************************************************/

MS_TEST_STATUS ms_playback_begin(MS_TEST_SESSION_TYPE session_type,
				 char *file_name,
				 int speed,
				 MS_TEST_SEEK_MODE seek_mode,
				 int position,
				 MS_TEST_SESSION *p_ms_test_session)
{
    MS_TEST_STATUS status = MS_TEST_PlaybackBegin(session_type, file_name, speed, seek_mode, position, p_ms_test_session);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		 "ms_playback_begin",
		 "MS_TEST_PlaybackBegin failed");
    return status;
}

MS_TEST_STATUS ms_playback_end(MS_TEST_SESSION ms_test_session)
{
    return MS_TEST_PlaybackEnd(ms_test_session);
}

MS_TEST_STATUS ms_playback_X_seconds(MS_TEST_SESSION_TYPE session_type,
				     char *file_name,
				     int speed,
				     MS_TEST_SEEK_MODE seek_mode,
				     int position,
				     int num_seconds)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_playback_begin(session_type, file_name, speed, seek_mode, position, &test_session);   
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_X_seconds",
		    "ms_playback_begin failed");
    if (status == MS_TEST_OK)
    {
	sleep(num_seconds); 
	status = ms_playback_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_playback_X_seconds",
			"ms_playback_end failed");
    }
    
    return status;
}


MS_TEST_STATUS ms_playback_X_seconds_validate_frames(MS_TEST_SESSION_TYPE session_type,
						     char *file_name,
						     int speed,
						     MS_TEST_SEEK_MODE seek_mode,
						     int position,
						     int num_seconds)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_playback_begin(session_type, file_name, speed, seek_mode, position, &test_session);   
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_X_seconds",
		    "ms_playback_begin failed");
    /* start the frame validation thread  */
    helpers_start_validate_frame_count(25*(speed/1000),FRAME_PROGRESSION_TOLLERANCEIN_MSEC*(speed/1000));
    if (status == MS_TEST_OK)
    {
	sleep(num_seconds); 
	helpers_stop_validate_frame_count();
	status = ms_playback_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_playback_X_seconds",
			"ms_playback_end failed");
    }
    
    return status;
}


MS_TEST_STATUS ms_playback_X_seconds_check_avg_frame_progression(MS_TEST_SESSION_TYPE session_type,
								  char *file_name,
								  int speed,
								  MS_TEST_SEEK_MODE seek_mode,
								  int position,
								  int num_seconds)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_playback_begin(session_type, file_name, speed, seek_mode, position, &test_session);

/* /\* only for "Device in use" test *\/ */
/*     sleep(1); */
/*     MS_TEST_SetSpeed(test_session,3001);     */

    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_X_seconds",
		    "ms_playback_begin failed");
    /* wait for 4 seconds untill the PB and the frame count will be valid  */
    sleep(4);
    /* take time stamp for the average frame progression test  */
    helpers_update_frame_count_and_time_stamp();
    if (status == MS_TEST_OK)
    {
	sleep(num_seconds-4); 
	/* check average frame progression. 10 precent deviation allowed */
	helpers_check_frame_progression(25,20);
	status = ms_playback_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_playback_X_seconds",
			"ms_playback_end failed");
    }
    
    return status;
}


void ms_playback_check_position_diff(MS_TEST_SESSION ms_test_session, int sleep_time, int expected_time_diff, int min_tollerance, XBOOL reduce_debug_level)
{
    MS_TEST_STATUS status;
    XLONG position_before, position_after;      
    int tollerance;

    if (DisableGetPosition)
    {
	printf(MS_TEST_PRINT_HEADER "Position diff checking is disabled\n");
	usleep(sleep_time*1000); /* need to sleep to let playback progress as expected */
	return;
    }
    
    usleep(1000*1000); /* stabilize playback */
    
    status = MS_TEST_GetPosition(ms_test_session, &position_before);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_check_position_diff",
		    "Get position failed");

    if (reduce_debug_level)
	MS_TEST_DecreaseDebugLevel();

    usleep(sleep_time*1000);

    if (reduce_debug_level)
	MS_TEST_IncreaseDebugLevel();
    
    status = MS_TEST_GetPosition(ms_test_session, &position_after);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_check_position_diff",
		    "Get position failed");

#if defined(DEBUG)
    /* Debug mode - if no error difference specified, assume +-10% */
    tollerance = (expected_time_diff / 10) + 1500;
#else
    /* Release mode - if no error difference specified, assume +-5% */
    tollerance = (expected_time_diff / 20) + 1500;
#endif

if (tollerance < min_tollerance)
{	
	tollerance = min_tollerance;
}
    /* no tpid monitoring  - if no error difference specified, assume +-20% */
    if (TpidMonitoringSupported == XFALSE)
    {
	printf(MS_TEST_PRINT_HEADER "tpid monitoring disabled. override tollerance to +-20 percent since position is not accurate\n");
	tollerance = (expected_time_diff / 5) + 1500;
    }


    /* tollerance should be absolute diff */
    if (tollerance < 0)
	tollerance *= -1;


    if ((position_after - position_before > expected_time_diff  + tollerance) ||
	(position_after - position_before < expected_time_diff - tollerance))
    {
	printf(MS_TEST_PRINT_HEADER "ERROR position_before=%ld position_after=%ld expected_time_diff=%d tollerance=%d FAILED\n",
		       position_before, position_after, expected_time_diff, tollerance);
	MS_CUNIT_ASSERT(XFALSE,
			"ms_playback_check_position_diff",
			"Check position diff failed");
    }
    else
    {
	printf(MS_TEST_PRINT_HEADER "position_before=%ld position_after=%ld expected_time_diff=%d tollerance=%d PASSED\n",
		       position_before, position_after, expected_time_diff, tollerance);
    }
}

MS_TEST_STATUS ms_playback_seek_and_test(MS_TEST_SESSION ms_test_session, MS_TEST_SEEK_MODE seek_mode, int position)
{    
    XLONG          position_before;
    XLONG          position_after;
    MS_TEST_STATUS status = MS_TEST_OK;
    int            diff; 

    status = MS_TEST_GetPosition(ms_test_session, &position_before);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_seek",
		    "Get position failed before set position from current");
    
    status = MS_TEST_Seek(ms_test_session, position, seek_mode);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_seek",
		    "Set position failed");
    
    status = MS_TEST_GetPosition(ms_test_session, &position_after);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_seek",
		    "Get position failed after set position from current");

    switch(seek_mode)
    {
	case MS_TEST_SEEK_START:
	    diff = HLP_ABS(position_after - position);
	    MS_CUNIT_ASSERT(diff < 3000,
			    "ms_playback_seek",
			    "set position is not accurate. Diff larger than 3 seconds");
	    break;
	case MS_TEST_SEEK_CURRENT:
	    diff = HLP_ABS((position_after - position_before) - position);
	    MS_CUNIT_ASSERT(diff < 5000,
			    "ms_playback_seek",
			    "set position from current is not accurate. Diff larger than 5 seconds");
	    break;
	case MS_TEST_SEEK_END:
	    printf("seek not tested for MS_TEST_SEEK_END");
	    break;
    }

    return status;
}

void ms_playback_test_seek_at_speed(char *file_name, int speed, MS_TEST_SEEK_MODE seek_mode, int position)
{
    MS_TEST_STATUS status = MS_TEST_OK;
    MS_TEST_SESSION ms_test_session;
    
    status = ms_playback_begin(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
			       file_name, 
			       1000, 
			       MS_TEST_SEEK_START, 
			       0, 
			       &ms_test_session);   
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_test_seek_at_speed",
		    "ms_playback_begin failed");

    if (speed != 1000)
    {
	status = ms_playback_set_speed(ms_test_session, speed);	
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_open_seek_and_test",
			"set speed failed");
    }

    sleep(1);
    
    status = ms_playback_seek_and_test(ms_test_session, seek_mode, position);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_open_seek_and_test",
		    "seek and test failed");

    status = ms_playback_end(ms_test_session);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
                    "ms_playback_open_seek_and_test",
                    "playback end failed");


}

MS_TEST_STATUS ms_playback_set_speed(MS_TEST_SESSION ms_test_session, int speed)
{
    MS_TEST_STATUS status = MS_TEST_OK;    

    status = MS_TEST_SetSpeed(ms_test_session, speed);
    
    return status;
}


void ms_playback_10_seconds(MS_TEST_SESSION_TYPE session_type, char *file_name)
{    
    ms_playback_10_seconds_at_speed(session_type, file_name, 1000);
}

void ms_playback_10_seconds_at_speed(MS_TEST_SESSION_TYPE session_type, char *file_name,int speed)
{
    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, speed, MS_TEST_SEEK_START, 0, &test_session);    
    if (status == MS_TEST_OK)
    {
	ms_playback_check_position_diff(test_session, 10000, 10000, 1500, XTRUE /* reduce debug */);
	ms_playback_end(test_session);
    }
}

void ms_playback_reach_eof(MS_TEST_SESSION_TYPE session_type, char *file_name)
{
    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 1000, MS_TEST_SEEK_END, 5000, &test_session);
    if (status == MS_TEST_OK)
    {
	ms_wait_eof(test_session, XTRUE /* eof */, 5000 /* timeout */, XFALSE /* no need to reduce debug */);
	ms_playback_end(test_session);    
    }
}

void ms_playback_speed_12000_reach_eof(MS_TEST_SESSION_TYPE session_type, char *file_name)
{
    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 1000, MS_TEST_SEEK_END, 50000, &test_session);
    if (status == MS_TEST_OK)
    {	
	usleep(1000*1000);
	status = MS_TEST_SetSpeed(test_session, 12000);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_speed_12000_reach_eof",
			"Set speed to 12000 failed");    
	
	ms_wait_eof(test_session, XTRUE /* eof */, 6000 /* timeout */, XTRUE /* reduce debug */);

	ms_playback_end(test_session);    
    }
}

void ms_playback_speed_4000_reach_eof(MS_TEST_SESSION_TYPE session_type, char *file_name)
{
    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 1000, MS_TEST_SEEK_END, 50000, &test_session);
    if (status == MS_TEST_OK)
    {	
	usleep(1000*1000);
	status = MS_TEST_SetSpeed(test_session, 4000);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_speed_12000_reach_eof",
			"Set speed to 12000 failed");    
	
	ms_wait_eof(test_session, XTRUE /* eof */, 18000 /* timeout */, XTRUE /* reduce debug */);

	ms_playback_end(test_session);    
    }
}


MS_TEST_STATUS ms_playback_set_position_after_eof_reached_and_speed_0(MS_TEST_SESSION_TYPE session_type, char *file_name)
{
    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 1000, MS_TEST_SEEK_END, 5000, &test_session);
    if (status == MS_TEST_OK)
    {
	ms_wait_eof(test_session, XTRUE /* eof */, 5000 /* timeout */, XFALSE /* no need to reduce debug */);

	status = MS_TEST_SetSpeed(test_session, 0);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_set_position_after_eof_reached_and_speed_0",
			"Set speed to 0 failed");    

	status = ms_playback_seek_and_test(test_session, MS_TEST_SEEK_START, 50000);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_set_position_after_eof_reached_and_speed_0",
			"Set speed to 0 failed");    

	ms_playback_end(test_session);    
    }
    return status; 
}

void ms_playback_speed_RW4000_reach_bof(MS_TEST_SESSION_TYPE session_type, char *file_name)
{
    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 0, MS_TEST_SEEK_START, 20000, &test_session);
    if (status == MS_TEST_OK)
    {
	usleep(1000*1000);
	status = MS_TEST_SetSpeed(test_session, -4000);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_speed_RW4000_reach_bof",
			"Set speed to -4000 failed");    

	ms_wait_eof(test_session, XFALSE /* bof */, 5000 /* timeout */, XTRUE /* reduce debug */);

	ms_playback_end(test_session);    
    }
}

void ms_playback_speed_RW30000_reach_bof(MS_TEST_SESSION_TYPE session_type, char *file_name)
{

    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 0, MS_TEST_SEEK_START, 110000, &test_session);
    if (status == MS_TEST_OK)
    {
	usleep(1000*1000);
	status = MS_TEST_SetSpeed(test_session, -30000);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_speed_RW30000_reach_bof",
			"Set speed to -30000 failed");    

	ms_wait_eof(test_session, XFALSE /* bof */, 4000 /* timeout */, XTRUE /* reduce debug */);

	ms_playback_end(test_session);    
    }
}

void ms_playback_speed_1000_speed_1000(MS_TEST_SESSION_TYPE session_type, char *file_name, int speed)
{
    MS_TEST_SESSION test_session;
    int sleep_secs;
	
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 1000, MS_TEST_SEEK_START, 0, &test_session);
    if (status == MS_TEST_OK)
    {
	sleep(1);
	status = MS_TEST_SetSpeed(test_session, speed);
	
	/* assume 2 mintues files - check how much we can play - assume as safety 80 seconds content */
	sleep_secs = 80*1000 / speed;
	if (sleep_secs > 20)
	    sleep_secs = 20; /* no need to play for more than 20 seconds */
	
	ms_playback_check_position_diff(test_session, sleep_secs*1000, sleep_secs*speed, speed /* minimum tollerance */, XTRUE /* reduce debug */);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_speed_1000_speed_1000",
			"Check position diff failed");    
		
	status = MS_TEST_SetSpeed(test_session, 1000);
	
	usleep(1000*1000);
	
	ms_playback_end(test_session);    
    }
}

void ms_playback_append_same_polarity(MS_TEST_SESSION_TYPE session_type, char *file_name)
{
    MS_TEST_SESSION test_session;
    MS_TEST_STATUS status = ms_playback_begin(session_type, file_name, 1000, MS_TEST_SEEK_START, 55000, &test_session);
    if (status == MS_TEST_OK)
    {
	ms_playback_check_position_diff(test_session, 10000, 10000, 0, XTRUE /* reduce debug */);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_playback_append_same_polarity",
			"Did not playback properly 10 seconds of content over append point");    

	ms_playback_end(test_session);    
    }
}

void ms_user_content_playback_do_transition(MS_TEST_SESSION        session,
					    TRANSITION_TYPE        transition_type,
					    int                    transition_duration,
					    int                    position)
{
    XLONG position_before;
    XLONG expected_position =0;   
    MS_TEST_STATUS status;
    int new_speed = 0;
    XBOOL do_set_speed = XFALSE;
    XBOOL do_set_position = XFALSE;
    int   tollerance;
       
    status = MS_TEST_GetPosition(session, &position_before);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_user_content_playback_do_transition",
		    "Get position failed");

    switch (transition_type)
    {
	case E_TRANSITION_TYPE_GO_NORMAL:
	    do_set_speed = XTRUE;
	    new_speed = 1000;
	    break;
	case E_TRANSITION_TYPE_GO_SMOOTH_TM:	   
	    do_set_speed = XTRUE;
	    if (g_user_content_current_speed == 2000)
	    {
		new_speed = 1500;
	    }
	    else
	    {
		new_speed = 2000;
	    }    
	    break;
	case E_TRANSITION_TYPE_GO_NON_SMOOTH_FF:
	    do_set_speed = XTRUE;
	    if (g_user_content_current_speed == 6000)
	    {
		new_speed = 5000;
	    }
	    else
	    {
		new_speed = 6000;
	    }    
	    break;
	case E_TRANSITION_TYPE_GO_REWIND:
	    do_set_speed = XTRUE;
            if (g_user_content_current_speed == -6000)
            {
                new_speed = -4000;
            }
            else
            {
                new_speed = -5000;
            }
	    break;
	case E_TRANSITION_TYPE_GO_REWIND_2000:
	    do_set_speed = XTRUE;
	    new_speed = -2000;
	    break;
	case E_TRANSITION_TYPE_GO_PAUSE:
	    do_set_speed = XTRUE;
	    new_speed = 0;
	    break;
	case E_TRANSITION_TYPE_GO_SET_POSITION:
	    do_set_position = XTRUE;
	    
	    break;
	default:
	    MS_CU_FAIL("ms_user_content_playback_do_transition: Wrong case. Fix test.");
	    break;
	    
    }

    if (do_set_speed == XTRUE)
    {
	status = MS_TEST_SetSpeed(session, new_speed);
	MS_CUNIT_ASSERT(status == 0,
			"ms_user_content_playback_do_transition",
			"Failed to set speed.");	    	 
	if (status == 0)
	{
	    g_user_content_current_speed = new_speed;
	}
	expected_position = position_before;
    }
    else if (do_set_position == XTRUE)
    {
	status = MS_TEST_Seek(session,
			    position,
			    MS_TEST_SEEK_START);
	MS_CUNIT_ASSERT(status == 0,
                        "ms_user_content_playback_do_transition",
                        "Failed to seek");
	
	expected_position = position;

    }

    if( expected_position < 0)
    {
	expected_position = 0;
    }
    tollerance = 30000 + TOLLERANCE_FACTOR * HLP_ABS(g_user_content_current_speed);
    expected_position = helpers_assert_position(session, expected_position, tollerance);

    sleep (transition_duration);

    expected_position += g_user_content_current_speed*transition_duration;

    if( expected_position < 0)
    {
	expected_position = 0;
    }

    helpers_assert_position(session, expected_position, tollerance);
   

}

void ms_user_content_playback_set_custom_speed(MS_TEST_SESSION  session,
					       int 		sleep_time, 
					       int 		new_speed)
{
    XLONG position_before, expected_position;   
    MS_TEST_STATUS status;
    int   tollerance;

    status = MS_TEST_GetPosition(session, &position_before);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_user_content_playback_set_custom_speed",
		    "Get position failed");
    
    status = MS_TEST_SetSpeed(session, new_speed);
    MS_CUNIT_ASSERT(status == 0,
		    "ms_user_content_playback_set_custom_speed",
		    "Failed to set speed.");	    	 
    if (status == 0)
    {
	g_user_content_current_speed = new_speed;
    }
    expected_position = position_before;

    if( expected_position < 0)
    {
	expected_position = 0;
    }
	
    tollerance = 4000 + TOLLERANCE_FACTOR * HLP_ABS(g_user_content_current_speed);
    expected_position = helpers_assert_position(session, expected_position, tollerance);

    sleep (sleep_time);

    if( expected_position < 0)
    {
	expected_position = 0;
    }

    expected_position += g_user_content_current_speed*sleep_time;
    helpers_assert_position(session, expected_position, tollerance);

}

/*****************************************************************************\
\Review Buffer helpers
\*****************************************************************************/
void ms_rb_live_pause(MS_TEST_CHANNEL_TYPE channel_type, int time_shift, int time_to_play_in_shift, XBOOL should_catchup, int catchup_speed)
{
    MS_TEST_SESSION live_session;
    MS_TEST_SESSION record_session;
    MS_TEST_SESSION pb_session;
    MS_TEST_STATUS status;

    if (!DecoderEventsSupported && time_shift < 10000)
    {
	printf(MS_TEST_PRINT_HEADER "override time_shift to 10000 seconds in order not to play near live since decoder events are not supported\n");
	time_shift=20000; /* if decoder events are not supported, shift at least 20 seconds from live for safety */
    }

    status = ms_record_begin(channel_type, "rb1\\str.str", XFALSE /* is_append */, &record_session);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_rb_live_pause",
		    "Check position diff failed");    
    
    if (status == MS_TEST_OK)
    {
	ms_live_begin(channel_type, &live_session);
	sleep(10);
	ms_live_end(live_session);
	ms_clear_eof();
	ms_playback_begin(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "rb1\\str.str", 0 /*speed*/, MS_TEST_SEEK_END, 0, &pb_session);
	usleep(1000*time_shift);
	status = MS_TEST_SetSpeed(pb_session, 1000);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_rb_live_pause",
			"set speed to 1000 to resume after live pause failed");
	ms_check_no_eof(time_to_play_in_shift, XFALSE /* no need to reduce debug */);
	if (should_catchup)
	{
	    status = MS_TEST_SetSpeed(pb_session, catchup_speed);
	    MS_CUNIT_ASSERT(status == MS_TEST_OK,
			    "ms_rb_live_pause",
			    "Set speed in order to catchup to live failed");    
	    
	    ms_wait_eof(pb_session, 
			XTRUE /* eof */, 
			(time_shift*1000/(catchup_speed-1000))+3000, /* give 2 seconds for safety as we may gather drift while playing in shift */
			XTRUE /* reduce debug */);  
	}
	ms_playback_end(pb_session);    
	ms_record_end(record_session);
    }
}

void ms_rb_rewind_into_rb(MS_TEST_CHANNEL_TYPE channel_type, int rewind_speed, int time_to_rewind, XBOOL should_catchup, int catchup_speed)
{
    MS_TEST_SESSION live_session;
    MS_TEST_SESSION record_session;
    MS_TEST_SESSION pb_session;
    MS_TEST_STATUS status;
    int rb_depth, rec_start_time;

    if (!DecoderEventsSupported && 
	(channel_type == MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR || channel_type == MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED) &&
	rewind_speed >= -4000)
    {
	printf(MS_TEST_PRINT_HEADER "override speed to -6000 since smooth rewind without decoder events will stop long before real BOF\n");
	rewind_speed = -6000;
    }

    status = ms_record_begin(channel_type, "rb1\\str.str", XFALSE /* is_append */, &record_session);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_rb_rewind_into_rb",
		    "Check position diff failed");    
    rec_start_time = get_time_in_milli();
    
    if (status == MS_TEST_OK)
    {
        ms_live_begin(channel_type, &live_session);
	usleep(1000*(((rewind_speed*-1)/1000)*(time_to_rewind))); /* get RB buffer deep enough for rewind */
	ms_live_end(live_session);
	ms_clear_eof();
	ms_playback_begin(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, "rb1\\str.str", rewind_speed, MS_TEST_SEEK_END, 0, &pb_session);
	rb_depth = (get_time_in_milli() - rec_start_time);
	while (rb_depth <= 2000)
	{
	    sleep(1);
	    rb_depth = (get_time_in_milli() - rec_start_time);
	}
	printf(MS_TEST_PRINT_HEADER "rb_depth is %d\n", rb_depth);
	ms_wait_eof(pb_session, XFALSE /* bof */, (rb_depth*1000)/(rewind_speed*-1)+5000, XTRUE /* reduce debug level */);
	if (should_catchup)
	{
	    rb_depth = (get_time_in_milli() - rec_start_time);
	    printf(MS_TEST_PRINT_HEADER "rb_depth is %d\n", rb_depth);
	    ms_clear_eof();

	    /* add this hijack because of drivers problem on DBS box when changing from i-frame trick mode at speed -6000 to smooth at speed 2000*/
	    status = MS_TEST_SetSpeed(pb_session, 1000);
	    sleep(2);

	    status = MS_TEST_SetSpeed(pb_session, catchup_speed);
	    MS_CUNIT_ASSERT(status == MS_TEST_OK,
			    "ms_rb_rewind_into_rb",
			    "Set speed in order to catchup to live failed");    
	    ms_wait_eof(pb_session, 
			XTRUE /* eof */, 
			((rb_depth/(catchup_speed-1000))*1000)+5000, /* add 5 seconds since the stream is growing and we may have a drift */
			XTRUE /* reduce debug */); 
	}
	ms_playback_end(pb_session);    
	ms_record_end(record_session);
    }
}


/*****************************************************************************\
\PDL helpers
\*****************************************************************************/
void ms_pdl_download(XCONNECTION xcon, 
		     char *url, 
		     int   download_offset, 
		     int   download_length, 
		     int   expected_download_time, 
		     XBOOL  is_stream,
		     char *file_name)
{
    MS_TEST_STATUS status;
    char dir_name[100];
    char *dir_end;
    
    memset(dir_name, 0, sizeof(dir_name));
    dir_end = strrchr(file_name, '\\');
    if (dir_end == NULL)
    {
	MS_CUNIT_ASSERT(dir_end != NULL,
			"ms_pdl_download",
			"Failed to parse directory name");
	return;
    }
    strncpy(dir_name, file_name, dir_end - file_name);
    XTVFS_MkDir(dir_name);

    status = MS_TEST_DownloadOpen((XUCHAR*)url, 
				download_offset, 
				download_length, 
				is_stream, 
				(XUCHAR*)file_name, 
				xcon);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_pdl_download",
		    "Open download failed");    

    if (status == MS_TEST_OK)
    {
	status = MS_TEST_DownloadRun(xcon);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_pdl_download",
			"run download failed");

	ms_wait_eof(xcon, XTRUE /* eof */, expected_download_time, XTRUE /* reduce debug level */);

	status = MS_TEST_DownloadStop(xcon);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_pdl_download",
			"stop download failed");

	status = MS_TEST_DownloadClose(xcon);
	MS_CUNIT_ASSERT(status == MS_TEST_OK,
			"ms_pdl_download",
			"close download failed");
    }
}

/*****************************************************************************\
\user content playback helpers
\*****************************************************************************/
MS_TEST_STATUS ms_user_content_playback_update_selection(XBOOL change_video, 
							 XBOOL change_audio,
							 XBOOL change_subtitles, 
							 int new_audio_offset, 
							 int new_subs_offset)
{
    assert(0);
    return MS_TEST_OK;
}

/*****************************************************************************\
\ABR VOD/LIVE helpers
\*****************************************************************************/

MS_TEST_STATUS ms_abr_streaming_begin(
    char 			*url, 
    int 			 video_pid,
    int 			 audio_pid,
    MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
    MS_COMPONENT_ENCODING_TYPE 	 audio_encoding,
    int                          is_abr_vod,
    int                          record_duration_seconds,
    MS_TEST_SESSION             *p_session)
{

    printf(MS_TEST_PRINT_HEADER "ms_abr_live_begin url=%s video_pid=%d audio_pid=%d video_enc=%d audio_enc=%d\n", 
	   url, 
	   video_pid, 
	   audio_pid,
	   video_encoding,
	   audio_encoding);

    /* dummy recording - we don't care about the channel since we are overriding the pids,
       nevertheless the duration of the recording should be long enough for cases we want to perform SetPosition 
       as we're hijacking local playback*/
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
			DUMMY_REC_FILE, 
			record_duration_seconds,
			XFALSE);
    
    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE;
    Url=url;
    DisableGetPosition = 1;
    EnableAV = 1;
    ShouldOverridePids = 1;
    VideoPid = video_pid;
    AudioPid = audio_pid;
    VideoEncoding = video_encoding;
    AudioEncoding = audio_encoding;
    IsABRVoD = is_abr_vod;
    
    return ms_playback_begin(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
			     DUMMY_REC_FILE,
			     1000, /* speed */
			     MS_TEST_SEEK_START,
			     0, /* position */
			     p_session);   
}


MS_TEST_STATUS ms_abr_vod_set_and_get_pos(
    XLONG           	 position_to_set,
    MS_TEST_SESSION      session)
{
            
    MS_TEST_STATUS 	status 		    = MS_TEST_OK;
    XLONG          	actual_new_position = 0;
    /* the allowed tollerance is max chunk size we assume now (5 seconds)
       because ABRlib currently jumps in chunk resolution */
    XULONG              allowed_jump_tollerance = 5000;

    status = MS_TEST_AbrSetAndGetPosition(session,
					position_to_set,
					MS_TEST_SEEK_START,
					&actual_new_position);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_abr_set_and_get_pos",
		    "MS_TEST_AbrSetAndGetPosition failed");
    
    if(status == MS_TEST_OK)
    {
	/* cmoparing the actual and expected position*/
	
	/* NOTE: currently this function supports only jump with start ref point on VOD asset,
	   to support diffenrent jump the caculation below should be changed */
	
	if ((actual_new_position > (position_to_set + allowed_jump_tollerance)) || (actual_new_position < (position_to_set - allowed_jump_tollerance)))
	{
	    printf(MS_TEST_PRINT_HEADER "ERROR!! jump out of allowed interval. Expected position is %ld, actual is %ld \n", position_to_set, actual_new_position);
	    status = MS_TEST_ERROR;
	    MS_CUNIT_ASSERT(status == MS_TEST_OK,
			    "ms_abr_set_and_get_pos",
			    "MS_TEST_AbrSetAndGetPosition failed");
	}
	else
	{
	    printf(MS_TEST_PRINT_HEADER "jump suceeded. Expected position is %ld, actual is %ld\n", position_to_set, actual_new_position);
	}
	
    }
    
    return status;
}

MS_TEST_STATUS ms_abr_streaming_end(MS_TEST_SESSION session)
{
    printf(MS_TEST_PRINT_HEADER "ms_abr_live_end\n");
    
    HijackPlaybackConnection = 0;
    XconTypeToHijack = MS_XCON_TYPE_INVALID;
    Url="";
    DisableGetPosition = 0;
    EnableAV = 0;
    ShouldOverridePids = 0;
    
    return ms_playback_end(session);
}


/*****************************************************************************\
\Vertical Home Network
\   Full functionality and helper functions
\*****************************************************************************/
MS_TEST_STATUS ms_load_slaves(int *p_num_clients_connected)
{
    FILE *file;
    int i, j;
    char *p_ip;
    int num_clients_in_files=0;

    *p_num_clients_connected=0;
    
    if (SlavesCount == 0) 
    {
	file = fopen(SLAVES_FILE, "r");
	
	for (i=0 ; i<MAX_SLAVES ; ++i)
	{
	    p_ip = fgets(SlaveIPAddresses[i], MAX_IP, file);
	    if (p_ip == NULL)
		break;
	    
	    if (SlaveIPAddresses[i][strlen(SlaveIPAddresses[i])-1] == '\n')
	    {
		SlaveIPAddresses[i][strlen(SlaveIPAddresses[i])-1] = '\0';
	    }
	    
	    num_clients_in_files++;
	    printf(MS_TEST_PRINT_HEADER "Slave %i ip %s\n", i+1, SlaveIPAddresses[i]);
	}
	
	for (i=0 ; i<num_clients_in_files ; ++i)
	{
	    int connected=0;
	    for (j=0 ; j<60 ; j++)
	    {
		if (ms_check_connection_to_client(i) != MS_TEST_OK)
		{
		    printf(MS_TEST_PRINT_HEADER "Slave %d address %s is not ready yet.... try number %d\n", 
			   i+1,
			   SlaveIPAddresses[i], 
			   j);
		}
		else
		{
		    printf(MS_TEST_PRINT_HEADER "Slave %d address %s connected!\n", 
			   i+1,
			   SlaveIPAddresses[i]);
		    connected=1;
		    /* only inc for sucessfull client */
		    SlavesCount++;
		    break;
		}
		sleep(1);
	    }
	    if (connected == 0)
	    {
		MS_CUNIT_ASSERT(false, 
				"ms_load_slaves",
				"Error. Couldn't connect to slaves...");
		return MS_TEST_ERROR;
	    }
	}
    }

    *p_num_clients_connected = SlavesCount;
    

    printf(MS_TEST_PRINT_HEADER "%d Slaves connected!\n",
	   *p_num_clients_connected );
    return MS_TEST_OK;
}

MS_TEST_STATUS ms_check_connection_to_client(int client_id)
{
    char endpoint[100];
    int  soap_res;
    struct soap soap;
    struct ns__GetSessionIDResult result;

    sprintf(endpoint, "http://%s:8080/msl_server", SlaveIPAddresses[client_id]); /* interactive address */
    soap_init(&soap); 
    soap_res = soap_call_ns__GetSessionID(&soap, endpoint, NULL, &result);   
    
    soap_destroy(&soap); // dealloc class instances 
    soap_end(&soap); // dealloc deserialized data 
    soap_done(&soap); // cleanup and detach soap struct     
    if (soap_res != 0)
	return MS_TEST_ERROR;
    return MS_TEST_OK;    
}

int ms_get_my_ip_address(char *p_address_buf, int buf_len)
{
    int sock, i;
    struct ifreq ifreqs[20];
    struct ifconf ic;
    ic.ifc_len = sizeof ifreqs;
    ic.ifc_req = ifreqs;    

    memset(p_address_buf, 0, buf_len);
    sock = socket(AF_INET, SOCK_DGRAM, 0);    
    if (sock < 0)
    {
        perror("socket");
        return 0;
    }
    if (ioctl(sock, SIOCGIFCONF, &ic) < 0)
    {
        perror("SIOCGIFCONF");
        return 0;
    }
    for (i = 0; i < ic.ifc_len/sizeof(struct ifreq); ++i)
    {
	if (strcmp(ifreqs[i].ifr_name, "eth0") == 0)
	{
	    strcpy(p_address_buf, inet_ntoa(((struct sockaddr_in*)&ifreqs[i].ifr_addr)->sin_addr));
	    return 1;	
	}
    }
    return 0;
}


MS_TEST_STATUS ms_vertical_hn_live_on_client_begin_with_DRM_sim(int                   client_id, 
								int 			 cm_id, 
								int 			 uri_tag,
								MS_TEST_CHANNEL_TYPE  channel_type, 
								MS_TEST_SESSION 	*p_session,
								int                  drm_sim_num_op)
{
    MS_TEST_STATUS 		status = MS_TEST_OK;
    pthread_t 			thread_id;
    StreamFromNetCallRequest 	request;

    printf(MS_TEST_PRINT_HEADER "ms_vertical_hn_live_on_client_begin client_id=%d, cm_id=%d, channel_type=%d\n",
	   client_id, 
	   cm_id,
	   (int)channel_type);

    if (client_id < 0 || client_id > (SlavesCount - 1))
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_live_on_client_begin",
			"Slave does not exist");
	return MS_TEST_ERROR;
    }
    
    /* @todo HN: when working on client pass informtion on regular gsoap */
    request.client_id = client_id;
    request.channel_type = channel_type;
    request.cm_id = cm_id;
    request.is_valid = 0;
    request.drm_sim_num_op = drm_sim_num_op;
    pthread_create(&thread_id, NULL, StreamFromNetCallerThread, (void*)&request);

    /* this is going to get stuck until the client connects.... */
    status = ms_live_to_net_begin(SlaveIPAddresses[client_id], cm_id, uri_tag, channel_type, p_session);
    if (status != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(false,
			"ms_vertical_hn_live_on_client_begin",
			"Error starting live to net");
	return status;
    }
    
    while (request.is_valid == 0)
    {
	sleep(1);
    }
    
    if (request.status != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_live_on_client_begin",
			"Error requesting to remotely start stream from net on client"); 
	ms_live_to_net_end(*p_session);
    }	

    return status;
}


MS_TEST_STATUS ms_vertical_hn_live_on_client_begin(int                   client_id, 
						   int 			 cm_id, 
						   int 			 uri_tag,
						   MS_TEST_CHANNEL_TYPE  channel_type, 
						   MS_TEST_SESSION 	*p_session)
{
    return ms_vertical_hn_live_on_client_begin_with_DRM_sim(client_id,
						     cm_id,
						     uri_tag, 
						     channel_type,
						     p_session,
						     0);
}


void* StreamFromNetCallerThread(void *p_arg)
{
    StreamFromNetCallRequest *p_request = (StreamFromNetCallRequest*)p_arg;

    /* a bit hacky - wait for the live to net connection to be openned */    
    sleep(2);

    /* make the remote request */
    p_request->status = ms_soap_stream_from_net_begin(
	SlaveIPAddresses[p_request->client_id], 
	p_request->channel_type, 
	p_request->cm_id,
	p_request->drm_sim_num_op);

    p_request->is_valid = 1;

    return NULL;
}


 
MS_TEST_STATUS ms_vertical_hn_live_on_client_end(int client_id, MS_TEST_SESSION session)
{    
    MS_TEST_STATUS status = MS_TEST_OK;
    printf(MS_TEST_PRINT_HEADER "ms_vertical_hn_live_on_client_end client_id=%d\n",
	   client_id);

    if (ms_live_to_net_end(session) != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_live_on_client_end",
			"Error stopping live to net"); 
 	status = MS_TEST_ERROR;
    }

    if (ms_soap_stream_from_net_end(SlaveIPAddresses[client_id]) != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_live_on_client_end",
			"Error requesting to remotely stop stream from net on client"); 
	status = MS_TEST_ERROR;
    }


    return status;
}


MS_TEST_STATUS ms_vertical_hn_playback_on_client_begin_with_DRM_sim(int                       client_id,
								    int                       cm_id,
								    char                     *file_name,
								    MS_TEST_CHANNEL_TYPE      channel_type,
								    MS_TEST_SESSION          *p_session,
								    int                      drm_sim_num_op)
{

    MS_TEST_STATUS status = MS_TEST_OK;
    pthread_t thread_id;
    StreamFromNetCallRequest request;

    printf(MS_TEST_PRINT_HEADER "ms_vertical_hn_playback_on_client_begin client_id=%d, cm_id=%d, channel_type=%d\n",
	   client_id,
	   cm_id,
	   (int)channel_type);    

    if (client_id < 0 || client_id > (SlavesCount - 1))
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_playback_on_client_begin",
			"Slave does not exist");
	return MS_TEST_ERROR;
    }
    
    request.client_id = client_id;
    request.channel_type = channel_type;
    request.cm_id = cm_id;
    request.is_valid = 0;
    request.drm_sim_num_op = drm_sim_num_op;
    pthread_create(&thread_id, NULL, StreamFromNetCallerThread, (void*)&request);

    /* this is going to get stuck until the client connects.... */
    status = ms_play_to_net_begin(SlaveIPAddresses[client_id], cm_id, file_name, channel_type, p_session);
    if (status != MS_TEST_OK)
    {	
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_playback_on_client_begin",
			"Error starting play to net for client"); 
	return status;
    }
    
    while (request.is_valid == 0)
    {
	sleep(1);
    }    

    if (request.status != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_playback_on_client_begin",
			"Error requesting to remotely start stream from net on client"); 
	ms_play_to_net_end(*p_session);
    }	
    return status;
}



MS_TEST_STATUS ms_vertical_hn_playback_on_client_begin(int                     	 client_id, 
						       int 			 cm_id, 
						       char                     *file_name,
						       MS_TEST_CHANNEL_TYPE 	 channel_type, 
						       MS_TEST_SESSION 		*p_session)
{
    return ms_vertical_hn_playback_on_client_begin_with_DRM_sim(client_id,cm_id,file_name,channel_type,p_session,0);
}





MS_TEST_STATUS ms_vertical_hn_playback_on_client_end(int client_id, MS_TEST_SESSION session)
{    
    MS_TEST_STATUS status = MS_TEST_OK;

    printf(MS_TEST_PRINT_HEADER "ms_vertical_hn_playback_on_client_end client_id=%d\n",
	   client_id);

    if (ms_play_to_net_end(session) != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_playback_on_client_begin",
			"Error stopping play to net"); 
	status = MS_TEST_ERROR;
    }

    if (ms_soap_stream_from_net_end(SlaveIPAddresses[client_id]) != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(false, 
			"ms_vertical_hn_playback_on_client_begin",
			"Error requesting to remotely stop stream from net on client"); 
	status = MS_TEST_ERROR;
    }


    return status;
}

/*****************************************************************************\
\Vertical Home Network
\   Remote control on client
\*****************************************************************************/

MS_TEST_STATUS ms_soap_stream_from_net_begin(char *p_ip, MS_TEST_CHANNEL_TYPE channel_type, int cm_id, int drm_sim_num_op)
{
    char endpoint[100];
    char file_name[100];
    int  soap_res;
    struct soap soap;
    long result;
    char my_address[16];

    printf(MS_TEST_PRINT_HEADER "ms_soap_stream_from_net_begin ip=%s, channel_type=%d, cm_id=%d\n",
	   p_ip,
	   (int)channel_type,
	   cm_id);
    
    ms_get_my_ip_address(my_address, 16);
    
    sprintf(endpoint, "http://%s:8080/msl_server", p_ip); /* interactive address */
    sprintf(file_name, "stream_from_net;%d;%d;%d;http://%s:%d%s", 
	    channel_type, 
	    cm_id, 
	    drm_sim_num_op,
	    my_address,
	    HTTPServerPort,
	    HTTPServerPath);
    soap_init(&soap); 
    soap_res = soap_call_ns__PlaybackStart(&soap, endpoint, NULL, file_name, &result);
    
    soap_destroy(&soap); // dealloc class instances 
    soap_end(&soap); // dealloc deserialized data 
    soap_done(&soap); // cleanup and detach soap struct     
    
    if (soap_res != SOAP_OK)
	return MS_TEST_ERROR;
    return MS_TEST_OK;
}

MS_TEST_STATUS ms_soap_stream_from_net_end(char *p_ip)
{
    char endpoint[100];
    int  soap_res;
    struct soap soap;
    long result;

    printf(MS_TEST_PRINT_HEADER "ms_soap_stream_from_net_end ip=%s\n",
	   p_ip);


    sprintf(endpoint, "http://%s:8080/msl_server", p_ip);

    soap_init(&soap); 
    soap_res = soap_call_ns__PlaybackStop(&soap, endpoint, NULL, "stream_from_net", &result);
    
    soap_destroy(&soap); // dealloc class instances 
    soap_end(&soap); // dealloc deserialized data 
    soap_done(&soap); // cleanup and detach soap struct     

    if (soap_res != SOAP_OK)
	return MS_TEST_ERROR;
    return MS_TEST_OK;
}

/*****************************************************************************\
\Vertical Home Network
\   Live to net (server side)
\*****************************************************************************/

MS_TEST_STATUS ms_live_to_net_begin(char 			*url,   
				    int 			 cm_id, 
				    int 			 uri_tag,
				    MS_TEST_CHANNEL_TYPE 	 channel_type,
				    MS_TEST_SESSION 		*p_session)
{
    MS_TEST_STATUS status = MS_TEST_OK;

    printf(MS_TEST_PRINT_HEADER "ms_live_to_net_begin url=%s, cm_id=%d, uri_tag=%d, channel_type=%d \n",
	   url,
	   cm_id,
	   uri_tag,
	   (int)channel_type);
    
    status = MS_TEST_LiveToNetBegin(channel_type, cm_id, uri_tag, p_session);

    if (status != MS_TEST_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Error starting hijacked record for live to net\n"); 
    }

    return status;
}

MS_TEST_STATUS ms_live_to_net_end(MS_TEST_SESSION session)
{
    printf(MS_TEST_PRINT_HEADER "ms_live_to_net_end\n");

    return MS_TEST_LiveToNetEnd(session);
}

/*****************************************************************************\
\Vertical Home Network
\   Playback to net (server side)
\*****************************************************************************/

MS_TEST_STATUS ms_play_to_net_begin(char 			*url,
				    int 			 cm_id, 
				    char                        *file_name,
				    MS_TEST_CHANNEL_TYPE         channel_type,
				    MS_TEST_SESSION 	        *p_session)
{
    printf(MS_TEST_PRINT_HEADER "ms_play_to_net_begin url=%s, cm_id=%d, file_name=%s\n",
	   url,
	   cm_id,
	   file_name);

    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
    CMID=cm_id;    
    
    MS_TEST_PlaybackBegin(MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY, file_name, 1000, MS_TEST_SEEK_START, 0, p_session);

    HijackRecordConnection = 0;
    XconTypeToHijack = MS_XCON_TYPE_INVALID;
    CMID=-1;    
	
    return MS_TEST_OK;
}

MS_TEST_STATUS ms_play_to_net_end(MS_TEST_SESSION session)
{
    printf(MS_TEST_PRINT_HEADER "ms_play_to_net_end\n");

    MS_TEST_PlaybackEnd(session);

    return MS_TEST_OK;
}


/*****************************************************************************\
\Vertical Home Network
\   Stream from net (on client side)
\*****************************************************************************/

MS_TEST_STATUS ms_stream_from_net_begin(char 				*url,   
					int 			 	 cm_id,
					MS_TEST_CHANNEL_TYPE 	 	 channel_type,
					int 			 	 should_override_pids,
					int 			 	 video_pid, 
					int 			 	 audio_pid,
					MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
					MS_COMPONENT_ENCODING_TYPE 	 audio_encoding,
					MS_TEST_SESSION 		*p_session,
					int                             drm_sim_num_op)
{

#ifdef MS_DRM_VIDEOGUARD_SIM
    printf(MS_TEST_PRINT_HEADER "ms_stream_from_net_begin url=%s, cm_id=%d, channel_type=%d, drm_sim_num_op=%d\n",
           url,
           cm_id,
           (int)channel_type,
	   drm_sim_num_op);


    ms_set_DRM_sim_param(DRM_SIM_CONTROL_RECORD_MODE,  /* NextDRMMode */
			 0x1,                          /* alignment */
			 0x1,                          /* chunk_min_size */
			 0xA00000,                     /* chunk_max_size */
			 0x1,                          /* granuality */
			 drm_sim_num_op,               /* num_op */
			 DRM_SIM_CONTROL_INPLACE,        /* inplace */
			 XFALSE);                        /* useIV */
#else
    printf(MS_TEST_PRINT_HEADER "ms_stream_from_net_begin url=%s, cm_id=%d, channel_type=%d\n",
           url,
           cm_id,
           (int)channel_type);


#endif

    

    ms_record_X_seconds(channel_type, DUMMY_REC_FILE, 1, XFALSE);
    
    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_STREAM_FROM_NETWORK;
    Url=url;
    CMID=cm_id;
    DisableGetPosition = 1;
    EnableAV = 1;
    ShouldOverridePids = should_override_pids;
    VideoPid = video_pid;
    AudioPid = audio_pid;
    VideoEncoding = video_encoding;
    AudioEncoding = audio_encoding;

#ifdef MS_DRM_VIDEOGUARD_SIM
    ms_set_DRM_sim_param(DRM_SIM_CONTROL_PLAYBACK_MODE,  /* NextDRMMode */
			 0x1,                            /* alignment */
			 0x1,                            /* chunk_min_size */
			 0xA00000,                       /* chunk_max_size */
			 0x1,                            /* granuality */
			 drm_sim_num_op,                 /* num_op */
			 DRM_SIM_CONTROL_INPLACE,        /* inplace */
			 XFALSE);                        /* useIV */
#endif


    
    return ms_playback_begin(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
			     DUMMY_REC_FILE,
			     1000, /* speed */
			     MS_TEST_SEEK_START,
			     0, /* position */
			     p_session);	
}

MS_TEST_STATUS ms_stream_from_net_end(MS_TEST_SESSION session)
{
    MS_TEST_STATUS status = MS_TEST_OK;

    printf(MS_TEST_PRINT_HEADER "ms_stream_from_net_end\n");
    
    status = ms_playback_end(session);
    
    HijackPlaybackConnection = 0;
    XconTypeToHijack = MS_XCON_TYPE_INVALID;
    Url="";
    DisableGetPosition = 0;
    ShouldOverridePids = 0; 

    return status;
}


/*****************************************************************************\
\UDP client helpers
\*****************************************************************************/
void ms_udp_client_enable_override_playback(char 			*url,       
					    int 			 enable_av,
					    int 			 video_pid, 
					    int 			 audio_pid, 
					    MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
					    MS_COMPONENT_ENCODING_TYPE 	 audio_encoding)
{
    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_UDP_CLIENT;
    Url=url;
    DisableGetPosition = 1;
    EnableAV = enable_av;
    ShouldOverridePids = 1;
    VideoPid = video_pid;
    AudioPid = audio_pid;
    VideoEncoding = video_encoding;
    AudioEncoding = audio_encoding;
    InjectedContentToDemux=0;
}

void ms_udp_multicast_enable_override_playback(char *url,
                                            int enable_av,
                                            int video_pid,
                                            int audio_pid)
{
    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_UDP_TO_DEMUX;
    Url=url;
    DisableGetPosition = 1;
    EnableAV = enable_av;
    ShouldOverridePids = 1;
    VideoPid = video_pid;
    AudioPid = audio_pid;
    InjectedContentToDemux=0;
}

void ms_udp_client_disable_override_playback()
{
    HijackPlaybackConnection = 0;
    XconTypeToHijack = MS_XCON_TYPE_INVALID;
    Url="";
    DisableGetPosition = 0;
    ShouldOverridePids = 0; 
    MS_CUNIT_ASSERT(InjectedContentToDemux == 1,
		    "ms_udp_client_disable_override_playback",
		    "Nothing was injected to the demux. Failed to test udp streaming.");	    	 

}
/*****************************************************************************\
\Mediashare client helpers
\*****************************************************************************/
void ms_mediashare_enable_override_playback(char 			*url,       
					    int 			 video_pid, 
					    int 			 audio_pid, 
					    MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
					    MS_COMPONENT_ENCODING_TYPE 	 audio_encoding)
{
    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER;
    Url=url;
    EnableAV = 1;
    ShouldOverridePids = 1;
    VideoPid = video_pid;
    AudioPid = audio_pid;
    VideoEncoding = video_encoding;
    AudioEncoding = audio_encoding;
    InjectedContentToDemux=0;
}

void ms_mediashare_disable_override_playback(void)
{
    HijackPlaybackConnection = 0;
    XconTypeToHijack = MS_XCON_TYPE_INVALID;
    Url="";
    DisableGetPosition = 0;
    ShouldOverridePids = 0; 
    ms_clear_eof();
    MS_CUNIT_ASSERT(InjectedContentToDemux == 1,
		    "ms_mediashare_disable_override_playback",
		    "Nothing was injected to the demux. Failed to test udp streaming.");	    	 

}



MS_TEST_STATUS ms_mediashare_playback_X_seconds_at_speed_X(MS_TEST_SESSION_TYPE session_type,
							   char *file_name,
							   int speed,
							   MS_TEST_SEEK_MODE seek_mode,
							   int position,
							   int num_seconds,
							   int next_speed)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_playback_begin(session_type, file_name, speed, seek_mode, position, &test_session);   
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_X_seconds",
		    "ms_playback_begin failed");
    sleep(3);
    /* send pmt processing done  */
    printf("sending PMT processing done!\n");
    status = MS_TEST_SetSpeed(test_session, MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE); 
    printf("after PMT processing done!\n");
    /*  set speed */
    MS_TEST_SetSpeed(test_session, next_speed);
    if (status == MS_TEST_OK)
    {
	sleep(num_seconds-3); 
	status = ms_playback_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_playback_X_seconds",
			"ms_playback_end failed");
    }
    
    return status;
}

MS_TEST_STATUS ms_mediashare_playback_to_eof_at_speed_X(MS_TEST_SESSION_TYPE session_type,
							char *file_name,
							int speed,
							MS_TEST_SEEK_MODE seek_mode,
							int position,
							int next_speed)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_playback_begin(session_type, file_name, speed, seek_mode, position, &test_session);   
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_X_seconds",
		    "ms_playback_begin failed");
    sleep(3);
    /* send pmt processing done  */
    status = MS_TEST_SetSpeed(test_session, MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE); 
    /*  set speed */
    
    MS_TEST_SetSpeed(test_session, next_speed);
    if (status == MS_TEST_OK)
    {
	ms_wait_eof(test_session, XTRUE /* eof */, (210000/(next_speed/1000))+10000 /* timeout */, XFALSE /* no need to reduce debug */);
	status = ms_playback_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_playback_X_seconds",
			"ms_playback_end failed");
    }
    
    return status;
}


MS_TEST_STATUS ms_mediashare_playback_to_eof_at_multiple_speeds(MS_TEST_SESSION_TYPE session_type,
								char *file_name,
								int speed,
								MS_TEST_SEEK_MODE seek_mode,
								int position)
								
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_playback_begin(session_type, file_name, speed, seek_mode, position, &test_session);   
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_X_seconds",
		    "ms_playback_begin failed");
    sleep(3);
    /* send pmt processing done  */
    status = MS_TEST_SetSpeed(test_session, MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE); 
    /*  set speed */
    sleep(7);
    MS_TEST_SetSpeed(test_session, 2000);
    sleep(7);
    MS_TEST_SetSpeed(test_session, 4000);
    sleep(7);
    MS_TEST_SetSpeed(test_session, 16000);
    sleep(7);
    MS_TEST_SetSpeed(test_session, 4000);
    sleep(7);
    MS_TEST_SetSpeed(test_session, 2000);
    
    if (status == MS_TEST_OK)
    {
	ms_wait_eof(test_session, XTRUE /* eof */, 20000 /* timeout */, XFALSE /* no need to reduce debug */);
	status = ms_playback_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_playback_X_seconds",
			"ms_playback_end failed");
    }
    
    return status;
}



MS_TEST_STATUS ms_mediashare_playback_40_seconds_and_rewind_to_bof_at_speed_X(MS_TEST_SESSION_TYPE session_type,
									      char *file_name,
									      int speed,
									      MS_TEST_SEEK_MODE seek_mode,
									      int position,
									      int next_speed)
{
    MS_TEST_STATUS status;
    MS_TEST_SESSION test_session;
    
    status = ms_playback_begin(session_type, file_name, speed, seek_mode, position, &test_session);   
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "ms_playback_X_seconds",
		    "ms_playback_begin failed");
    sleep(3);
    /* send pmt processing done  */
    status = MS_TEST_SetSpeed(test_session, MS_MEDIASHARE_SET_SPEED_HOOK_FOR_PMT_PROCESSING_DONE); 
    
    sleep(40);
    /*  set speed */
    MS_TEST_SetSpeed(test_session, next_speed);
    
    if (status == MS_TEST_OK)
    {
	ms_wait_eof(test_session, XFALSE /* eof */, 40000/(next_speed/(-1000)) /* timeout */, XFALSE /* no need to reduce debug */);
	status = ms_playback_end(test_session);
	MS_CUNIT_ASSERT(status == 0,
			"ms_playback_X_seconds",
			"ms_playback_end failed");
    }
    
    return status;
}


void helpers_start_validate_frame_count(int frames_per_second,
			     int tolerance)
{
    pthread_t thread_id;
    struct sched_param param;
    pthread_attr_t tattr;
    static FrameValidationRequest req;
    
    memset(&req,0,sizeof(FrameValidationRequest));
    
    /* modify child thread priority */
    pthread_attr_init(&tattr);
    pthread_attr_setschedpolicy(&tattr, SCHED_RR);
    pthread_attr_getschedparam(&tattr, &param);
    /* printf("MS_TEST_FRAME_VALIDATION Initial validation therad priority is %d\n",param.sched_priority); */
    param.sched_priority = sched_get_priority_max(SCHED_RR);
    /* printf("MS_TEST_FRAME_VALIDATION current validation therad priority is %d\n",param.sched_priority); */
    pthread_attr_setschedparam(&tattr, &param);

    printf("MS_TEST_FRAME_VALIDATION Starting frame validation thread\n");
    
    /* set the flag  - used in the frame validation thread  */
    FrameTestInProgress = XTRUE;
    /* set the bad frame progression counter to zero  */
    BadFrameProgressionCount = 0;
    
    /*init thread that will be sent to the thread  */
    req.frames_per_second = frames_per_second;
    req.tolerance = tolerance;
    /* create thread  */
    pthread_create(&thread_id, &tattr, FrameValidationThread, (void*)&req);
}

void helpers_stop_validate_frame_count(void)
{
    printf("MS_TEST_FRAME_VALIDATION about to stop frame validation thread\n");
    FrameTestInProgress = XFALSE;
    printf("MS_TEST_FRAME_VALIDATION There were %d seconds in which the frame progression was bad\n",BadFrameProgressionCount);
    /* currrently we allow 4 seconds in which there was bad frame progression since we UDP stream can restart and cause this */
    MS_CUNIT_ASSERT(BadFrameProgressionCount <= 5,
		    "helpers_stop_validate_frame_count",
		    "Frame progression problem!");	    	 
}


void helpers_update_frame_count_and_time_stamp(void)
{
    time_stamp_for_frame_count = get_time_in_milli();
    frame_count = helpers_get_frame_count();
    printf("MS_TEST_CHECK_FRAME_COUNT taking time stamp = %u with frame count = %d\n",
	   time_stamp_for_frame_count,
	   frame_count);
}

void helpers_check_frame_progression(int fps, int allowed_deviation_percentage)
{
    uint32_t 	current_time_stamp 		   = get_time_in_milli();
    int 	current_frame_count 		   = helpers_get_frame_count();
    uint32_t 	time_diff 			   = MSUTILS_CalcualateTimeDiff(time_stamp_for_frame_count,current_time_stamp);
    int 	frame_diff 			   = current_frame_count - frame_count; 
    int 	allowed_frame_deviation_per_second = (fps*allowed_deviation_percentage)/(100);
    int 	actual_fps 			   = (frame_diff*1000)/time_diff;
    
    printf("MS_TEST_CHECK_FRAME_COUNT old time stamp = %u frame count = %d "
	   "new time stamp = %u new frame count = %d "
	   "time_diff = %u frame_diff = %d needed fps = %d, actual fps = %d , allowed fps deviation = %d\n",
	   time_stamp_for_frame_count,
	   frame_count,
	   current_time_stamp,
	   current_frame_count,
	   time_diff,
	   frame_diff,
	   fps,
	   actual_fps,
	   allowed_frame_deviation_per_second);
    
    MS_CUNIT_ASSERT((actual_fps+allowed_frame_deviation_per_second) >= fps,"helpers_check_frame_progression","frame proggression problem!");

    
}

/*****************************************************************************\
\DTT helpers
\*****************************************************************************/
void ms_dtt_enable_override_playback(int enable_av,
				     int video_pid, 
				     int audio_pid)
{
    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX;
    Url="udp://233.10.47.11:8090"; /* this is not  really needed as we pass this to the dtt sim, but it causes runtime error without in ms_mor  */
    DisableGetPosition = 1;
    EnableAV = enable_av;
    ShouldOverridePids = 1;
    VideoPid = video_pid;
    AudioPid = audio_pid;
    InjectedContentToDemux=0;
}

void ms_dtt_disable_override_playback(void)
{
    HijackPlaybackConnection = 0;
    XconTypeToHijack = MS_XCON_TYPE_INVALID;
    Url="";
    DisableGetPosition = 0;
    ShouldOverridePids = 0; 
    MS_CUNIT_ASSERT(InjectedContentToDemux == 1,
		    "ms_dtt_disable_override_playback",
		    "Nothing was injected to the demux. Failed to test dtt live.");	    	 
    
}



void ms_udp_multicast_disable_override_playback()
{
    ms_udp_client_disable_override_playback();
}

void ms_udp_set_multicasr_group_addr(char* multicast_group_addr)
{
    MulticastAddrArray = multicast_group_addr;
}


void ms_udp_client_enable_override_set_speed(int speed,
					     MS_MULTICAST_ACTION   action,
					     char*                 addr_array,
					     unsigned int          addr_array_size,
					     unsigned short        port)
{
    HijackSetSpeed = 1;
    SpeedToHijack = speed;
    MulticastAction = action;
    ms_udp_set_multicasr_group_addr(addr_array);
    MulticastAddrArraySize = addr_array_size;
    MulticastPort = port;
}

void ms_udp_client_disable_override_set_speed(void)
{
    HijackSetSpeed = 0;
    MulticastAction = MS_COMPONENT_OPERATION_INVALID;
    ms_udp_set_multicasr_group_addr("");
    MulticastAddrArraySize = 0;
    MulticastPort = 0;
}


void ms_udp_client_update_multicast_via_set_speed(int speed,
						  MS_MULTICAST_ACTION   action,
						  char*                 addr_array,
						  unsigned int          addr_array_size,
						  unsigned short        port,
						  MS_TEST_SESSION       ms_test_session)
{
    ms_udp_client_enable_override_set_speed(speed,action,addr_array,addr_array_size,port);
    ms_playback_set_speed(ms_test_session,speed);
    ms_udp_client_disable_override_set_speed();
}

/*****************************************************************************\
\IPTV local in fusion  helpers
\*****************************************************************************/
void ms_local_iptv_enable_override_playback(char 			*url,       
					    int 			 video_pid, 
					    int 			 audio_pid, 
					    MS_COMPONENT_ENCODING_TYPE 	 video_encoding,
					    MS_COMPONENT_ENCODING_TYPE 	 audio_encoding)
{
    HijackPlaybackConnection = 1;
    XconTypeToHijack = MS_XCON_TYPE_IPTV_LIVE;
    Url=url;
    DisableGetPosition = 1;
    EnableAV = 1;
    ShouldOverridePids = 1;
    VideoPid = video_pid;
    AudioPid = audio_pid;
    VideoEncoding = video_encoding;
    AudioEncoding = audio_encoding;
    InjectedContentToDemux=0;
}

void ms_local_iptv_disable_override_playback(void)
{
    HijackPlaybackConnection = 0;
    XconTypeToHijack = MS_XCON_TYPE_INVALID;
    Url="";
    DisableGetPosition = 0;
    ShouldOverridePids = 0; 
    MS_CUNIT_ASSERT(InjectedContentToDemux == 1,
		    "ms_udp_client_disable_override_playback",
		    "Nothing was injected to the demux. Failed to test udp streaming.");	    	 

}


/*****************************************************************************\
 \Private functions								    

 \*****************************************************************************/
int helpers_get_frame_count(void)
{
    FILE   *procfs_fd = NULL;
    char    line[MS_MAX_DEBUG_LINE];
    XBOOL   found = XFALSE;
    char*   p_frames = NULL;
    int     cur_frame_count = 0;
    static  char* frame_prefix = NULL;
    

    /*
      use frame prefix according to the platform  - init only once
      @note we depend on cdi server to update the DecoderProcfsPath - this is done only in debug
     */
    if(frame_prefix == NULL)
    {
	if(strstr(DecoderProcfsPath,"callisto"))
	{
	    /* printf("-MS_HELPERS_PROCFS- this is a broadcom box using Frames: as frame prefix\n"); */
	    frame_prefix = "Frames:";
	}
	else if(strstr(DecoderProcfsPath,"oberon"))
	{
	    /* printf("-MS_HELPERS_PROCFS- this is an intel box using 0:frames: as frame prefix\n"); */
	    frame_prefix = "0:frames:";
	}
	else
	{
	    printf("-MS_HELPERS_PROCFS- Unknown procfs path - need to update helpers.c return 0\n");
	    return 0;
	}
    }
    printf("-MS_HELPERS_PROCFS- Getting Frame Count\n");
    procfs_fd = (FILE*)fopen(DecoderProcfsPath, "r");

    if (procfs_fd == NULL)
    {
	printf("-MS_HELPERS_PROCFS- Failed to open file %s\n", DecoderProcfsPath);
    }
    else
    {
	while (((char *)fgets(line, MS_MAX_DEBUG_LINE, procfs_fd)) != NULL)
	{
	    found = XTRUE;
	    if((p_frames = strstr(line,frame_prefix)))
	    {
		/* printf("-MS_HELPERS_PROCFS- %s is a substring printing from the frames start we get %s\n",frame_prefix, p_frames); */
		p_frames += strlen(frame_prefix);
		/* printf("-MS_HELPERS_PROCFS- after adding length of %s  we get %s\n",frame_prefix, p_frames); */
		cur_frame_count = atoi(p_frames);
		/* printf("-MS_HELPERS_PROCFS- after conversion to int we get %d\n",cur_frame_count ); */
		break;
	    }
	}
	if (found == XFALSE)
	{
	    printf("Failed to read from %s\n", DecoderProcfsPath);
	}

	fclose(procfs_fd);
    }
    return cur_frame_count;
}

void* FrameValidationThread(void *p_arg)
{
    FrameValidationRequest* 	req 		    	  = (FrameValidationRequest*)p_arg;
    int 			fps 		    	  = req->frames_per_second;
    int         		tolerance           	  = req->tolerance; 
        int 			last_frame_count    	  = 0;
    int         		current_frame_count 	  = 0;
    int           		diff                	  = 0;
    uint32_t                    frame_progression_per_sec = 0;
    uint32_t                    last_time 		  = 0;
    uint32_t                    current_time 		  = 0;
    uint32_t                    time_diff 		  = 0;
    int                         num_of_iterations         = 1; 
	
    /*let the xcon start before testing frame progression  */
    sleep(4);
    printf("MS_TEST_FRAME_VALIDATION starting to validate %d fps with error tolerance of %d\n",fps,tolerance);
    /*first time  */
    last_frame_count = helpers_get_frame_count();
    last_time = get_time_in_milli();
    sleep(1);
    
    /*Enter a loop in which the thread checks frame proggression every second  */
    while (FrameTestInProgress)
    {
	current_frame_count = helpers_get_frame_count();
	current_time = get_time_in_milli();
	printf("MS_TEST_FRAME_VALIDATION FRAME_VALIDATION_ITERATION #%d last timestamp was at %u, current timestamp = %u\n",num_of_iterations,last_time,current_time);
	diff = current_frame_count - last_frame_count;
	time_diff = MSUTILS_CalcualateTimeDiff(last_time,
					       current_time);
	frame_progression_per_sec = (diff *1000)/time_diff;
	printf("MS_TEST_FRAME_VALIDATION current frame count is %d last frame count was %d diff is %d time diff = %u frame progression per second = %u\n",
	       current_frame_count,
	       last_frame_count,
	       diff,
	       time_diff,
	       frame_progression_per_sec);
	
	if((frame_progression_per_sec+tolerance) < fps )
	{
	    printf("MS_TEST_FRAME_VALIDATION ERROR: frame count is not ok\n");
	    BadFrameProgressionCount++;
	}
	last_frame_count = current_frame_count;
	last_time = current_time;
	num_of_iterations++;
	sleep(1);
    } 
    printf("MS_TEST_FRAME_VALIDATION Exiting Frame validation thread\n");
    return NULL;
}

int get_time_in_milli(void)
{
    /* TODO: remove after the GetTime server is ready */
    struct timeval tv;

    gettimeofday(&tv, 0);
    return (int)((tv.tv_sec*1000) + (tv.tv_usec/1000));
}

void ms_clear_eof(void)
{
    EofReached = XFALSE;    
}

void ms_wait_eof(MS_TEST_SESSION ms_test_session, XBOOL is_eof, int timeout, XBOOL reduce_debug_level)
{
    int start_time = get_time_in_milli();
    int time_tollerance;

    if (timeout < 1000)
	printf(MS_TEST_PRINT_HEADER "Note: timeout of %d is very small. You may have a bug in the test!\n", timeout);

    /* set tollerance to 20% or minimum of 3 seconds */
    time_tollerance = (timeout * 20) /100;
    if (time_tollerance < 3000)
	time_tollerance = 3000;

    EofReached = XFALSE;    

    if (reduce_debug_level)
	MS_TEST_DecreaseDebugLevel();

    while ((EofReached == XFALSE) && (get_time_in_milli() - start_time < (timeout+time_tollerance)))
    {
	usleep(100*1000);
    }
    
    if (reduce_debug_level)
	MS_TEST_IncreaseDebugLevel();

    if (is_eof)
    {
	MS_CUNIT_ASSERT(EofReached && IsEof == is_eof && EofSession == ms_test_session,
			"ms_wait_eof",
			"Timed out waiting for End of file");
    }
    else
    {
	MS_CUNIT_ASSERT(EofReached && IsEof == is_eof && EofSession == ms_test_session,
			"ms_wait_eof",
			"Timed out waiting for Beginning of file");
    }
}

void ms_check_no_eof(int test_time, XBOOL reduce_debug_level)
{
    int start_time = get_time_in_milli();
    
    if (test_time < 1000)
	printf(MS_TEST_PRINT_HEADER "Note: time of %d is very small. You may have a bug in the test!\n", test_time);

    if (reduce_debug_level)
	MS_TEST_DecreaseDebugLevel();
    
    while ((EofReached == XFALSE) && (get_time_in_milli() - start_time < test_time))
    {
	usleep(100*1000);
    }

    if (reduce_debug_level)
	MS_TEST_IncreaseDebugLevel();
    
    MS_CUNIT_ASSERT(!EofReached,
		    "ms_check_no_eof",
		    "Got unexpected EOF/BOF");
}

static int helpers_assert_position(MS_TEST_SESSION 	test_session,
				   int         		expected_position, 
				   int         		tollerance)
{
    MS_TEST_STATUS status;
    XLONG          position;
    
    status = MS_TEST_GetPosition(test_session, &position);
    MS_CUNIT_ASSERT(status == MS_TEST_OK,
		    "helpers_assert_position",
		    "Get position failed");
    

    printf(MS_TEST_PRINT_HEADER "expected position: %d, actual position %ld tollerance %d\n", expected_position, position, tollerance);

    
    MS_CUNIT_ASSERT( (expected_position >= ((position > tollerance) ? (position - tollerance) : 0))
		     && ( expected_position <= position + tollerance),
		     "helpers_assert_position",
		     "position not as expected");
    
    return position;
}

/*****************************************************************************\
 \Callbacks								    
 \*****************************************************************************/


static void helpers_ms_test_nfy(MS_TEST_SESSION  test_session, XBOOL isEof)
{
    IsEof = isEof;
    EofSession = test_session;    
    EofReached = XTRUE;
    printf(MS_TEST_PRINT_HEADER "got eof, test_session = %d, isEof = %d \n",(int)test_session, isEof);
}

void MS_TEST_HOOKS_NotifyAssert(const char *file, int line, const char *message)
{
   char error_message[ERROR_MSG_SIZE];
    char cu_error_message[ERROR_MSG_SIZE];
    memset(error_message, 0, sizeof(error_message));
    snprintf(error_message, ERROR_MSG_SIZE, "ASSERT file:%s, line:%d, message:%s", file, line, message);
    printf(MS_TEST_PRINT_HEADER "x %s\n", error_message);
    if (MSCUNIT_IsStarted())
    {
	snprintf(cu_error_message, ERROR_MSG_SIZE, "CU_FAIL(\"%s\")", error_message);
	CU_assertImplementation(XFALSE, line, cu_error_message, (char*)file, "", XFALSE); 
    }
}

void MS_TEST_HOOKS_NotifyError(const char *file, int line, const char *message)
{
    char error_message[ERROR_MSG_SIZE];
    char cu_error_message[ERROR_MSG_SIZE];
    memset(error_message, 0, sizeof(error_message));
    snprintf(error_message, ERROR_MSG_SIZE, "ERROR reported file:%s, line:%d, message:%s", file, line, message);
    printf(MS_TEST_PRINT_HEADER "x %s\n", error_message);
    if (MSCUNIT_IsStarted())
    {
	snprintf(cu_error_message, ERROR_MSG_SIZE, "CU_FAIL(\"%s\")", error_message);
	CU_assertImplementation(XFALSE, line, cu_error_message, (char*)file, "", XFALSE); 
    }
}

void MS_TEST_HOOKS_NotifyValue(MS_TEST_HOOKS_VAR_NAME var_name, int value)
{
/*     printf(MS_TEST_PRINT_HEADER "NotifyValue %s=%d\n", VarToString(var_name), value); */

    switch (var_name)
    {
	case E_MS_TEST_HOOKS_VAR_NAME_DECODER_EVENTS_SUPPORTED:
	    DecoderEventsSupported=value;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_TPID_MONITORING_SUPPORTED:
	    TpidMonitoringSupported=value;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_INJECTED_TO_DEMUX:
	    InjectedContentToDemux=value;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PATH:
	    strcpy(HTTPServerPath, (char*)value);
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PORT:
	    HTTPServerPort = value;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_PLAYBACK_CONNECTION:
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_RECORD_CONNECTION:
	case E_MS_TEST_HOOKS_VAR_NAME_XCON_TYPE_TO_HIJACK:
	case E_MS_TEST_HOOKS_VAR_NAME_URL:
	case E_MS_TEST_HOOKS_VAR_NAME_CM_ID:
	case E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV:
	case E_MS_TEST_HOOKS_VAR_NAME_SHOULD_OVERRIDE_PIDS:
	case E_MS_TEST_HOOKS_VAR_NAME_VIDEO_PID:
	case E_MS_TEST_HOOKS_VAR_NAME_AUDIO_PID:
	case E_MS_TEST_HOOKS_VAR_NAME_VIDEO_ENCODING:
	case E_MS_TEST_HOOKS_VAR_NAME_AUDIO_ENCODING:
	case E_MS_TEST_HOOKS_VAR_NAME_IS_ABR_VOD:
	case E_MS_TEST_HOOKS_VAR_NAME_FORCE_NO_DRN:
	case E_MS_TEST_HOOKS_VAR_NAME_PROCFS_DECODER_PATH:
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_SET_SPEED:
	case E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK:
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ACTION:
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY:
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY_SIZE:
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_PORT:
	    printf(MS_TEST_PRINT_HEADER "Value is set only\n");
	    break;
	    
	case E_MS_TEST_HOOKS_VAR_NAME_INVALID:
	case E_MS_TEST_HOOKS_VAR_NAME_LAST:
	    printf(MS_TEST_PRINT_HEADER "invalid value\n");
	    break;
    }
}

void MS_TEST_HOOKS_UpdateValue(MS_TEST_HOOKS_VAR_NAME var_name, int *p_value)
{
/*     printf(MS_TEST_PRINT_HEADER "UpdateValue %s=%d before update\n", VarToString(var_name), *p_value);     */
    
    switch (var_name)
    {
	case E_MS_TEST_HOOKS_VAR_NAME_PROCFS_DECODER_PATH:
	    DecoderProcfsPath = (char*)p_value;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_PLAYBACK_CONNECTION:
	    *p_value = HijackPlaybackConnection;
	    break;	    
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_RECORD_CONNECTION:
	    *p_value = HijackRecordConnection;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_XCON_TYPE_TO_HIJACK:
	    *p_value = XconTypeToHijack;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_URL:
	    *p_value = (int)Url;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_CM_ID:
	    *p_value = CMID;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV:
	    *p_value = EnableAV;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_SHOULD_OVERRIDE_PIDS:
	    *p_value = ShouldOverridePids;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_VIDEO_PID:
	    *p_value = VideoPid;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_AUDIO_PID:
	    *p_value = AudioPid;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_VIDEO_ENCODING:
	    *p_value = VideoEncoding;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_AUDIO_ENCODING:
	    *p_value = AudioEncoding;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_IS_ABR_VOD:
	    *p_value = IsABRVoD;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_FORCE_NO_DRN:
	    *p_value = ForceNoDRM;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_SET_SPEED:
	    *p_value = HijackSetSpeed;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK:
	    *p_value = SpeedToHijack;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ACTION:
	    *p_value = MulticastAction;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY:
	    memcpy((char*)p_value,MulticastAddrArray,strlen(MulticastAddrArray));
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY_SIZE:
	    *p_value = MulticastAddrArraySize;
	    break;
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_PORT:
            *p_value = MulticastPort;
            break;
	case E_MS_TEST_HOOKS_VAR_NAME_DECODER_EVENTS_SUPPORTED:
	case E_MS_TEST_HOOKS_VAR_NAME_TPID_MONITORING_SUPPORTED:
	case E_MS_TEST_HOOKS_VAR_NAME_INJECTED_TO_DEMUX:
	case E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PATH:
	case E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PORT:
	    printf(MS_TEST_PRINT_HEADER "This value cannot be updated\n");
	    break;
	
	case E_MS_TEST_HOOKS_VAR_NAME_INVALID:
	case E_MS_TEST_HOOKS_VAR_NAME_LAST:
	    printf(MS_TEST_PRINT_HEADER "invalid value\n");
	    break;
    }

/*     printf(MS_TEST_PRINT_HEADER "UpdateValue %s=%d before update\n", VarToString(var_name), *p_value); */
}

void ms_force_no_drm(void)
{
    ForceNoDRM = 1;
}

void ms_cancel_force_no_drm(void)
{

    ForceNoDRM = 0;
}


void  helper_ignore_cu_error(void)
{
    IgnoreFailure = XTRUE;
}
    
void  helper_cancel_ignore_cu_error(void)
{
    IgnoreFailure = XFALSE;
}

XBOOL helper_should_ignore_cu_error(void)
{
    return IgnoreFailure;
}



void ms_start_unicast_stream_server(char* port)
{
    char ip[MAX_IP];
    memset(ip,0,MAX_IP);
    ms_get_my_ip_address(ip, MAX_IP);    
    ms_start_stream_server(ip, port);
}

void ms_stop_unicast_stream_server(char* port)
{
    char ip[MAX_IP];
    memset(ip,0,MAX_IP);
    ms_get_my_ip_address(ip, MAX_IP);
    ms_stop_stream_server(ip, port);
}


void ms_start_stream_server(char *ip,char* port)
{
    char    *script_name = "/build/tools/startVLCstream.sh";
    int     ret = 0,len = 0;
    int     buff_len = 100;        
    char    script_str[buff_len];  /* Root+"/build/tools/startVLCstream.sh 010.045.005.107 80900\0" */
    
    memset(script_str,0,buff_len);
    
    /* sanity check */
    len = strlen(ip);
    MS_CUNIT_ASSERT(len < MAX_IP, "ms_start_stream_server", "given IP length is too big.");

    sprintf(script_str,"%s%s %s %s",Root,script_name,ip,port);
    
    printf(MS_TEST_PRINT_HEADER "ms_start_stream_server - calling script %s\n", script_str);

    ret = system(script_str);

    MS_CUNIT_ASSERT(ret == 0, "ms_start_stream_server", "Stream Start Script fail.");
}

void ms_stop_stream_server(char *ip,char* port)
{
    char    *script_name = "/build/tools/stopVLCstream.sh";
    int     ret = 0,len = 0;
    int     buff_len = 100;
    char    script_str[buff_len];  /* Root+"/build/tools/startVLCstream.sh 010.045.005.107 80900\0" */

    memset(script_str,0,buff_len);

    /* sanity check */
    len = strlen(ip);
    MS_CUNIT_ASSERT(len < MAX_IP, "ms_stop_stream_server", "given IP length is too big.");

    sprintf(script_str,"%s%s %s %s",Root,script_name,ip,port);

    printf(MS_TEST_PRINT_HEADER "ms_stop_stream_server - calling script %s\n", script_str);

    ret = system(script_str);

    MS_CUNIT_ASSERT(ret == 0, "ms_stop_stream_server", "Stream Start Script fail.");
}

void ms_set_sleep_check_InjectedContentToDemux(int sleep_time,int expected_value)
{
    InjectedContentToDemux = 0;
    sleep(sleep_time);
    MS_CUNIT_ASSERT(InjectedContentToDemux == expected_value,
		    "ms_set_sleep_check_InjectedContentToDemux",
		    "The value of InjectedContentToDemux is invalid.");
}

#ifdef MS_DRM_VIDEOGUARD_SIM
void ms_set_DRM_sim_param(int mode,
			  uint32_t alignment,
			  uint32_t chunk_min_size,
			  uint32_t chunk_max_size,
			  uint32_t granuality,
			  int num_op,
			  int inplace,
			  XBOOL useIV)
{        
    printf(MS_TEST_PRINT_HEADER "ms_set_DRM_sim_param: mode=%d, alignment=%d, chunk_min_size=%d, chunk_max_size=%d, granuality=%d, num_op=%d, inplace=%d useIV=%s\n",
	   mode,
	   alignment,
	   chunk_min_size,
	   chunk_max_size,
	   granuality,
	   num_op,
	   inplace,
	   XBOOL_TO_STRING(useIV));

    SetNextDRMMode(mode);
    SetNextDRMParams(alignment,
		     chunk_min_size,
		     chunk_max_size,
		     granuality,
		     num_op,
                     inplace,
		     useIV);
}

void ms_set_DRM_sim_param_on_client(int mode,
				    uint32_t alignment,
				    uint32_t chunk_min_size,
				    uint32_t chunk_max_size,
				    uint32_t granuality,
				    int num_op,
				    int inplace,
				    XBOOL useIV)
{
    printf(MS_TEST_PRINT_HEADER "DO NOTHING - ms_set_DRM_sim_param_on_client: mode=%d, alignment=%d, chunk_min_size=%d, chunk_max_size=%d, granuality=%d, num_op=%d, inplace=%d useIV=%s\n",
	   mode,
	   alignment,
	   chunk_min_size,
	   chunk_max_size,
	   granuality,
	   num_op,
	   inplace,
           XBOOL_TO_STRING(useIV));   
}
#endif

char* VarToString(MS_TEST_HOOKS_VAR_NAME var_name)
{
    switch (var_name)
    {
	case E_MS_TEST_HOOKS_VAR_NAME_INVALID:
	    return "E_MS_TEST_HOOKS_VAR_NAME_INVALID";
	case E_MS_TEST_HOOKS_VAR_NAME_DECODER_EVENTS_SUPPORTED:
	    return "E_MS_TEST_HOOKS_VAR_NAME_DECODER_EVENTS_SUPPORTED";
	case E_MS_TEST_HOOKS_VAR_NAME_TPID_MONITORING_SUPPORTED:
	    return "E_MS_TEST_HOOKS_VAR_NAME_TPID_MONITORING_SUPPORTED";
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_PLAYBACK_CONNECTION:
	    return "E_MS_TEST_HOOKS_VAR_NAME_HIJACK_PLAYBACK_CONNECTION";
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_RECORD_CONNECTION:
	    return "E_MS_TEST_HOOKS_VAR_NAME_HIJACK_RECORD_CONNECTION";
	case E_MS_TEST_HOOKS_VAR_NAME_XCON_TYPE_TO_HIJACK:
	    return "E_MS_TEST_HOOKS_VAR_NAME_XCON_TYPE_TO_HIJACK";
	case E_MS_TEST_HOOKS_VAR_NAME_URL:
	    return "E_MS_TEST_HOOKS_VAR_NAME_URL";
	case E_MS_TEST_HOOKS_VAR_NAME_CM_ID:
	    return "E_MS_TEST_HOOKS_VAR_NAME_CM_ID";
	case E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV:
	    return "E_MS_TEST_HOOKS_VAR_NAME_ENABLE_AV";
	case E_MS_TEST_HOOKS_VAR_NAME_SHOULD_OVERRIDE_PIDS:
	    return "E_MS_TEST_HOOKS_VAR_NAME_SHOULD_OVERRIDE_PIDS";
	case E_MS_TEST_HOOKS_VAR_NAME_VIDEO_PID:
	    return "E_MS_TEST_HOOKS_VAR_NAME_VIDEO_PID";
	case E_MS_TEST_HOOKS_VAR_NAME_AUDIO_PID:
	    return "E_MS_TEST_HOOKS_VAR_NAME_AUDIO_PID";
	case E_MS_TEST_HOOKS_VAR_NAME_VIDEO_ENCODING:
	    return "E_MS_TEST_HOOKS_VAR_NAME_VIDEO_ENCODING";
	case E_MS_TEST_HOOKS_VAR_NAME_AUDIO_ENCODING:
	    return "E_MS_TEST_HOOKS_VAR_NAME_AUDIO_ENCODING";
	case E_MS_TEST_HOOKS_VAR_NAME_IS_ABR_VOD:
	    return "E_MS_TEST_HOOKS_VAR_NAME_IS_ABR_VOD";
	case E_MS_TEST_HOOKS_VAR_NAME_INJECTED_TO_DEMUX:
	    return "E_MS_TEST_HOOKS_VAR_NAME_INJECTED_TO_DEMUX";
	case E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PATH:
	    return "E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PATH";
	case E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PORT:
	    return "E_MS_TEST_HOOKS_VAR_NAME_HTTP_SERVER_PORT";
	case E_MS_TEST_HOOKS_VAR_NAME_FORCE_NO_DRN:
	    return "E_MS_TEST_HOOKS_VAR_NAME_FORCE_NO_DRN";
	case E_MS_TEST_HOOKS_VAR_NAME_HIJACK_SET_SPEED:
	    return "E_MS_TEST_HOOKS_VAR_NAME_HIJACK_SET_SPEED";
	case E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK:
	    return "E_MS_TEST_HOOKS_VAR_NAME_SPEED_TO_HILACK";
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ACTION:
	    return "E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ACTION";
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY:
	    return "E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY";
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY_SIZE:
	    return "E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_ADDRESS_ARRAY_SIZE";
	case E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_PORT:
            return "E_MS_TEST_HOOKS_VAR_NAME_MULTICAST_PORT";
	case E_MS_TEST_HOOKS_VAR_NAME_LAST:
	    return "E_MS_TEST_HOOKS_VAR_NAME_LAST";
	case E_MS_TEST_HOOKS_VAR_NAME_PROCFS_DECODER_PATH:
	    return "E_MS_TEST_HOOKS_VAR_NAME_PROCFS_DECODER_PATH";
    }
    return "Invalid variable name";
}
