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
#include <stdio.h>
#include <string.h>
#include "xporting.h"
#include "xdebug_ng.h"

/* project include files */
/* project include files */
#include "CUnit.h"
#include "rcm_test_common.h"
#include "rcm_test_basic_steps.h"
#include "rcm.h"
#include "rcm_common.h"

#include "manual_sized_xquota_test_support.h"
#include "xtvser_used_by_rcm.h"
#include "rcm_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern RCM_CLIENT_HANDLE    g_crcm_psc_handle;
extern XCLIENT_ID           g_crcm_epg_client_id;   /*defined in basic_tests.c */
extern XRCM_CONFLICT_HANDLE client_conflict_handle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void                RCM_TEST_TunerSharing1(void);
PUBFUNC void                RCM_TEST_B2B_SR_1S_1P(void);
PUBFUNC void RCM_TEST_B2B_2SR_S_S(void);
PUBFUNC void RCM_TEST_B2B_2SR_S_IP(void);
PUBFUNC void RCM_TEST_B2B_2SR_S_IP_IP(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo  AstroTunerSharing[] = { 
		{ "[6.2] OneMinute Conflict", RCM_TEST_TunerSharing1 }, 
		{ "2", RCM_TEST_B2B_SR_1S_1P },
		{"3",RCM_TEST_B2B_2SR_S_S},
		{"4",RCM_TEST_B2B_2SR_S_IP},
		{"4",RCM_TEST_B2B_2SR_S_IP_IP},
	    CU_TEST_INFO_NULL };

static CU_SuiteInfo         AstroTunerSharing_TestSuite[] = { { "[6] OneMinute Conflict Test Case Suite", RCM_TEST_NULL, RCM_TEST_NULL, AstroTunerSharing }, CU_SUITE_INFO_NULL };

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_AstroTunerSharing(void)
{
    CU_register_suites(AstroTunerSharing_TestSuite);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/

/*****************************************************************************/

PUBFUNC void RCM_TEST_B2B_2SR_S_IP_IP(void)
{
	 XRCM_JOB_HANDLE							 job_handle[10];
	 RCM_RESOURCE_USES_ASSIGNMENT_SET	 job_assignment;
	 RCM_ASSIGNMENT_REQUEST_STATUS		 result;
	 RCM_JOB_FAIL_REASON_INFO				 info;
	 RCM_BATCH_UPDATE_HANDLE				 batch_handle;

	 XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
	 XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 2);

	 CRCM_UTIL_Init();

	 XSETUP_SetMaxSR(2);

	 CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
	 CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_100, CRCM_PROG_HNDL_100, CRCM_SERVICE_ID_2, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3], &job_assignment, &result);

	 CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_1, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1]);
	 MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
	 RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);


	 CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_2, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[4]);
	 MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
	 RCM_AssignJobResources(job_handle[4], &job_assignment, &result, &info);

	 CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_3, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[5]);
	 RCM_TEST_SetPropNumberWithoutUpdate(CRCM_PROG_HNDL_102, E_XCATALOG_PROP_BOOKING_TYPE, F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES);
	 MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_102, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
	 RCM_AssignJobResources(job_handle[5], &job_assignment, &result, &info);

	 //PeriodicalStatusPrinter(NULL);

	 RCM_BeginBatchUpdate(&batch_handle);

	 MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT, batch_handle);
	 MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_100, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT, batch_handle);


	 MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);
	 MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);
	 MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_102, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);

	 RCM_EndBatchUpdate(batch_handle);

	 //PeriodicalStatusPrinter(NULL);

	 CRCM_UTIL_BeginReleaseResource(job_handle[0]);
	 MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_STOP_REQ);

	 CRCM_UTIL_BeginReleaseResource(job_handle[3]);
	 MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_100, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_STOP_REQ);

	 CRCM_UTIL_ReleaseTuner(job_handle[0]);
	 CRCM_UTIL_ReleaseTuner(job_handle[3]);

	 //PeriodicalStatusPrinter(NULL);

	 RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);
	 RCM_AssignJobResources(job_handle[4], &job_assignment, &result, &info);
	 RCM_AssignJobResources(job_handle[5], &job_assignment, &result, &info);

	 //PeriodicalStatusPrinter(NULL);

	 CRCM_UTIL_Term();
}


PUBFUNC void RCM_TEST_B2B_2SR_S_IP(void)

{
    XRCM_JOB_HANDLE                     job_handle[10];
    RCM_RESOURCE_USES_ASSIGNMENT_SET    job_assignment;
    RCM_ASSIGNMENT_REQUEST_STATUS       result;
    RCM_JOB_FAIL_REASON_INFO            info;
    RCM_BATCH_UPDATE_HANDLE             batch_handle;

    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 2);

    CRCM_UTIL_Init();

    XSETUP_SetMaxSR(2);

    CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
    CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_100, CRCM_PROG_HNDL_100, CRCM_SERVICE_ID_2, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3], &job_assignment, &result);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_1, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
    RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);


    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_2, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[4]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
    RCM_AssignJobResources(job_handle[4], &job_assignment, &result, &info);

    //PeriodicalStatusPrinter(NULL);

    RCM_BeginBatchUpdate(&batch_handle);

    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT, batch_handle);
    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_100, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT, batch_handle);


    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);
    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);

    RCM_EndBatchUpdate(batch_handle);

    //PeriodicalStatusPrinter(NULL);

    CRCM_UTIL_BeginReleaseResource(job_handle[0]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_STOP_REQ);

    CRCM_UTIL_BeginReleaseResource(job_handle[3]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_100, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_STOP_REQ);

    CRCM_UTIL_ReleaseTuner(job_handle[0]);
	 CRCM_UTIL_ReleaseTuner(job_handle[3]);

    //PeriodicalStatusPrinter(NULL);

    RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);
    RCM_AssignJobResources(job_handle[4], &job_assignment, &result, &info);

    //PeriodicalStatusPrinter(NULL);

    CRCM_UTIL_Term();
}


