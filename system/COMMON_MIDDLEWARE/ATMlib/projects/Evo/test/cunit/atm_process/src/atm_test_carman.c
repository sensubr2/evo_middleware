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

/* Project include files */
#include "atm_test_debug.h"
#include "atmlib_os_wl.h"
#include "carman.h"
#include "carman_common.h"
#include "carman_parser.h"
#include "carman_mgr.h"
#include "atm_test_common.h"
#include "mhc_stub.h"
#include "campman.h"
#include "dpe_api.h"
#include "atm_test_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define CARMAN_TEST_0		"[12.0]  Initialize the ATM (set run level to PVR)"
#define CARMAN_TEST_99		"[12.99] Shutdown the ATM (set run level to Shutdown)"

#define CARMAN_TEST_01		"[12.01] Shutdown CAMPMAN to enable registration to CARMAN"
#define CARMAN_TEST_1		"[12.1] Test Error APIs Use"
#define CARMAN_TEST_2		"[12.2] Register, Receive Payload, Parse, Release Resources, Unregister"
#define CARMAN_TEST_3		"[12.3] Register, Receive 10 Campaign Payload, Parse, Release Resources, Unregister"
#define CARMAN_TEST_4		"[12.4] Test Cloning"
#define CARMAN_TEST_5		"[12.5] Test Wrong Sequence: parse before moving to next collection"
#define CARMAN_TEST_6		"[12.6] Test Bad Handles"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* client for the CARMAN */
static CARMAN_CLIENT_HANDLE CarmanClient = CARMAN_HANDLE_INVALID;
/* main parsing client */
static CARMAN_DESCRIPTOR_HANDLE  DescriptorHandle = CARMAN_HANDLE_INVALID;
/* cloned parsing client */
static CARMAN_DESCRIPTOR_HANDLE CloneHandle = CARMAN_HANDLE_INVALID;
/* invalid client handle for error handling testing */
static CARMAN_DESCRIPTOR_HANDLE BadHandle = 1234;
/* used for parsing collections (campaigns) */
static CARMAN_COLLECTION collection, collectionClone;
/* used for parsing collection instances */
static CARMAN_INSTANCE instance, instanceClone;

/*****************************************************************************\
  \Function prototypes
\*****************************************************************************/

/* Testing functions */
static void ShutdownCampman(void);
static void SetupCaAndTpm(void);
static void SimpleCallback(CARMAN_DESCRIPTOR_HANDLE handle);
static void RegisterToCarman(void);
static void UnRegisterFromCarman(void);
static void SendPayload(void);
static void SendLargePayload(void);
static void ReleaseResource(void);
static void ReleaseResourceClone(void);
static void ParseCollection(void);
static void ParseAndCheckLargeCollection(void);
static void ParseCollectionClone(void);
static void ParseCollectionInstance(void);
static void ParseCollectionInstanceClone(void);
static void CheckEndOfCollection(void);
static void CheckEndOfCollectionClone(void);
static void CheckEndOfInstance(void);
static void CheckEndOfInstanceClone(void);
static void CheckFirstPayload(void);
static void CheckSecondPayload(void);
static void CheckClonePayload(void);
static void CheckFirstInstance(void);
static void CheckSecondFirstInstance(void);
static void CheckSecondInstance(void);
static void CheckThirdInstance(void);
static void CheckFourthInstance(void);
static void CheckCloneInstance(void);
static void CloneCampaign(void);
static void ParseBeforeMove(void);
static void ParseInstanceBeforeMove(void);
static void RegisterBadType(void);
static void RegisterBadCallback(void);
static void UnRegisterUsingBadHandle(void);
static void ParseCollectionUsingBadHandle(void);
static void ParseCollectionInstanceUsingBadHandle(void);
static void TestErrorsCarman(void);
static void TestNotInitializedCarman(void);

