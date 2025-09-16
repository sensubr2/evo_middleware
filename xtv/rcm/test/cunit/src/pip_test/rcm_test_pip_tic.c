/* system include files */
#include <stdio.h>
#include <string.h>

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
#include "rcm_common.h"
#include "rcm_test_basic_steps.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XRCM_CONFLICT_HANDLE   client_conflict_handle;
extern XCLIENT_ID             g_crcm_epg_client_id;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void                  CRCM_PIP_TIC_CurrentViewingConflict1(void);
PRVFUNC void                  CRCM_PIP_TIC_CurrentViewingConflict2(void);

PRVFUNC void                  CRCM_PIP_TIC_M_P_CCP(void);
PRVFUNC void                  CRCM_PIP_TIC_MR1_P_CCP(void);
PRVFUNC void                  CRCM_PIP_TIC_M_PR1_CCP(void);
PRVFUNC void                  CRCM_PIP_TIC_MR1_PR2_CCP(void);
PRVFUNC void                  CRCM_PIP_TIC_M_R1_CCP(void);
PRVFUNC void                  CRCM_PIP_TIC_MR1_R2_CCP(void);

PRVFUNC void                  CRCM_PIP_TIC_M_P_CCM(void);
PRVFUNC void                  CRCM_PIP_TIC_MR1_P_CCM(void);
PRVFUNC void                  CRCM_PIP_TIC_M_PR1_CCM(void);
PRVFUNC void                  CRCM_PIP_TIC_MR1_PR2_CCM(void);
PRVFUNC void                  CRCM_PIP_TIC_M_R1_CCM(void);
PRVFUNC void                  CRCM_PIP_TIC_MR1_R2_CCM(void);

