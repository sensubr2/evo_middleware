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
#include "asm_test_debug.h"
#include "asm_test_suites.h"
#include "asm_test_utils.h"
#include "asm_test_common.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_record_info.h"
#include "asm_test_msm.h"
#include "asm_test_mfs.h"
#include "asm_session.h"
#include "asm_playlist.h"
#include "systemobject_mssi.h"
#include "systemobject_sci.h"
#include "tuner.h"
#include "asm_deviceman.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

typedef struct ASM_TEST10_ACTIVITY_RESPONSE_DATA_TAG_
{
  MCM_MEDIACONN_ACTIVITY_TYPE activity_type;
  ASM_DEVICEMAN_Activity activity;
} ASM_TEST10_ACTIVITY_RESPONSE_DATA;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_10(void);
static int asmTestSuiteCleanup_10(void);

static void asmTest10_0(void);
static void asmTest10_1(void);
static void asmTest10_2(void);
static void asmTest10_3(void);
static void asmTest10_4(void);
static void asmTest10_5(void);
static void asmTest10_6(void);
static void asmTest10_7(void);
static void asmTest10_8(void);
static void asmTest10_9(void);
static void asmTest10_10(void);
static void asmTest10_11(void);
static void asmTest10_12(void);
static void asmTest10_13(void);
static void asmTest10_14(void);
static void asmTest10_15(void);
static void asmTest10_16(void);
static void asmTest10_17(void);
static void asmTest10_18(void);
static void asmTest10_19(void);
static void asmTest10_20(void);
static void asmTest10_21(void);

static void asmTest10_99(void);

static void Test10_ClearRbPlayTest(void);
static void Test10_ClearLiveTest(void);

static void Test10_CreateRB(void);
static void Test10_CreateRBPlay(void);
static void Test10_CreateLive(void);
static void Test10_RBPlaylist_Add_S1(void);
static void Test10_RBPlaylist_Add_B2B(void);
static void Test10_RBPlaylist_Add_S3(void);
static void Test10_RBPlaylist_Add_S4(void);
static void Test10_RBPlaylist_S1_OutIndex(void);
static void Test10_RBPlaylist_S1_InIndex(void);
static void Test10_RBPlaylist_S2_InIndex(void);
static void Test10_RBPlaylist_S3_OutIndex(void);
static void Test10_RBPlaylist_S3_InIndex(void);
static void Test10_RBPlaylist_S4_InIndex(void);

static void Test10_exceptionUpdate_SSI(void);
static void Test10_exceptionUpdate_MSSI(uint32_t mssiReason);
static void Test10_exceptionUpdate_SCI(uint32_t serviceStatus);
static void Test10_exceptionUpdate_SCI_withUpdates(uint32_t serviceStatus);

static void Test10_exceptionUpdateWrongType(void);
static void Test10_exceptionUpdateFailure_SSI(void);
static void Test10_exceptionUpdateFailure1_MSSI(void);
static void Test10_exceptionUpdateFailure2_MSSI(void);
static void Test10_exceptionUpdateFailure1_SCI(void);
static void Test10_exceptionUpdateFailure2_SCI(void);

static void Test10_MCM_StopFree(void);
static void Test10_MCM_StopFree_withUpdates(void);
static void Test10_MCM_PrepareRun(void);

static void Test10_RbPlay_VerifySkipped_S1(void);
static void Test10_RbPlay_VerifyNotSkipped_S1(void);
static void Test10_RbPlay_VerifyByPositionFail_S1(void);
static void Test10_RbPlay_VerifyByPositionFail_S3(void);
static void Test10_RbPlay_VerifyByPositionFail_S4(void);
static void Test10_RbPlay_VerifyByPositionFail_M2(void);
static void Test10_RbPlay_VerifyByPositionSucceed_S1(void);
static void Test10_RbPlay_VerifyByPositionSucceed_M4(void);
static void Test10_Live_VerifyStartingEntry_M2(void);
static void Test10_Live_VerifyStartingEntry_S3(void);


static void TEST10_FetchListener(ASM_COMMON_SESSION_HANDLE hSession,
								 ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus,
								 SYSTEM_STATUS nStatus,
								 ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
								 const void* pUserData);

static void TEST10_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									  const void* pUserData);

static void TEST10_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity);