/* Multipurpose private functions */
static int Init_PrintTestName(void);
static void MultParseCollection(CARMAN_DESCRIPTOR_HANDLE handle,CARMAN_COLLECTION* col);
static void MultCheckEndOfCollection(CARMAN_DESCRIPTOR_HANDLE handle);
static void MultParseCollectionInstance(CARMAN_DESCRIPTOR_HANDLE handle,CARMAN_INSTANCE* inst);
static void MultCheckEndOfInstance(CARMAN_DESCRIPTOR_HANDLE handle);
static void MultReleaseResource(CARMAN_DESCRIPTOR_HANDLE handle);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Test names for debug printing */
static const char *TestsNames[] = {
		CARMAN_TEST_01,
		CARMAN_TEST_1,
		CARMAN_TEST_2,
		CARMAN_TEST_3,
		CARMAN_TEST_4,
		CARMAN_TEST_5, 
		CARMAN_TEST_6,
		NULL
};

/* Shutdown CAMPMAN in order to register to CARMAN */
static CU_TestInfo TestsArray_ShutdownCAMPMAN[] = {
		{"[1] Shutdown CAMPMAN and restart it to 'init' state", ShutdownCampman},
		{"[2] Send CA attribute and PAM", SetupCaAndTpm},
		CU_TEST_INFO_NULL
};

/* Basic flow test: Register to Carman, receive a campaign manifest containing one campaign
 * and parse it correctly */
static CU_TestInfo TestsArray_ReceivePayload[] = {
		{"[1] Register to Carman", RegisterToCarman},
		{"[2] Send Payload (using MHC stub)", SendPayload},
		{"[3] Parse Collection", ParseCollection},
		{"[4] Parse Collection Instance", ParseCollectionInstance},
		{"[5] Check Parsing", CheckFirstPayload},
		{"[6] Check Instance Parsing", CheckFirstInstance},
		{"[7] Parse Collection Instance", ParseCollectionInstance},
		{"[8] Check Instance Parsing", CheckSecondInstance},
		{"[9] Parse Collection Instance", ParseCollectionInstance},
		{"[10] Check Instance Parsing", CheckThirdInstance},
		{"[11] Parse Collection Instance", ParseCollectionInstance},
		{"[12] Check Instance Parsing", CheckFourthInstance},
		{"[13] Check End of Instances", CheckEndOfInstance},
		{"[14] Check End of Collections", CheckEndOfCollection},
		{"[15] Release resource", ReleaseResource},
		{"[16] Unregister from Carman", UnRegisterFromCarman},
		CU_TEST_INFO_NULL
};

/* Basic flow test: Register to Carman, receive a campaign manifest containing two campaigns
 * and parse it correctly */
static CU_TestInfo TestsArray_ReceiveBigPayload[] = {
		{"[1] Register to Carman", RegisterToCarman},
		{"[2] Send Double Payload (using MHC stub)", SendLargePayload},
		{"[3] Parse and Check large Collection", ParseAndCheckLargeCollection},
		{"[4] Check End of Collection", CheckEndOfCollection},
		{"[5] Release resource", ReleaseResource},
		{"[6] Unregister from Carman", UnRegisterFromCarman},
		CU_TEST_INFO_NULL
};

/* Test the cloning functionality */
static CU_TestInfo TestsArray_Cloning[] = {
		{"[1] Register to Carman", RegisterToCarman},
		{"[2] Send Payload (using MHC stub)", SendPayload},
		{"[3] Clone", CloneCampaign},
		{"[4] Parse Collection", ParseCollection},
		{"[5] Parse Collection Instance", ParseCollectionInstance},
		{"[6] Parse Clone Collection", ParseCollectionClone},
		{"[7] Parse Clone Collection Instance", ParseCollectionInstanceClone},
		{"[8] Check Clone is identical to source", CheckClonePayload},
		{"[9] Check Clone instance is identical to source instance", CheckCloneInstance},
		{"[10] Parse Collection Instance", ParseCollectionInstance},
		{"[11] Parse Clone Collection Instance", ParseCollectionInstanceClone},
		{"[12] Check Clone instance is identical to source instance", CheckCloneInstance},
		{"[13] Parse Collection Instance", ParseCollectionInstance},
		{"[14] Parse Clone Collection Instance", ParseCollectionInstanceClone},
		{"[15] Check Clone instance is identical to source instance", CheckCloneInstance},
		{"[16] Parse Collection Instance", ParseCollectionInstance},
		{"[17] Parse Clone Collection Instance", ParseCollectionInstanceClone},
		{"[18] Check Clone instance is identical to source instance", CheckCloneInstance},
		{"[19] Check End of Instances", CheckEndOfInstance},
		{"[20] Check End of Collection", CheckEndOfCollection},
		{"[21] Release resource", ReleaseResource},
		{"[22] Check End of Clone Instances", CheckEndOfInstanceClone},
		{"[23] Check End of Clone Collection", CheckEndOfCollectionClone},
		{"[24] Check Clone is identical to source", CheckClonePayload},
		{"[25] Check Clone instance is identical to source instance", CheckCloneInstance},
		{"[26] Release Clone resource", ReleaseResourceClone},
		{"[27] Unregister from Carman", UnRegisterFromCarman},
		CU_TEST_INFO_NULL
};

