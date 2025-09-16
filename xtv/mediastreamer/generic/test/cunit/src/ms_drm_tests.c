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

/** @addtogroup ms_drm_tests ms_drm_tests
 * @{
 */
/**
 * 
 * @file   ms_drm_tests.c
 * @author Erez Turjeman
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit DRM tests for MS regression.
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

#ifdef MS_DRM_VIDEOGUARD_SIM
#include "drm_vgc_sim/inc/drm_sim_control.hpp"
#endif /* MS_DRM_VIDEOGUARD_SIM */

#ifdef MS_MSM_INDEXER_SIM
#include "msm_indexer_sim/inc/msm_indexer_sim_control.hpp"
#endif /* MS_MSM_INDEXER_SIM */

/* project include files */						    
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */
#include <assert.h>
/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/
#define ZERO_OPERATIONS_RECORD_FILE "rec_0\\str.str"
#define ONE_OPERATION_RECORD_FILE "rec_1\\str.str"
#define ONE_OPERATION_MULTIPLE_INDICES_RECORD_FILE "rec_2\\str.str"
#define ONE_OPERATION_MULTIPLE_INDICES_TRICKMODE_RECORD_FILE "rec_3\\str.str"
#define ONE_OPERATION_MULTIPLE_INDICES_NEAR_LIVE_RECORD_FILE "rec_4\\str.str"
/*****************************************************************************\
\Prototypes
\*****************************************************************************/

void ms_drm_test_zero_operations(void);
void ms_drm_test_one_operations(void);
void ms_drm_test_one_operations_multiple_indices(void);
void ms_drm_test_one_operations_multiple_indices_trickmode(void);
void ms_drm_test_one_operations_multiple_indices_near_live(void);

void ms_record_mpeg2_60_secs_0_drm_ops(char *file_name);
void ms_record_mpeg2_60_secs_1_drm_ops(char *file_name);
void ms_record_mpeg2_60_secs_1_drm_ops_multiple_indices(char *file_name);
void ms_record_mpeg2_180_secs_1_drm_ops_multiple_indices(char *file_name);
void ms_playback_mpeg2_60_secs_0_drm_ops(char *file_name);
void ms_playback_mpeg2_60_secs_1_drm_ops(char *file_name);
void ms_playback_mpeg2_1_drm_ops_trickmodes(char *file_name);

/*****************************************************************************\
\Tests - Choose content
\*****************************************************************************/
void ms_drm_test_zero_operations(void)
{    
#ifndef MS_DRM_VIDEOGUARD_SIM
    MS_CUNIT_ASSERT(0,
		    "ms_drm_test_zero_operations",
		    "test failed, MS_DRM_VIDEOGUARD_SIM not defined");
#else

#ifdef MS_MSM_INDEXER_SIM
    uint32_t file_handle = MSM_INDEXER_SIM_CONTROL_GenFileHandle();
    MSM_INDEXER_SIM_CONTROL_RegisterNextFileHandle(file_handle);
#endif

    ms_record_mpeg2_60_secs_0_drm_ops(ZERO_OPERATIONS_RECORD_FILE);
    ms_playback_mpeg2_60_secs_0_drm_ops(ZERO_OPERATIONS_RECORD_FILE);

#ifdef MS_MSM_INDEXER_SIM
    MSM_INDEXER_SIM_CONTROL_UnregisterNextFileHandle();
#endif

#endif
}

void ms_drm_test_one_operations(void)
{
#ifndef MS_DRM_VIDEOGUARD_SIM
    MS_CUNIT_ASSERT(0,
		    "ms_drm_test_one_operations",
		    "test failed, MS_DRM_VIDEOGUARD_SIM not defined");
#else

#ifdef MS_MSM_INDEXER_SIM
    uint32_t file_handle = MSM_INDEXER_SIM_CONTROL_GenFileHandle();
    MSM_INDEXER_SIM_CONTROL_RegisterNextFileHandle(file_handle);
#endif

    ms_record_mpeg2_60_secs_1_drm_ops(ONE_OPERATION_RECORD_FILE);
    ms_playback_mpeg2_60_secs_1_drm_ops(ONE_OPERATION_RECORD_FILE);

#ifdef MS_MSM_INDEXER_SIM
    MSM_INDEXER_SIM_CONTROL_UnregisterNextFileHandle();
#endif

#endif
}

