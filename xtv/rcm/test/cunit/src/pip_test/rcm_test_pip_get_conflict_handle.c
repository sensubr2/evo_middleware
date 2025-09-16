/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
/* project include files */
#include "CUnit.h"
#include "xdebug_ng.h"
#include "xporting.h"
#include "rcm.h"
#include "xtvser_used_by_rcm.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "manual_sized_xquota_test_support.h"
#include "rcm_test_common.h"
#include "x37_rcm.h"
#include "tdate_mtu_test_support.h"
#include "xclient_cdu_test_support.h"
#include "xtv_stubs.h"
#include "rcm_test_description.h"
#include "rcm_test_basic_steps.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XCLIENT_ID 			g_crcm_epg_client_id; /*defined in basic_tests.c */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void         CRCM_PIP_GetConflictHandle_L1_L2(void);
PUBFUNC void         CRCM_PIP_GetConflictHandle_L1R1_R2(void);
PUBFUNC void         CRCM_PIP_GetConflictHandle_L1_R1(void);
PUBFUNC void         CRCM_PIP_GetConflictHandle_R1_R2(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*$off*/
static CU_TestInfo         PIP_GetConflictHandleTestInfoArray[] =
{
   {
      "PIP_GetConflictHandle_L1_L2", CRCM_PIP_GetConflictHandle_L1_L2
   },
   {
      "PIP_GetConflictHandle_L1R1_R2", CRCM_PIP_GetConflictHandle_L1R1_R2
   },
   {
      "PIP_GetConflictHandle_L1_R1", CRCM_PIP_GetConflictHandle_L1_R1
   },
   {
      "PIP_GetConflictHandle_R1_R2", CRCM_PIP_GetConflictHandle_R1_R2
   },

   CU_TEST_INFO_NULL
};

static CU_SuiteInfo        PIP_GetConflictHandleSuiteInfoArray[] =
{
   {
      "PIP GetConflictHandle Suite", RCM_TEST_NULL, RCM_TEST_NULL, PIP_GetConflictHandleTestInfoArray
   },
   CU_SUITE_INFO_NULL
};
/*$on*/
/*
Descritpion:

Following is the matrix of the GetConflictHndl for the PIP

---------------------------------------------------------|
           |  GetConflictHndl(L1) | GetConflictHndl(L2)  |
-----------|----------------------|----------------------|
L1      L2 |  NoConflict          |  NoConflict          |
L1/R1   R2 |  Conflict            |  Conflict            |
L1      R1 |  NoConflict          |  Conflict          |
R1      R2 |  Conflict            |  Conflict            |
---------------------------------------------------------
*/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_PipGetConflictHandle(void)
{
   CU_register_suites(PIP_GetConflictHandleSuiteInfoArray);
}

static void CRCM_INTL_CheckGetConflictHandle(
										#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
											XUSHORT  decoderId,
										#else
											XUSHORT  contextId,
										#endif
                                             XUSHORT  progId,
                                             XBOOL    checkValue)
{
   XSTATUS                       stat;
   XBOOL                         bIsExist;
   XRCM_CONFLICT_PARAMS_HANDLE   param_bag;
   XLOCATOR                      dest_loc;
   XLOCATOR                      src_loc;
   MW_EVENT_REF                  event_ref;
   XRCM_CONFLICT_HANDLE          conflictHandle;

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_IMMEDIATE);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictStrategy(param_bag, E_XRCM_STRATEGY_VAL_CHECK_AHEAD);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveStrategy(param_bag, F_XPVR_LIVE_STRATEGY_MONITOR);
   CU_ASSERT(stat == XSTATUS_OK);

#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
	stat = XMW_LOCATOR_MakeDecoder(decoderId, &dest_loc);
#else
	stat = XMW_LOCATOR_MakeContext(contextId, &dest_loc);
#endif
	CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveDestination(param_bag, &dest_loc);
   CU_ASSERT(stat == XSTATUS_OK);

   if(X_OK == stat)
   {
      memset(&event_ref, 0, sizeof(event_ref));
      event_ref.service_id = (XUSHORT) progId;
      stat = XMW_LOCATOR_MakeEvent(XFALSE, event_ref, &src_loc);
   }

   stat = XRCM_SetLiveSource(param_bag, &src_loc);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, &conflictHandle, &bIsExist);

   CU_ASSERT(bIsExist == checkValue);
   if(bIsExist)
   {
       stat = XRCM_ReleaseConflictHandle(conflictHandle,g_crcm_epg_client_id);
       CU_ASSERT(stat == XSTATUS_OK);
   }
   stat = XRCM_ReleaseConflictParams(param_bag);
   CU_ASSERT(stat == XSTATUS_OK);;
}

/*===========================================================================*/
PUBFUNC void CRCM_PIP_GetConflictHandle_L1_L2(void)
{

   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );


   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment2.num_assignments);

   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID1, CRCM_PROG_ID_3, XFALSE);
   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID2, CRCM_PROG_ID_3, XFALSE);

   CRCM_UTIL_Term();
}

PUBFUNC void CRCM_PIP_GetConflictHandle_L1R1_R2(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS    result3;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 10, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment2.num_assignments);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 10, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment3.num_assignments);

   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID1, CRCM_PROG_ID_3, XTRUE);
   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID2, CRCM_PROG_ID_3, XTRUE);

   CRCM_UTIL_Term();
}

PUBFUNC void CRCM_PIP_GetConflictHandle_L1_R1(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 10, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment2.num_assignments);

   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID1, CRCM_PROG_ID_3, XFALSE);
   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID2, CRCM_PROG_ID_3, XTRUE);

   CRCM_UTIL_Term();
}

PUBFUNC void CRCM_PIP_GetConflictHandle_R1_R2(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 10, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle1, &job_assignment1, &result1);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 10, CRCM_DURATION_2_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment2.num_assignments);

   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID1, 3, XTRUE);
   CRCM_INTL_CheckGetConflictHandle(EPG_DEST_ID2, 3, XTRUE);

   CRCM_UTIL_Term();
}
