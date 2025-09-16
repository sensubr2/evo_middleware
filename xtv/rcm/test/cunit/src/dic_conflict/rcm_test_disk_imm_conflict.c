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
XUCHAR	XDEBUG_TEST_DIC_idx;
XDEBUG_DEFINE_VAR(TEST_DIC)
XDEBUG_DEFINE_FILE(__FILE__, TEST_DIC)
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern RCM_CLIENT_HANDLE      g_crcm_psc_handle;
extern XCLIENT_ID             g_crcm_epg_client_id; /*defined in basic_tests.c */
extern XRCM_CONFLICT_HANDLE   client_conflict_handle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void                  RCM_TEST_RESOLVE_DiskImmConflictAuto(void);
static XSTATUS                RCM_TEST_ResolveDIC(XRCM_CONFLICT_HANDLE conflict_handle);
static void                          RCM_TEST_RESOLVE_DiskImmConflictManual(void);
static void                          RCM_TEST_RESOLVE_DiskImmConflictWithRBAndLive(void);

static void RCM_TEST_RESOLVE_DiskImmConflict_4SR(void);

void RCM_TEST_RESOLVE_DiskImmConflictForMaxRecords(XDEL_MODE delMode,XUSHORT maxNoOfRecords,XBOOL needToKeep,XBOOL toCheckConflict);
void RCM_TEST_DIC_Check4MaxRecDelNBook(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo            DIC_TestArray[] =
{
   { RCM_DIC_TEST_1, RCM_TEST_DIC_Check4MaxRecDelNBook },
//   { RCM_DIC_TEST_2, RCM_TEST_RESOLVE_DiskImmConflictAuto },		
   { "[6.2] DiskImm Conflict Manual", RCM_TEST_RESOLVE_DiskImmConflictManual },
   { "[6.3] DiskImm Conflict with RB and Live", RCM_TEST_RESOLVE_DiskImmConflictWithRBAndLive },
#if	( MAX_TUNERS == 4 )
   { "[6.4] DiskImm Conflict Resolve 4SR", RCM_TEST_RESOLVE_DiskImmConflict_4SR },
#endif

   CU_TEST_INFO_NULL
};

static CU_SuiteInfo           DIC_TestSuite[] = { { "[6] Disk Immediate Conflict Test Case Suite", RCM_TEST_NULL, RCM_TEST_NULL, DIC_TestArray }, CU_SUITE_INFO_NULL };

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_disk_imm_conflict(void)
{
   CU_register_suites(DIC_TestSuite);
}

void RCM_TEST_DIC_Check4MaxRecDelNBook(void)
{
	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   RCM_TEST_RESOLVE_DiskImmConflictForMaxRecords ( E_XDEL_MODE_AUTO,10,XFALSE,XTRUE);

   CRCM_UTIL_Term();
}


static void RCM_TEST_CreateJobs(XDEL_MODE   delMode,
                                XBOOL       isKeeped,
                                XBOOL       toCheckConflict)
{
   XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
   RCM_ASSIGNMENT_REQUEST_STATUS    result;
   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

   XSETUP_SetDeletionMode(delMode);

   /*Set the quota sizes to
	Max    - 1000KB
	Free   - 1000KB
	Thres  - 20KB
	*/
   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 1000, 20, 200);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[0], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[0], XTRUE, XFALSE);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[1], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[1], XTRUE, XFALSE);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[2], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[2], XTRUE, XFALSE);
   MY_XCATALOG_SetPropNumber_UpdateJob(3, E_XCATALOG_PROP_CONTENT_MOVE_STATE, E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE);


	TIME_MTU_SetClock (301);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 301, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[3], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);

   /*Set the quota sizes to
	Max    - 1000KB
	Free   - 10KB
	Thres  - 20KB
	*/
   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 10, 20, 10);

   resUpdateInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD;

   resUpdateInfo.resource_identifier.host_id = RCM_SINGLE_HOST;
   resUpdateInfo.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
   resUpdateInfo.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

   resUpdateInfo.specific_info.disk_info.event_info.total_kb_left = 20;
   resUpdateInfo.specific_info.disk_info.quota_part_handle = 1;

   status = RCM_UpdateResource(&resUpdateInfo);
   CU_ASSERT(status == X_OK);

}


static void RCM_TEST_CreateJobs_4SR(XDEL_MODE   delMode,
                                XBOOL       isKeeped,
                                XBOOL       toCheckConflict)
{
   XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
   RCM_ASSIGNMENT_REQUEST_STATUS    result;
   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;

   XSETUP_SetDeletionMode(delMode);

   /*Set the quota sizes to
	Max    - 1000KB
	Free   - 1000KB
	Thres  - 20KB
	*/
   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 1000, 20, 200);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[0], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[0], XTRUE, XFALSE);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[1], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[1], XTRUE, XFALSE);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[2], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[2], XTRUE, XFALSE);


	TIME_MTU_SetClock (301);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 301, CRCM_DURATION_10_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[3], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 301, CRCM_DURATION_10_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[4], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_5, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_6, CRCM_PROG_HNDL_6, CRCM_SERVICE_ID_6, 301, CRCM_DURATION_10_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[5], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_6, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   
   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_7, CRCM_PROG_HNDL_7, CRCM_SERVICE_ID_7, 301, CRCM_DURATION_10_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, isKeeped, &job_handle[6], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_7, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   
   /*Set the quota sizes to
	Max    - 1000KB
	Free   - 10KB
	Thres  - 20KB
	*/
   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 10, 20, 10);

   resUpdateInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD;

   resUpdateInfo.resource_identifier.host_id = RCM_SINGLE_HOST;
   resUpdateInfo.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
   resUpdateInfo.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

   resUpdateInfo.specific_info.disk_info.event_info.total_kb_left = 20;
   resUpdateInfo.specific_info.disk_info.quota_part_handle = 1;

   status = RCM_UpdateResource(&resUpdateInfo);
   CU_ASSERT(status == X_OK);

}


