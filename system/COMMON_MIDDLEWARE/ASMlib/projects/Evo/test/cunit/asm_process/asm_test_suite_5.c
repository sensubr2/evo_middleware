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
#include "asm_test_vgv.h"
#include "asm_playlist.h"
#include "asm_deviceman.h"
#include "vgc_api.h"



/******************************************************************************\
  \Definitions
\******************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static MCM_MEDIACONN_HANDLE  mconHandle = 0U;
static SYSTEMLOCATOR_Handle	SrcLoc = SYSTEMLOCATOR_ILLEGAL_HANDLE;
static SYSTEMLOCATOR_Handle	DestLoc = SYSTEMLOCATOR_ILLEGAL_HANDLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_5(void);
static int asmTestSuiteCleanup_5(void);
static void asmTest5_0(void);
static void asmTest5_1(void);
static void asmTest5_2(void);
static void asmTest5_3(void);
static void asmTest5_4(void);
static void asmTest5_5(void);
static void asmTest5_6(void);
static void asmTest5_7(void);
static void asmTest5_8(void);
static void asmTest5_9(void);
static void asmTest5_10(void);
static void asmTest5_11(void);
static void asmTest5_12(void);
static void asmTest5_13(void);
static void asmTest5_14(void);
static void asmTest5_15(void);
static void asmTest5_16(void);
static void asmTest5_17(void);
static void asmTest5_18(void);
static void asmTest5_19(void);
static void asmTest5_20(void);
static void asmTest5_21(void);
static void asmTest5_22(void);
static void asmTest5_23(void);
static void asmTest5_24(void);
static void asmTest5_25(void);
static void asmTest5_26(void);
static void asmTest5_27(void);
static void asmTest5_28(void);
static void asmTest5_29(void);
static void asmTest5_30(void);
static void asmTest5_31(void);
static void asmTest5_32(void);
static void asmTest5_33(void);
static void asmTest5_34(void);
static void asmTest5_35(void);
static void asmTest5_36(void);
static void asmTest5_37(void);
static void asmTest5_38(void);
static void asmTest5_39(void);
static void asmTest5_40(void);
static void asmTest5_41(void);
static void asmTest5_42(void);

static void ASM_TEST_5_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
	ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID, const void* pUserData);

extern void asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity);


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_5[] = {
	{ "[5.0] Init MCM and ASM session", asmTest5_0 },
	{ "[5.1] Destroy MCM and ASM session", asmTest5_1 },
	{ "[5.2] Disable subscription status", asmTest5_2 },
	{ "[5.3] Enable subscription status", asmTest5_3 },
	{ "[5.4] Create live session 1", asmTest5_4 },
	{ "[5.5] Stop and destroy live session 1", asmTest5_5 },
	{ "[5.6] Set smart card is removed", asmTest5_6 },
	{ "[5.7] Set smart card is inserted", asmTest5_7 },
	{ "[5.8] Notify subscriber config update", asmTest5_8 },
	{ "[5.9] Notify subscriber info update", asmTest5_9 },
	{ "[5.10] Set smart card not paired", asmTest5_10 },
	{ "[5.11] Set smart card paired", asmTest5_11 },
	{ "[5.12] Check only 1 main entry exists", asmTest5_12 },
	{ "[5.13] Check there are not ATM requests", asmTest5_13 },
	{ "[5.14] SFM detects and tries to send rules and splice for spot 1", asmTest5_14 },
	{ "[5.15] SFM detects and tries to send rules and splice for spot 2", asmTest5_15 },
	{ "[5.16] SFM detects and tries to send rules and splice for spot 3", asmTest5_16 },
	{ "[5.17] SFM detects and tries to send rules and splice for spot 4", asmTest5_17 },
	{ "[5.18] Handle ATM request for spot 1", asmTest5_18 },
	{ "[5.19] Handle ATM request for spot 2", asmTest5_19 },
	{ "[5.20] Handle ATM request for spot 3", asmTest5_20 },
	{ "[5.21] Handle ATM request for spot 4", asmTest5_21 },
	{ "[5.22] Check there are two new transitions", asmTest5_22 },
	{ "[5.23] VGC API Init fails", asmTest5_23 },
	{ "[5.24] VGC_API_SubscriberInfo_CreateObject_Status fails", asmTest5_24 },
	{ "[5.25] VGC_API_SubscriberConfig_CreateObject_Status fails", asmTest5_25 },
	{ "[5.26] VGC_API_SubscriberConfig_SetClientNotify_Status fails", asmTest5_26 },
	{ "[5.27] VGC_API_SubscriberInfo_SetClientNotify_Status fails", asmTest5_27 },
	{ "[5.28] VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status fails", asmTest5_28 },
	{ "[5.29] VGC_API_SubscriberConfig_GetRegionBit_Status fails", asmTest5_29 },
	{ "[5.30] Termination fails", asmTest5_30 },
	{ "[5.31] End of error cases", asmTest5_31 },
	{ "[5.32] Check no active session", asmTest5_32 },
	{ "[5.33] Check for active session", asmTest5_33 },
	{ "[5.34] Check there are now four transitions on live1 session", asmTest5_34 },
	{ "[5.35] suspend live1 session", asmTest5_35 },
	{ "[5.36] resume live1 session", asmTest5_36 },
	{ "[5.37] open mcon and attach to live1", asmTest5_37 },
	{ "[5.38] run attached mcon ", asmTest5_38 },
	{ "[5.39] stop attached mcon ", asmTest5_39 },
	{ "[5.40] close mcon and device man", asmTest5_40 },
	{ "[5.41] Set STAR asmlib config file", asmTest5_41 },
	{ "[5.42] Restore original asmlib config file", asmTest5_42 }
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*===========================================================================*/
void ASM_TEST_addSuite_5(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_5, asmTestSuiteCleanup_5); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_5)/sizeof(asmTestSuiteTestsArray_5[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_5[i].pName, asmTestSuiteTestsArray_5[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_5[testNumber].pName, asmTestSuiteTestsArray_5[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_5(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_5(void)
{
	return 0; /* SUCCESS */
}

/*===========================================================================*/
static void asmTest5_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_0");

	ASM_TEST_LOG_FN_ENTRY();

	InitAndRegisterMCM();
	InitASMSession();
	ASM_TEST_TRY (ASM_PLAYLIST_Init());

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void asmTest5_1(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_1");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (ASM_PLAYLIST_Terminate());
	UnregisterAndTermMCM();
	TermASMSession();

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void asmTest5_2(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest5_2");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 0U;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_3(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest5_3");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 1U;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_4(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;

	DIAG_DECLARE_FUNCTION("asmTest5_4");

	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunLive1();
	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetLive1SessionHandle(), ASM_TEST_5_PlaylistUpdateCallback, NULL));
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));

	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE);

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void asmTest5_5(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_5");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetLive1SessionHandle()));

	StopAndDestroyLive1();

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void asmTest5_6(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_6");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_NOT_READY;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_NOT_READY;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_NOT_READY;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_7(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_7");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_OK;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_8(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_8");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_VGV_STUBS_NotifySubscriberConfigUpdate();

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_9(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_9");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_VGV_STUBS_NotifySubscriberInfoUpdate();

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_10(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_10");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberInfo_IsCardPaired = 0U;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_11(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_11");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberInfo_IsCardPaired = 1U;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_12(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;

	DIAG_DECLARE_FUNCTION("asmTest5_12");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

static void asmTest5_13(void)
{
	uint32_t nRequests = 0U;
	DIAG_DECLARE_FUNCTION("asmTest5_13");

	ASM_TEST_LOG_FN_ENTRY();

	nRequests = ASM_ATM_STUB_GetNumOfEvaluateRequests();

	ASM_CHECK_TRUE(nRequests == 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void asmTest5_14(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_14");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void asmTest5_15(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_15");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}
static void asmTest5_16(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_16");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}
static void asmTest5_17(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_17");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(4U));

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(4U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_18(void)
{
	uint32_t nRequests = 0U;
	DIAG_DECLARE_FUNCTION("asmTest5_18");

	ASM_TEST_LOG_FN_ENTRY();

	nRequests = ASM_ATM_STUB_GetNumOfEvaluateRequests();
	ASM_TEST_LOG_LOW_REPORT_1("nRequests %d", nRequests);

	ASM_CHECK_TRUE(nRequests == 1U);

	ASM_ATM_STUB_Notify(1U, 0U);
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_19(void)
{
	uint32_t nRequests = 0U;
	DIAG_DECLARE_FUNCTION("asmTest5_19");

	ASM_TEST_LOG_FN_ENTRY();

	nRequests = ASM_ATM_STUB_GetNumOfEvaluateRequests();

	ASM_CHECK_TRUE(nRequests == 1U);

	ASM_ATM_STUB_Notify(2U, 0U);
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}
/*===========================================================================*/
static void asmTest5_20(void)
{
	uint32_t nRequests = 0U;
	DIAG_DECLARE_FUNCTION("asmTest5_20");

	ASM_TEST_LOG_FN_ENTRY();

	nRequests = ASM_ATM_STUB_GetNumOfEvaluateRequests();

	ASM_CHECK_TRUE(nRequests == 1U);

	ASM_ATM_STUB_Notify(3U, 0U);
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}
/*===========================================================================*/
static void asmTest5_21(void)
{
	uint32_t nRequests = 0U;
	DIAG_DECLARE_FUNCTION("asmTest5_21");

	ASM_TEST_LOG_FN_ENTRY();

	nRequests = ASM_ATM_STUB_GetNumOfEvaluateRequests();

	ASM_CHECK_TRUE(nRequests == 1U);

	ASM_ATM_STUB_Notify(4U, 0U);
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_22(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;

	DIAG_DECLARE_FUNCTION("asmTest5_22");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_Time_Delay(1U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void asmTest5_23(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_23");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_LOG_LOW_REPORT_0("START VGV ERROR CASES");

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_FAIL;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_24(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_24");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_FAIL;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_25(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_25");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_FAIL;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_26(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_26");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_FAIL;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_27(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_27");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_FAIL;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_28(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_28");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_FAIL;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_29(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_29");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_FAIL;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_30(void)
{
	ASM_TEST_STUBS_VGV_TEST_STATUS* vgv_statuses = NULL;

	DIAG_DECLARE_FUNCTION("asmTest5_30");

	ASM_TEST_LOG_FN_ENTRY();

	vgv_statuses = ASM_VGV_STUBS_GetFuncStatuses();

	vgv_statuses->VGC_API_Init_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_Term_Status = VGC_API_STATUS_FAIL;
	vgv_statuses->VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_OK;
	vgv_statuses->VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_OK;

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_31(void)
{
	DIAG_DECLARE_FUNCTION("asmTest5_31");

	ASM_TEST_LOG_FN_ENTRY();
	ASM_TEST_LOG_LOW_REPORT_0("END VGV ERROR CASES");

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_32(void)
{
	bool noSignaling = false;
	
	DIAG_DECLARE_FUNCTION("asmTest5_32");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(SFM_TEST_API_MPEG_CheckNoSignaling(&noSignaling));
	ASM_CHECK_TRUE(noSignaling == true);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_33(void)
{
	bool noSignaling = true;
	
	DIAG_DECLARE_FUNCTION("asmTest5_33");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(SFM_TEST_API_MPEG_CheckNoSignaling(&noSignaling));
	ASM_CHECK_TRUE(noSignaling == false);

	ASM_TEST_LOG_FN_EXIT("end");
}


/*===========================================================================*/
static void asmTest5_34(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;

	DIAG_DECLARE_FUNCTION("asmTest5_34");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_Time_Delay(1U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void asmTest5_35(void)
{

	DIAG_DECLARE_FUNCTION("asmTest5_35");

	ASM_TEST_LOG_FN_ENTRY();

	SuspendLiveSession1();
	ASM_PLAYLIST_Clear(GetLive1SessionHandle());

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_36(void)
{

	DIAG_DECLARE_FUNCTION("asmTest5_36");

	ASM_TEST_LOG_FN_ENTRY();
	ResumeLiveSession1();

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_37(void)
{
	SYSTEMOBJECT_HANDLE Sci_mso_handle;
	uint32_t rules_pid = 1003U;
	uint32_t splice_pid = 1004U;

	DIAG_DECLARE_FUNCTION("asmTest5_37");

	ASM_TEST_LOG_FN_ENTRY();

    ASM_TEST_TRY(ASM_DEVICEMAN_Init());

	ASMTestCreateServiceLocator(1, &SrcLoc);
	ASM_TEST_TRY(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION, &DestLoc));

    ASM_TEST_TRY(ASM_DEVICEMAN_Open(mconHandle,
		                            MCM_MEDIACONN_HANDLE_INVALID,
									MCM_MEDIACONN_TYPE_LIVEVIEWING, SrcLoc, DestLoc));  

	ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&Sci_mso_handle,  rules_pid, splice_pid));
    ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(mconHandle, Sci_mso_handle));

	ASM_TEST_TRY(ASM_SESSION_Attach(GetLive1SessionHandle(), mconHandle ));	

	ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(mconHandle, ASM_DEVICEMAN_ActivityPrepareASM));
    asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_38(void)
{

	DIAG_DECLARE_FUNCTION("asmTest5_38");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(mconHandle));
    asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_39(void)
{

	DIAG_DECLARE_FUNCTION("asmTest5_39");

	ASM_TEST_LOG_FN_ENTRY();
    ASM_TEST_TRY(ASM_DEVICEMAN_Stop(mconHandle));
    asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
                                                    ASM_DEVICEMAN_UNDEF);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_40(void)
{

	DIAG_DECLARE_FUNCTION("asmTest5_40");

	ASM_TEST_LOG_FN_ENTRY();
    ASM_TEST_TRY(ASM_DEVICEMAN_Free(mconHandle, ASM_DEVICEMAN_ActivityPrepareASM));
    asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

   ASM_TEST_TRY(ASM_DEVICEMAN_Close(mconHandle)); 
   ASM_TEST_TRY(ASM_DEVICEMAN_Term());

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest5_41(void)
{
	int  rtn;



	DIAG_DECLARE_FUNCTION("asmTest5_41");
	ASM_TEST_LOG_FN_ENTRY();

	/* backup current config files */
	rtn = rename (STD_CONFIG_NAME, BAK_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_3("backup systemcommon config file %s to %s returned %d ", SYSTEMCOMMON_CFG_FILE, BCK_SYSTEMCOMMON_CONFIG_FILE, rtn);
	ASM_CHECK_TRUE(rtn==0);

	(void)unlink(STD_CONFIG_NAME);

	/* set STAR config files */
	rtn = rename (STAR_CONFIG_NAME, STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("rename asm star config returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

	ASM_TEST_LOG_FN_EXIT("end");
}


/*===========================================================================*/
static void asmTest5_42(void)
{
	int  rtn;


	DIAG_DECLARE_FUNCTION("asmTest5_42");
	ASM_TEST_LOG_FN_ENTRY();

	rtn = rename (STD_CONFIG_NAME, STAR_CONFIG_NAME);

	ASM_TEST_LOG_LOW_REPORT_1("rename asmlib config to STAR file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

	(void)unlink(STD_CONFIG_NAME);

	/* restore backed-up config files */
	rtn = rename (BAK_CONFIG_NAME, STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("restore asm config file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

	ASM_TEST_LOG_FN_EXIT("end");
}


/*===========================================================================*/
static void ASM_TEST_5_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									   ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									   ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									   const void* pUserData)
{
}
