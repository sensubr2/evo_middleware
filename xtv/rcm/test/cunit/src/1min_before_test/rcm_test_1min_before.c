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
extern RCM_CLIENT_HANDLE      g_crcm_psc_handle;
extern XCLIENT_ID             g_crcm_epg_client_id; /*defined in basic_tests.c */
extern XRCM_CONFLICT_HANDLE   client_conflict_handle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void                  CRCM_TC_INTL_OneMinuteBefore(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*$off*/
static CU_TestInfo gs_ti_one_minute_before[] =
{
   {
      "[6.2] OneMinute Conflict", CRCM_TC_INTL_OneMinuteBefore
   },
   CU_TEST_INFO_NULL
};

static CU_SuiteInfo gs_ts_one_min_before[] =
{
   {
      "[6] OneMinute Conflict Test Case Suite", RCM_TEST_NULL, RCM_TEST_NULL, gs_ti_one_minute_before
   },
   CU_SUITE_INFO_NULL
};
/*$on*/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void CRCM_TEST_SUITE_OneMinuteBefore(void)
{
   CU_register_suites(gs_ts_one_min_before);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/

/*****************************************************************************/
PUBFUNC void CRCM_TC_INTL_OneMinuteBefore(void)
{
   XRCM_JOB_HANDLE                  job_handle[10];
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
   RCM_ASSIGNMENT_REQUEST_STATUS    result;
	XSTATUS									stat;
	RCM_JOB*									job;

   CRCM_SetSRConfig(E_CRCM_SR_CONFIG_SAT_2SR);

   CRCM_UTIL_Init();

   CRCM_UTIL_CreateAssignLiveJob(EPG_DEST_ID1,
                                 CRCM_PROG_ID_1,
                                 CRCM_SERVICE_ID_1 /* channel */,
                                 XTRUE /* is monitored*/,
                                 &job_handle[0],
                                 &job_assignment,
                                 &result);

   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2,
                                      CRCM_PROG_HNDL_2,
                                      CRCM_SERVICE_ID_2,
                                      100,      /*start_time*/
                                      CRCM_DURATION_10_MIN,
                                      E_RECORD_STATE_PRE_TUNE,
                                      XFALSE,   /*temp*/
                                      XFALSE,   /*keep*/
                                      &job_handle[1],
                                      &job_assignment,
                                      &result);

   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_2, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);

   	//TIME_MTU_SetClock(150);
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1,
                                CRCM_PROG_HNDL_1,
                                CRCM_SERVICE_ID_1,
                                260,            /*start_time*/
                                CRCM_DURATION_10_MIN,
                                E_RECORD_STATE_PRE_TUNE,
                                XFALSE,         /*temp*/
                                XFALSE,         /*keep*/
                                &job_handle[2]);

   MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_PRE_TUNE);

	TIME_MTU_SetClock(200);

   CRCM_UTIL_Term();
}