void ms_drm_test_one_operations_multiple_indices(void)
{
#ifndef MS_DRM_VIDEOGUARD_SIM
    MS_CUNIT_ASSERT(0,
		    "ms_drm_test_one_operations_multiple_indices",
		    "test failed, MS_DRM_VIDEOGUARD_SIM not defined");
#else

#ifdef MS_MSM_INDEXER_SIM
    uint32_t file_handle = MSM_INDEXER_SIM_CONTROL_GenFileHandle();
    MSM_INDEXER_SIM_CONTROL_RegisterNextFileHandle(file_handle);
#endif

    ms_record_mpeg2_60_secs_1_drm_ops_multiple_indices(ONE_OPERATION_MULTIPLE_INDICES_RECORD_FILE);
    ms_playback_mpeg2_60_secs_1_drm_ops(ONE_OPERATION_MULTIPLE_INDICES_RECORD_FILE);

#ifdef MS_MSM_INDEXER_SIM
    MSM_INDEXER_SIM_CONTROL_UnregisterNextFileHandle();
#endif

#endif
}

void ms_drm_test_one_operations_multiple_indices_trickmode(void)
{
#ifndef MS_DRM_VIDEOGUARD_SIM
    MS_CUNIT_ASSERT(0,
		    "ms_drm_test_one_operations_multiple_indices_trickmode",
		    "test failed, MS_DRM_VIDEOGUARD_SIM not defined");
#else

#ifdef MS_MSM_INDEXER_SIM
    uint32_t file_handle = MSM_INDEXER_SIM_CONTROL_GenFileHandle();
    MSM_INDEXER_SIM_CONTROL_RegisterNextFileHandle(file_handle);
#endif

    ms_record_mpeg2_180_secs_1_drm_ops_multiple_indices(ONE_OPERATION_MULTIPLE_INDICES_TRICKMODE_RECORD_FILE);
    ms_playback_mpeg2_1_drm_ops_trickmodes(ONE_OPERATION_MULTIPLE_INDICES_TRICKMODE_RECORD_FILE);

#ifdef MS_MSM_INDEXER_SIM
    MSM_INDEXER_SIM_CONTROL_UnregisterNextFileHandle();
#endif

#endif
}

void ms_drm_test_one_operations_multiple_indices_near_live(void)
{
#ifndef MS_DRM_VIDEOGUARD_SIM
    MS_CUNIT_ASSERT(0,
		    "ms_drm_test_one_operations_multiple_indices_near_live",
		    "test failed, MS_DRM_VIDEOGUARD_SIM not defined");
#else
    MS_TEST_STATUS stat;
    MS_TEST_SESSION record_session = MS_TEST_SESSION_ILLEGAL;

#ifdef MS_MSM_INDEXER_SIM
    uint32_t file_handle = MSM_INDEXER_SIM_CONTROL_GenFileHandle();
    MSM_INDEXER_SIM_CONTROL_RegisterNextFileHandle(file_handle);
#endif

    SetNextDRMMode(DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_1, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);

    /* Start local record */
    stat = ms_record_begin(
	MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 
	ONE_OPERATION_MULTIPLE_INDICES_NEAR_LIVE_RECORD_FILE,
	XFALSE,
	&record_session);    
    if (stat != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(stat == MS_TEST_OK,
			"ms_drm_test_one_operations_multiple_indices_near_live",
			"Failed to start record");
	goto ms_drm_test_one_operations_multiple_indices_near_live_EXIT;
    }
    /* Sleep for 30 seconds */
    sleep (30);
    /* Initialize the DRM simulator */
    SetNextDRMMode(DRM_SIM_CONTROL_PLAYBACK_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_1, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);

    /* Start playback for 120 seconds */
    stat = ms_playback_X_seconds_validate_frames(
	MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
	ONE_OPERATION_MULTIPLE_INDICES_NEAR_LIVE_RECORD_FILE,
	1000,
	MS_TEST_SEEK_START,
	0,
	60);
    if (stat != MS_TEST_OK)
    {
	MS_CUNIT_ASSERT(stat == MS_TEST_OK,
			"ms_drm_test_one_operations_multiple_indices_near_live",
			"Playback failed");
    }
ms_drm_test_one_operations_multiple_indices_near_live_EXIT:
    if (record_session != MS_TEST_SESSION_ILLEGAL)
    {
	stat = ms_record_end(record_session);
	MS_CUNIT_ASSERT(stat == MS_TEST_OK,
			"ms_drm_test_one_operations_multiple_indices_near_live",
			"Failed to end record");
   }

#ifdef MS_MSM_INDEXER_SIM	
    MSM_INDEXER_SIM_CONTROL_UnregisterNextFileHandle();
#endif

#endif
}



void ms_record_mpeg2_60_secs_0_drm_ops(char *file_name)
{
#ifdef MS_DRM_VIDEOGUARD_SIM
    SetNextDRMMode(DRM_SIM_CONTROL_RECORD_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_0, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, file_name, 60, XFALSE);
#else
    assert(0);
#endif
}

