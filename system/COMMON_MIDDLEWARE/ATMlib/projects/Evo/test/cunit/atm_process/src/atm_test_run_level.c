/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include <fcntl.h>

#include "sysinit_api.h"
#include "Basic.h"
#include "atm_test_suites.h"
#include "atm_test_debug.h"
#include "atm_test_common.h"
#include "atm_test_utils.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/
ATM_TEST_DEFINE_LOGGING_ID

/* number of config file error tests */
#define MAX_CONFIG_ERROR_TESTS (45)

/*******************************************************************************
For each new config value in atmlib.cfg:
- Increase MAX_CONFIG_ERROR_TESTS by one
- Increase by one number of tests in atm_config_gen_all_err.sh 
- In atm_err.h add the new config keyword encapsulated by #ifndef CONFIG_ERR_X
*******************************************************************************/

#define MAX_TEST_NAMES (25 + MAX_CONFIG_ERROR_TESTS)
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char *TestsNames[MAX_TEST_NAMES];
static int TestNamesCounter = 0;

static char strBuffer[50*MAX_CONFIG_ERROR_TESTS];
static char* configErrTestNames[MAX_CONFIG_ERROR_TESTS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int StoreTestName(char* test_name);
static int Init_PrintTestName(void);

static void AtmTest_RunLevelRequest(SYSINIT_RunLevelRequest newRunLevel);
static void AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequest newRunLevel);
static void AtmTest_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel);

static void AtmTest0_0(void);
static void AtmTest0_1_Init(void);
static void AtmTest0_2_Prepare(void);
static void AtmTest0_3_Active(void);
static void AtmTest0_4_PVR(void);
static void AtmTest0_5_Standby(void);
static void AtmTest0_6_Shutdown(void);
static void AtmTest0_7_Lowpower(void);
/*error tests*/
static void AtmTest0_8_Init_Err(void);
static void AtmTest0_9_Prepare_Err(void);
static void AtmTest0_10_Active_Err(void);
static void AtmTest0_11_PVR_Err(void);
static void AtmTest0_12_Standby_Err(void);
static void AtmTest0_13_Shutdown_Err(void);
static void AtmTest0_14_Lowpower_Err(void);
/* config error tests*/
static void OverrideAtmConfigFile(void);
static void BackupOriginalConfigFile(void);
static void RestoreOriginalConfigFile(void);
static void CallAtmApiInit(void);
static void CallAtmApiTerm(void);
static void EnableCanalDConfiguration(void);
static void DisableCanalDConfiguration(void);



/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo ATM_TEST_SuiteTestsArray_0[] = {
	{ "[0.00] ATM (do nothing)",                            			    AtmTest0_0 },
	{ "[0.01] ATM init (SYSINIT_RunLevelRequestInitialise)",     			AtmTest0_1_Init },
	{ "[0.02] ATM prepare (SYSINIT_RunLevelRequestPrepare)",     			AtmTest0_2_Prepare },
	{ "[0.03] ATM activate (SYSINIT_RunLevelRequestActive)",     			AtmTest0_3_Active },
	{ "[0.04] ATM PVR (SYSINIT_RunLevelRequestPVR)",             			AtmTest0_4_PVR },
	{ "[0.05] ATM standby (SYSINIT_RunLevelRequestStandby)",     			AtmTest0_5_Standby },
	{ "[0.06] ATM shutdown (SYSINIT_RunLevelRequestShutdown)",   			AtmTest0_6_Shutdown },
	{ "[0.07] ATM Lowpower (SYSINIT_RunLevelRequestLowPower)",      	AtmTest0_7_Lowpower },
	{ "[0.08] ATM init (SYSINIT_RunLevelRequestInitialise) with error", 	AtmTest0_8_Init_Err },
	{ "[0.09] ATM prepare (SYSINIT_RunLevelRequestPrepare) with error", 	AtmTest0_9_Prepare_Err },
	{ "[0.10] ATM activate (SYSINIT_RunLevelRequestActive) with error", 	AtmTest0_10_Active_Err },
	{ "[0.11] ATM PVR (SYSINIT_RunLevelRequestPVR) with error", 			AtmTest0_11_PVR_Err },
	{ "[0.12] ATM standby (SYSINIT_RunLevelRequestStandby) with error", 	AtmTest0_12_Standby_Err },
	{ "[0.13] ATM shutdown (SYSINIT_RunLevelRequestShutdown) with error", 	AtmTest0_13_Shutdown_Err },
	{ "[0.14] ATM Lowpower (SYSINIT_RunLevelRequestLowPower) with error", 	AtmTest0_14_Lowpower_Err },
};