/*===========================================================================
Test cases  
===========================================================================*/
/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_10[] = {

	{ "[10.0] Init MCM and ASM", asmTest10_0 },
    { "[10.1] RB connection, exception before SA: signal loss ", asmTest10_1 },
	{ "[10.2] RB connection, exception before SA: RASP overflow", asmTest10_2 },
	{ "[10.3] RB connection, exception before SA: demux overflow", asmTest10_3 },
	{ "[10.4] RB connection, exception before SA: invalid PAT", asmTest10_4 },
	{ "[10.5] RB connection, exception before SA: invalid PMT", asmTest10_5 },
	{ "[10.6] RB connection, exception before SA: invalid service in PAT", asmTest10_6 },
	{ "[10.7] RB + RB playback, exception before SA: invalid TS", asmTest10_7 },

	{ "[10.8] RB + RB playback, exception before SA: signal loss ", asmTest10_8 },

	/*{ "[10.9] RB + RB playback, signal loss update after MC stop, SA not skipped", asmTest10_9 },not valid test because*/

	{ "[10.10] RB connection, exception before SA, check live inheritance", asmTest10_10 },
	{ "[10.11] RB connection, B2B: exception inside first SA, check live inheritance", asmTest10_11 },

	{ "[10.12] RB connection, B2B: exception inside second SA, check live inheritance", asmTest10_12 },

	{ "[10.13] RB connection, B2B: exception in both SAs, check live inheritance", asmTest10_13 },
	{ "[10.14] RB connection, B2B: exception recovered before third SA, live inheritance before index", asmTest10_14 },
	{ "[10.15] RB connection, B2B: exception recovered before third SA, live inheritance after index", asmTest10_15 },
	{ "[10.16] fetchByPosition inside exception, no start offset", asmTest10_16 },
	{ "[10.17] fetchByPosition inside exception, no end offset ", asmTest10_17 },
	{ "[10.18] fetchByPosition inside exception, no start and end offsets", asmTest10_18 },
	{ "[10.19] more than one exception, check for correct nearest ", asmTest10_19 },

	/*{ "[10.20] fetchByPosition inside multiple exceptions ", asmTest10_20 },tbd-not correct test*/

	{ "[10.21] invalid MCM system object updates ", asmTest10_21 },

	{ "[10.99] Terminate MCM and ASM", asmTest10_99 }
};



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
void ASM_TEST_addSuite_10(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_10, asmTestSuiteCleanup_10); 
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_10)/sizeof(asmTestSuiteTestsArray_10[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_10[i].pName, asmTestSuiteTestsArray_10[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_10[testNumber].pName, asmTestSuiteTestsArray_10[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_10(void)
{
	ASM_MSM_STUBS_Init();
	return 0; /* SUCCESS */
}

/*===========================================================================*/
static int asmTestSuiteCleanup_10(void)
{
	return 0; /* SUCCESS */
}


/*===========================================================================*/
static void asmTest10_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_0");

	ASM_TEST_LOG_FN_ENTRY();

	InitAndRegisterMCM();
	InitASMSession();
	ASM_PLAYLIST_Init();
	return;
}

/*===========================================================================*/
static void asmTest10_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_99");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (ASM_PLAYLIST_Terminate());
	UnregisterAndTermMCM();
	TermASMSession();
	return;
}

/*===========================================================================*/
static void Test10_ClearRbPlayTest(void)
{
	DIAG_DECLARE_FUNCTION("Test10_ClearRbPlayTest");
	ASM_TEST_LOG_FN_ENTRY();

	AsmMsmStubsResetRecordPosition();
	StopAndDestroyRecord1();	
	ASM_TEST_Time_Delay(1U);

	StopAndDestroyRbPlayback1();
	ASM_TEST_Time_Delay(1U);

	return;
}

/*===========================================================================*/
static void Test10_ClearLiveTest(void)
{
	DIAG_DECLARE_FUNCTION("Test10_ClearLiveTest");
	ASM_TEST_LOG_FN_ENTRY();

	StopAndDestroyRecord1();
	ASM_TEST_Time_Delay(1U);

	StopAndDestroyLive1();
	ASM_TEST_Time_Delay(1U);

	return;
}

/*===========================================================================*/
static void TEST10_FetchListener(ASM_COMMON_SESSION_HANDLE hSession,
							     ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus,
							     SYSTEM_STATUS nStatus,
							     ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
							     const void* pUserData)
{
	ASM_TEST_FETCH_LISTENER_MSG msg;

	DIAG_DECLARE_FUNCTION("TEST10_FetchListener");

	msg.m_hSession = hSession;
	msg.m_eFetchStatus = eFetchStatus;
	msg.m_nStatus = nStatus;
	msg.m_nCurrentEntryID = nCurrentEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED,(void*)&msg, sizeof(msg)));
}