PRVFUNC void                  CRCM_PIP_TIC_ML_PL_R1(void);
PRVFUNC void                  CRCM_PIP_TIC_ML_PLR1_R2(void);
PRVFUNC void                  CRCM_PIP_TIC_MLR1_PLR2_R3(void);
PRVFUNC void                  CRCM_PIP_TIC_MLR1_PL_R2(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*$off*/
static CU_TestInfo         PIP_TIC_TestInfoArray[] =
{
#if 0
	/*Channel Change PIP*/
   {
      "PIP_TIC_M_P_CCP", CRCM_PIP_TIC_M_P_CCP
   },
   {
      "PIP_TIC_MR1_P_CCP", CRCM_PIP_TIC_MR1_P_CCP
   },
   {
      "PIP_TIC_M_PR1_CCP", CRCM_PIP_TIC_M_PR1_CCP
   },
   {
      "PIP_TIC_MR1_PR2_CCP", CRCM_PIP_TIC_MR1_PR2_CCP
   },
   {
      "PIP_TIC_M_R1_CCP", CRCM_PIP_TIC_M_R1_CCP
   },
   {
      "PIP_TIC_MR1_R2_CCP", CRCM_PIP_TIC_MR1_R2_CCP
   },

	/*Channel Change Main*/

   {
      "PIP_TIC_M_P_CCM", CRCM_PIP_TIC_M_P_CCM
   },
   {
      "PIP_TIC_MR1_P_CCM", CRCM_PIP_TIC_MR1_P_CCM
   },
   {
      "PIP_TIC_M_PR1_CCM", CRCM_PIP_TIC_M_PR1_CCM
   },
   {
      "TIC_MR1_PR2_CCM", CRCM_PIP_TIC_MR1_PR2_CCM
   },
   {
      "TIC_M_R1_CCM", CRCM_PIP_TIC_M_R1_CCM
   },
   {
      "PIP_TIC_MR1_R2_CCM", CRCM_PIP_TIC_MR1_R2_CCM
   },
#endif
	/*Third Recording Conflict*/
   {
      "PIP_TIC_ML_PL_R1", CRCM_PIP_TIC_ML_PL_R1
   },
/*   {
      "PIP_TIC_ML_PLR1_R2", CRCM_PIP_TIC_ML_PLR1_R2
   },
   {
      "PIP_TIC_MLR1_PLR2_R3", CRCM_PIP_TIC_MLR1_PLR2_R3
   },

   {
      "PIP_TIC_MLR1_PL_R2", CRCM_PIP_TIC_MLR1_PL_R2
   },*/
   CU_TEST_INFO_NULL
};

static CU_SuiteInfo        PIP_TIC_TestSuiteInfoArray[] =
{
   {
      "PIP TIC Test", RCM_TEST_NULL, RCM_TEST_NULL, PIP_TIC_TestInfoArray
   },
   CU_SUITE_INFO_NULL
};
/*$on*/
/*
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void CRCM_TEST_SUITE_PipTic(void)
{
   CU_register_suites(PIP_TIC_TestSuiteInfoArray);
}

/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------PL------------------------|
                 |--------------PL-----------------|

Affecting: None
Dependant: None
Monitored: None

*/
PRVFUNC void CRCM_PIP_TIC_M_P_CCP(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;

	XRCM_CONFLICT_HANDLE 				conflictHandle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_2, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle == XRCM_CONFLICT_HANDLE_ILLEGAL);
	CU_ASSERT(bIsExist == XFALSE);

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML + R1-------------------|
|------------------------PL------------------------|
                 |--------------PL-----------------|

Affecting: None
Dependant: None
Monitored: None

*/
PRVFUNC void CRCM_PIP_TIC_MR1_P_CCP(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result3;

	XRCM_CONFLICT_HANDLE 				conflictHandle;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_2, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle == XRCM_CONFLICT_HANDLE_ILLEGAL);
	CU_ASSERT(bIsExist == XFALSE);

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------PL + R1-------------------|
                 |--------------PL-----------------|

Affecting: R1
Dependant: None
Monitored: ML,CCP

*/
PRVFUNC void CRCM_PIP_TIC_M_PR1_CCP(void)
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

   XRCM_CONFLICT_HANDLE             conflictHandle;
   XBOOL                            bIsExist;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

   CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_2, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

   CU_ASSERT(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle3);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(conflictHandle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
/*

|------------------------ML + R1-------------------|
|------------------------PL + R2-------------------|
                 |-------------PL------------------|

Affecting: R2
Dependant: R1
Monitored: ML,CCP

*/
PRVFUNC void CRCM_PIP_TIC_MR1_PR2_CCP(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;
   XRCM_JOB_HANDLE                  job_handle4;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment4;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS    result3;
   RCM_ASSIGNMENT_REQUEST_STATUS    result4;

   XRCM_CONFLICT_HANDLE             conflictHandle;
   XBOOL                            bIsExist;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle3, &job_assignment3, &result3);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle4, &job_assignment4, &result4);

   CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_2, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

   CU_ASSERT(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle4);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(conflictHandle, job_handle_array[0], &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------R1------------------------|
                 |-------------PL------------------|

Affecting: R1
Dependant: None
Monitored: ML,CCP

*/
PRVFUNC void CRCM_PIP_TIC_M_R1_CCP(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;

   XRCM_CONFLICT_HANDLE             conflictHandle;
   XBOOL                            bIsExist;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_2, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

   CU_ASSERT(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle2);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(conflictHandle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
/*

|------------------------ML + R1-------------------|
|------------------------R2------------------------|
                 |-------------PL------------------|

Affecting: R2
Dependant: R1
Monitored: ML,CCP

*/
PRVFUNC void CRCM_PIP_TIC_MR1_R2_CCP(void)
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

   XRCM_CONFLICT_HANDLE             conflictHandle;
   XBOOL                            bIsExist;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

   CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_2, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

   CU_ASSERT(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle3);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(conflictHandle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle2);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------PL------------------------|
                 |-------------ML------------------|

Affecting: None
Dependant: None
Monitored: None

*/
PRVFUNC void CRCM_PIP_TIC_M_P_CCM(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;

	XRCM_CONFLICT_HANDLE 				conflictHandle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_1, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle == XRCM_CONFLICT_HANDLE_ILLEGAL);
	CU_ASSERT(bIsExist == XFALSE);

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML + R1-------------------|
|------------------------PL------------------------|
                 |-------------ML------------------|

Affecting: R1
Dependant: None
Monitored: PL,CCP

*/
PRVFUNC void CRCM_PIP_TIC_MR1_P_CCM(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result3;

	XRCM_CONFLICT_HANDLE 				conflictHandle;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_1, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle3);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(conflictHandle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);
	}

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------PL + R1-------------------|
                 |-------------ML------------------|

Affecting: None
Dependant: None
Monitored: None

*/
PRVFUNC void CRCM_PIP_TIC_M_PR1_CCM(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result3;

	XRCM_CONFLICT_HANDLE 				conflictHandle;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_1, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle == XRCM_CONFLICT_HANDLE_ILLEGAL);
	CU_ASSERT(bIsExist == XFALSE);

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML + R1-------------------|
|------------------------PL + R2-------------------|
                 |-------------ML------------------|

Affecting: R2
Dependant: R1
Monitored: PL,CCP

*/
PRVFUNC void CRCM_PIP_TIC_MR1_PR2_CCM(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment4;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result3;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result4;

	XRCM_CONFLICT_HANDLE 				conflictHandle;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle3, &job_assignment3, &result3);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle4, &job_assignment4, &result4);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_1, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle2);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(conflictHandle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle4);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);
	}

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------R1------------------------|
                 |-------------ML------------------|