static const CU_TestInfo ATM_TEST_SuiteTestsArray_1[] = {
	{ "[0] ATM (backup original config file)",             			    BackupOriginalConfigFile },
	{ "[1] ATM change config file ",					    			OverrideAtmConfigFile },
	{ "[2] ATM init (SYSINIT_RunLevelRequestInitialise)",     			AtmTest0_1_Init },
	{ "[3] ATM prepare (SYSINIT_RunLevelRequestPrepare)",     			AtmTest0_2_Prepare },
	{ "[4] ATM activate (SYSINIT_RunLevelRequestActive)",     			AtmTest0_3_Active },
	{ "[5] ATM PVR (SYSINIT_RunLevelRequestPVR)",             			AtmTest0_4_PVR },
	{ "[6] Call ATM API Init",											CallAtmApiInit},
	{ "[7] Call ATM API Term",											CallAtmApiTerm},
	{ "[8] ATM (restore original config file)",             		    RestoreOriginalConfigFile },
	{ "[9] ATM shutdown (SYSINIT_RunLevelRequestShutdown)",   			AtmTest0_6_Shutdown },
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Runlevel(void)
{
    int i;
    int strSize;
    char tmpStr[50];

    /* test all init sequence of atm - level after level */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.1]ATM init->prepare->active->pvr->standby->shutdown ",6,1,2,3,4,5,6);
    /* test init, prepare, active , pvr */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.2]ATM init->prepare->active->pvr ",4,1,2,3,4);
    /* test lowpower, pvr */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.3]ATM lowpower->pvr ",2,7,4);
    /* test lowpower, shutdown */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.4]ATM lowpower->shutdown ",2,7,6);
    /* test init, prepare, active, standby, shutdown */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.5]ATM init->prepare->active->standby->shutdown ",5,1,2,3,5,6);
    /* test init, prepare, active , shutdown */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.6]ATM init->prepare->active->shutdown ",4,1,2,3,6);
    /* test init, error with PVR request , */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.7]ATM init->error with PVR request ",5,1,11,2,3,6);
    /* test init, several errors: standby, active, prepare(no error), shutdown, init , lowpower, PVR, standby(no error), active(no error), prepare, shutdown(no error) */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.8]ATM init->several error sysinit states ",12,1,12,10,2,13,8,14,11,5,3,9,6);

    for (i = 0; i < MAX_CONFIG_ERROR_TESTS; i++)
    {
        configErrTestNames[i] = strBuffer+(50*i);
        sprintf(tmpStr, "[1.9.%d]ATM init->config error #%d", i+1, i+1);
        strcpy(configErrTestNames[i], tmpStr);
        ATM_TEST_RUNLEVEL_ConfigErrorSuite(configErrTestNames[i], ALL_SUITE_TESTS) ;
    }

}


/*===========================================================================*/
void ATM_TEST_AddSuite_Runlevel_CanalD(void)
{
	int i;
	int strSize;
	char tmpStr[50];
	CU_pSuite pSuite = NULL;

	/*************************************************/
	/* CanalD Configuration (No Campaign Processing) */
	/*************************************************/
	pSuite = CU_add_suite("RunLevel Set CanalD Config", ATM_TEST_NULL, ATM_TEST_NULL); 
   	CU_add_test(pSuite, "RunLevel Set CanalD Config", EnableCanalDConfiguration);


	/* test all init sequence of atm - level after level*/
	ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.1.C]ATM init->prepare->active->pvr->standby->shutdown ", 6, 1,2,3,4,5,6); 

    /* test init, prepare, active , pvr*/
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.2.C]ATM init->prepare->active->pvr ", 4, 1,2,3,4);

    /* shutdown */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.3.C]ATM shutdown ",1, 6);
    
    /* test init, prepare, active, standby, shutdown , */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.4.C]ATM init->prepare->active->standby->shutdown ", 5, 1,2,3,5,6);
  
	/* test init, prepare, active , shutdown*/
	ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.5.C]ATM init->prepare->active->shutdown ", 4, 1,2,3,6);

	/* test init, error with PVR request , */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.6.C]ATM init->error with PVR request ", 5, 1,11,2,3,6);

	/* test init, several errors: standby, active, prepare(no error), shutdown, init , PVR, standby(no error), active(no error), prepare, shutdown(no error) */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite("[1.7.C]ATM init->several error sysinit states ", 11, 1,12,10,2,13,8,11,5,3,9,6);

	/*******************************************************************/
	/* Return to Adsmart Configuration (Including Campaign Processing) */
	/*******************************************************************/
	pSuite = CU_add_suite("RunLevel Return to  Adsmart Config", ATM_TEST_NULL, ATM_TEST_NULL); 
   	CU_add_test(pSuite, "RunLevel Return to  Adsmart Config", DisableCanalDConfiguration);


}


