/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)            

#include <stdio.h>
#include <string.h>


/* project include files */
/* project include files */
#include "CUnit.h"
#include "xdebug_ng.h"
#include "xporting.h"
#include "rcm.h"
#include "rcm_common.h"
#include "xtvser_used_by_rcm.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "manual_sized_xquota_test_support.h"
#include "rcm_test_common.h"
#include "rcm_test_basic_steps.h"
#include "x37_rcm.h"
#include "tdate_mtu_test_support.h"
#include "xclient_cdu_test_support.h"
#include "xtv_stubs.h"
#include "rcm_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XCLIENT_ID          g_crcm_epg_client_id; /*defined in basic_tests.c */
extern RCM_CLIENT_HANDLE   g_crcm_psc_handle;    /*defined in basic_tests.c */
extern XRCM_CONFLICT_HANDLE   client_conflict_handle;
extern XBOOL bPerform_Instruction_CB_Called;
extern XBOOL bRetry_CB_Called;

/*****************************************************************************\
  \Functions prototypes

  
\*****************************************************************************/

PUBFUNC void RCM_TEST_CreateTranscodeJob(void);
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Disk_Success(void);
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_When_High_Priority_Transcoding();
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_When_Low_Priority_Transcoding();
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_When_Streaming();
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_With_No_Free_Space_And_lp_Jobs();
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_With_No_Free_Space_When_Warning_Or_Manual_Mode();
PUBFUNC void RCM_TEST_Create_TC_Job_Disk_Fails_With_No_Free_Space_And_Resolve_Conflict();
PUBFUNC void RCM_TEST_Create_Cont_Str_Job_Success();
PUBFUNC void RCM_TEST_Create_Streaming_Job_Decoder_Fails_When_Transcoding_Resolve_Conflict();
PUBFUNC void RCM_TEST_Start_Stop_And_Restart_Transcoding();
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_And_Retried_On_Decoder_Free();

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestsArray_transcode_job_tests[] = {

	{ "i", RCM_TEST_CreateTranscodeJob},
	{ "j", RCM_TEST_Create_TC_Job_Decoder_Disk_Success},
	{ "k", RCM_TEST_Create_TC_Job_Decoder_Fails_When_High_Priority_Transcoding},
	{ "l", RCM_TEST_Create_TC_Job_Decoder_Fails_When_Low_Priority_Transcoding},
	{ "m", RCM_TEST_Create_TC_Job_Decoder_Fails_When_Streaming},
	{ "n", RCM_TEST_Create_TC_Job_Decoder_Fails_With_No_Free_Space_And_lp_Jobs},
	{ "o", RCM_TEST_Create_TC_Job_Decoder_Fails_With_No_Free_Space_When_Warning_Or_Manual_Mode},
	{ "p", RCM_TEST_Create_TC_Job_Disk_Fails_With_No_Free_Space_And_Resolve_Conflict},
	{ "q", RCM_TEST_Create_Cont_Str_Job_Success},
	{ "r", RCM_TEST_Create_Streaming_Job_Decoder_Fails_When_Transcoding_Resolve_Conflict},
	{ "s", RCM_TEST_Start_Stop_And_Restart_Transcoding},
	{ "t", RCM_TEST_Create_TC_Job_Decoder_Fails_And_Retried_On_Decoder_Free},

	 
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { "Transcode tests",		RCM_TEST_NULL,     RCM_TEST_NULL,   TestsArray_transcode_job_tests},
  CU_SUITE_INFO_NULL
};


PUBFUNC void RCM_TEST_AddSuite_TranscodeJob(void)
{
	CU_register_suites(SuitesArray);
}

