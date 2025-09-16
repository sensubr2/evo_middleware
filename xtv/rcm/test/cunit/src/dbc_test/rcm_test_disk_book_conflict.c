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
#include "CUnit.h"
#include "rcm_test_common.h"
#include "rcm_test_basic_steps.h"
#include "rcm.h"

#include "manual_sized_xquota_test_support.h"
#include "xtvser_used_by_rcm.h"
#include "rcm_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XUCHAR	XDEBUG_TEST_DBC_idx;
XDEBUG_DEFINE_VAR(TEST_DBC)
XDEBUG_DEFINE_FILE(__FILE__, TEST_DBC)
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XBOOL bPerform_Instruction_CB_Called;
extern RCM_INSTRUCTION_ITERATOR  last_instruction_iterator;
extern RCM_CLIENT_HANDLE         g_crcm_psc_handle;
extern XCLIENT_ID                g_crcm_epg_client_id; /*defined in basic_tests.c */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void                             RCM_TEST_DBC_ManualMode(void);
void                             RCM_TEST_DBC_AutoModeNonKeep(void);
void                             RCM_TEST_DBC_AutoModeKeep(void);
XSTATUS                          RCM_TEST_ResolveDBC(XRCM_CONFLICT_HANDLE conflict_handle);
void                             RCM_TEST_CreateJobs(XDEL_MODE delMode, XBOOL isKeeped, XBOOL toCheckConflict);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo               DBC_TestArray[] =
{
   { RCM_DBC_TEST_1, RCM_TEST_DBC_ManualMode },
   { RCM_DBC_TEST_2, RCM_TEST_DBC_AutoModeNonKeep },
   { RCM_DBC_TEST_3, RCM_TEST_DBC_AutoModeKeep },
   CU_TEST_INFO_NULL
};

static CU_SuiteInfo              DBC_TestSuite[] = { { "[5] Disk Booking Conflict Test Case Suite", RCM_TEST_NULL, RCM_TEST_NULL, DBC_TestArray }, CU_SUITE_INFO_NULL };

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_disk_book_conflict(void)
{
   CU_register_suites(DBC_TestSuite);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/

/*****************************************************************************/
void RCM_TEST_DBC_ManualMode(void)
{
	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   RCM_TEST_CreateJobs(E_XDEL_MODE_MANUAL, XFALSE, XTRUE);

   CRCM_UTIL_Term();

}

void RCM_TEST_DBC_AutoModeKeep(void)
{
	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   RCM_TEST_CreateJobs(E_XDEL_MODE_AUTO, XTRUE, XTRUE);

   CRCM_UTIL_Term();
}

void RCM_TEST_DBC_AutoModeNonKeep(void)
{
	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   RCM_TEST_CreateJobs(E_XDEL_MODE_AUTO, XFALSE, XFALSE);

   CRCM_UTIL_Term();
}

void RCM_TEST_CreateJobs(XDEL_MODE   delMode,
                         XBOOL       isKeeped,
                         XBOOL       toCheckConflict)
{
   XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
   XRCM_JOB_HANDLE                  recorded_job_handle;
   XRCM_JOB_HANDLE                  cdl_job_handle;
   XRCM_CONFLICT_HANDLE             conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
   XBOOL                            is_exist;
   RCM_RESOURCE_USES_ASSIGNMENT_SET assignment;
   RCM_ASSIGNMENT_REQUEST_STATUS    result;
   XRCM_CONFLICT_PARAMS_HANDLE      param_bag;

   XSETUP_SetDeletionMode(delMode);

   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 1000, 20, 200);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 0, CRCM_DURATION_1_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[0], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[0], XTRUE, XFALSE);

   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 750, 20, 200);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 101, CRCM_DURATION_1_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[1], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[1], XTRUE, XFALSE);

   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 500, 20, 200);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 201, CRCM_DURATION_1_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[2], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[2], XTRUE, XFALSE);

   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 250, 20, 200);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 301, CRCM_DURATION_1_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[3]);

   RCM_TEST_SetRemainingProgramSize(4, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 300);

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_DISK_BOOKING);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetProgramId(param_bag, 4);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, &conflict_handle, &is_exist);

   stat = XRCM_ReleaseConflictParams(param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   if(toCheckConflict)
   {
      CU_ASSERT(is_exist == XTRUE);
      CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
   }
   else
   {
      CU_ASSERT(is_exist == XFALSE);
      CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);
   }

   if(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_CONFLICT_TYPE   conflict_type;
      XBOOL                resolved;

      XRCM_GetConflictType(conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_DISK_BOOKING);

      stat = RCM_TEST_ResolveDBC(conflict_handle);

      XRCM_IsResolved(conflict_handle, &resolved);

      XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

      CU_ASSERT(stat == XSTATUS_OK);
   }
}

PUBFUNC XSTATUS RCM_TEST_ResolveDBC(XRCM_CONFLICT_HANDLE conflict_handle)
{
   //XDEBUG_DEFINE_FUNC(RCM_TEST_ResolveDBC)

	   XSTATUS stat = X_OK;

   XRCM_SESSION_HANDLE                             sessionHandle;
   XRCM_QUERY_HANDLE                               queryHandle;

   XRCM_JOB_HANDLE                                 pJobHandle[5];
   XRCM_JOB_SET                                    jobs;

   jobs.p_jobs = pJobHandle;
   jobs.max_jobs = 5;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(jobs.actual_num_jobs > 0)
   {
      stat = RCMSIM_CancelJob(jobs.p_jobs[0], F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG);
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;

}
