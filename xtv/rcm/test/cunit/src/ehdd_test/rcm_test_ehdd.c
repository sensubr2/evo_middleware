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
XUCHAR	XDEBUG_TEST_DSC_idx;
XDEBUG_DEFINE_VAR(TEST_DSC)
XDEBUG_DEFINE_FILE(__FILE__, TEST_DSC)
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern RCM_CLIENT_HANDLE      g_crcm_psc_handle;
extern XCLIENT_ID             g_crcm_epg_client_id; /*defined in basic_tests.c */
extern XRCM_CONFLICT_HANDLE   client_conflict_handle;
static XQUOTA_PART_HANDLE     gQuotaParthandleExt = 5;  

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void RCM_TEST_CreateJobsForInternalAndExternalDisk();
static void RCM_TEST_UpdateResource(void);
static void RCM_TEST_DiskSaveConflict(void);


/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo            DSC_TestArray[] =
{
   { RCM_DIC_TEST_2, RCM_TEST_UpdateResource },		
//   { RCM_DIC_TEST_3, RCM_TEST_CreateJobsForInternalAndExternalDisk },      
  // { RCM_DIC_TEST_4, RCM_TEST_DiskSaveConflict },		

   CU_TEST_INFO_NULL
};

static CU_SuiteInfo           DSC_TestSuite[] = { { "[6] Disk Immediate Conflict Test Case Suite", RCM_TEST_NULL, RCM_TEST_NULL, DSC_TestArray }, CU_SUITE_INFO_NULL };

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_disk_save_conflict(void)
{
   CU_register_suites(DSC_TestSuite);
}


static void RCM_TEST_CreateJobsForInternalAndExternalDisk()
{
   XRCM_JOB_HANDLE                  job_handle[10];
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
   RCM_ASSIGNMENT_REQUEST_STATUS    result;
   RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
   RCM_JOB_INFO	                    job_info;
     

   /*Set the quota sizes to
	Max    - 1000KB
	Free   - 1000KB
	Thres  - 20KB
	*/


   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[0], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_CONTENT_MOVE_STATE, E_XCATALOG_CONTENT_MOVE_STATE_UNDEF);
   RCMSIM_StopRecording(job_handle[0], XTRUE, XFALSE);
   memset(&job_assignment,0,sizeof(RCM_RESOURCE_USES_ASSIGNMENT_SET));
   RCM_GetJobInfo (job_handle[0], &job_info);
   memset(&job_info,0,sizeof(RCM_JOB_INFO));

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[1], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_CONTENT_MOVE_STATE, E_XCATALOG_CONTENT_MOVE_STATE_UNDEF);
   RCMSIM_StopRecording(job_handle[1], XTRUE, XFALSE);
   memset(&job_assignment,0,sizeof(RCM_RESOURCE_USES_ASSIGNMENT_SET));
   RCM_GetJobInfo (job_handle[1], &job_info);
   memset(&job_info,0,sizeof(RCM_JOB_INFO));

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[2], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_CONTENT_MOVE_STATE, E_XCATALOG_CONTENT_MOVE_STATE_UNDEF);
   RCMSIM_StopRecording(job_handle[2], XTRUE, XFALSE);
   memset(&job_assignment,0,sizeof(RCM_RESOURCE_USES_ASSIGNMENT_SET));
   RCM_GetJobInfo (job_handle[2], &job_info);
   memset(&job_info,0,sizeof(RCM_JOB_INFO));

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[3], XTRUE, XFALSE);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_CONTENT_MOVE_STATE, E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE);
   RCM_GetJobInfo (job_handle[3], &job_info);
   memset(&job_info,0,sizeof(RCM_JOB_INFO));

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[4], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_5, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   RCMSIM_StopRecording(job_handle[4], XTRUE, XFALSE);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_5, E_XCATALOG_PROP_CONTENT_MOVE_STATE, E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE);
   RCM_GetJobInfo (job_handle[4], &job_info);
   memset(&job_info,0,sizeof(RCM_JOB_INFO));

   RCM_TEST_DiskSaveConflict();


   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_6, CRCM_PROG_HNDL_6, CRCM_SERVICE_ID_6, 301, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3], &job_assignment, &result);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_6, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);

   
}


static void RCM_TEST_UpdateResource(void)
{
    RCM_RESOURCE_UPDATE_INFO         resUpdateInfo;
    XSTATUS                          status;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 1000, 20, 200);

   resUpdateInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_ENABLED;

   resUpdateInfo.resource_identifier.host_id = RCM_SINGLE_HOST;
   resUpdateInfo.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
   resUpdateInfo.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

   resUpdateInfo.specific_info.disk_info.event_info.total_kb_left = 1000;
   resUpdateInfo.specific_info.disk_info.quota_part_handle = gQuotaParthandleExt;

   status = RCM_UpdateResource(&resUpdateInfo);
   CU_ASSERT(status == X_OK);

   RCM_TEST_CreateJobsForInternalAndExternalDisk();
   
   CRCM_UTIL_Term();
}


static void RCM_TEST_DiskSaveConflict(void)
{
    XSTATUS                       stat = X_OK;
    XRCM_CONFLICT_PARAMS_HANDLE   param_bag;
    XRCM_CONFLICT_HANDLE          conflict_hadnle;
    XBOOL                         bIs_exist;
    

    RCM_TEST_BASIC_Set_Quota_Sizes(gQuotaParthandleExt, 1000,1000, 20, 200);
   
    stat = XRCM_CreateConflictParams(&param_bag);
    CU_ASSERT(stat == XSTATUS_OK);
    
    stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_DISK_SAVE);
    CU_ASSERT(stat == XSTATUS_OK);
    
    stat = XRCM_SetProgramId(param_bag, 3);
    CU_ASSERT(stat == XSTATUS_OK);

    stat = XRCM_SetPartHandle( param_bag, gQuotaParthandleExt);
    CU_ASSERT(stat == XSTATUS_OK);

    stat = XRCM_SetTargetQuota(param_bag,XQUOTA_ID_USER);
    CU_ASSERT(stat == XSTATUS_OK);
    
    stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, &conflict_hadnle, &bIs_exist);
    CU_ASSERT(stat == XSTATUS_OK);
    
    stat = XRCM_ReleaseConflictParams(param_bag);
    CU_ASSERT(stat == XSTATUS_OK);
    
    return stat;
    
}