PUBFUNC void RCM_TEST_CreateTranscodeJob()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

      XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;
   RCM_JOB_FAIL_REASON_INFO         			info;
    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */
    RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
    
    CRCM_UTIL_CreateAssignRecordingJob(1, 1, 1,1, 1000000, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
    MY_XCATALOG_SetPropNumber_UpdateJob(1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
    RCMSIM_StopRecording(job_handle[0],  XTRUE, XFALSE);
    
    CRCM_UTIL_CreateAssignRecordingJob(2, 2, 1,1, 1000000, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1], &job_assignment, &result);
    MY_XCATALOG_SetPropNumber_UpdateJob(2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
    RCMSIM_StopRecording(job_handle[1], XTRUE, XFALSE);
    
    CRCM_UTIL_CreateAssignRecordingJob(3, 3, 1,1, 1000000, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[2], &job_assignment, &result);
    MY_XCATALOG_SetPropNumber_UpdateJob(3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
    RCMSIM_StopRecording(job_handle[2], XTRUE, XFALSE);


//    RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 10, 20, 10);

		
	CRCM_UTIL_CreateAssignTranscodeJob(4,4,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
		
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Disk_Success()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;
   RCM_JOB_FAIL_REASON_INFO         			info;
	
    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


	RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
		
	CRCM_UTIL_CreateAssignTranscodeJob(1,1,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(2 == job_assignment.num_assignments);
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	
		
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_When_High_Priority_Transcoding()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

    CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


	RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
		
	CRCM_UTIL_CreateAssignTranscodeJob(1,1,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(2 == job_assignment.num_assignments);
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	
	CRCM_UTIL_CreateAssignTranscodeJob(5,5,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);

	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL);
	CU_ASSERT(info.reason == E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC);

	CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_When_Low_Priority_Transcoding()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

    CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


	RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
		
	CRCM_UTIL_CreateAssignTranscodeJob(1,1,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);

	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(2 == job_assignment.num_assignments);
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);

    MY_XCATALOG_SetPropNumber_UpdateJob(1, E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_ENDED);
	
	CRCM_UTIL_CreateAssignTranscodeJob(5,5,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING);
	
	CU_ASSERT(bPerform_Instruction_CB_Called == XTRUE);
	bPerform_Instruction_CB_Called = XFALSE;	
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_When_Streaming()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

       CRCM_UTIL_Init();
   
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


	RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
    
		
	CRCM_UTIL_CreateAssignContStrJob(1,1,100000,&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(1 == job_assignment.num_assignments);
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	
	CRCM_UTIL_CreateAssignTranscodeJob(5,5,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);

	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL);
	CU_ASSERT(info.reason == E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC);

	CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_With_No_Free_Space_And_lp_Jobs()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

    CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


       RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 10, 20, 10);
		
	CRCM_UTIL_CreateAssignTranscodeJob(5,5,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);

	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL);
	
	CU_ASSERT(info.reason == E_RCM_JOB_FAIL_REASON_DISK_CANT_START);

	CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_With_No_Free_Space_When_Warning_Or_Manual_Mode()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

    CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_WARN);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


       RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 10, 20, 10);
		
	CRCM_UTIL_CreateAssignTranscodeJob(5,5,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);

	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL);
	
	CU_ASSERT(info.reason == E_RCM_JOB_FAIL_REASON_DISK_CANT_START);

	CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_Create_TC_Job_Disk_Fails_With_No_Free_Space_And_Resolve_Conflict()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

      XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;
   	RCM_JOB_FAIL_REASON_INFO         			info;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */
    RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
    
    CRCM_UTIL_CreateAssignRecordingJob(1, 1, 1,1, 1000000, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
    MY_XCATALOG_SetPropNumber_UpdateJob(1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
    RCMSIM_StopRecording(job_handle[0], XTRUE, XFALSE);
    
    CRCM_UTIL_CreateAssignRecordingJob(2, 2, 1,1, 1000000, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1], &job_assignment, &result);
    MY_XCATALOG_SetPropNumber_UpdateJob(2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
    RCMSIM_StopRecording(job_handle[1], XTRUE, XFALSE);
    
    CRCM_UTIL_CreateAssignRecordingJob(3, 3, 1,1, 1000000, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[2], &job_assignment, &result);
    MY_XCATALOG_SetPropNumber_UpdateJob(3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
    RCMSIM_StopRecording(job_handle[2], XTRUE, XFALSE);


    RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 10, 20, 10);

		
	CRCM_UTIL_CreateAssignTranscodeJob(4,4,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);

	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 		
	CU_ASSERT(info.reason == E_RCM_JOB_FAIL_REASON_DISK_WAIT_FOR_RETRY);
#endif
	CU_ASSERT(bPerform_Instruction_CB_Called == XTRUE);		
	if(bPerform_Instruction_CB_Called  == XTRUE)
	{
		RCMSIM_DeleteRecording(job_handle[0]);

		RCM_DestroyJob(job_handle[0]);
		RCM_DestroyJob(job_handle[1]);
		RCM_DestroyJob(job_handle[2]);

	  	RCM_AssignJobResources(job_handle2, &job_assignment, &result, &info);	
		CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	}
	bPerform_Instruction_CB_Called = XFALSE;
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_Create_Cont_Str_Job_Success()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

	CRCM_UTIL_Init();
		
	CRCM_UTIL_CreateAssignContStrJob(1,1,100000,
			&job_handle2,&job_assignment, &result,&info);
	
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(1 == job_assignment.num_assignments);
	
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
    
	CRCM_UTIL_CreateAssignContStrJob(2,2,100000,
			&job_handle2,&job_assignment, &result,&info);
	
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_Create_Streaming_Job_Decoder_Fails_When_Transcoding_Resolve_Conflict()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

    CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


	RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
		
	CRCM_UTIL_CreateAssignTranscodeJob(1,1,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);

	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(2 == job_assignment.num_assignments);
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);


	CRCM_UTIL_CreateAssignContStrJob(2,2,100000,
			&job_handle3,&job_assignment, &result,&info);	
	CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING);
	
	CU_ASSERT(bPerform_Instruction_CB_Called == XTRUE);

	if(bPerform_Instruction_CB_Called )	
	{
		RCMSIM_StopTransocde(job_handle2);
		MY_XCATALOG_SetPropNumber_UpdateJob(1, E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);
	}
	CU_ASSERT(bRetry_CB_Called == XTRUE);

	if(bRetry_CB_Called)	
	{
		RCM_AssignJobResources(job_handle3, &job_assignment, &result, &info);	
		CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	}

	RCMSIM_EndStreaming(job_handle2);
	bPerform_Instruction_CB_Called = XFALSE;
	bRetry_CB_Called = XFALSE;
	CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_Start_Stop_And_Restart_Transcoding()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

    CRCM_UTIL_Init();
   
    
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


	RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
		
	CRCM_UTIL_CreateAssignTranscodeJob(1,1,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);

	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(2 == job_assignment.num_assignments);
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	
	MY_XCATALOG_SetPropNumber_UpdateJob(1, E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE);
	
	RCMSIM_StopTransocde(job_handle2);
	MY_XCATALOG_SetPropNumber_UpdateJob(1, E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);

	RCM_AssignJobResources(job_handle2, &job_assignment, &result, &info);	
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);

	CRCM_UTIL_Term();
}



PUBFUNC void RCM_TEST_Create_TC_Job_Decoder_Fails_And_Retried_On_Decoder_Free()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

    XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];

   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

       CRCM_UTIL_Init();
   
    XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);
    
    /*Set the quota sizes to
     Max    - 1000KB
     Free   - 1000KB
     Thres  - 20KB
     */


	RCM_TEST_BASIC_Set_Quota_Sizes(1, 1000, 1000, 20, 200);
    
		
	CRCM_UTIL_CreateAssignContStrJob(1,1,100000,&job_handle1,&job_assignment, &result,&info);
	CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
	
	CU_ASSERT(1 == job_assignment.num_assignments);
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
	
	CRCM_UTIL_CreateAssignTranscodeJob(5,5,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE,
			&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
    
	CU_ASSERT(result == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL);
	CU_ASSERT(info.reason == E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC);
    
    RCMSIM_EndStreaming(job_handle1);
    
	CU_ASSERT(bRetry_CB_Called == XTRUE);
    bRetry_CB_Called = XFALSE;

	CRCM_UTIL_Term();
}

#endif