static XSTATUS RCM_TEST_ResolveDIC(XRCM_CONFLICT_HANDLE conflict_handle)
{
//   XDEBUG_DEFINE_FUNC(RCM_TEST_ResolveDIC)

   XSTATUS stat = X_OK;
   XRCM_SESSION_HANDLE                             sessionHandle;
   XRCM_QUERY_HANDLE                               initiatingQueryHandle;
   XRCM_QUERY_HANDLE                               disk_space_QueryHandle;
   XRCM_JOB_HANDLE                                 pJobHandle[5];
   XRCM_JOB_SET                                    initiating_jobs;
   XRCM_JOB_SET                                    disk_space_jobs;
   XBOOL                                           is_resolved;
   XSHORT                                          loop;

   initiating_jobs.p_jobs = pJobHandle;
   initiating_jobs.max_jobs = 5;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(initiating_jobs.actual_num_jobs > 0)
   {
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   disk_space_jobs.p_jobs = pJobHandle;
   disk_space_jobs.max_jobs = 5;

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET, XTRUE, &disk_space_QueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && disk_space_QueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, disk_space_QueryHandle, &disk_space_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   for(loop = 0; loop < disk_space_jobs.actual_num_jobs; loop++)
   {
      stat = XRCM_AddJobToResolution(conflict_handle, sessionHandle, disk_space_jobs.p_jobs[loop], 0);
      CU_ASSERT(stat == XSTATUS_OK);
   }

   if(disk_space_jobs.actual_num_jobs > 0)
   {
	   XBOOL	is_cancelled;
      stat = XRCM_CommitResolution(conflict_handle, sessionHandle, XTRUE, &is_resolved);
      CU_ASSERT(stat == XSTATUS_OK);

	  stat = XRCM_ResolutionIsJobCancelled(conflict_handle, sessionHandle,disk_space_jobs.p_jobs[0], &is_cancelled);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, disk_space_QueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_ResetResolution(conflict_handle, sessionHandle);

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;

}

static void RCM_TEST_RESOLVE_DiskImmConflictAuto(void)
{
   XRCM_CONFLICT_HANDLE conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
   XSTATUS              stat = X_OK;

	client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   RCM_TEST_CreateJobs(E_XDEL_MODE_WARN, XFALSE, XTRUE);

   /*After calling the above RCM_UpdateResource api, the conflict is found and it is notifed
	 to EPG. Since this is testing the NotifyEPG function is stub and simply we store the
	 conflict handle to the global variable client_conflict_handle. The next statement is to get
	 the conflict handle which is sent by the NotifyEPG function.*/
   conflict_handle = client_conflict_handle;

   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_CONFLICT_TYPE   conflict_type;
      XBOOL                resolved;

      XRCM_GetConflictType(conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_DISK_IMMEDIATE);

      stat = RCM_TEST_ResolveDIC(conflict_handle);

      XRCM_IsResolved(conflict_handle, &resolved);

      XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

      CU_ASSERT(stat == XSTATUS_OK);
   }

   CRCM_UTIL_Term();
}

static void RCM_TEST_RESOLVE_DiskImmConflict_4SR(void)
{
   XRCM_CONFLICT_HANDLE conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
   XSTATUS              stat = X_OK;

	client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 4 );

   CRCM_UTIL_Init();

   RCM_TEST_CreateJobs_4SR(E_XDEL_MODE_WARN, XFALSE, XTRUE);

   /*After calling the above RCM_UpdateResource api, the conflict is found and it is notifed
	 to EPG. Since this is testing the NotifyEPG function is stub and simply we store the
	 conflict handle to the global variable client_conflict_handle. The next statement is to get
	 the conflict handle which is sent by the NotifyEPG function.*/
   conflict_handle = client_conflict_handle;

   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_CONFLICT_TYPE   conflict_type;
      XBOOL                resolved;

      XRCM_GetConflictType(conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_DISK_IMMEDIATE);

      stat = RCM_TEST_ResolveDIC(conflict_handle);

      XRCM_IsResolved(conflict_handle, &resolved);

      XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

      CU_ASSERT(stat == XSTATUS_OK);
   }

   CRCM_UTIL_Term();
}