/*===========================================================================*/
static void TEST10_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									  const void* pUserData)
{
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;

	DIAG_DECLARE_FUNCTION("TEST10_PlaylistUpdateCallback");
	ASM_TEST_LOG_FN_ENTRY();

	msg.m_hSession = hSession;
	msg.m_nBeforeTransitionEntryID = nBeforeTransitionEntryID;
	msg.m_nAfterTransitionEntryID = nAfterTransitionEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(
								ASM_TEST_asyncEventQueue_getQueue(),
								ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED,
								(void*)&msg, sizeof(msg)));
}


/*===========================================================================*/
static void TEST10_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity)
{
	ASM_TEST10_ACTIVITY_RESPONSE_DATA activity_response_data;
	DIAG_DECLARE_FUNCTION("TEST10_RequestMCMActivityNotification");
  
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
										sizeof(activity_response_data), &activity_response_data);
								  
	CU_ASSERT_EQUAL_FATAL(activity_response_data.activity,activity);
	CU_ASSERT_EQUAL_FATAL(activity_response_data.activity_type, activity_type);
	ASM_TEST_LOG_LOW_REPORT_2("received notification of activity response. activity_type = %d, activity = %d\n", 
    activity_type, activity);
}

/*===========================================================================*/
static void Test10_CreateRB(void)
{
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("Test10_CreateRB");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	nPositionOffset = i32_to_xint64_t(0, 29000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

	ASM_TEST_TRY(ASM_SESSION_SetRBSupport(GetRecord1SessionHandle(), true));
}

/*===========================================================================*/
static void Test10_CreateRBPlay(void)
{
	DIAG_DECLARE_FUNCTION("Test10_CreateRBPlay");
	ASM_TEST_LOG_FN_ENTRY();

	CreateRbPlayback1();
	ASM_CHECK_TRUE(GetRbPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
}

/*===========================================================================*/
static void Test10_CreateLive(void)
{
	DIAG_DECLARE_FUNCTION("Test10_CreateLive");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunLive1();
	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
}


/*===========================================================================*/
static void Test10_RBPlaylist_Add_S1(void)
{
	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_Add_S1");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	AsmMsmStubsSetAndKeepRecordPosition(22000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_Delay(1U);
}


/*===========================================================================*/
static void Test10_RBPlaylist_Add_S2(void)
{
	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_Add_S2");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_Delay(1U);
}


/*===========================================================================*/
static void Test10_RBPlaylist_Add_S3(void)
{
	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_Add_S3");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_Delay(1U);
}

/*===========================================================================*/
static void Test10_RBPlaylist_Add_S4(void)
{
	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_Add_S4");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(4U));

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(4U));
	ASM_TEST_Time_Delay(1U);
}

/*===========================================================================*/
static void Test10_RBPlaylist_S1_OutIndex(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_S1_OutIndex");
	ASM_TEST_LOG_FN_ENTRY();

	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
}

/*===========================================================================*/
static void Test10_RBPlaylist_S1_InIndex(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_S1_InIndex");
	ASM_TEST_LOG_FN_ENTRY();

	/* in-out index of S1, S2 */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void Test10_RBPlaylist_S2_InIndex(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_S2_InIndex");
	ASM_TEST_LOG_FN_ENTRY();

	/* send in index for S2 */
	nPosition = i32_to_xint64_t(0, 90000);
	nPacketNumber = i32_to_xint64_t(0, 4500000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void Test10_RBPlaylist_S3_OutIndex(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_S3_OutIndex");
	ASM_TEST_LOG_FN_ENTRY();

	/* send in index for S2 */
	nPosition = i32_to_xint64_t(0, 120000);
	nPacketNumber = i32_to_xint64_t(0, 6000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void Test10_RBPlaylist_S3_InIndex(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_S3_InIndex");
	ASM_TEST_LOG_FN_ENTRY();

	/* send in index for S2 */
	nPosition = i32_to_xint64_t(0, 150000);
	nPacketNumber = i32_to_xint64_t(0, 9000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void Test10_RBPlaylist_S4_InIndex(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("Test10_RBPlaylist_S4_InIndex");
	ASM_TEST_LOG_FN_ENTRY();

	/* send in index for S2 */
	nPosition = i32_to_xint64_t(0, 210000);
	nPacketNumber = i32_to_xint64_t(0, 7500000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
}


/*===========================================================================*/
static void Test10_exceptionUpdate_SSI(void)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMOBJECT_HANDLE ssiHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdate_SSI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SSI, &ssiHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	msoStatus = SYSTEMOBJECT_SetInteger(ssiHandle, SYSTEMOBJECT_SSI_PROPID_I_LOCKED, 0U);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), ssiHandle));
}

/*===========================================================================*/
static void Test10_exceptionUpdate_MSSI(uint32_t mssiReason)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
	SYSTEMOBJECT_HANDLE mssiHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdate_MSSI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSSI, &mssiHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

    msoStatus = SYSTEMOBJECT_SetInteger(mssiHandle, 
										SYSTEMOBJECT_MSSI_PROPID_I_TYPE, 
										SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

    msoStatus = SYSTEMOBJECT_SetInteger(mssiHandle, 
										SYSTEMOBJECT_MSSI_PROPID_I_REASON,
										mssiReason);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), mssiHandle));
}

/*===========================================================================*/
static void Test10_exceptionUpdate_SCI(uint32_t serviceStatus)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
	SYSTEMOBJECT_HANDLE sciHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdate_SCI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &sciHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

    msoStatus = SYSTEMOBJECT_SetInteger(sciHandle, 
										SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, 
										serviceStatus);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), sciHandle));
}