Affecting: None
Dependant: None
Monitored: None

*/
PRVFUNC void CRCM_PIP_TIC_M_R1_CCM(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;

	XRCM_CONFLICT_HANDLE 				conflictHandle;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_1, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle == XRCM_CONFLICT_HANDLE_ILLEGAL);
	CU_ASSERT(bIsExist == XFALSE);

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML + R1-------------------|
|------------------------R2------------------------|
					  |-------------ML------------------|

Affecting: R1,R2
Dependant: None
Monitored: CCM

*/
PRVFUNC void CRCM_PIP_TIC_MR1_R2_CCM(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS 	result1;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result2;
	RCM_ASSIGNMENT_REQUEST_STATUS 	result3;

	XRCM_CONFLICT_HANDLE 				conflictHandle;
	XBOOL 									bIsExist;

    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

	CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_1, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);

	CU_ASSERT(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);
		CU_ASSERT(job_handle_array[0] == job_handle2);
		CU_ASSERT(job_handle_array[1] == job_handle3);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(conflictHandle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(conflictHandle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);
	}

	CRCM_UTIL_Term();
}


/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------PL------------------------|
                 |-------------R1------------------|

Affecting: R1
Dependant: None
Monitored: ML,PL

*/
PRVFUNC void CRCM_PIP_TIC_ML_PL_R1(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;
   XRCM_JOB_HANDLE					job_handle4;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS	result3;

   client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_3, CRCM_SERVICE_ID_2, XTRUE, &job_handle3, &job_assignment3, &result3);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle4);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_KEEP, XFALSE);

   TIME_MTU_SetClock(1440);

   CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle3);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(client_conflict_handle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 0);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle3);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
/*

|------------------------ML------------------------|
|------------------------PL + R1-------------------|
                 |-------------R2------------------|

Affecting: R2
Dependant: R1
Monitored: ML,PL

*/
PRVFUNC void CRCM_PIP_TIC_ML_PLR1_R2(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;
   XRCM_JOB_HANDLE                  job_handle4;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment4;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS    result3;
   RCM_ASSIGNMENT_REQUEST_STATUS    result4;

   client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle4);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_KEEP, XTRUE);

   TIME_MTU_SetClock(1440);

   CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle4);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(client_conflict_handle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle3);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle4);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
/*

|------------------------ML + R1-------------------|
|------------------------PL + R2-------------------|
                 |-------------R3------------------|

Affecting: R3
Dependant: R1,R2
Monitored: ML,PL

*/
PRVFUNC void CRCM_PIP_TIC_MLR1_PLR2_R3(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;
   XRCM_JOB_HANDLE                  job_handle4;
   XRCM_JOB_HANDLE                  job_handle5;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment4;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS    result3;
   RCM_ASSIGNMENT_REQUEST_STATUS    result4;

   client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle3, &job_assignment3, &result3);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle4, &job_assignment4, &result4);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle5);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_KEEP, XTRUE);

   TIME_MTU_SetClock(1440);

   CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle5);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(client_conflict_handle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);
		CU_ASSERT(job_handle_array[0] == job_handle2);
		CU_ASSERT(job_handle_array[1] == job_handle4);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle5);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
