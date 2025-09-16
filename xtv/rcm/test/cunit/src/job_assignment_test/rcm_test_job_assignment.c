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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* create and assign resources for a recording job */
static CU_TestInfo TestsArray_CreateAssignRec[] = {
	{ "[1.1] Job assignment - recording job",	 CRCM_UTIL_CreateAssignRecordingJob},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { "[2.0] Assign recording job",		RCM_TEST_NULL,     RCM_TEST_NULL,   TestsArray_CreateAssignRec},
  CU_SUITE_INFO_NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_job_assignment(void)
{
	/* CU_register_suites(SuitesArray);*/
}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

