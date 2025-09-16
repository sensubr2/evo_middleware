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

/*****************************************************************************\
  \Functions prototypes

  
\*****************************************************************************/

PUBFUNC void RCM_TEST_CreateContStrJob(void);
	
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestsArray_cont_str_job_tests[] = {

	{ "i", RCM_TEST_CreateContStrJob},

	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { "[3] Channel change tests",		RCM_TEST_NULL,     RCM_TEST_NULL,   TestsArray_cont_str_job_tests},
  CU_SUITE_INFO_NULL
};


PUBFUNC void RCM_TEST_AddSuite_ContStrJob(void)
{
	CU_register_suites(SuitesArray);
}

PUBFUNC void RCM_TEST_CreateContStrJob()
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO         			info;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();
		
	CRCM_UTIL_CreateAssignContStrJob(1,1,100000,
			&job_handle2,&job_assignment, &result,&info);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(1 == job_assignment.num_assignments);
	CRCM_UTIL_CreateAssignContStrJob(2,2,100000,
			&job_handle2,&job_assignment, &result,&info);
		
	CRCM_UTIL_Term();
}
#endif