void ATM_TEST_RUNLEVEL_ChangeLevelSuite(const char *suiteName, int numOfTests, ...)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ChangeLevelSuite)
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	StoreTestName(suiteName);
	pSuite = CU_add_suite(suiteName, Init_PrintTestName, ATM_TEST_NULL); 
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(ATM_TEST_SuiteTestsArray_0)/sizeof(ATM_TEST_SuiteTestsArray_0[0])); i++){
            CU_add_test(pSuite, ATM_TEST_SuiteTestsArray_0[i].pName, ATM_TEST_SuiteTestsArray_0[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
        
		ATM_TEST_LOG_REPORT_1("TEST: %s", suiteName);

		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
           	CU_add_test(pSuite, ATM_TEST_SuiteTestsArray_0[testNumber].pName, ATM_TEST_SuiteTestsArray_0[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}


void ATM_TEST_RUNLEVEL_ConfigErrorSuite(const char *suiteName, int numOfTests, ...)
{
	int i = 0;
	CU_pSuite pSuite = NULL;

	StoreTestName(suiteName);
	pSuite = CU_add_suite(suiteName, Init_PrintTestName, ATM_TEST_NULL); 

	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(ATM_TEST_SuiteTestsArray_1)/sizeof(ATM_TEST_SuiteTestsArray_1[0])); i++){
            CU_add_test(pSuite, ATM_TEST_SuiteTestsArray_1[i].pName, ATM_TEST_SuiteTestsArray_1[i].pTestFunc);
		}
	}
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
static int StoreTestName(char* test_name)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(StoreTestName)
	if (TestNamesCounter < MAX_TEST_NAMES)
	{
		TestsNames[TestNamesCounter] = test_name;
		TestNamesCounter++;
	}
	else
	{
		ATM_TEST_LOG_REPORT_1("Increase MAX_TEST_NAMES. Should be greater than:[%d]", MAX_TEST_NAMES);
	}
	return (0);
}
/*---------------------------------------------------------------------------*/
static void EnableCanalDConfiguration(void)
{
	ATM_TEST_UTILS_Set_Project_Configuration(E_ATM_TEST_UTILS_PROJECT_SETUP_CANALD);
}

/*---------------------------------------------------------------------------*/
static void DisableCanalDConfiguration(void)
{
	ATM_TEST_UTILS_Set_Project_Configuration(E_ATM_TEST_UTILS_PROJECT_SETUP_ADSMART);
}

/*---------------------------------------------------------------------------*/
static int Init_PrintTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
	static int i=0;

	if ((i < TestNamesCounter) && (i < MAX_TEST_NAMES))
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNames[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return (0);
}

/*---------------------------------------------------------------------------*/
static void AtmTest0_0(void)
{
	/*TBD - remove this function & rearrange the array of tests (need to change test 1->0, 2->1 etc & 
	   also remove ATM_TEST_RUN_LEVEL_FIRST & LAST and change the defines: ATM_TEST_RUN_LEVEL_INIT to 0 (etc)
	   meanwhile - this is a palceholder*/
	return;
}

/*---------------------------------------------------------------------------*/
static void AtmTest0_1_Init(void)
{
  AtmTest_RunLevelRequest(SYSINIT_RunLevelRequestInitialise);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_2_Prepare(void)
{
  AtmTest_RunLevelRequest(SYSINIT_RunLevelRequestPrepare);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_3_Active(void)
{
  AtmTest_RunLevelRequest(SYSINIT_RunLevelRequestActive);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_4_PVR(void)
{
  AtmTest_RunLevelRequest(SYSINIT_RunLevelRequestPVR);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_5_Standby(void)
{
  AtmTest_RunLevelRequest(SYSINIT_RunLevelRequestStandby);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_6_Shutdown(void)
{
  AtmTest_RunLevelRequest(SYSINIT_RunLevelRequestShutdown);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_7_Lowpower(void)
{
  AtmTest_RunLevelRequest(SYSINIT_RunLevelRequestLowPower);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_8_Init_Err(void)
{
  AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequestInitialise);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_9_Prepare_Err(void)
{
  AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequestPrepare);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_10_Active_Err(void)
{
  AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequestActive);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_11_PVR_Err(void)
{
  AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequestPVR);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_12_Standby_Err(void)
{
  AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequestStandby);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_13_Shutdown_Err(void)
{
  AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequestShutdown);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest0_14_Lowpower_Err(void)
{
  AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequestLowPower);
  return;
}
/*---------------------------------------------------------------------------*/
static void AtmTest_RunLevelRequest(SYSINIT_RunLevelRequest newRunLevel)
{
    ATM_TEST_TRY(ATM_RunLevelRequest(newRunLevel, 1234)); //dummy handle
	AtmTest_RunLevelRequestNotification(newRunLevel);
}
/*---------------------------------------------------------------------------*/
static void AtmTest_RunLevelRequestWithError(SYSINIT_RunLevelRequest newRunLevel)
{
    ATM_TEST_FAILURE(ATM_RunLevelRequest(newRunLevel, 1234)); //dummy handle
}
/*---------------------------------------------------------------------------*/
static void AtmTest_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(RunLevelRequestNotification)
	SYSINIT_API_RunLevelNotification newRunLevelNotification;

	ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_asyncEventQueue_getQueue(),
		ATM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	CU_ASSERT_EQUAL_FATAL(newRunLevel, newRunLevelNotification);
	ATM_TEST_LOG_REPORT_1("Received notification of switch to runlevel %d", newRunLevel);
}

/*---------------------------------------------------------------------------*/
static void OverrideAtmConfigFile(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(OverrideAtmConfigFile)

	char *atmConfigName = "bsysconfig.bin";
	char newConfigName[24];
	char fullConfigName[40];
	char fullNewConfigName[40];
	int  rtn;
	static int configFileNum = 1;

	if (configFileNum > MAX_CONFIG_ERROR_TESTS)
	{
		configFileNum = 1;
	}

	sprintf(newConfigName, "bsysconfig.bin.err%d", configFileNum);
	sprintf(fullConfigName, "/NDS/config/%s", atmConfigName);
	sprintf(fullNewConfigName, "/NDS/config/%s", newConfigName);

	/* using printf because called before sysinit initialize */
	ATM_TEST_LOG_REPORT_2("override %s by %s ", atmConfigName, newConfigName); 

	(void)unlink(fullConfigName);

	rtn = rename (fullNewConfigName, fullConfigName);
	ATM_TEST_LOG_REPORT_1("override config file returned %d", rtn);
	
	configFileNum++;
}

/*---------------------------------------------------------------------------*/
static void BackupOriginalConfigFile(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(BackupOriginalConfigFile)

	char *fullConfigName = "/NDS/config/bsysconfig.bin";
	char *backupConfigName = "/NDS/config/backup_bsysconfig.bin";

	int  rtn;

	rtn = rename (fullConfigName, backupConfigName);
	ATM_TEST_LOG_REPORT_1("backup config file returned %d ", rtn);
}

/*---------------------------------------------------------------------------*/
static void RestoreOriginalConfigFile(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(RestoreOriginalConfigFile)

	char *fullConfigName = "/NDS/config/bsysconfig.bin";
	char *backupConfigName = "/NDS/config/backup_bsysconfig.bin";
	int  rtn;

	rtn = rename (backupConfigName, fullConfigName);
	ATM_TEST_LOG_REPORT_1("restore config file returned %d ", rtn);
}

/*---------------------------------------------------------------------------*/
static void CallAtmApiInit(void)
{
	SYSTEM_STATUS status;

	ATM_TEST_TRY(ATM_API_Init());
	ATM_TEST_TRY(ATMLIB_API_Init());
}

/*---------------------------------------------------------------------------*/
static void CallAtmApiTerm(void)
{
	SYSTEM_STATUS status;

	ATM_TEST_TRY(ATM_API_Term());
	ATM_TEST_TRY(ATMLIB_API_Term());
}