PUBFUNC void RCM_TEST_B2B_2SR_S_S(void)
{
    XRCM_JOB_HANDLE                     job_handle[10];
    RCM_RESOURCE_USES_ASSIGNMENT_SET    job_assignment;
    RCM_ASSIGNMENT_REQUEST_STATUS       result;
    RCM_JOB_FAIL_REASON_INFO            info;
    RCM_BATCH_UPDATE_HANDLE             batch_handle;

    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 2);

    CRCM_UTIL_Init();

    XSETUP_SetMaxSR(2);

    CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
    CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_2, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3], &job_assignment, &result);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_1, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
    RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);


    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_2, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[4]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
    RCM_AssignJobResources(job_handle[4], &job_assignment, &result, &info);

    //PeriodicalStatusPrinter(NULL);

    RCM_BeginBatchUpdate(&batch_handle);

    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT, batch_handle);
    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT, batch_handle);


    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);
    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);

    RCM_EndBatchUpdate(batch_handle);

    //PeriodicalStatusPrinter(NULL);

    CRCM_UTIL_BeginReleaseResource(job_handle[0]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_STOP_REQ);

    CRCM_UTIL_BeginReleaseResource(job_handle[3]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_STOP_REQ);

    CRCM_UTIL_ReleaseTuner(job_handle[0]);
	 CRCM_UTIL_ReleaseTuner(job_handle[3]);

    //PeriodicalStatusPrinter(NULL);

    RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);
    RCM_AssignJobResources(job_handle[4], &job_assignment, &result, &info);

    //PeriodicalStatusPrinter(NULL);

    CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_B2B_SR_1S_1P(void)
{
    XRCM_JOB_HANDLE                     job_handle[10];
    RCM_RESOURCE_USES_ASSIGNMENT_SET    job_assignment;
    RCM_ASSIGNMENT_REQUEST_STATUS       result;
    RCM_JOB_FAIL_REASON_INFO            info;
    RCM_BATCH_UPDATE_HANDLE             batch_handle;

    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 2);

    CRCM_UTIL_Init();

    XSETUP_SetMaxSR(2);

    CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_1, 130, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
    RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);

    RCM_BeginBatchUpdate(&batch_handle);

    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT, batch_handle);
    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);

    RCM_EndBatchUpdate(batch_handle);

    //PeriodicalStatusPrinter(NULL);

    CRCM_UTIL_BeginReleaseResource(job_handle[0]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_STOP_REQ);
    CRCM_UTIL_ReleaseTuner(job_handle[0]);

    //PeriodicalStatusPrinter(NULL);
    RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &info);

    //PeriodicalStatusPrinter(NULL);

    CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_TunerSharing1(void)
{
    XRCM_JOB_HANDLE                     job_handle[10];
    RCM_RESOURCE_USES_ASSIGNMENT_SET    job_assignment;
    RCM_ASSIGNMENT_REQUEST_STATUS       result;
    RCM_JOB_FAIL_REASON_INFO            failReasonInfo;
    XRCM_CONFLICT_HANDLE                conflictHadnle;
    XBOOL                               bIsExist;
    XSTATUS                             stat;
    RCM_JOB*                            job;
    RCM_JOB_FAIL_REASON_INFO            info;
    RCM_BATCH_UPDATE_HANDLE             batch_handle;

    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 2);

    CRCM_UTIL_Init();

    XSETUP_SetMaxSR(2);

    /*XPUSH SAT*/
    CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 100, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
    RCM_TEST_SetPropNumberWithoutUpdate(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_BOOKING_TYPE, F_XBOOKING_TYPE_PUSH);

    //RCM_TEST_SetPropNumberWithoutUpdate(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);
    /*SERIES IP*/
    CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_100, CRCM_PROG_HNDL_100, CRCM_SERVICE_ID_2, 110, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1], &job_assignment, &result);

    RCM_TEST_SetPropNumberWithoutUpdate(CRCM_PROG_HNDL_100, E_XCATALOG_PROP_BOOKING_TYPE, F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES);

    /*SAT*/
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_3, 120, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[2]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
    RCM_AssignJobResources(job_handle[2], &job_assignment, &result, &info);

    /*IP*/
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_4, 120, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3]);
    MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);
    RCM_AssignJobResources(job_handle[3], &job_assignment, &result, &info);

    RCM_BeginBatchUpdate(&batch_handle);

    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);
    MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY, batch_handle);

    RCM_EndBatchUpdate(batch_handle);

    CRCM_UTIL_ReleaseTuner(job_handle[0]);
    RCM_AssignJobResources(job_handle[2], &job_assignment, &result, &info);

    CRCM_UTIL_ReleaseTuner(job_handle[1]);
    RCM_AssignJobResources(job_handle[3], &job_assignment, &result, &info);

    CRCM_UTIL_Term();
}