/*

|------------------------M + R1-------------------|
|------------------------P------------------------|
                 |-------------R2-----------------|

Affecting: R2
Dependant: R1
Monitored: ML,PL

*/
PRVFUNC void CRCM_PIP_TIC_MLR1_PL_R2(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;
   XRCM_JOB_HANDLE                  job_handle4;
   XRCM_JOB_HANDLE                  job_handle5;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment4;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS    result3;
   RCM_ASSIGNMENT_REQUEST_STATUS    result4;

   client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_2, CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, XTRUE, &job_handle3, &job_assignment3, &result3);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle5);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_KEEP, XTRUE);

   TIME_MTU_SetClock(1440);

   CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	//CRCM_UTIL_CheckConflictQueries (client_conflict_handle);

   if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;

		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle5);

		num_of_jobs = 5;
		CRCM_UTIL_GetDependantJobs(client_conflict_handle, XRCM_JOB_HANDLE_ILLEGAL,&job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle2);

		num_of_jobs = 5;
		CRCM_UTIL_GetMonitoredJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 2);

		num_of_jobs = 5;
		CRCM_UTIL_GetInitiatingJobs(client_conflict_handle, &job_handle_array[0], &num_of_jobs);
		CU_ASSERT(num_of_jobs == 1);
		CU_ASSERT(job_handle_array[0] == job_handle5);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
PRVFUNC void CRCM_PIP_TIC_CurrentViewingConflict1(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;

   RCM_JOB_INFO                     p_info[3];
   EXTENDED_CONFLICT_INFO           info;

   client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

#if 0
   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment2.num_assignments);