/*===========================================================================*/
static void Test10_exceptionUpdateWrongType(void)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMOBJECT_HANDLE casiHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdateWrongType");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_CASI, &casiHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), casiHandle));
}


/*===========================================================================*/
static void Test10_exceptionUpdateFailure_SSI(void)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMOBJECT_HANDLE ssiHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdateFailure_SSI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SSI, &ssiHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	msoStatus = SYSTEMOBJECT_SetInteger(ssiHandle, 0xFFFFFFFEU, 0U);

	ASM_TEST_FAILURE(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), ssiHandle));
}

/*===========================================================================*/
static void Test10_exceptionUpdateFailure1_MSSI(void)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
	SYSTEMOBJECT_HANDLE mssiHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdateFailure1_MSSI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSSI, &mssiHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	ASM_TEST_FAILURE(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), mssiHandle));
}


/*===========================================================================*/
static void Test10_exceptionUpdateFailure2_MSSI(void)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
	SYSTEMOBJECT_HANDLE mssiHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdateFailure2_MSSI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSSI, &mssiHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

    msoStatus = SYSTEMOBJECT_SetInteger(mssiHandle, 
										SYSTEMOBJECT_MSSI_PROPID_I_TYPE, 
										SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

    msoStatus = SYSTEMOBJECT_SetInteger(mssiHandle, 
										SYSTEMOBJECT_MSSI_PROPID_I_REASON,
										0xFFFFFFFEU);

	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), mssiHandle));

}

/*===========================================================================*/
static void Test10_exceptionUpdateFailure1_SCI(void)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
	SYSTEMOBJECT_HANDLE sciHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdateFailure1_SCI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &sciHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	ASM_TEST_FAILURE(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), sciHandle));
}

/*===========================================================================*/
static void Test10_exceptionUpdateFailure2_SCI(void)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
	SYSTEMOBJECT_HANDLE sciHandle;

	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdateFailure2_SCI");
	ASM_TEST_LOG_FN_ENTRY();

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &sciHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

    msoStatus = SYSTEMOBJECT_SetInteger(sciHandle, 
										SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, 
										0xFFFFFFFEU);
    
	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), sciHandle));
}

