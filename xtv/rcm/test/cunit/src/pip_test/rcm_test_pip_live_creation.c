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
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void         CRCM_PIP_LiveCreationMatrix1(void);
PUBFUNC void         CRCM_PIP_LiveCreationMatrix2(void);
PUBFUNC void         CRCM_PIP_LiveCreationMatrix3(void);
PUBFUNC void         CRCM_PIP_LiveCreationMatrix4(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*$off*/
static CU_TestInfo         PIP_LiveCreationTestInfoArray[] =
{
   {
      "PIP_LiveCreationMatrix1", CRCM_PIP_LiveCreationMatrix1
   },
   {
      "PIP_LiveCreationMatrix2", CRCM_PIP_LiveCreationMatrix2
   },
   {
      "PIP_LiveCreationMatrix3", CRCM_PIP_LiveCreationMatrix3
   },
   {
      "PIP_LiveCreationMatrix4", CRCM_PIP_LiveCreationMatrix4
   },

   CU_TEST_INFO_NULL
};

static CU_SuiteInfo        PIP_LiveCreationSuiteInfoArray[] =
{
   {
      "PIP Live Creation Suite", RCM_TEST_NULL, RCM_TEST_NULL, PIP_LiveCreationTestInfoArray
   },
   CU_SUITE_INFO_NULL
};
/*$on*/

/*
Descritpion:

Following is the matrix of the live creation for the PIP

D1   D2   D1
D2   D1   D2
D2   D1   D1
D1   D2   D2

*/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void CRCM_TEST_SUITE_PipLiveCreation(void)
{
   CU_register_suites(PIP_LiveCreationSuiteInfoArray);
}

/*===========================================================================*/
PUBFUNC void CRCM_PIP_LiveCreationMatrix1(void)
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

   RCM_JOB_INFO                     p_info[3];

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment2.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_3, XTRUE, &job_handle3, &job_assignment3, &result3);
   CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment3.num_assignments);

   RCM_GetJobInfo(job_handle1, &p_info[0]);
   RCM_GetJobInfo(job_handle2, &p_info[1]);
   RCM_GetJobInfo(job_handle3, &p_info[2]);

	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_RELEASING == p_info[0].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[1].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[2].assignment.resource_assignments[0].use_assignments[0].state);

   CRCM_UTIL_Term();
}

PUBFUNC void CRCM_PIP_LiveCreationMatrix2(void)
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

   RCM_JOB_INFO                     p_info[3];

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment2.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_3, XTRUE, &job_handle3, &job_assignment3, &result3);
   CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment3.num_assignments);

   RCM_GetJobInfo(job_handle1, &p_info[0]);
   RCM_GetJobInfo(job_handle2, &p_info[1]);
   RCM_GetJobInfo(job_handle3, &p_info[2]);

	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_RELEASING == p_info[0].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[1].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[2].assignment.resource_assignments[0].use_assignments[0].state);

   CRCM_UTIL_Term();

}

PUBFUNC void CRCM_PIP_LiveCreationMatrix3(void)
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

   RCM_JOB_INFO                     p_info[3];

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment2.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_3, XTRUE, &job_handle3, &job_assignment3, &result3);
   CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment3.num_assignments);

   RCM_GetJobInfo(job_handle1, &p_info[0]);
   RCM_GetJobInfo(job_handle2, &p_info[1]);
   RCM_GetJobInfo(job_handle3, &p_info[2]);

	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[0].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_RELEASING == p_info[1].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[2].assignment.resource_assignments[0].use_assignments[0].state);

   CRCM_UTIL_Term();
}

PUBFUNC void CRCM_PIP_LiveCreationMatrix4(void)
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

   RCM_JOB_INFO                     p_info[3];

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);
   CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment1.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_2, XTRUE, &job_handle2, &job_assignment2, &result2);
   CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment2.num_assignments);

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID2, CRCM_PROG_ID_1, CRCM_SERVICE_ID_3, XTRUE, &job_handle3, &job_assignment3, &result3);
   CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(1 == job_assignment3.num_assignments);

   RCM_GetJobInfo(job_handle1, &p_info[0]);
   RCM_GetJobInfo(job_handle2, &p_info[1]);
   RCM_GetJobInfo(job_handle3, &p_info[2]);

	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[0].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_RELEASING == p_info[1].assignment.resource_assignments[0].use_assignments[0].state);
	CU_ASSERT(E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_info[2].assignment.resource_assignments[0].use_assignments[0].state);

   CRCM_UTIL_Term();
}