#endif

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment3, &result2);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment3.num_assignments);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_KEEP, XFALSE);

   RCM_GetJobInfo(job_handle1, &p_info[0]);
   RCM_GetJobInfo(job_handle2, &p_info[1]);
   RCM_GetJobInfo(job_handle3, &p_info[2]);

   TIME_MTU_SetClock(1440);

   CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_CONFLICT_TYPE   conflict_type;
      XBOOL                resolved;

      XRCM_GetConflictType(client_conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_IMMEDIATE);

      {
         XSTATUS              stat = X_OK;
         XRCM_SESSION_HANDLE  sessionHandle;
         XRCM_QUERY_HANDLE    initiatingQueryHandle;
         XBOOL                is_resolved;

         XRCM_JOB_HANDLE      pAffectingHandles[5];
         XRCM_JOB_HANDLE      pDependantHandles[5];
         XRCM_JOB_HANDLE      pMonitoringMonitoredHandles[5];
         XRCM_JOB_HANDLE      pInitiatingHandles[5];
         XRCM_JOB_HANDLE      pSharedWithMonitoredHandles[5];

         XRCM_JOB_SET         affecting_jobs;
         XRCM_JOB_SET         dependant_jobs;
         XRCM_JOB_SET         monitoring_jobs;
         XRCM_JOB_SET         initiating_jobs;
         XRCM_JOB_SET         shared_with_monitored_jobs;

         affecting_jobs.p_jobs = pAffectingHandles;
         affecting_jobs.max_jobs = 5;

         stat = XRCM_BeginConflictSession(client_conflict_handle, g_crcm_epg_client_id, &sessionHandle);
         CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &affecting_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(affecting_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         dependant_jobs.p_jobs = pDependantHandles;
         dependant_jobs.max_jobs = 5;

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &dependant_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(dependant_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         monitoring_jobs.p_jobs = pMonitoringMonitoredHandles;
         monitoring_jobs.max_jobs = 5;

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_MONITORED, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &monitoring_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(monitoring_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         initiating_jobs.p_jobs = pInitiatingHandles;
         initiating_jobs.max_jobs = 5;

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(initiating_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         shared_with_monitored_jobs.p_jobs = pSharedWithMonitoredHandles;
         shared_with_monitored_jobs.max_jobs = 5;

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &shared_with_monitored_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(shared_with_monitored_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         XRCM_AddJobToResolution(client_conflict_handle, sessionHandle, monitoring_jobs.p_jobs[0], 0);
         XRCM_CommitResolution(client_conflict_handle, sessionHandle, XTRUE, &is_resolved);

         info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_SELF_CHECKING;
         CM_Notify(&info);

         stat = XRCM_EndConflictSession(client_conflict_handle, g_crcm_epg_client_id, sessionHandle);
         CU_ASSERT(stat == XSTATUS_OK);
      }
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
PRVFUNC void CRCM_PIP_TIC_CurrentViewingConflict2(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;
   XRCM_JOB_HANDLE                  job_handle4;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS    result3;
   XSTATUS                          stat;
   XBOOL                            bIsExist;
   XRCM_CONFLICT_PARAMS_HANDLE      param_bag;
   XLOCATOR                         dest_loc;
   XLOCATOR                         src_loc;
   MW_EVENT_REF                     event_ref;
   XRCM_CONFLICT_HANDLE             conflictHandle;

   client_conflict_handle = 0;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

#if 0
   TIME_MTU_SetClock(540);

   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment2.num_assignments);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment3.num_assignments);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle4);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_3, E_XCATALOG_PROP_KEEP, XFALSE);

   TIME_MTU_SetClock(1440);

   CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_CONFLICT_TYPE   conflict_type;
      XBOOL                resolved;

      XRCM_GetConflictType(client_conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_IMMEDIATE);

      {
         XSTATUS              stat = X_OK;
         XRCM_SESSION_HANDLE  sessionHandle;
         XRCM_QUERY_HANDLE    initiatingQueryHandle;
         XRCM_JOB_HANDLE      pJobHandle[5];
         XRCM_JOB_SET         initiating_jobs;

         initiating_jobs.p_jobs = pJobHandle;
         initiating_jobs.max_jobs = 5;

         stat = XRCM_BeginConflictSession(client_conflict_handle, g_crcm_epg_client_id, &sessionHandle);
         CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(initiating_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(initiating_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(initiating_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         stat = XRCM_EndConflictSession(client_conflict_handle, g_crcm_epg_client_id, sessionHandle);
         CU_ASSERT(stat == XSTATUS_OK);
      }
   }
#endif
   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment2.num_assignments);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 600, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);
   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(2 == job_assignment3.num_assignments);

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_IMMEDIATE);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictStrategy(param_bag, E_XRCM_STRATEGY_VAL_CHECK_AHEAD);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveStrategy(param_bag, F_XPVR_LIVE_STRATEGY_MONITOR);
   CU_ASSERT(stat == XSTATUS_OK);

   #ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
   stat = XMW_LOCATOR_MakeDecoder(EPG_DEST_ID2, &dest_loc);
   #else
   stat = XMW_LOCATOR_MakeContext(EPG_DEST_ID2, &dest_loc);
   #endif
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveDestination(param_bag, &dest_loc);
   CU_ASSERT(stat == XSTATUS_OK);

   if(X_OK == stat)
   {
      memset(&event_ref, 0, sizeof(event_ref));
      event_ref.service_id = (XUSHORT) 3;
      stat = XMW_LOCATOR_MakeEvent(XFALSE, event_ref, &src_loc);
   }

   stat = XRCM_SetLiveSource(param_bag, &src_loc);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, &client_conflict_handle, &bIsExist);

   stat = XRCM_ReleaseConflictParams(param_bag);

   CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_CONFLICT_TYPE   conflict_type;
      XBOOL                resolved;

      XRCM_GetConflictType(client_conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_IMMEDIATE);

      {
         XSTATUS              stat = X_OK;
         XRCM_SESSION_HANDLE  sessionHandle;
         XRCM_QUERY_HANDLE    initiatingQueryHandle;
         XRCM_JOB_HANDLE      pJobHandle[5];
         XRCM_JOB_SET         initiating_jobs;

         initiating_jobs.p_jobs = pJobHandle;
         initiating_jobs.max_jobs = 5;

         stat = XRCM_BeginConflictSession(client_conflict_handle, g_crcm_epg_client_id, &sessionHandle);
         CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(initiating_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(initiating_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         stat = XRCM_OpenQuery(client_conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, XTRUE, &initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

         stat = XRCM_QueryGetNextJobs(client_conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
         CU_ASSERT(stat == XSTATUS_OK);

         if(initiating_jobs.actual_num_jobs > 0)
         {
            CU_ASSERT(stat == XSTATUS_OK);
         }

         stat = XRCM_CloseQuery(client_conflict_handle, sessionHandle, initiatingQueryHandle);
         CU_ASSERT(stat == XSTATUS_OK);

         stat = XRCM_EndConflictSession(client_conflict_handle, g_crcm_epg_client_id, sessionHandle);
         CU_ASSERT(stat == XSTATUS_OK);
      }
   }

   CRCM_UTIL_Term();
}