/*===========================================================================*/
static void Test10_exceptionUpdate_SCI_withUpdates(uint32_t serviceStatus)
{
    SYSTEM_STATUS msoStatus = SYSTEMOBJECT_STATUS_NOT_OK;
	SYSTEMOBJECT_HANDLE				sciHandle;
	ASM_TEST_PLAYLIST_UPDATED_MSG	msg;
	ASM_COMMON_PLAYLIST_ENTRY_INFO	info;
	
	DIAG_DECLARE_FUNCTION("Test10_exceptionUpdate_SCI_withUpdates");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), TEST10_PlaylistUpdateCallback, NULL));

    msoStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &sciHandle);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

    msoStatus = SYSTEMOBJECT_SetInteger(sciHandle, 
										SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, 
										serviceStatus);
    CU_ASSERT_EQUAL(msoStatus, SYSTEMOBJECT_STATUS_OK);

	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(GetRecord1McConnection(), sciHandle));

	/* get transition from main to skipped SA */
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	/* transition from skipped SA to main */
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetRbPlay1SessionHandle()));
}

/*===========================================================================*/
static void Test10_MCM_StopFree(void)
{
	DIAG_DECLARE_FUNCTION("Test10_MCM_StopFree");
	ASM_TEST_LOG_FN_ENTRY();

	StopRecord1();
}

/*===========================================================================*/
static void Test10_MCM_StopFree_withUpdates(void)
{
	ASM_TEST_PLAYLIST_UPDATED_MSG	msg;
	ASM_COMMON_PLAYLIST_ENTRY_INFO	info;

	DIAG_DECLARE_FUNCTION("Test10_MCM_StopFree_withUpdates");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), TEST10_PlaylistUpdateCallback, NULL));

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(GetRecord1McConnection()));

	/* get transition from main to skipped SA */
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);
	printf("Nurit: got SA skipped = %d \n", info.m_EntryData.m_bSkipped);

	/* transition from skipped SA to main */
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	printf("Nurit: got transition to main \n");

	TEST10_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP, ASM_DEVICEMAN_UNDEF);

	ASM_TEST_TRY(ASM_DEVICEMAN_Free(GetRecord1McConnection(), ASM_DEVICEMAN_ActivityPrepareASM));
	TEST10_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE, ASM_DEVICEMAN_ActivityPrepareASM);

	AsmMsmStubsCallCloseListenerClbk();
    AsmMsmStubsCallRaspFreeListenerClbk();

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetRbPlay1SessionHandle()));
}

/*===========================================================================*/
static void Test10_MCM_PrepareRun(void)
{
	DIAG_DECLARE_FUNCTION("Test10_MCM_PrepareRun");
	ASM_TEST_LOG_FN_ENTRY();

	PrepareAndRunRecord1();
}

/*===========================================================================*/
static void Test10_RbPlay_VerifySkipped_S1(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifySkipped_S1");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 0);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);

	/* skipped SA */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), transition.m_AfterTransitionEntryData.m_nEntryId, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	entryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	entryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	return;
}


/*===========================================================================*/
static void Test10_Live_VerifyStartingEntry_M2(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID	nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO	info;
	bool							bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO		transition;

	DIAG_DECLARE_FUNCTION("Test10_Live_VerifyStartingEntry_M2");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(), nEntryID, &bTrasitionIsValid, &transition));

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), transition.m_BeforeTransitionEntryData.m_nEntryId, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	return;
}

/*===========================================================================*/
static void Test10_Live_VerifyStartingEntry_S3(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID	nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO	info;
	bool							bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO		transition;

	DIAG_DECLARE_FUNCTION("Test10_Live_VerifyStartingEntry_S3");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(), nEntryID, &bTrasitionIsValid, &transition));

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyNotSkipped_S1(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	xint64_t							nPacketNumber = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyNotSkipped_S1");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 0);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), transition.m_AfterTransitionEntryData.m_nEntryId, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == false);

	entryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_Time_Delay(22U);

	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);

	AsmMsmStubsSetRaspData(nPositionOffset, nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));
#if 0
    /* in this case when MCM_Stop arrives before exception object */
	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	entryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));