/* Error Handling: Wrong sequence of calls - parse before moving to next descriptor (on both
 * collections and instances) */
static CU_TestInfo TestsArray_WrongSequence[] = {
		{"[1] Register to Carman", RegisterToCarman},
		{"[2] Send Payload (using MHC stub)", SendPayload},
		{"[3] Try to Parse Before moving to next collection", ParseBeforeMove},
		{"[4] Parse Collection", ParseCollection},
		{"[5] Try to Parse Instance Before moving to next collection", ParseInstanceBeforeMove},
		{"[6] Parse Collection Instance", ParseCollectionInstance},
		{"[7] Release resource", ReleaseResource},
		{"[8] Unregister from Carman", UnRegisterFromCarman},
		CU_TEST_INFO_NULL
};

/* Error Handling: Calling functions with bad parameters, mainly wrong handles */
static CU_TestInfo TestsArray_BadHandles[] = {
		{"[1] Register to Carman using a bad type", RegisterBadType},
		{"[2] Register to Carman using a NULL callback function", RegisterBadCallback},
		{"[3] Register to Carman", RegisterToCarman},
		{"[4] Send Payload (using MHC stub)", SendPayload},
		{"[5] Parse Collection using a bad handle", ParseCollectionUsingBadHandle},
		{"[6] Parse Collection Instance using a bad handle", ParseCollectionInstanceUsingBadHandle},
		{"[7] Release resource", ReleaseResource},
		{"[8] Unregister from Carman using a bad handle", UnRegisterUsingBadHandle},
		{"[9] Unregister from Carman", UnRegisterFromCarman},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_ErrorApis[] = {
	{ "[1] Carman uninitialized", TestNotInitializedCarman},
	{ "[2] Register to Carman", RegisterToCarman},
	{ "[3] Test wrong arguments scenarios",	TestErrorsCarman},
	{ "[4] Unregister from Carman", UnRegisterFromCarman},
	CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArray[] = {
		{CARMAN_TEST_01, Init_PrintTestName, ATM_TEST_NULL, TestsArray_ShutdownCAMPMAN},
		{CARMAN_TEST_1, Init_PrintTestName, ATM_TEST_NULL, TestsArray_ErrorApis},
		{CARMAN_TEST_2, Init_PrintTestName, ATM_TEST_NULL, TestsArray_ReceivePayload},
		{CARMAN_TEST_3, Init_PrintTestName, ATM_TEST_NULL, TestsArray_ReceiveBigPayload},
		{CARMAN_TEST_4, Init_PrintTestName, ATM_TEST_NULL, TestsArray_Cloning},
		{CARMAN_TEST_5, Init_PrintTestName, ATM_TEST_NULL, TestsArray_WrongSequence},
		{CARMAN_TEST_6, Init_PrintTestName, ATM_TEST_NULL, TestsArray_BadHandles},
		CU_SUITE_INFO_NULL
};

/*****************************************************************************\
  \Function bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Carman(void)
{
	/* initialize the ATM */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(CARMAN_TEST_0, 4, //ATM_TEST_RUN_LEVEL_FIRST,
			ATM_TEST_RUN_LEVEL_INIT,
			ATM_TEST_RUN_LEVEL_PREPARE,
			ATM_TEST_RUN_LEVEL_ACTIVE,
			ATM_TEST_RUN_LEVEL_PVR);

	/* run CARMAN tests */
	CU_register_suites(SuitesArray);

	/* terminate the ATM */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(CARMAN_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static int Init_PrintTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
	static int i=0;

	if (TestsNames[i] != NULL)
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
	return(0);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Parses next collection using given handle and collection.
 * Assumes such a collection exists.
 */
static void MultParseCollection(CARMAN_DESCRIPTOR_HANDLE handle,CARMAN_COLLECTION * col)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	/* must call before parsing */
	status = CARMAN_MoveToNextCollectionDescriptor(handle);
	CU_ASSERT(status == CARMAN_STATUS_OK);
	/* parse */
	status = CARMAN_ParseCollectionDescriptor(handle,col);
	CU_ASSERT(status == CARMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Searches for next collection using given handle.
 * Assumes such a collection doesn't exist.
 */
static void MultCheckEndOfCollection(CARMAN_DESCRIPTOR_HANDLE handle)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_MoveToNextCollectionDescriptor(handle);
	CU_ASSERT(status == CARMAN_STATUS_END_OF_LIST);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Parses given collection's instance into given instance.
 * Assumes only ONE instance exists.
 */
static void MultParseCollectionInstance(CARMAN_DESCRIPTOR_HANDLE handle,CARMAN_INSTANCE* inst)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	/* must call before parsing */
	status = CARMAN_MoveToNextInstanceDescriptor(handle);
	CU_ASSERT(status == CARMAN_STATUS_OK);
	/* parse */
	status = CARMAN_ParseInstanceDescriptor(handle,inst);
	CU_ASSERT(status == CARMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Searches for next collection using given handle.
 * Assumes such a collection doesn't exist.
 */
static void MultCheckEndOfInstance(CARMAN_DESCRIPTOR_HANDLE handle)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_MoveToNextInstanceDescriptor(handle);
	CU_ASSERT(status == CARMAN_STATUS_END_OF_LIST);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Releases given handle's resources.
 */
static void MultReleaseResource(CARMAN_DESCRIPTOR_HANDLE handle)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	/* assert handle is valid - there are resources to free */
	CU_ASSERT(DescriptorHandle != CARMAN_HANDLE_INVALID);
	status = CARMAN_FreeCollectionsSet(handle);
	CU_ASSERT(status == CARMAN_STATUS_OK);
}

/*****************************************************************************/
/***********************		Callback functions 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
/**
 * @brief A simple callback function that sets the global handle for
 * communication with CARMAN.
 */
static void SimpleCallback(CARMAN_DESCRIPTOR_HANDLE handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SimpleCallback)
	DescriptorHandle = handle;
	ATM_TEST_LOG_REPORT_0("SimpleCallback has been called");
}

/*****************************************************************************/
/***********************		Test functions	 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/**
 * @brief CARMAN has one client and it is CAMPMAN. In order to test it
 * CAMPMAN is shut down, and therefore registration to CARMAN is possible.
 */
static void ShutdownCampman(void)
{
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

	/* Shut down CAMPMAN */
	status = CAMPMAN_RunLevelRequest(E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN,0);
	CU_ASSERT(status == CAMPMAN_STATUS_OK);
	status = DPE_RunLevelRequest(E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN,0);
	CU_ASSERT(status == DPE_STATUS_OK);
	/* Move CAMPMAN to INIT state, so shutdown at test 12.99 is done correctly */
	status = CAMPMAN_RunLevelRequest(E_ATM_RUN_LEVEL_REQUEST_STATE_INIT,0);
	CU_ASSERT(status == CAMPMAN_STATUS_ASYNC);
	status = DPE_RunLevelRequest(E_ATM_RUN_LEVEL_REQUEST_STATE_INIT,0);
	CU_ASSERT(status == DPE_STATUS_ASYNC);

}

/*---------------------------------------------------------------------------*/
static void SetupCaAndTpm(void)
{
	ATM_TEST_UTILS_SendCaData(ATM_TEST_UTILS_CA_DATA_TYPE_1);
	ATM_TEST_UTILS_SendTPM(ATM_TEST_UTILS_TPM_TYPE_1);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Register to CARMAN as a client, waiting for campaigns.
 */
static void RegisterToCarman(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(RegisterToCarman)
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	ATM_TEST_LOG_REPORT_0("Registering to CARMAN");
	status = CARMAN_Register(CARMAN_MODULE_TYPE_CAMPAIGN, SimpleCallback,
			&CarmanClient);
	ATM_TEST_LOG_REPORT_1("CARMAN return handle = %d", CarmanClient);
	ATM_TEST_Time_Delay(1, 0);
	CU_ASSERT(status == CARMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Unregister from CARMAN.
 */
static void UnRegisterFromCarman(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(UnRegisterFromCarman)
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	ATM_TEST_LOG_REPORT_0("Unregistering from CARMAN");
	status = CARMAN_Unregister(CarmanClient);
	ATM_TEST_Time_Delay(3, 0);
	CU_ASSERT(status == CARMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Clones campaign handle. Assumes handle is valid.
 */
static void CloneCampaign(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(CloneCampaign)
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	CU_ASSERT(DescriptorHandle != CARMAN_HANDLE_INVALID);
	ATM_TEST_LOG_REPORT_0("Cloning...");
	status = CARMAN_CloneCollectionSet(DescriptorHandle,&CloneHandle);
	CU_ASSERT(status == CARMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief sends a single campaign payload to CARMAN.
 */
static void SendPayload(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendPayload)
	ATM_TEST_LOG_REPORT_0("Sending Payload to CARMAN");
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_7,false);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief sends a double campaign payload to CARMAN.
 */
static void SendLargePayload(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SendLargePayload)
	ATM_TEST_LOG_REPORT_0("Sending Double Payload to CARMAN");
	ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_6,false);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Release resources for the main client.
 */
static void ReleaseResource(void)
{
	MultReleaseResource(DescriptorHandle);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Release resources for the cloned client.
 */
static void ReleaseResourceClone(void)
{
	MultReleaseResource(CloneHandle);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Parses next collection for main client. Assumes such a collection exists.
 */
static void ParseCollection(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ParseCollection)
	ATM_TEST_LOG_REPORT_0("Parsing Collection");
	MultParseCollection(DescriptorHandle,&collection);
}

/*---------------------------------------------------------------------------*/
static void ParseAndCheckLargeCollection(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ParseAndCheckLargeCollection)
	uint8_t i;
	for(i=10; i>0; i--)
	{
		ATM_TEST_LOG_REPORT_1("Parsing Collection %d",10-i);
		MultParseCollection(DescriptorHandle,&collection);

		CU_ASSERT(collection.m_nCollectionID  == 10000+i-1);

		ATM_TEST_LOG_REPORT_1("Parsing Collection Instance %d",10-i);
		MultParseCollectionInstance(DescriptorHandle,&instance);

		CU_ASSERT(instance.m_nUPID == 100+i-1);

		MultCheckEndOfInstance(DescriptorHandle);
	}
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Parses next collection for cloned client. Assumes such a collection exists.
 */
static void ParseCollectionClone(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ParseCollectionClone)
	ATM_TEST_LOG_REPORT_0("Parsing Clone Collection");
	MultParseCollection(CloneHandle,&collectionClone);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Searches for next collection for main client.
 * Assumes such a collection doesn't exist.
 */
static void CheckEndOfCollection(void)
{
	MultCheckEndOfCollection(DescriptorHandle);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Searches for next collection for cloned client.
 * Assumes such a collection doesn't exist.
 */
static void CheckEndOfCollectionClone(void)
{
	MultCheckEndOfCollection(CloneHandle);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Parses current collection's instance for main client.
 * Assumes only ONE instance exists.
 */
static void ParseCollectionInstance(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ParseCollectionInstance)
	ATM_TEST_LOG_REPORT_0("Parsing Collection Instance");
	MultParseCollectionInstance(DescriptorHandle,&instance);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Parses current collection's instance for cloned client.
 * Assumes only ONE instance exists.
 */
static void ParseCollectionInstanceClone(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ParseCollectionInstanceClone)
	ATM_TEST_LOG_REPORT_0("Parsing Clone Collection Instance");
	MultParseCollectionInstance(CloneHandle,&instanceClone);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Searches for next instance for main client.
 * Assumes such an instance doesn't exist.
 */
static void CheckEndOfInstance(void)
{
	MultCheckEndOfInstance(DescriptorHandle);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Searches for next instance for cloned client.
 * Assumes such an instance doesn't exist.
 */
static void CheckEndOfInstanceClone(void)
{
	MultCheckEndOfInstance(CloneHandle);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the only campaign in the single campaign payload / the first
 * campaign in the double campaign payload was parsed correctly.
 */
static void CheckFirstPayload(void)
{
	/* check that payload was parsed correctly */
	CU_ASSERT(collection.m_nVersion == 0);
	CU_ASSERT(collection.m_nApplicationId == 1);
	CU_ASSERT(collection.m_nCollectionID  == 10000);
	CU_ASSERT(collection.m_nExtensionClassId  == 1);
	CU_ASSERT(collection.m_pExtensionClass != NULL);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the second campaign in the double campaign payload
 * was parsed correctly.
 */
static void CheckSecondPayload(void)
{
	/* check that payload was parsed correctly */
	CU_ASSERT(collection.m_nVersion == 0);
	CU_ASSERT(collection.m_nApplicationId == 1);
	CU_ASSERT(collection.m_nCollectionID  == 10001);
	CU_ASSERT(collection.m_nExtensionClassId  == 1);
	CU_ASSERT(collection.m_pExtensionClass != NULL);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the parsing of the main client and the cloned one
 * were identical.
 */
static void CheckClonePayload(void)
{
	/* check that cloned payload is identical to original */
	CU_ASSERT(collection.m_nVersion == collectionClone.m_nVersion);
	CU_ASSERT(collection.m_nApplicationId == collectionClone.m_nApplicationId);
	CU_ASSERT(collection.m_nCollectionID  == collectionClone.m_nCollectionID);
	CU_ASSERT(collection.m_nExtensionClassId  == collectionClone.m_nExtensionClassId);
	CU_ASSERT(collection.m_pExtensionClass == collectionClone.m_pExtensionClass);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the 1st instance of campaign in the single campaign
 * payload / the first campaign in the double campaign payload was parsed correctly.
 */
static void CheckFirstInstance(void)
{
	/* check that instance was parsed correctly */
	CU_ASSERT(instance.m_nUPID == 100);
	CU_ASSERT(instance.m_nContentDescriptorLength == 21);
	CU_ASSERT(instance.m_pContentDescriptors  != NULL);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the 1st instance of the 2nd campaign in the double campaign
 * payload / the first campaign in the double campaign payload was parsed correctly.
 */
static void CheckSecondFirstInstance(void)
{
	/* check that instance was parsed correctly */
	CU_ASSERT(instance.m_nUPID == 101);
	CU_ASSERT(instance.m_nContentDescriptorLength == 21);
	CU_ASSERT(instance.m_pContentDescriptors  != NULL);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the 2nd instance of campaign in the single campaign payload.
 */
static void CheckSecondInstance(void)
{
	/* check that instance was parsed correctly */
	CU_ASSERT(instance.m_nUPID == 300);
	CU_ASSERT(instance.m_nContentDescriptorLength == 21);
	CU_ASSERT(instance.m_pContentDescriptors  != NULL);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the 3rd instance of campaign in the single campaign payload.
 */
static void CheckThirdInstance(void)
{
	/* check that instance was parsed correctly */
	CU_ASSERT(instance.m_nUPID == 600);
	CU_ASSERT(instance.m_nContentDescriptorLength == 21);
	CU_ASSERT(instance.m_pContentDescriptors  != NULL);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the 4th instance of campaign in the single campaign payload.
 */
static void CheckFourthInstance(void)
{
	/* check that instance was parsed correctly */
	CU_ASSERT(instance.m_nUPID == 900);
	CU_ASSERT(instance.m_nContentDescriptorLength == 21);
	CU_ASSERT(instance.m_pContentDescriptors  != NULL);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Check that the instance parsing of the main client and the cloned
 * one were identical.
 */
static void CheckCloneInstance(void)
{
	/* check that clone instance is identical to original */
	CU_ASSERT(instance.m_nUPID == instanceClone.m_nUPID);
	CU_ASSERT(instance.m_nContentDescriptorLength == instanceClone.m_nContentDescriptorLength);
	CU_ASSERT(instance.m_pContentDescriptors  == instanceClone.m_pContentDescriptors);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Try to call the parsing function w/o calling the move function.
 * Expect appropriate status.
 */
static void ParseBeforeMove(void)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_ParseCollectionDescriptor(DescriptorHandle,&collection);
	CU_ASSERT(status == CARMAN_STATUS_WRONG_CALLING_ORDER);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Try to call the instance parsing function w/o calling the move function.
 * Expect appropriate status.
 */
static void ParseInstanceBeforeMove(void)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_ParseInstanceDescriptor(DescriptorHandle,&instance);
	CU_ASSERT(status == CARMAN_STATUS_WRONG_CALLING_ORDER);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Try registering to CARMAN as a client using a bad collection type.
 * Expect appropriate status.
 */
static void RegisterBadType(void)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_Register(66, SimpleCallback, &CarmanClient);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
	/* OFR_DBG now that LAST module type is Enum instead of defined to 0x2U comparing to int instead of uint */
	/*
	status = CARMAN_Register(-66, SimpleCallback, &CarmanClient);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
	*/
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Try registering to CARMAN as a client using a NULL pointer to a
 * callback function. Expect appropriate status.
 */
static void RegisterBadCallback(void)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_Register(CARMAN_MODULE_TYPE_CAMPAIGN, NULL, &CarmanClient);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Try unregistering from CARMAN using a bad handle.
 * Expect appropriate status.
 */
static void UnRegisterUsingBadHandle(void)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_Unregister(BadHandle);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Try parsing a collection using a bad handle.
 * Expect appropriate status.
 */
static void ParseCollectionUsingBadHandle(void)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_MoveToNextCollectionDescriptor(BadHandle);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
	status = CARMAN_ParseCollectionDescriptor(BadHandle,&collection);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief Try parsing a collection instance using a bad handle.
 * Expect appropriate status.
 */
static void ParseCollectionInstanceUsingBadHandle(void)
{
	SYSTEM_STATUS status = CARMAN_STATUS_OK;

	status = CARMAN_MoveToNextInstanceDescriptor(BadHandle);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
	status = CARMAN_ParseInstanceDescriptor(BadHandle,&instance);
	CU_ASSERT(status == CARMAN_STATUS_INVALID_PARAMS);
}
/*---------------------------------------------------------------------------*/
static void TestNotInitializedCarman(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestNotInitializedCarman)
	SYSTEM_STATUS status;

	/* unregister before register */
	status = CARMAN_Unregister(1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	/* Resource handle not allocated yet */
	status = CARMAN_GetResourceParams(1, 0x1, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	/* Resource handle not allocated yet */
	status = CARMAN_UpdateResourceUsers(1, true);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_ParseCollectionDescriptor(1, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_ParseInstanceDescriptor(1, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);


}
/*---------------------------------------------------------------------------*/
static void TestErrorsCarman(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestErrorsCarman)
	SYSTEM_STATUS status;
	ATMLIB_MSG msg;

	status = CARMAN_NewModule(CARMAN_MODULE_TYPE_LAST, 1, NULL);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_Register(CARMAN_MODULE_TYPE_LAST, 0x1, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_Register(CARMAN_MODULE_TYPE_CAMPAIGN, NULL, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	/* Exceed Max Clients number - Starts */
	/* MaxCollectionSets = (maxNumCollections * maxNumClients) + MAX_NUM_CLONED_COLLECTIONS */
	/* MaxCollectionSets = (1 * 2) + 5 = 7 */
	status = CARMAN_Unregister(10);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_CloneCollectionSet(10, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_RestartCollectionSet(10);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_FreeClientCollectionSets(10);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_OK);

	status = CARMAN_FreeClientCollectionSets(10);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_OK);

	status = CARMAN_MoveToNextCollectionDescriptor(10);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_ParseCollectionDescriptor(10, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_MoveToNextInstanceDescriptor(10);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_ParseInstanceDescriptor(10, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);	
	/* Exceed Max Clients number - Ends */

	status = CARMAN_RequestCurrentModule(CARMAN_HANDLE_INVALID);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_GetResourceParams(CARMAN_MAX_NUM_RESOURCES, 0x1, 0x1);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_UpdateResourceUsers(CARMAN_MAX_NUM_RESOURCES, true);
	ATM_TEST_CU_CHECK_P(status, CARMAN_STATUS_INVALID_PARAMS);

	msg.msg_class = E_CARMAN_MSG_CLASS_INVALID;
	CARMAN_MGR_HandleMessage(&msg);
}
