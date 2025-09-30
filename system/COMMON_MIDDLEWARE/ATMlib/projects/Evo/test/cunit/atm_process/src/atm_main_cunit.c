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
#include "Automated.h"

#include "systemtime.h"
#include "memman.h"
#include "memman_api.h"
#include "diag.h"
#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "fusionsafec.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define COMP_TEST_NULL	0

/*****************************************************************************\
  \Variables
\*****************************************************************************/
uint32_t ATM_TEST_LoggingId = 0U;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void InitDebug(void);
static void CreateResources(void);
static void FreeResources(void);


/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_InitComp[] = {
	{ "[0.1] COMP_TEST Init debug",			InitDebug },
	{ "[0.1] COMP_TEST create resources",	CreateResources },
	CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArrayInit[] = {
  { "Initialize Components", COMP_TEST_NULL, COMP_TEST_NULL, TestsArray_InitComp},
  CU_SUITE_INFO_NULL
};

static CU_TestInfo TestsArrayTerm[] = {
	{ "[0.1] COMP_TEST Term COMP",	FreeResources },
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArrayTerm[] = {
  { "Terminate Components", COMP_TEST_NULL, COMP_TEST_NULL, TestsArrayTerm},
  CU_SUITE_INFO_NULL
};
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef SAFEC_SAFECLIB
DECLARE_SAFEC_HANDLERS
#endif

/*===========================================================================*/
int main(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(main)

    ATM_TEST_LOG_MIL_0("---Start COMP unit-test---");

#ifdef SAFEC_SAFECLIB
    INIT_SAFEC_HANDLERS
#endif

    /* initialize the CUnit test registry */
    CU_initialize_registry();

    /* init debug & create resources*/
    CU_register_suites(SuitesArrayInit);

    ATM_TEST_AddSuite_InitCompsPreATM();

    ATM_TEST_AddSuite_Runlevel();

    ATM_TEST_AddSuite_Runlevel_CanalD();

    ATM_TEST_AddSuite_MplCat();

    ATM_TEST_AddSuite_MplCat_Lowpower();

    ATM_TEST_AddSuite_MplContent();

    ATM_TEST_AddSuite_MplProfileStorage();

    ATM_MPL_TEST_AddSuite_MplDiskMan();

    ATM_TEST_AddSuite_MplProfileMessage();

    ATM_TEST_AddSuite_MplBlacklist();

#ifdef FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED
    ATM_TEST_AddSuite_Dpe();

    ATM_TEST_AddSuite_Dpe_Lowpower();
#endif /*FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED*/

    ATM_TEST_AddSuite_Dpe_Launch1();

    ATM_TEST_AddSuite_Carman();

    ATM_TEST_AddSuite_Campman();

    ATM_TEST_AddSuite_Campman_Lowpower();

    ATM_TEST_AddSuite_Dpg();

    ATM_TEST_AddSuite_Dpg_Launch1();

    ATM_TEST_AddSuite_Performance();

    ATM_TEST_AddSuite_Api();

    ATM_TEST_AddSuite_TermCompsPreATM();
    /* term the message queue*/
    CU_register_suites(SuitesArrayTerm);
    /* Run all tests using the automated interface */
    CU_set_output_filename("/NDS/CUnit_ATM_test");
    CU_list_tests_to_file();
    CU_automated_run_tests();

    ATM_TEST_LOG_REPORT_2("\n*** %d/%d TEST(S) FAILED ***\n\n",
                        CU_get_number_of_tests_failed(),
                        CU_get_number_of_tests_run());

    /* End - Cleanup */
    ATM_Test_UnInitialiseMocks();
    CU_cleanup_registry();

    return CU_get_number_of_tests_failed();
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static void InitDebug(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(InitDebug)
	SYSTEM_STATUS	status;

	status = DIAG_LOG_Init();

	status = DIAG_LOG_RegisterTraceSegment(ATM_TEST_NAME, strlen(ATM_TEST_NAME), NULL, &ATM_TEST_LoggingId);
	if (status != DIAG_LOG_STATUS_SUCCESS)
	{
		ATM_TEST_LOG_ERROR_1("Test Debug Init: DIAG_LOG_RegisterTraceSegment failed (status = %d)", status);
	}
	else
	{
		ATM_TEST_LOG_REPORT_0("ATM_TEST Debug Registered");
	}

	CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
}


/*---------------------------------------------------------------------------*/
static void CreateResources(void)
{
	/* setting time */
	struct timespec curtime;
	int32_t local_offset = 0;
	SYSTEMTIME_CLOCK_CALENDAR clockcalendar;
	SYSTEM_STATUS	status;

	ATM_TEST_DEBUG_DEFINE_FUNC(CreateResources)
    ATM_TEST_LOG_REPORT_0("Enter");


	/*SYSTEMUTIL_THR_SetProcessName("MW_Process", 11U);*/
	clock_gettime(CLOCK_REALTIME, &curtime);
    ATM_TEST_LOG_MIL_0("call SYSTEMTIME_Init");
    ATM_TEST_TRY(SYSTEMTIME_Init());

	ATM_TEST_TRY(SYSTEMTIME_ConvertTimeDateToClockCalendar((SYSTEMTIME_TIMEDATE)curtime.tv_sec,&clockcalendar));
    ATM_TEST_LOG_MIL_6("call SYSTEMTIME_SetTime - (Year:Month:Day:Hour:Min:Sec) %04d:%02d:%02d:%02d:%02d:%02d",
                            clockcalendar.year,clockcalendar.month,clockcalendar.day,clockcalendar.hour,clockcalendar.minute,clockcalendar.second);
	ATM_TEST_TRY(SYSTEMTIME_SetTime(&clockcalendar,local_offset));
    ATM_TEST_TRY(SYSTEMTIME_AddSeconds((SYSTEMTIME_TIMEDATE *)&curtime.tv_sec,SYSTEMTIME_SECS_IN_DAY*30));
    ATM_TEST_TRY(SYSTEMTIME_ConvertTimeDateToClockCalendar((SYSTEMTIME_TIMEDATE)curtime.tv_sec,&clockcalendar));
    ATM_TEST_TRY(SYSTEMTIME_SetFutureOffset(&clockcalendar, local_offset));
	ATM_TEST_TRY(MEMMAN_API_Init());
    
    status = MEMMAN_API_MemoryInit(NULL, 1024 * 5 * 1000 /*init size=10kb */, 2048 /*chunk size=2kb */, MEMMAN_API_MEMORY_POOL_NO_LIMIT);

	SYSTEMUTIL_THR_SetProcessName("MW_Process", 11U);
    
    ATM_Test_InitialiseMocks();
}

/*---------------------------------------------------------------------------*/
static void FreeResources(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(FreeResources)
    
    ATM_TEST_LOG_REPORT_0("Enter");
    
    ATM_TEST_DeleteTestQueues();
    
    ATM_TEST_TRY(MEMMAN_API_Term());

    return;
}
