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
#include "xdebug_ng.h"

/* project include files */
#include "rcm_test_version.h"
#include "CUnit.h"
#include "Automated.h"
#include "xporting.h"
#include "rcm_test_common.h"
#include "x37_rcm.h"
#include "rcm.h"
#include "xtvser_used_by_rcm.h"
#include "tdate_mtu_test_support.h"
#include "xclient_cdu_test_support.h"
#include "xtv_stubs.h"
#include "alarm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(TEST)
XDEBUG_DEFINE_FILE(__FILE__, TEST)
/*****************************************************************************\
  \Variables
\*****************************************************************************/
//static const char*   RCM_TEST_VersionString = XTVSER_VERSION_STRING("CRCM", CRCM_VERSION);

#define MAX_TUNERS_AVAIL 2

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void         FreeResources(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
void main(void)
{
   XDEBUG_DEFINE_FUNC(main) CU_pFailureRecord   failureRecords = NULL;

	//GMS_Init();
   XDEBUG_Start();
   //XDEBUG_REGISTER(TEST, XTRUE, EXTRA_DEBUG, RCM_TEST_VersionString, XDEBUG_UNIT_TEST_NONE);
   XDEBUG_LOW_REPORT_0(0u, "Start RCM unit-test");

   /* initialize the CUnit test registry */
   CU_initialize_registry();

   //CRCM_TEST_SUITE_PipTic();
   //CRCM_TEST_SUITE_OneMinuteBefore();
   //CRCM_TEST_SUITE_PrimeTime();
   CRCM_TEST_SUITE_MainPipFcz();
#if 0
#if	( MAX_TUNERS_AVAIL == 4 )

	RCM_TEST_AddSuite_AstroTunerSharing ();
   
#elif	( MAX_TUNERS_AVAIL == 3 )
    
  	RCM_TEST_AddSuite_channel_change();
	RCM_TEST_AddSuite_TunerBookConflict();

#elif (MAX_TUNERS_AVAIL == 2 )

	RCM_TEST_AddSuite_disk_book_conflict();
	RCM_TEST_AddSuite_channel_change();
	CRCM_TEST_SUITE_PipLiveCreation();
	CRCM_TEST_SUITE_PipTic();
	RCM_TEST_AddSuite_PipGetConflictHandle();
	RCM_TEST_AddSuite_TunerBookConflict();
	RCM_TEST_AddSuite_disk_imm_conflict();
#else
	printf ("No Test Suite Added\n");
#endif

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)            
    RCM_TEST_AddSuite_TranscodeJob();
#endif
#endif

   /* Run all tests using the automated interface */
   CU_set_output_filename("./rcm");
   CU_list_tests_to_file();
   CU_automated_run_tests();

   XDEBUG_LOW_REPORT_2(XDEBUG_RAW_MSG_FLAG, "\n*** %d/%d TEST(S) FAILED ***\n", CU_get_number_of_tests_failed(), CU_get_number_of_tests_run());
   printf("\n*** %d/%d TEST(S) FAILED ***\n", CU_get_number_of_tests_failed(), CU_get_number_of_tests_run());

   failureRecords = CU_get_failure_list();

   while(failureRecords)
   {
      printf("%s %d %s %s\n", failureRecords->strFileName, failureRecords->uiLineNumber, failureRecords->strCondition,failureRecords->pTest->pName);
      failureRecords = failureRecords->pNext;
   }

   CU_cleanup_registry();
   FreeResources();

   X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 5);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
PRVFUNC void FreeResources(void)
{
   TEST_RESOURCE_Free();
}

