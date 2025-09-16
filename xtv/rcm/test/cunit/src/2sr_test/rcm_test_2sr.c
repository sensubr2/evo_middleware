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




/* project include files */
#include "CUnit.h"
#include "xdebug_ng.h" 
#include "xporting.h"
#include "rcm.h"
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
extern XCLIENT_ID			g_crcm_epg_client_id; /*defined in basic_tests.c */
extern RCM_CLIENT_HANDLE	g_crcm_psc_handle;/*defined in basic_tests.c */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void RCM_TEST_2SR_no_live_no_conflict(void);
PUBFUNC void RCM_TEST_2SR_plus_live_no_conflict(void);
PUBFUNC void RCM_TEST_2SR_plus_live_rb_no_conflict(void);
PUBFUNC void RCM_TEST_2SR_disk_conflict(void);
PUBFUNC void RCM_TEST_2R_OnSameService(void);



/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestsArray_2sr_tests[] = {
	{ RCM_2SR_TEST_0,	 RCM_TEST_2SR_no_live_no_conflict},
	{ RCM_2SR_TEST_1,	 RCM_TEST_2SR_plus_live_no_conflict},
	{ RCM_2SR_TEST_2,	 RCM_TEST_2SR_plus_live_rb_no_conflict},
	{ RCM_2SR_TEST_3,	 RCM_TEST_2SR_disk_conflict},
	{ "[1.6] 2r on same service", RCM_TEST_2R_OnSameService},

	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { "[1] 2SR tests",		RCM_TEST_NULL,     RCM_TEST_NULL,   TestsArray_2sr_tests},
  CU_SUITE_INFO_NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_2sr(void)
{
	 CU_register_suites(SuitesArray); 
}

/*===========================================================================*/
PUBFUNC void RCM_TEST_2SR_no_live_no_conflict(void)
{
	XRCM_JOB_HANDLE						job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	RCM_TEST_BASIC_Set_Quota_Sizes(0, 100, 100, 10, 200 /* free size in Sec */);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,0,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,0,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);	

	CRCM_UTIL_Term();

}

/*===========================================================================*/
PUBFUNC void RCM_TEST_2SR_plus_live_no_conflict(void)
{
	XRCM_JOB_HANDLE						job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	RCM_TEST_BASIC_Set_Quota_Sizes(0, 100, 100, 10, 200 /* free size in Sec */);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,0,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,0,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);	

	/* if channel == prog id of previous recording the tuner will be shared */
	CRCM_UTIL_CreateLiveJob(EPG_DEST_ID1, 2,2 /* channel */,XTRUE /* is monitored*/,&job_handle);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);

	CRCM_UTIL_Term();
}


/*===========================================================================*/
PUBFUNC void RCM_TEST_2SR_plus_live_rb_no_conflict(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XSTATUS                         status = X_OK;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	RCM_TEST_BASIC_Set_Quota_Sizes(0, 100, 100, 10, 200 /* free size in Sec */);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,0,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle1,&job_assignment, &result);
	CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,0,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle2,&job_assignment, &result);
	CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);	

	/* if channel == prog id of previous recording the tuner will be shared */
	CRCM_UTIL_CreateLiveJob(EPG_DEST_ID1, 2,2 /* channel */,XTRUE /* is monitored*/,&job_handle3);
	CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);

#if 0
	status=RCM_TEST_BASIC_GET_JOB_INFO(job_handle2,&jobInfo1);
	CU_ASSERT(X_OK == status);	
	status=RCM_TEST_BASIC_GET_JOB_INFO(job_handle1,&jobInfo2);
	CU_ASSERT(X_OK == status);
	status=RCM_TEST_BASIC_GET_JOB_INFO(job_handle3,&jobInfo3);
	CU_ASSERT(X_OK == status);

	CU_ASSERT(E_RCM_JOB_TYPE_RECORDING == jobInfo1.job_type);
	CU_ASSERT(E_RCM_JOB_TYPE_RECORDING== jobInfo2.job_type);	
	CU_ASSERT(E_RCM_JOB_TYPE_LIVE== jobInfo3.job_type);	

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3,0,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,
		&job_handle3,&job_assignment, &result);
	CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
#endif
	CRCM_UTIL_Term();
}

/*===========================================================================*/
PUBFUNC void RCM_TEST_2SR_disk_conflict(void)
{
	XRCM_JOB_HANDLE						job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;


	RCM_RESOURCE_UPDATE_INFO resUpdateInfo;
 	XRCM_CONFLICT_HANDLE	conflictHadnle;

	XSTATUS status;

	CRCM_UTIL_Init();

	RCM_TEST_BASIC_Set_Quota_Sizes(0, 100, 100, 10, 200 /* free size in Sec */);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,15,CRCM_DURATION_2_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);	

	/* Update Resource : Disk space reached Threshold */


	
	resUpdateInfo.event =E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD;
	resUpdateInfo.resource_identifier=job_assignment.resource_assignments[0].resource_identifier;
	resUpdateInfo.specific_info.disk_info.event_info.total_kb_left = 12;
	resUpdateInfo.specific_info.disk_info.quota_part_handle = 0;	

	status=RCM_UpdateResource(&resUpdateInfo);

	CRCM_UTIL_Term();

}

/*===========================================================================*/
PUBFUNC void RCM_TEST_2R_OnSameService(void)
{
	
	XRCM_JOB_HANDLE						job_handle[4];
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_BATCH_UPDATE_HANDLE batch_handle;
	RCM_JOB_UPDATE_INFO		info;
	
	XSTATUS                         stat = X_OK;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	RCM_TEST_BASIC_Set_Quota_Sizes(0, 1000, 1000, 20, 200);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,500,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle[0],&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);

  	
	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,500,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE/*is temp*/,XFALSE,
		&job_handle[1],&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(2 == job_assignment.num_assignments);	


	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_2, 531, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[2],&job_assignment, &result);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_1, 531, CRCM_DURATION_30_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle[3],&job_assignment, &result);


	if (X_OK == stat)
	{
		stat = RCM_BeginBatchUpdate(&batch_handle);
	}
	if (X_OK == stat)
	{
		stat = SQLITE_XCATALOG_SIM_SetPropNumber(1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT);
		info.specific_info.xcatalog_prop = E_XCATALOG_PROP_RECORD_STATE;
		info.type = E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED;
		stat = RCM_UpdateJob(batch_handle, job_handle[0], &info);
	}
	if (X_OK == stat)
	{
		stat = SQLITE_XCATALOG_SIM_SetPropNumber(2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_EGT);
		info.specific_info.xcatalog_prop = E_XCATALOG_PROP_RECORD_STATE;
		info.type = E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED;
		stat = RCM_UpdateJob(batch_handle, job_handle[1], &info);
	}
	if (X_OK == stat)
	{
		stat = SQLITE_XCATALOG_SIM_SetPropNumber(3, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
		info.specific_info.xcatalog_prop = E_XCATALOG_PROP_RECORD_STATE;
		info.type = E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED;
		stat = RCM_UpdateJob(batch_handle, job_handle[2], &info);
	}
	if (X_OK == stat)
	{
		stat = SQLITE_XCATALOG_SIM_SetPropNumber(4, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
		info.specific_info.xcatalog_prop = E_XCATALOG_PROP_RECORD_STATE;
		info.type = E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED;
		stat = RCM_UpdateJob(batch_handle, job_handle[3], &info);
	}
	if (X_OK == stat)
	{
		stat = RCM_EndBatchUpdate(batch_handle);
	}
	
	
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