static void RCM_TEST_RESOLVE_DiskImmConflictManual(void)
{
   XRCM_CONFLICT_HANDLE conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   RCM_TEST_CreateJobs(E_XDEL_MODE_MANUAL, XFALSE, XTRUE);

   conflict_handle = client_conflict_handle;

   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   CRCM_UTIL_Term();
}

static void RCM_TEST_RESOLVE_DiskImmConflictWithRBAndLive(void)
{
   XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[10];
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
   RCM_ASSIGNMENT_REQUEST_STATUS    result;
   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XSTATUS                          status;
   RCM_JOB_FAIL_REASON_INFO         failure_info;
   RCM_JOB_INFO                     job_info;
   XRCM_CONFLICT_HANDLE conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	client_conflict_handle = 0;

    
   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   XSETUP_SetDeletionMode(E_XDEL_MODE_AUTO);

   /*Set the quota sizes to
	Max    - 1000KB
	Free   - 1000KB
	Thres  - 20KB
	*/
   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 1000, 20, 200);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[0], XTRUE, XFALSE);

   RCM_CreateRbJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle[1]);
   RCM_GetJobInfo(job_handle[0], &job_info);
   RCM_AssignJobResources(job_handle[1], &job_assignment, &result, &failure_info);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);

   /*Set the quota sizes to
	Max    - 1000KB
	Free   - 10KB
	Thres  - 20KB
	*/
   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 10, 20, 10);

   resUpdateInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD;

   resUpdateInfo.resource_identifier.host_id = RCM_SINGLE_HOST;
   resUpdateInfo.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
   resUpdateInfo.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

   resUpdateInfo.specific_info.disk_info.event_info.total_kb_left = 20;
   resUpdateInfo.specific_info.disk_info.quota_part_handle = 1;

   status = RCM_UpdateResource(&resUpdateInfo);
   CU_ASSERT(status == X_OK);

   conflict_handle = client_conflict_handle;

   CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);

   CRCM_UTIL_Term();
}


void RCM_TEST_RESOLVE_DiskImmConflictForMaxRecords(XDEL_MODE delMode,XUSHORT maxNoOfRecords,XBOOL needToKeep,XBOOL toCheckConflict)
{
   XSTATUS                          stat = X_OK;
   XRCM_JOB_HANDLE                  job_handle[100] = { 0 };
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   XRCM_CONFLICT_HANDLE             conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
   RCM_ASSIGNMENT_REQUEST_STATUS    result;
	XUSHORT		jobCount;

	if ( maxNoOfRecords < 2 )
	{
		return;
	}
	client_conflict_handle = 0;

   XSETUP_SetDeletionMode(delMode);

   RCM_TEST_BASIC_Set_Quota_Sizes(0, 6000, 6000, 20, 200);

	for ( jobCount = 0; jobCount < maxNoOfRecords; ++jobCount )
	{
	   CRCM_UTIL_CreateAssignRecordingJob(1+jobCount, 1+jobCount, 1+jobCount,((jobCount*100)+1), 100, E_RECORD_STATE_PRE_TUNE, XFALSE, needToKeep, &job_handle[jobCount], &job_assignment, &result);
	   MY_XCATALOG_SetPropNumber_UpdateJob(1+jobCount, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
	   RCMSIM_StopRecording(job_handle[jobCount], XTRUE, XFALSE);
	}	

	TIME_MTU_SetClock ((jobCount*100)+1);
	CRCM_UTIL_CreateAssignRecordingJob(1+jobCount, 1+jobCount, 1+jobCount,((jobCount*100)+1), 5900, E_RECORD_STATE_PRE_TUNE, XFALSE, needToKeep, &job_handle[jobCount], &job_assignment, &result);
	MY_XCATALOG_SetPropNumber_UpdateJob(1+jobCount, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
	RCM_TEST_BASIC_Set_Quota_Sizes(0, 6000, 6000 -(jobCount*100),20,200 );

	resUpdateInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD;
	resUpdateInfo.resource_identifier.host_id = RCM_SINGLE_HOST;
	resUpdateInfo.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resUpdateInfo.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

	resUpdateInfo.specific_info.disk_info.event_info.total_kb_left = 20;
	resUpdateInfo.specific_info.disk_info.quota_part_handle = 1;

	stat = RCM_UpdateResource(&resUpdateInfo);
	CU_ASSERT(stat == X_OK);

	/*After calling the above RCM_UpdateResource api, the conflict is found and it is notifed
	 to EPG. Since this is testing the NotifyEPG function is stub and simply we store the
	 conflict handle to the global variable client_conflict_handle. The next statement is to get
	 the conflict handle which is sent by the NotifyEPG function.*/
	if ( delMode == E_XDEL_MODE_WARN )
	{
		conflict_handle = client_conflict_handle;

		CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

		if(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_CONFLICT_TYPE	conflict_type;
			XBOOL 					resolved;

			XRCM_GetConflictType(conflict_handle, &conflict_type);

			CU_ASSERT(conflict_type == E_XRCM_TYPE_DISK_IMMEDIATE);

			stat = RCM_TEST_ResolveDIC(conflict_handle);

			XRCM_IsResolved(conflict_handle, &resolved);

			XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

			CU_ASSERT(stat == XSTATUS_OK);
		}
	}	
}