#endif
	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyByPositionFail_S1(void)
{
	SYSTEM_STATUS						status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	bool								trasitionIsValid;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyByPositionFail_S1");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 200000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 40000);

	status = ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL);

	ASM_CHECK_TRUE(status == ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);
	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	/* prev nearest is first main */
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));
	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	/* next nearest is next main */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetRbPlay1SessionHandle(),entryID,
												&trasitionIsValid, &transition));
	ASM_CHECK_TRUE(trasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), transition.m_BeforeTransitionEntryData.m_nEntryId, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyByPositionFail_S3(void)
{
	SYSTEM_STATUS						status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	xint64_t							nVerifyOffset = i64zero;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyByPositionFail_S3");
	ASM_TEST_LOG_FN_ENTRY();


	nPositionOffset = i32_to_xint64_t(0, 140000);

	status = ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL);

	ASM_CHECK_TRUE(status == ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);
	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	/* prev nearest is M2 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	nVerifyOffset = i32_to_xint64_t(0, 90000);
	ASM_CHECK_TRUE(xint64_t_cmp(&(info.m_InPoint.m_nOffset), &nVerifyOffset) == 0);

	/* next nearest is last main, M3 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyByPositionFail_M2(void)
{
	SYSTEM_STATUS						status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	xint64_t							nVerifyOffset = i64zero;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyByPositionFail_M2");
	ASM_TEST_LOG_FN_ENTRY();


	nPositionOffset = i32_to_xint64_t(0, 100000);

	status = ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL);

	ASM_CHECK_TRUE(status == ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);
	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	/* prev nearest is M2 itself */
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	nVerifyOffset = i32_to_xint64_t(0, 90000);
	ASM_CHECK_TRUE(xint64_t_cmp(&(info.m_InPoint.m_nOffset), &nVerifyOffset) == 0);

	/* next nearest is last main, M3 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyByPositionFail_S4(void)
{
	SYSTEM_STATUS						status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	xint64_t							nVerifyOffset = i64zero;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyByPositionFail_S4");
	ASM_TEST_LOG_FN_ENTRY();


	nPositionOffset = i32_to_xint64_t(0, 200000);

	status = ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL);

	ASM_CHECK_TRUE(status == ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);
	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	/* prev nearest is M3 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	ASM_CHECK_TRUE(xint64_t_cmp(&(info.m_InPoint.m_nOffset), &nVerifyOffset) == 0);

	/* next nearest is last main, M4 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyByPositionSucceed_S1(void)
{
	SYSTEM_STATUS						status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID		foundEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyByPositionSucceed_S1");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 40000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	foundEntryID = entryID;

	/* prev nearest is the found entry */
	ASM_TEST_TRY(ASMLIB_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(entryID == foundEntryID);

	/* next nearest is the found entry */
	ASM_TEST_TRY(ASMLIB_PLAYLIST_GetNextEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(entryID == foundEntryID);
	return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyByPositionFail_M4(void)
{
    SYSTEM_STATUS						status = ASM_COMMON_PLAYLIST_STATUS_OK;
    ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
    ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
    ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
    xint64_t							nPositionOffset = i64zero;
    xint64_t							nVerifyOffset = i64zero;

    DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyByPositionFail_M4");
    ASM_TEST_LOG_FN_ENTRY();


    nPositionOffset = i32_to_xint64_t(0, 300000);

    status = ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
        nPositionOffset, TEST10_FetchListener,
        &eFetchStatus, &entryID, NULL);

    ASM_CHECK_TRUE(status == ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);
    ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

    /* prev nearest is M4 itself */
    ASM_TEST_TRY(ASM_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
    ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

    ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
    ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
    ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
    ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);

    return;
}

/*===========================================================================*/
static void Test10_RbPlay_VerifyByPositionSucceed_M4(void)
{
	SYSTEM_STATUS						status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID		foundEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("Test10_RbPlay_VerifyByPositionSucceed_M4");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 300000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 250000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, TEST10_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	foundEntryID = entryID;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												TEST10_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	/* prev nearest is the found entry */
	ASM_TEST_TRY(ASMLIB_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(entryID == foundEntryID);

	/* next nearest is the found entry */
	ASM_TEST_TRY(ASMLIB_PLAYLIST_GetNextEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
	ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(entryID == foundEntryID);
	return;
}

/*===========================================================================*/
static void asmTest10_1(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_1");
	ASM_TEST_LOG_FN_ENTRY();

	/* SSI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	Test10_CreateRBPlay();
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_2(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_2");
	ASM_TEST_LOG_FN_ENTRY();

	/* MSSI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_MSSI(SYSTEM_EXCEPTION_TYPE_RASP_OVERFLOW);
	Test10_MCM_StopFree();
	Test10_CreateRBPlay();
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_3(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_3");
	ASM_TEST_LOG_FN_ENTRY();

	/* MSSI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_MSSI(SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW);
	Test10_MCM_StopFree();
	Test10_CreateRBPlay();
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_4(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_4");
	ASM_TEST_LOG_FN_ENTRY();

	/* SCI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_MCM_StopFree();
	Test10_exceptionUpdate_SCI(SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_PROGRAM_ASSOCIATIONS);
	Test10_CreateRBPlay();
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_5(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_5");
	ASM_TEST_LOG_FN_ENTRY();

	/* SCI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_MCM_StopFree();
	Test10_exceptionUpdate_SCI(SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_SERVICE_MAP);
	Test10_CreateRBPlay();
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_6(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_6");
	ASM_TEST_LOG_FN_ENTRY();

	/* SCI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_MCM_StopFree();
	Test10_exceptionUpdate_SCI(SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_SERVICE_PROGRAM_ASSOCIATION);
	Test10_CreateRBPlay();
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_7(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_7");
	ASM_TEST_LOG_FN_ENTRY();

	/* SCI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_MCM_StopFree();
	Test10_exceptionUpdate_SCI_withUpdates(SYSTEMOBJECT_SCI_SERVICE_STATUS_INVALID_TS);
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_8(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_8");
	ASM_TEST_LOG_FN_ENTRY();

	/* SSI exception  |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree_withUpdates();
	Test10_RbPlay_VerifySkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_9(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_9");
	ASM_TEST_LOG_FN_ENTRY();

	/* SSI exception wrong order |--M1-[-|--S1--|--M2--  */

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_MCM_StopFree();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_PrepareRun();
	Test10_RbPlay_VerifyNotSkipped_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_10(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_10");
	ASM_TEST_LOG_FN_ENTRY();

	/* --M1--|-[-S1-]-|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_RBPlaylist_S1_OutIndex();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	Test10_MCM_PrepareRun();
	Test10_CreateLive();
	Test10_Live_VerifyStartingEntry_M2();
	Test10_ClearLiveTest();
}

/*===========================================================================*/
static void asmTest10_11(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_11");
	ASM_TEST_LOG_FN_ENTRY();

	/* B2B: SSI exception in first SA  |--M1--|-[--S1-]-|--S2--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_RBPlaylist_S1_OutIndex();
    Test10_RBPlaylist_Add_S2();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	Test10_MCM_PrepareRun();
	Test10_RBPlaylist_S1_InIndex();
	Test10_CreateLive();
	Test10_Live_VerifyStartingEntry_M2();
	Test10_ClearLiveTest();
}

/*===========================================================================*/
static void asmTest10_12(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_12");
	ASM_TEST_LOG_FN_ENTRY();

	/* B2B: SSI exception in second SA |--M1--|--S1--|-[-]-S2--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_RBPlaylist_S1_OutIndex();
    Test10_RBPlaylist_Add_S2();
	Test10_RBPlaylist_S1_InIndex();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	Test10_MCM_PrepareRun();
	Test10_CreateLive();
	Test10_Live_VerifyStartingEntry_M2();
	Test10_ClearLiveTest();
}


/*===========================================================================*/
static void asmTest10_13(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_13");
	ASM_TEST_LOG_FN_ENTRY();

	/* B2B: SSI exception in both |--M1--|-[-S1--|--]-S2--|--M2--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_RBPlaylist_S1_OutIndex();
    Test10_RBPlaylist_Add_S2();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	Test10_MCM_PrepareRun();
	Test10_RBPlaylist_S2_InIndex();
	Test10_CreateLive();
	Test10_Live_VerifyStartingEntry_M2();
	Test10_ClearLiveTest();
}

/*===========================================================================*/
static void asmTest10_14(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_14");
	ASM_TEST_LOG_FN_ENTRY();

	/* B2B: exception recovered before third SA, live inheritance before index 
                                 X    
	|--M1--|-[-S1--|--S2--|-]-M2-|--S3--|--M3--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_RBPlaylist_S1_OutIndex();
    Test10_RBPlaylist_Add_S2();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	Test10_MCM_PrepareRun();
	Test10_RBPlaylist_Add_S3();
	Test10_CreateLive();
	Test10_Live_VerifyStartingEntry_M2();
	Test10_ClearLiveTest();
}

/*===========================================================================*/
static void asmTest10_15(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_15");
	ASM_TEST_LOG_FN_ENTRY();

	/* B2B: exception recovered before third SA, live inheritance after index 
	                             V  
	|--M1--|-[-S1--|--S2--|-]-M2-|--S3--|--M3--  */

	Test10_CreateRB();
	Test10_RBPlaylist_Add_S1();
	Test10_RBPlaylist_S1_OutIndex();
    Test10_RBPlaylist_Add_S2();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();
	Test10_RBPlaylist_Add_S3();
	Test10_RBPlaylist_S3_OutIndex();
	Test10_CreateLive();
	Test10_Live_VerifyStartingEntry_S3();
	Test10_ClearLiveTest();
}

/*===========================================================================*/
static void asmTest10_16(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_16");
	ASM_TEST_LOG_FN_ENTRY();

	/* fetchByPosition inside exception 
	        x       v                
	|--M1-[-|--S1-]-|--M2--- */

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();
	ASM_TEST_Time_Delay(30U);
	Test10_RBPlaylist_S1_InIndex();

	Test10_RbPlay_VerifyByPositionFail_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_17(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_17");
	ASM_TEST_LOG_FN_ENTRY();

	/* fetchByPosition inside exception 
	       v        x                
	|--M1--|-[--S1--|-]-M2--- */

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_RBPlaylist_S1_OutIndex();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();

	Test10_RbPlay_VerifyByPositionSucceed_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_18(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_18");
	ASM_TEST_LOG_FN_ENTRY();

	/* fetchByPosition inside exception 
	        x        x                
	|--M1-[-|-[--S1--|-]-M2--- */

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();

	Test10_RbPlay_VerifyByPositionFail_S1();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_19(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_19");
	ASM_TEST_LOG_FN_ENTRY();

	/* fetchByPosition inside multiple exceptions
	        x      x       v       x       x
	|--M1-[-|--S1--|--S2-]-|--M2-[-|--S3-]-|--M3-- */

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_SSI();
    Test10_RBPlaylist_Add_S2();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();
	ASM_TEST_Time_Delay(30U);
	Test10_RBPlaylist_S2_InIndex();
	Test10_RBPlaylist_Add_S3();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();

	Test10_RbPlay_VerifyByPositionFail_S1();
	Test10_RbPlay_VerifyByPositionFail_S3();
	Test10_RbPlay_VerifyByPositionFail_M2();
	Test10_ClearRbPlayTest();
}

/*===========================================================================*/
static void asmTest10_20(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_20");
	ASM_TEST_LOG_FN_ENTRY();

	/* fetchByPosition inside multiple exceptions
	        x        x       v       x       v       x      v
	|--M1-[-|-[--S1--|--S2-]-|--M2-[-|--S3-]-|--M3-[-|--S4--|--M4--- 

    Expected playlist:
            x        x               x       x     x        x
    |--M1-[-|-[--S1--|--M2-]-------[-|--S3-]-|--M3-[-|--S4--|--M4--- */

	Test10_CreateRB();
	Test10_CreateRBPlay();
    Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
    //Test10_RBPlaylist_Add_S2();
	Test10_MCM_PrepareRun();
	ASM_TEST_Time_Delay(22U);
	Test10_RBPlaylist_S2_InIndex();
	Test10_RBPlaylist_Add_S3();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();
	ASM_TEST_Time_Delay(25U);
	Test10_RBPlaylist_S3_InIndex();
	Test10_RBPlaylist_Add_S4();
	Test10_exceptionUpdate_SSI();
	Test10_MCM_StopFree();
	ASM_TEST_Time_DelayMilli(250U);
	Test10_MCM_PrepareRun();
	ASM_TEST_Time_Delay(25U);
	Test10_RBPlaylist_S4_InIndex();
	
	Test10_RbPlay_VerifyByPositionFail_S1();
	Test10_RbPlay_VerifyByPositionFail_S4();
	Test10_RbPlay_VerifyByPositionFail_M4();
	Test10_ClearRbPlayTest();
}



/*===========================================================================*/
static void asmTest10_21(void)
{
	DIAG_DECLARE_FUNCTION("asmTest10_21");
	ASM_TEST_LOG_FN_ENTRY();

	Test10_CreateRB();
	Test10_CreateRBPlay();
	Test10_RBPlaylist_Add_S1();
	Test10_exceptionUpdateWrongType();
	Test10_exceptionUpdateFailure_SSI();
	Test10_exceptionUpdateFailure1_MSSI();
	Test10_exceptionUpdateFailure2_MSSI();
	Test10_exceptionUpdateFailure1_SCI();
	Test10_exceptionUpdateFailure2_SCI();
	Test10_ClearRbPlayTest();	
}