void ms_playback_mpeg2_60_secs_0_drm_ops (char *file_name)
{
#ifdef MS_DRM_VIDEOGUARD_SIM

    SetNextDRMMode(DRM_SIM_CONTROL_PLAYBACK_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_0, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);

    ms_playback_X_seconds_validate_frames(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
					  file_name,
					  1000,
					  MS_TEST_SEEK_START,
					  0,
					  60);
#else
    assert(0);
#endif
}

void ms_record_mpeg2_60_secs_1_drm_ops(char *file_name)
{
#ifdef MS_DRM_VIDEOGUARD_SIM
    SetNextDRMMode(DRM_SIM_CONTROL_RECORD_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_1, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, file_name, 60, XFALSE);
#else
    assert(0);
#endif
}

void ms_playback_mpeg2_60_secs_1_drm_ops(char *file_name)
{
#ifdef MS_DRM_VIDEOGUARD_SIM
    SetNextDRMMode(DRM_SIM_CONTROL_PLAYBACK_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_1, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);

    ms_playback_X_seconds_validate_frames(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
					  file_name,
					  1000,
					  MS_TEST_SEEK_START,
					  0,
					  60);
#else
    assert(0);
#endif
}


void ms_record_mpeg2_60_secs_1_drm_ops_multiple_indices(char *file_name)
{
#ifdef MS_DRM_VIDEOGUARD_SIM
    SetNextDRMMode(DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_1, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, file_name, 60, XFALSE);
 #else
    assert(0);
#endif
}

void ms_record_mpeg2_180_secs_1_drm_ops_multiple_indices(char *file_name)
{
#ifdef MS_DRM_VIDEOGUARD_SIM
    SetNextDRMMode(DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_1, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);
    ms_record_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, file_name, 180, XFALSE);
 #else
    assert(0);
#endif
}


void ms_playback_mpeg2_1_drm_ops_trickmodes(char *file_name)
{
#ifdef MS_DRM_VIDEOGUARD_SIM
    MS_TEST_STATUS stat;
    MS_TEST_SESSION test_session;
    int speed = 1000;
    int position = 0;

    /* Initialize the DRM simulator */
    SetNextDRMMode(DRM_SIM_CONTROL_PLAYBACK_MODE);
    SetNextDRMParams(0x1, 
		     0x1, 
		     0xA00000, 
		     0x1, 
		     DRM_SIM_CONTROL_VERSION_1, 
		     DRM_SIM_CONTROL_INPLACE,
		     XFALSE);
    stat = ms_playback_begin(
	MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK, 
	file_name, 
	speed, 
	MS_TEST_SEEK_START, 
	position, 
	&test_session);

    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "ms_playback_begin failed");
/* Play at 1000 speed for 30 seconds (30 seconds of content) */
    sleep(30);

/* Play at 3000 speed for 10 seconds (30 seconds of content) */
    speed = 3000;
    
    stat = MS_TEST_SetSpeed(test_session, speed);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "MS_TEST_SetSpeed failed");
    sleep(10);

/* Play at 6000 speed for 10 seconds (60 seconds of content) */
    speed = 6000;
    
    stat = MS_TEST_SetSpeed(test_session, speed);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "MS_TEST_SetSpeed failed");
    
    sleep(10);

/* Play at 12000 speed for 5 seconds (60 seconds of content) */
    speed = 12000;
    
    stat = MS_TEST_SetSpeed(test_session, speed);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "MS_TEST_SetSpeed failed");
    
    sleep(5);

/* Play at -1000 speed for 30 seconds (30 seconds of content) */
    speed = -1000;
    stat = MS_TEST_SetSpeed(test_session, speed);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "MS_TEST_SetSpeed failed");
    
    sleep(30);

/* Play at -3000 speed for 10 seconds (30 seconds of content) */
    speed = -3000;
    stat = MS_TEST_SetSpeed(test_session, speed);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "MS_TEST_SetSpeed failed");
    
    sleep(10);

/* Play at -6000 speed for 10 seconds (60 seconds of content) */
    speed = -6000;
    stat = MS_TEST_SetSpeed(test_session, speed);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "MS_TEST_SetSpeed failed");
    
    sleep(10);

/* Play at -12000 speed for 5 seconds (60 seconds of content) */
    speed = -12000;
    stat = MS_TEST_SetSpeed(test_session, speed);
    MS_CUNIT_ASSERT(stat == MS_TEST_OK,
		    "ms_playback_mpeg2_1_drm_ops_trickmodes",
		    "MS_TEST_SetSpeed failed");
    
    sleep(5);


    
    if (stat == MS_TEST_OK)
    {
	stat = ms_playback_end(test_session);
 	MS_CUNIT_ASSERT(stat == 0,
			"ms_playback_mpeg2_1_drm_ops_trickmodes",
			"ms_playback_end failed");
    }
    
#else
    assert(0);
#endif
}
