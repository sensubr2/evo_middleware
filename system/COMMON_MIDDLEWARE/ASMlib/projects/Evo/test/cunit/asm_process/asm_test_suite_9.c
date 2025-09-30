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
#include "asm_test_vgv.h"
#include "asm_test_suites.h"
#include "asm_test_utils.h"
#include "asm_test_common.h"
#include "asm_playlist.h"
#include "asm_test_msm.h"
#include "asmlib_sd_signaling_info.h"
#include "asm_test_mfs.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

#define ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE (8192U)

#define MAX_TEST_PLAYLIST_ENTRIES  10

#define NOT_EXPECTED_POS			    (ASM_MSM_STUBS_MAX_ASSIGNMENTS-1)

/* verify additional data mask */
#define MASK_VERIFY_DATA_SKIPPED		(0x01)
#define MASK_VERIFY_DATA_VALID_LOCATOR  (0x02)
#define MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL	(0x04) /* indicated that rules not to be sent to evaluation */
#define MASK_VERIFY_DATA_SKIPPED_GAP	(0x08) /* GC-hole skipped */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static uint8_t AsmMsmStubsGlobalBuffer[ASM_MSM_STUBS_MAX_ASSIGNMENTS][ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE];

/* array of additional data mask */
static uint8_t additionalDataArr[MAX_TEST_PLAYLIST_ENTRIES];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_9(void);
static int asmTestSuiteCleanup_9(void);

static void asmTest9_0(void);
static void asmTest9_1(void);
static void asmTest9_2(void);
static void asmTest9_3(void);
static void asmTest9_4(void);
static void asmTest9_5(void);
static void asmTest9_6(void);
static void asmTest9_7(void);
static void asmTest9_8(void);
static void asmTest9_9(void);
static void asmTest9_10(void);
static void asmTest9_11(void);
static void asmTest9_12(void);
static void asmTest9_13(void);
static void asmTest9_14(void);
static void asmTest9_15(void);
static void asmTest9_14a(void);
static void asmTest9_15a(void);
static void asmTest9_16(void);
static void asmTest9_17(void);
static void asmTest9_18(void);
static void asmTest9_19(void);
static void asmTest9_20(void);
static void asmTest9_21(void);
static void asmTest9_22(void);
static void asmTest9_23(void);
static void asmTest9_24(void);

static void asmTest9_99(void);

void ClearTestData(void);

static void ASM_TEST9_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
											ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
											ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
											const void* pUserData);

static void ASM_TEST9_FetchListener(ASM_COMMON_SESSION_HANDLE hSession, 
									ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus,
									SYSTEM_STATUS nStatus,
									ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
									const void* pUserData);

static void ASM_TEST9_CancellationCallback(ASM_COMMON_SESSION_HANDLE hSession, 
											SYSTEM_STATUS nStatus, 
											const void* pUserData);

static void VerifyEntryAdditionalData(ASM_COMMON_PLAYLIST_ENTRY_INFO info,
									  uint8_t			additionalDataMask);

static void VerifyFromPosition_Forward(xint64_t						*nGetByPositionOffset,
                                       uint32_t numOfPositionOffsets,
                                       int32_t							numEntriesFromCurPosForward,
                                       ASM_COMMON_PLAYLIST_ENTRY_ID	*arrEntryTypeCurPosForward,
                                       uint8_t							*arrVerifyAdditionalData);

static void VerifyFromPosition_Backward(xint64_t						*nGetByPositionOffset,
                                        uint32_t numOfPositionOffsets,
                                        int32_t							numEntriesFromCurPosBackward,
                                        ASM_COMMON_PLAYLIST_ENTRY_ID	*arrEntryTypeCurPosBackward,
                                        uint8_t							*arrVerifyAdditionalData);


/*===========================================================================
Test cases MSM stub assignment functions 
===========================================================================*/
static void Test9_1_FromMiddleS1Backward(void);
static void Test9_1_FromBetweenAppendAndS1Backward(void);
static void Test9_1_FromBetweenBOFAndAppendForward(void);
static void Test9_1_FromMiddleS1Forward(void);
static void Test9_1_FromBetweenBOFAppendAndS1Forward(void);
static void Test9_1_FromBetweenBOFAndAppendForward(void);

static void Test9_2_FromMiddleS1Backward(void);
static void Test9_2_FromBetweenAppendAndS1Backward(void);
static void Test9_2_FromBetweenBOFAndAppendForward(void);
static void Test9_2_FromMiddleS1Forward(void);
static void Test9_2_FromBetweenBOFAppendAndS1Forward(void);
static void Test9_2_FromBetweenBOFAndAppendForward(void);

static void Test9_3_FromM1Forward(void);
static void Test9_3_FromM2Backward(void);
static void Test9_3_FromM2Forward(void);
static void Test9_3_FromS1BeforeAppendForward(void);
static void Test9_3_FromS1BeforeAppendBackward(void);
static void Test9_3_FromS1AfterAppendForward(void);
static void Test9_3_FromS1AfterAppendBackward(void);

static void Test9_4_FromS1withAppendForward(void);
static void Test9_4_FromS2Backward(void);
static void Test9_4_FromS2WithAppendBackward(void);
static void Test9_4_FromS1Forward(void);

static void Test9_5_FromS1Forward(void);
static void Test9_5_FromAfterFirstAppendForward(void);
static void Test9_5_FromAfterSecondAppendBackward(void);

static void Test9_6_FromBOFForward(void);
static void Test9_6_FromEOFBackward(void);
static void Test9_6_FromBetweenS1AndAppendForward(void);
static void Test9_6_FromBetweenAppendAndS2Forward(void);
static void Test9_6_FromBetweenAppendAndS2Backward(void);

static void Test9_7_FromBOFForward(void);
static void Test9_7_FromM2Forward(void);
static void Test9_7_FromM2Backward(void);
static void Test9_7_FromBOFBackward(void);

static void Test9_8_FromBOFForward(void);
static void Test9_8_FromM2Backward(void);
static void Test9_8_FromBOFBackward(void);


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_9[] = {
    { "[9.0] Init MCM and ASM", asmTest9_0 },
    { "[9.1] Append before first assignment", asmTest9_1 },
    { "[9.2] More than one append before first assignment", asmTest9_2 },
    { "[9.3] Append inside first assignment", asmTest9_3 },
    { "[9.4] Append inside assignment with b2b", asmTest9_4 },
    { "[9.5] More than one append inside assignment", asmTest9_5 },
    { "[9.6] Append between two assignments", asmTest9_6 },
    { "[9.7] SFRB inside substitution", asmTest9_7 },
    { "[9.8] SFRB assign in effect before BOF", asmTest9_8 },
    { "[9.9] Two GC-holes, assignment after GC2", asmTest9_9 },
    { "[9.10] Two GC-holes, assignment between GC1 and GC2", asmTest9_10 },
    { "[9.11] One GC-hole, assignment before GC1", asmTest9_11 },
    { "[9.12] S1_out before GC1, S1_in lost", asmTest9_12 },
    { "[9.13] S1_in after GC1, S1_out lost", asmTest9_13 },
    { "[9.14] S1 adjacent to GC1 (B2B S1|GC)", asmTest9_14 },
    { "[9.15] GC1 adjacent to S1 (B2B GC|S1)", asmTest9_15 }, 
    { "[9.14a] S1 close (less than 20milli) to GC1 (S1|M|GC)", asmTest9_14a },
    { "[9.15a] GC1 close to S1 (GC|M|S1)", asmTest9_15a }, 
    { "[9.16] Read GC1_out, read GC2_in, merge unknown region between them", asmTest9_16 },
    { "[9.17] Read GC1_out, read S1_in, merge unknown region between them", asmTest9_17 },
    { "[9.18] Read S1_out till EOF, then read from BOF, merge unknown region between them", asmTest9_18 },
    { "[9.19] One GC-hole, append before GC-hole", asmTest9_19 },
    { "[9.20] One GC-hole, append after GC-hole", asmTest9_20 },
    { "[9.21] Set position inside GC-hole - read correct status from MDI", asmTest9_21 },
    { "[9.22] GC-hole starts and ends in the middle of S1", asmTest9_22 },

    /* Test coverage for MID-7432/MID-7445 Append scenarios */
    { "[9.23] Start Playback backward inside APPEND which follows another APPEND", asmTest9_23 },
    { "[9.24] Start Playback forward inside APPEND which follows another APPEND", asmTest9_24 },

    { "[9.99] Terminate MCM and ASM", asmTest9_99 }
};



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
void ASM_TEST_addSuite_9(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_9, asmTestSuiteCleanup_9); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_9)/sizeof(asmTestSuiteTestsArray_9[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_9[i].pName, asmTestSuiteTestsArray_9[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_9[testNumber].pName, asmTestSuiteTestsArray_9[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_9(void)
{
	ASM_MSM_STUBS_Init();
	ASM_MFS_STUBS_Init();
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_9(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/

static void ASM_TEST9_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									 const void* pUserData)
{

	ASM_TEST_PLAYLIST_UPDATED_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST9_PlaylistUpdateCallback");

	msg.m_hSession = hSession;
	msg.m_nBeforeTransitionEntryID = nBeforeTransitionEntryID;
	msg.m_nAfterTransitionEntryID = nAfterTransitionEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
				ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED,
				(void*)&msg,
				sizeof(msg)));
}

/*===========================================================================*/
void ASM_TEST9_FetchListener(ASM_COMMON_SESSION_HANDLE hSession, 
							  ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus, 
							  SYSTEM_STATUS nStatus,
							  ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
							  const void* pUserData)
{
	ASM_TEST_FETCH_LISTENER_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST9_FetchListener");

	msg.m_hSession = hSession;
	msg.m_eFetchStatus = eFetchStatus;
	msg.m_nStatus = nStatus;
	msg.m_nCurrentEntryID = nCurrentEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
				 ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED,
				 (void*)&msg, 
				 sizeof(msg)));
}

/*===========================================================================*/
static void ASM_TEST9_CancellationCallback(ASM_COMMON_SESSION_HANDLE hSession, 
								   SYSTEM_STATUS nStatus, 
								   const void* pUserData)
{
	ASM_TEST_COMPLETION_CLBK_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST9_CancellationCallback");

	msg.m_hSession = hSession;
	msg.m_nStatus = nStatus;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
				ASM_TEST_ASYNC_EVENT_FETCH_CANCELLED,
				(void*)&msg, 
				sizeof(msg)));
}

/*===========================================================================*/
static void asmTest9_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest9_0");
	
	ASM_TEST_LOG_FN_ENTRY();

    AsmMsmStubsClearAssignmentData();
    AsmMsmStubsClearBoundaryParamsData();
    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);
	
	InitAndRegisterMCM();
	InitASMSession();
	ASM_TEST_TRY (ASM_PLAYLIST_Init());
	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

	return;
}

/*===========================================================================*/
static void asmTest9_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest9_99");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (ASM_PLAYLIST_Terminate());
	UnregisterAndTermMCM();
	TermASMSession();
	return;
}

/*===========================================================================*/
void ClearTestData(void)
{
	DIAG_DECLARE_FUNCTION("ClearTestData");

	ASM_TEST_LOG_FN_ENTRY();

	AsmMsmStubsClearAssignmentData();
	AsmMsmStubsClearBoundaryParamsData();
	StopAndDestroyPlayback1();

	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

	ASM_TEST_TRY(ASM_ATM_STUB_CheckAllInstancesReleased());
}


/*===========================================================================*/
static void VerifyEntryAdditionalData(ASM_COMMON_PLAYLIST_ENTRY_INFO info,
									  uint8_t			additionalDataMask)
{
	DIAG_DECLARE_FUNCTION("VerifyEntryAdditionalData");

	ASM_CHECK_TRUE(additionalDataMask != 0U);

	if ((additionalDataMask & MASK_VERIFY_DATA_SKIPPED))
	{
		ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);
	}

	if ((additionalDataMask & MASK_VERIFY_DATA_VALID_LOCATOR))
	{
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	}

}

/*===========================================================================*/
static void VerifyFromPosition_Forward(xint64_t						*nGetByPositionOffset,
                                       uint32_t numOfPositionOffsets,
                                       int32_t							numEntriesFromCurPosForward,
                                       ASM_COMMON_PLAYLIST_ENTRY_ID	*arrEntryTypeCurPosForward,
                                       uint8_t							*arrVerifyAdditionalData)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID	 nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_TRANSITION_INFO		 transition;
	ASM_TEST_FETCH_LISTENER_MSG		 msg;
	ASM_COMMON_PLAYLIST_ENTRY_INFO   info;
	bool						     bTrasitionIsValid = false;
	int								 i;
    uint32_t                         positionsUsedCounter=0U;
    bool                             is_called_by_position=false;

	DIAG_DECLARE_FUNCTION("VerifyFromPosition_Forward");

	ASM_TEST_LOG_FN_ENTRY();

	/* get curPos entry by position */
    ASM_CHECK_TRUE(positionsUsedCounter<numOfPositionOffsets);
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
														nGetByPositionOffset[positionsUsedCounter],
														ASM_TEST9_FetchListener,
														&eFetchStatus, &nEntryID, NULL));
    positionsUsedCounter++;

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	if (arrEntryTypeCurPosForward[0] == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		/* don't send rules to evaluation for skipped spot */
		/* only in case we have only in point */
		if ((arrVerifyAdditionalData[0] & MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL)==0)
		{
			ASM_ATM_STUB_Notify(201U, 0U);

			ASM_TEST_Time_DelayMilli(250U);
		}
	}

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nCurrentEntryID, &info));

	/* verify correct entry type for requested position */
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == arrEntryTypeCurPosForward[0]);
	
	if (arrVerifyAdditionalData[0] != 0U)
	{
		VerifyEntryAdditionalData(info, arrVerifyAdditionalData[0]);
	}

	nEntryID = msg.m_nCurrentEntryID;


	/* go forward, verify entry type and data for each entry */
	for (i = 1; i < numEntriesFromCurPosForward; i++)
	{
        if ((arrEntryTypeCurPosForward[i-1]==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) && ((arrVerifyAdditionalData[i-1] & MASK_VERIFY_DATA_SKIPPED_GAP)))
        {
            ASM_CHECK_TRUE(positionsUsedCounter<numOfPositionOffsets);
            ASM_TEST_LOG_LOW_REPORT_3("Calling ASM_PLAYLIST_FetchStartingEntryIDAtPosition at position=(%d,%d) positionsUsedCounter=%d",
                xint64_t_high(&nGetByPositionOffset[positionsUsedCounter]),
                xint64_t_low(&nGetByPositionOffset[positionsUsedCounter]),
                positionsUsedCounter);
            /* get curPos entry by position */
            ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
                nGetByPositionOffset[positionsUsedCounter],
                ASM_TEST9_FetchListener,
                &eFetchStatus, &nEntryID, NULL));
            positionsUsedCounter++;
            is_called_by_position=true;
        }
        else
        {
            /* FetchNext() */
            ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), nEntryID,
                ASM_TEST9_FetchListener, &eFetchStatus, NULL));
        }
        

        if (eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING)
        {
            ASM_TEST_Time_DelayMilli(250U);

            if (arrEntryTypeCurPosForward[i] == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
            {
                if ((arrVerifyAdditionalData[i] & MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL)==0)
                {
                    ASM_ATM_STUB_Notify(201U, 0U);

                    ASM_TEST_Time_DelayMilli(250U);
                }
            }

            ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
                ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

            ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
            ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);	
            nEntryID=msg.m_nCurrentEntryID;

        }
        else
        {
            ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
            msg.m_nCurrentEntryID=nEntryID;
        }

        if (is_called_by_position)
        {
            ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nCurrentEntryID, &info));

            /* verify correct entry type for requested position */
            ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == arrEntryTypeCurPosForward[i]);

            if (arrVerifyAdditionalData[i] != 0U)
            {
                VerifyEntryAdditionalData(info, arrVerifyAdditionalData[i]);
            }

            nEntryID = msg.m_nCurrentEntryID;
            is_called_by_position=false;
        }
        else /* called next by handle */
        {
            ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), nEntryID,
                &bTrasitionIsValid, &transition));
            ASM_CHECK_TRUE(bTrasitionIsValid == true);

            /* verify expected entry type */
            ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == arrEntryTypeCurPosForward[i-1]);
            ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
            ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == arrEntryTypeCurPosForward[i]);
            nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

            if (arrVerifyAdditionalData[i] != 0U)
            {
                /* in case need to verify additional data, get entry info */
                ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nEntryID, &info));

                VerifyEntryAdditionalData(info, arrVerifyAdditionalData[i]);
            }
        }

	}

	/* verify end of playlist */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), nEntryID,
													ASM_TEST9_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void VerifyFromPosition_Backward(xint64_t						*nGetByPositionOffset,
                                        uint32_t numOfPositionOffsets,
                                        int32_t							numEntriesFromCurPosBackward,
                                        ASM_COMMON_PLAYLIST_ENTRY_ID	*arrEntryTypeCurPosBackward,
                                        uint8_t							*arrVerifyAdditionalData)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID	 nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_TRANSITION_INFO		 transition;
	ASM_TEST_FETCH_LISTENER_MSG		 msg;
	ASM_COMMON_PLAYLIST_ENTRY_INFO   info;
	bool						     bTrasitionIsValid = false;
	int								 i;
    uint32_t                         positionsUsedCounter=0U;
    bool                             is_called_by_position=false;

	DIAG_DECLARE_FUNCTION("VerifyFromPosition_Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* get curPos entry by position */
    ASM_CHECK_TRUE(positionsUsedCounter<numOfPositionOffsets);
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
													nGetByPositionOffset[positionsUsedCounter], 
													ASM_TEST9_FetchListener,
													&eFetchStatus, &nEntryID, NULL));
    positionsUsedCounter++;

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	if ( arrEntryTypeCurPosBackward[0] == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		/* don't send rules to evaluation for skipped spot */
		if ((arrVerifyAdditionalData[0] & MASK_VERIFY_DATA_SKIPPED)==0)
		{
			ASM_ATM_STUB_Notify(201U, 0U);

			ASM_TEST_Time_DelayMilli(250U);
		}
	}

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nCurrentEntryID, &info));

	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == arrEntryTypeCurPosBackward[0]);

	if (arrVerifyAdditionalData[0] != 0U)
	{
		VerifyEntryAdditionalData(info, arrVerifyAdditionalData[0]);
	}

	nEntryID = msg.m_nCurrentEntryID;
    

	/* go backward, verify entry type and data for each entry */
	for (i = 1; i < numEntriesFromCurPosBackward; i++)
	{
        if ((arrEntryTypeCurPosBackward[i-1]==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) && ((arrVerifyAdditionalData[i-1] & MASK_VERIFY_DATA_SKIPPED_GAP)))
        {
            ASM_CHECK_TRUE(positionsUsedCounter<numOfPositionOffsets);
            ASM_TEST_LOG_LOW_REPORT_3("Calling ASM_PLAYLIST_FetchStartingEntryIDAtPosition at position=(%d,%d) positionsUsedCounter=%d",
                xint64_t_high(&nGetByPositionOffset[positionsUsedCounter]),
                xint64_t_low(&nGetByPositionOffset[positionsUsedCounter]),
                positionsUsedCounter);
            /* get curPos entry by position */
            ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
                nGetByPositionOffset[positionsUsedCounter],
                ASM_TEST9_FetchListener,
                &eFetchStatus, &nEntryID, NULL));
            positionsUsedCounter++;
            is_called_by_position=true;
        }
        else
        {
            ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), nEntryID,
                ASM_TEST9_FetchListener, &eFetchStatus, NULL));
        }

        if (eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING)
        {		
            ASM_TEST_Time_DelayMilli(250U);    

            if (arrEntryTypeCurPosBackward[i] == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
            {
                /* don't send rules to evaluation for skipped spot */
                if (((arrVerifyAdditionalData[i] & MASK_VERIFY_DATA_SKIPPED)==0) || 
                    ((arrVerifyAdditionalData[i] & MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL)==0))
                {
                    ASM_ATM_STUB_Notify(201U, 0U);

                    ASM_TEST_Time_DelayMilli(250U);
                }
            }

            ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
                ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

            ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
            ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
        }
		else
		{
			ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
            msg.m_nCurrentEntryID=nEntryID;
		}

        if (is_called_by_position)
        {
            ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nCurrentEntryID, &info));

            /* verify correct entry type for requested position */
            ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == arrEntryTypeCurPosBackward[i]);

            if (arrVerifyAdditionalData[i] != 0U)
            {
                VerifyEntryAdditionalData(info, arrVerifyAdditionalData[i]);
            }

            nEntryID = msg.m_nCurrentEntryID;
            is_called_by_position=false;
        }
        else /* called prev by handle */
        {
            ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), nEntryID,
                &bTrasitionIsValid, &transition));
            ASM_CHECK_TRUE(bTrasitionIsValid == true);

            ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == arrEntryTypeCurPosBackward[i]);
            ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
            ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == arrEntryTypeCurPosBackward[i-1]);
            nEntryID = transition.m_BeforeTransitionEntryData.m_nEntryId;

            if (arrVerifyAdditionalData[i] != 0U)
            {
                /* in case need to verify additional data, get entry info */
                ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nEntryID, &info));

                VerifyEntryAdditionalData(info, arrVerifyAdditionalData[i]);
            }
        }

    }

	/* verify start of playlist */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), nEntryID,
													ASM_TEST9_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	ASM_TEST_LOG_FN_EXIT("end");

	return;
}

/*===========================================================================*/
static void Test9_1_FromMiddleS1Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_1_FromMiddleS1Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Append before first assignment,position at S1,go backwards scenario:  <BOF-|--M1--a--|--S1-curpos-|--M2--| */

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);
	
	/* Append */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 15000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* go to prev data from append point (BOF) */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

    /* append (from BOF) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 15000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

    /* append (from BOF) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 15000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	ASM_TEST_LOG_FN_EXIT("end");


}
/*===========================================================================*/
static void Test9_2_FromMiddleS1Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_2_FromMiddleS1Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Append before first assignment,position at S1,go backwards scenario:  <BOF-|--M1--a-a-a-|--S1-curpos-|--M2--| */

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* Append 1*/
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 15000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);
	
	/* Append 2*/
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 20000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);
	
	/* Append 3 */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 25000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* go to prev data from append point (BOF) */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

    /* Append 3 (from BOF) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 25000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");


}
/*===========================================================================*/
static void Test9_1_FromBetweenBOFAndAppendBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_1_FromBetweenBOFAndAppendBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Reading backwards: <BOF-|--M1-curpos-a--|--S1--|--M2--| */

	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);


	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    /* BOF */
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	nPts = i32_to_xint64_t(0, 0x053BEC04);

	nPositionOffset = i32_to_xint64_t(0, 15000);

	nPacket = i32_to_xint64_t(0, 750000);

	nDuration = i64zero;



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;


	/* Append with status=MSM_INDEXER_STATUS_OK (read from disk from BOF) */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* Append with status=MSM_INDEXER_STATUS_OK (FetchByHandle) */

    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 15000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
static void Test9_1_FromBetweenAppendAndS1Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_1_FromBetweenAppendAndS1Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Reading backwards: <BOF-|--M1--a-curpos-|--S1--|--M2--| */

	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);


	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	nPts = i32_to_xint64_t(0, 0x053BEC04);

	nPositionOffset = i32_to_xint64_t(0, 15000);

	nPacket = i32_to_xint64_t(0, 750000);

	nDuration = i64zero;



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);



	/* Append */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* go to prev data from append point (BOF) */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

    /* Append (FetchNext() from BOF) */

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

        nPts, nPositionOffset, nPacket, nDuration, 

        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF */

    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

        ASM_INDEX_EVENT_TYPE_RASP_EVENT,

        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

        nPts, nPositionOffset, nPacket, nDuration, 

        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

    /* Append (FetchNext() from BOF) */

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

        nPts, nPositionOffset, nPacket, nDuration, 

        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	ASM_TEST_LOG_FN_EXIT("end");

}
/*===========================================================================*/
static void Test9_2_FromBetweenAppendAndS1Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_2_FromBetweenAppendAndS1Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Reading backwards: <BOF-|--M1--a-a-a-curpos-|--S1--|--M2--| */

	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);


	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	nPts = i32_to_xint64_t(0, 0x053BEC04);

	nPositionOffset = i32_to_xint64_t(0, 15000);

	nPacket = i32_to_xint64_t(0, 750000);

	nDuration = i64zero;

	/* Append 1 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append 2 */
	nPositionOffset = i32_to_xint64_t(0, 20000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append 3 */
	nPositionOffset = i32_to_xint64_t(0, 25000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* go to prev data from append point (BOF) */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);



	ASM_TEST_LOG_FN_EXIT("end");

}
/*===========================================================================*/

static void Test9_1_FromMiddleS1Forward(void)

{

	xint64_t nPts = i64zero;

	xint64_t nPacket = i64zero;

	xint64_t nDuration = i64zero;

	xint64_t nPositionOffset = i64zero;

	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;



	DIAG_DECLARE_FUNCTION("Test9_1_FromMiddleS1Forward");



	ASM_TEST_LOG_FN_ENTRY();



	/* Append before first assignment,position at S1,go forward scenario:  <BOF-|--M1--a--|--S1-curpos-|--M2--| */



	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);


	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1_out */

	nPts = i32_to_xint64_t(0, 0x05651EE4);

	nPositionOffset = i32_to_xint64_t(0, 30000);

	nPacket = i32_to_xint64_t(0, 1500000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);



	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* S1_in */

	nPts = i32_to_xint64_t(0, 0x058E51C4);

	nPositionOffset = i32_to_xint64_t(0, 60000);

	nPacket = i32_to_xint64_t(0, 3000000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_OK, 0U);



	/* no more data in buffer */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_END_OF_FILE/*MSM_INDEXER_STATUS_DATA_NOT_CACHED*/, 0U);



	ASM_TEST_LOG_FN_EXIT("end");



}


/*===========================================================================*/
static void Test9_1_FromBetweenBOFAppendAndS1Forward(void)

{

	xint64_t nPts = i64zero;

	xint64_t nPacket = i64zero;

	xint64_t nDuration = i64zero;

	xint64_t nPositionOffset = i64zero;

	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;



	DIAG_DECLARE_FUNCTION("Test9_1_FromBetweenBOFAppendAndS1Forward");



	ASM_TEST_LOG_FN_ENTRY();



	/* Append before first assignment scenario:  <BOF-|--M1--a--curpos--|--S1--|--M2--| */



	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);
	
	nPts = i32_to_xint64_t(0, 0x053BEC04);

	nPositionOffset = i32_to_xint64_t(0, 15000);

	nPacket = i32_to_xint64_t(0, 750000);

	nDuration = i64zero;



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

	/* Append with status=MSM_INDEXER_STATUS_OK */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* go to prev data from append point (BOF) */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);



	/* Append with status=MSM_INDEXER_STATUS_OK */

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* Append with status=MSM_INDEXER_STATUS_OK */

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* S1_out */

	nPts = i32_to_xint64_t(0, 0x05651EE4);

	nPositionOffset = i32_to_xint64_t(0, 30000);

	nPacket = i32_to_xint64_t(0, 1500000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);



	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* S1_in */

	nPts = i32_to_xint64_t(0, 0x058E51C4);

	nPositionOffset = i32_to_xint64_t(0, 60000);

	nPacket = i32_to_xint64_t(0, 3000000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_OK, 0U);



	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);



	ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
static void Test9_2_FromBetweenBOFAppendAndS1Forward(void)

{

	xint64_t nPts = i64zero;

	xint64_t nPacket = i64zero;

	xint64_t nDuration = i64zero;

	xint64_t nPositionOffset = i64zero;

	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;



	DIAG_DECLARE_FUNCTION("Test9_2_FromBetweenBOFAppendAndS1Forward");


	ASM_TEST_LOG_FN_ENTRY();


	/* Append before first assignment scenario:  <BOF-|--M1--a-a-a---curpos--|--S1--|--M2--| */


	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);


	/* Append 3 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 25000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append 2 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 20000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append 1 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 15000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* go to prev data from append point (BOF) */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);



	/* Append 1 with status=MSM_INDEXER_STATUS_OK */

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append 2 with status=MSM_INDEXER_STATUS_OK */
	nPositionOffset = i32_to_xint64_t(0, 20000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append 3 with status=MSM_INDEXER_STATUS_OK */
	nPositionOffset = i32_to_xint64_t(0, 25000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* S1_out */

	nPts = i32_to_xint64_t(0, 0x05651EE4);

	nPositionOffset = i32_to_xint64_t(0, 30000);

	nPacket = i32_to_xint64_t(0, 1500000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);



	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* S1_in */

	nPts = i32_to_xint64_t(0, 0x058E51C4);

	nPositionOffset = i32_to_xint64_t(0, 60000);

	nPacket = i32_to_xint64_t(0, 3000000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[8], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_OK, 0U);



	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[9], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_END_OF_FILE, 0U);



	ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_6_FromBetweenAppendAndS2Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_6_FromBetweenAppendAndS2Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Test9_6 Case 5: Backward <BOF-|--|S1|---a-curpos--M1----|--S2--|--M2-- */

	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 130000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Append */
	nPositionOffset = i32_to_xint64_t(0, 70000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	/* S1_out with status=MSM_INDEXER_STATUS_OK (from BOF) */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");

}
static void Test9_6_FromEOFBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_6_FromEOFBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Test9_6 Case 2: Backward <BOF-|--|S1|---a---M1----|--S2--|--M2-curpos- */

	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 130000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);
	
	/* S2_in */
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 120000);
	nPacket = i32_to_xint64_t(0, 6000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append */
	nPositionOffset = i32_to_xint64_t(0, 70000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	/* S1_out with status=MSM_INDEXER_STATUS_OK (from BOF) */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_6_FromBetweenAppendAndS2Forward(void)
{

	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_6_FromBetweenAppendAndS2Forward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Test9_6 Case 4: Forward <BOF-|--|S1|---a-curpos--M1----|--S2--|--M2-- */
	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 130000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Append */
	nPositionOffset = i32_to_xint64_t(0, 70000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* Append */
	nPositionOffset = i32_to_xint64_t(0, 70000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);
	

	/* S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S2_in */
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 120000);
	nPacket = i32_to_xint64_t(0, 6000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_6_FromBetweenS1AndAppendForward(void)
{

	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_6_FromBetweenS1AndAppendForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Test9_6 Case 3: Forward <BOF-|--|S1|--curpos-a---M1----|--S2--|--M2-- */

	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 130000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);


	/* Append */
	nPositionOffset = i32_to_xint64_t(0, 70000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S2_in */
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 120000);
	nPacket = i32_to_xint64_t(0, 6000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_6_FromBOFForward(void)
{

	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_6_FromBOFForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Test9_6 Case 1: Forward <BOF-|-curpos-|S1|---a---M1----|--S2--|--M2-- */

	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 130000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    /* BOF */
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

// 	/* S1_out with status=MSM_INDEXER_STATUS_OK*/
// 	nPts = i32_to_xint64_t(0, 0x05651EE4);
// 	nPositionOffset = i32_to_xint64_t(0, 30000);
// 	nPacket = i32_to_xint64_t(0, 1500000);
// 	nDuration = i32_to_xint64_t(0, 2700000);
// 	
// 	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
// 	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
// 		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
// 		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
// 		nPts, nPositionOffset, nPacket, nDuration, 
// 		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out with status=MSM_INDEXER_STATUS_OK (from BOF) */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out with status=MSM_INDEXER_STATUS_OK (for FetchNext()) */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);


	/* Append */
	nPositionOffset = i32_to_xint64_t(0, 70000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S2_in */
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 120000);
	nPacket = i32_to_xint64_t(0, 6000000);
	nDuration = i64zero;
	
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
static void Test9_1_FromBetweenBOFAndAppendForward(void)

{

	xint64_t nPts = i64zero;

	xint64_t nPacket = i64zero;

	xint64_t nDuration = i64zero;

	xint64_t nPositionOffset = i64zero;

	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;



	DIAG_DECLARE_FUNCTION("Test9_1_FromBetweenBOFAndAppendForward");



	ASM_TEST_LOG_FN_ENTRY();



	/* Append before first assignment scenario:  <BOF-|--curpos--M1--a----|--S1--|--M2--| */



	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    /* BOF */
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	nPts = i32_to_xint64_t(0, 0x053BEC04);

	nPositionOffset = i32_to_xint64_t(0, 15000);

	nPacket = i32_to_xint64_t(0, 750000);

	nDuration = i64zero;



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;


	/* Append with status=MSM_INDEXER_STATUS_OK */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

								nPts, nPositionOffset, nPacket, nDuration, 

								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* Append with status=MSM_INDEXER_STATUS_OK */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* Append with status=MSM_INDEXER_STATUS_OK */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */

	nPts = i32_to_xint64_t(0, 0x05651EE4);

	nPositionOffset = i32_to_xint64_t(0, 30000);

	nPacket = i32_to_xint64_t(0, 1500000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);



	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

								ASM_INDEX_EVENT_TYPE_RASP_EVENT,

								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 

								nPts, nPositionOffset, nPacket, nDuration, 

								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* S1_in */

	nPts = i32_to_xint64_t(0, 0x058E51C4);

	nPositionOffset = i32_to_xint64_t(0, 60000);

	nPacket = i32_to_xint64_t(0, 3000000);

	nDuration = i32_to_xint64_t(0, 2700000);



	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

								ASM_INDEX_EVENT_TYPE_RASP_EVENT,

								0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

								nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

								MSM_INDEXER_STATUS_OK, 0U);



	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);



	ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
static void Test9_2_FromBetweenAppendAndAppendForward(void)
{

	xint64_t nPts = i64zero;

	xint64_t nPacket = i64zero;

	xint64_t nDuration = i64zero;

	xint64_t nPositionOffset = i64zero;

	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;



	DIAG_DECLARE_FUNCTION("Test9_2_FromBetweenAppendAndAppendForward");



	ASM_TEST_LOG_FN_ENTRY();



	/* Append before first assignment scenario:  <BOF-|----M1--a-curpos--a--a--|--S1--|--M2--| */


	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Append 1 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 15000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/*BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);


	/* Append 1 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 15000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);
	
	/* Append 2 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 20000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append 3 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 25000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_OK, 0U);



	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);



	ASM_TEST_LOG_FN_EXIT("end");
}
/*===========================================================================*/
static void Test9_2_FromBetweenBOFAndAppendForward(void)
{

	xint64_t nPts = i64zero;

	xint64_t nPacket = i64zero;

	xint64_t nDuration = i64zero;

	xint64_t nPositionOffset = i64zero;

	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;



	DIAG_DECLARE_FUNCTION("Test9_2_FromBetweenBOFAndAppendForward");



	ASM_TEST_LOG_FN_ENTRY();



	/* Append before first assignment scenario:  <BOF-|--curpos--M1--a-a-a--|--S1--|--M2--| */



	CreateAndRunPlayback1();

	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle,MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* Append 1 with status=MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 15000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* Append 1 with status=MSM_INDEXER_STATUS_OK */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);



	/* Append 1 with status=MSM_INDEXER_STATUS_OK */

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);
	
	/* Append 2 with status=MSM_INDEXER_STATUS_OK */
	nPositionOffset = i32_to_xint64_t(0, 20000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);
	
	/* Append 3 with status=MSM_INDEXER_STATUS_OK */
	nPositionOffset = i32_to_xint64_t(0, 25000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,

		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,

		nPts, nPositionOffset, nPacket, nDuration, 

		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* S1_in */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_OK, 0U);



	/* no more data in cache */

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[8], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

		ASM_INDEX_EVENT_TYPE_RASP_EVENT,

		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 

		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);



	ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
static void asmTest9_1(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_1");

	ASM_TEST_LOG_FN_ENTRY();

	/* Test9_1 scenario:  <BOF-|--M1--a--|--S1--|--M2--| */


	/*-----------------------------------------------------------------------------------------*/
	/* Test9_1 Case 1:  <BOF-|--M1--a--|--S1-curpos-|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 1: start");
	Test9_1_FromMiddleS1Backward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
	
	nPositionOffset = i32_to_xint64_t(0, 45000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 1: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_1 Case 2:  <BOF-|--M1--a-curpos-|--S1--|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 2: start");

	Test9_1_FromBetweenAppendAndS1Backward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 20000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 2: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_1 Case 3:  <BOF-|-curpos-M1--a--|--S1--|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 3: start");

	Test9_1_FromBetweenBOFAndAppendBackward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 10000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 3: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_1 Case 4:  <BOF-curpos-|--M1--a-|--S1--|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 4: start");

	Test9_1_FromBetweenBOFAndAppendForward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 0);
	VerifyFromPosition_Forward(&nPositionOffset, 1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 4: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_1 Case 5:  <BOF-|--M1--a-curpos-|--S1--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 5: start");

	Test9_1_FromBetweenBOFAppendAndS1Forward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 15000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 5: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_1 Case 6:  <BOF-|--M1--a--|--S1-curpos-|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 6: start");

	Test9_1_FromMiddleS1Forward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 45000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_1 Case 6: end");
}

/*===========================================================================*/
static void asmTest9_2(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_2");

	ASM_TEST_LOG_FN_ENTRY();

	/* Test9_2 scenario:  <BOF-|--M1--a-a-a-|--S1--|--M2--| */


	/*-----------------------------------------------------------------------------------------*/
	/* Test9_2 Case 1:  <BOF-|--M1--a-a-a-|--S1-curpos-|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 1: start");
	Test9_2_FromMiddleS1Backward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 45000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 1: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_2 Case 2:  <BOF-|--M1--a-a-a-curpos-|--S1--|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 2: start");

	Test9_2_FromBetweenAppendAndS1Backward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 20000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 2: end");


	/*-----------------------------------------------------------------------------------------*/
	/* Test9_2 Case 3:  <BOF-curpos-|--M1--a--a-a-|--S1--|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 3: start");

	Test9_2_FromBetweenBOFAndAppendForward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 0);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 3: end");
	
	/*-----------------------------------------------------------------------------------------*/
	/* Test9_2 Case 4:  <BOF--|--M1--a-curpos-a-a-|--S1--|--M2--| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 4: start");

	Test9_2_FromBetweenAppendAndAppendForward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 0);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 4: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_2 Case 5:  <BOF-|--M1--a-a-a-curpos-|--S1--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 5: start");

	Test9_2_FromBetweenBOFAppendAndS1Forward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 15000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_2 Case 5: end");

}

/*===========================================================================*/
static void Test9_23_FromBOFtoSpotWithSpotInNotCached(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;

	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_23_FromBOFtoSpotWithSpotInNotCached");
	ASM_TEST_LOG_FN_ENTRY();

	/* <BOF-|--curpos--M1--a----|--S1-[NOT_CACHED] */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    /* BOF */
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 15000);
	nPacket = i32_to_xint64_t(0, 750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	returnAssignHandle.bIs_dummy_handle=false;

	/* Append with status=MSM_INDEXER_STATUS_OK */
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append with status=MSM_INDEXER_STATUS_OK */
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append with status=MSM_INDEXER_STATUS_OK */
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
/* Test cases to cover MID-7432/MID-7445 scenario */
static void asmTest9_23(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_23");
	ASM_TEST_LOG_FN_ENTRY();

	/* The aim of case1 is to create a situation where the last request from */
	/* FETCH to SD_PLAYBACK sets uncompleted_spot_match_id to some valid value */
	/* We achieve this by setting NOT_CACHED status for S1 spot end below */
	/*----------------------------------------------------------------------------*/
	/* Test9_23 Case 1: <BOF-|--curpos--M1--a----|--S1-[NOT_CACHED] */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_23 Case 1: start");

	Test9_23_FromBOFtoSpotWithSpotInNotCached();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	nPositionOffset = i32_to_xint64_t(0, 15000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 1, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_23 Case 1: end");

	/* This is the main scenario for this test copied from asmTest9_2 case 2. */
	/* We do start playback inside an append point which follows another append point */
	/*-----------------------------------------------------------------------------------------*/
	/* asmTest9_23 Case 2:  <BOF-|--M1--a-a-a-curpos-|--S1--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_23 Case 2: start");

	/* Reusing Test9_2 Case2 */
	Test9_2_FromBetweenAppendAndS1Backward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 20000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_23 Case 2: end");

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
/* Test cases to cover MID-7432/MID-7445 scenario */
static void asmTest9_24(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_24");
	ASM_TEST_LOG_FN_ENTRY();

	/* The aim of case1 is to create a situation where the last request from */
	/* FETCH to SD_PLAYBACK sets uncompleted_spot_match_id to some valid value */
	/* We achieve this by setting NOT_CACHED status for S1 spot end below */
	/*----------------------------------------------------------------------------*/
	/* Test9_24 Case 1: <BOF-|--curpos--M1--a----|--S1-[NOT_CACHED] */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_24 Case 1: start");

	Test9_23_FromBOFtoSpotWithSpotInNotCached();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	nPositionOffset = i32_to_xint64_t(0, 15000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 1, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_24 Case 1: end");

	/* This is the main scenario for this test copied from asmTest9_2 case 5. */
	/* We do start playback inside an append point which follows another append point */
	/*-----------------------------------------------------------------------------------------*/
	/* Test9_24 Case 2:  <BOF-|--M1--a-a-a-curpos-|--S1--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_24 Case 2: start");

	/* Reusing Test9_2 Case5 */
	Test9_2_FromBetweenBOFAppendAndS1Forward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 15000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_24 Case 2: end");

	ASM_TEST_LOG_FN_EXIT("end");
}


static void Test9_3_FromM1Forward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_3_FromM1Forward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  <BOF-|--M1-curpos--|--S1-a--|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    /* BOF */
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S1_out with MSM_INDEXER_STATUS_OK (from BOF) */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

// 	/* another time for determining next region after BOF */
// 	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
// 		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
// 		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
// 		nPts, nPositionOffset, nPacket, nDuration, 
// 		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* another time for FetxhNext() */
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	/* Append */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);


	ASM_TEST_LOG_FN_EXIT("end");

}


static void Test9_3_FromM2Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_3_FromM2Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Backward scenario:  <BOF-|--M1---|--S1-}--A---M2-curpos-|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out for append */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out for FetchPrev() */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* Append (FetchNext() from BOF) */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}


static void Test9_3_FromS1BeforeAppendBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_3_FromS1BeforeAppendBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Backward scenario:  <BOF-|--M1---|-curpos-S1-a--|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* Append (for next region from BOF) */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}


static void Test9_3_FromS1AfterAppendForward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_3_FromS1AfterAppendForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Backward scenario:  <BOF-|--M1---|--S1-a-curpos-|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);


	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_3_FromS1AfterAppendBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_3_FromS1AfterAppendBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  <BOF-|--M1---|--S1-A-}--curpos---M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out (for append) */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out (for FetchPrev()) */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1_out (for BOF) */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_3_FromS1BeforeAppendForward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_3_FromS1BeforeAppendForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  <BOF-|--M1---|-curpos-S1-A--}--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest9_3(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_3");

	ASM_TEST_LOG_FN_ENTRY();

	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

	/* Test9_3 scenario:  <BOF-|--M1---|--S1-a-|--M2--| 

	   substitution positions: <30000, 6000>
	   append position: 45000							*/

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_3 Case 1:  <BOF-|--M1-curpos--|--S1-}--A--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 1: start");

	Test9_3_FromM1Forward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 0);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 1: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_3 Case 1:  <BOF-|--M1---|--S1-}--A----M2-curpos-| */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 2: start");

	Test9_3_FromM2Backward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 70000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 4, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 2: end");


	/*-----------------------------------------------------------------------------------------*/
	/* Test9_3 Case 3:  <BOF-|--M1---|-curpos-S1--A--}--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 3: start");

	Test9_3_FromS1BeforeAppendForward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 40000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 3: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_3 Case 4:  <BOF-|--M1---|-curpos-S1-a--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 4: start");

	Test9_3_FromS1BeforeAppendBackward();

	/* verify entries type from curPos bacward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 40000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 4: end");



	/*-----------------------------------------------------------------------------------------*/
	/* Test9_3 Case 5:  <BOF-|--M1---|--S1-A-}--curpos-|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 5: start");

	Test9_3_FromS1AfterAppendForward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 50000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 1, entriesArr, additionalDataArr);
              
	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 5: end");


	/*-----------------------------------------------------------------------------------------*/
	/* Test9_3 Case 6:  <BOF-|--M1---|--S1-A-}--curpos--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 6: start");

	Test9_3_FromS1AfterAppendBackward();

	/* verify entries type from curPos bacward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 50000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 4, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_3 Case 6: end");

}

static void Test9_4_FromS1withAppendForward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_4_FromS1withAppendForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:   <BOF-|--M1---|-curpos-S1-a--|--S2--|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S1_out */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	/* Append */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S2_in */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
							ASM_INDEX_EVENT_TYPE_RASP_EVENT,
							ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
							nPts, nPositionOffset, nPacket, nDuration, 
							returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_4_FromS2Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_4_FromS2Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Backward scenario:   <BOF-|--M1---|--S1-a-|-curpos-S2--|--M2--| */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S2_in */
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out again */
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1_out again */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}


static void Test9_4_FromS2WithAppendBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_4_FromS2WithAppendBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Backward scenario:  <BOF-|--M1---|--S1--|-curpos-S2-a-|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								0x21, 0x22, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* Append */
	nPts = i32_to_xint64_t(0, 0x05A2EB34);
	nPositionOffset = i32_to_xint64_t(0, 75000);
	nPacket = i32_to_xint64_t(0, 3750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1_out again */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* go to prev data from append point (BOF) */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
							ASM_INDEX_EVENT_TYPE_RASP_EVENT,
							ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
							nPts, nPositionOffset, nPacket, nDuration, 
							returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);


	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_4_FromS1Forward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_4_FromS1Forward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  <BOF-|--M1---|--S1--|-curpos-S2-a-|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* S1_in, S2_out */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								0x21, 0x22, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* Append */
	nPts = i32_to_xint64_t(0, 0x05A2EB34);
	nPositionOffset = i32_to_xint64_t(0, 75000);
	nPacket = i32_to_xint64_t(0, 3750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
							ASM_INDEX_EVENT_TYPE_RASP_EVENT,
							ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
							nPts, nPositionOffset, nPacket, nDuration, 
							returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

/*===========================================================================*/
static void asmTest9_4(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_4");

	ASM_TEST_LOG_FN_ENTRY();

	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

	/* asmTest9_4 scenario:  <BOF-|--M1---|--S1--|--S2--|--M2--|  */

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_4 Case 1:   <BOF-|--M1---|-curpos-S1-a--|--S2--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 1: start");

	Test9_4_FromS1withAppendForward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[2] = MASK_VERIFY_DATA_VALID_LOCATOR;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 35000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 4, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 1: end");
	/*-----------------------------------------------------------------------------------------*/
	/* Test9_4 Case 2:   <BOF-|--M1---|--S1-a-|-curpos-S2--|--M2--| */ 
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 2: start");

	Test9_4_FromS2Backward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_VALID_LOCATOR;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
	
	nPositionOffset = i32_to_xint64_t(0, 65000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 5, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 2: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_4 Case 3:   <BOF-|--M1---|--S1--|-curpos-S2-a-|--M2--| */ 
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 3: start");

	Test9_4_FromS2WithAppendBackward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_VALID_LOCATOR;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
	
	nPositionOffset = i32_to_xint64_t(0, 65000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 4, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 3: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_4 Case 2:   <BOF-|--M1---|--S1--|-curpos-S2-a-|--M2--| */ 
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 4: start");

	Test9_4_FromS1Forward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_VALID_LOCATOR;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 35000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_4 Case 4: end");
}


static void Test9_5_FromS1Forward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_5_FromS1Forward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  <BOF-|--M1---|-curpos-S1--a-a-a--|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* first Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* second Append */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* third Append again*/
	nPts = i32_to_xint64_t(0, 0x05A2EB34);
	nPositionOffset = i32_to_xint64_t(0, 75000);
	nPacket = i32_to_xint64_t(0, 3750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
							ASM_INDEX_EVENT_TYPE_RASP_EVENT,
							ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
							nPts, nPositionOffset, nPacket, nDuration, 
							returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}


static void Test9_5_FromAfterFirstAppendForward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_5_FromAfterFirstAppendForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  <BOF-|--M1---|--S1--a-curpos-a-a--|--M2--| */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* first Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* second Append */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* third Append again*/
	nPts = i32_to_xint64_t(0, 0x05A2EB34);
	nPositionOffset = i32_to_xint64_t(0, 75000);
	nPacket = i32_to_xint64_t(0, 3750000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
							ASM_INDEX_EVENT_TYPE_RASP_EVENT,
							ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
							nPts, nPositionOffset, nPacket, nDuration, 
							returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}


static void Test9_5_FromAfterSecondAppendBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_5_FromAfterSecondAppendBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Backward scenario:    <BOF-|--M1---|--S1--a-a-curpos-a--|--M2--|  */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* second Append */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* first Append */
	nPts = i32_to_xint64_t(0, 0x0579B854);
	nPositionOffset = i32_to_xint64_t(0, 45000);
	nPacket = i32_to_xint64_t(0, 2250000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1_out again */
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* BOF */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1_out again */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
								ASM_INDEX_EVENT_TYPE_RASP_EVENT,
								ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
								nPts, nPositionOffset, nPacket, nDuration, 
								returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);


	ASM_TEST_LOG_FN_EXIT("end");
}


/*===========================================================================*/
static void asmTest9_5(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_5");

	ASM_TEST_LOG_FN_ENTRY();

	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

	/* asmTest9_5 scenario:  <BOF-|--M1---|--S1--a-a-a--|--M2--|  */

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_5 Case 1:   <BOF-|--M1---|-curpos-S1--a-a-a--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_5 Case 1: start");

	Test9_5_FromS1Forward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 35000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_5 Case 1: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_5 Case 2:   <BOF-|--M1---|--S1--a-curpos-a-a--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_5 Case 2: start");

	Test9_5_FromAfterFirstAppendForward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 50000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 1, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_5 Case 2: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_5 Case 3:   <BOF-|--M1---|--S1--a-a-curpos-a--|--M2--| */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_5 Case 3: start");

	Test9_5_FromAfterSecondAppendBackward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 65000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 4, entriesArr, additionalDataArr);


	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_5 Case 3: end");
}


/*===========================================================================*/
static void asmTest9_6(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_6");

	ASM_TEST_LOG_FN_ENTRY();

	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);


	/* Test9_6 scenario:  <BOF-|-|S1|----M1--a--|--S2--|--M2-- */


	/*-----------------------------------------------------------------------------------------*/
	/* Test9_6 Case 1: Forward <BOF-|-curpos-|S1|---a---M1----|--S2--|--M2-- */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 1: start");
	
	Test9_6_FromBOFForward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 0);
	VerifyFromPosition_Forward(&nPositionOffset,1, 5, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 1: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_6 Case 2: Backward <BOF-|--|S1|--a----M1----|--S2--|--curpos--M2-- */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 2: start");
	
	Test9_6_FromEOFBackward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0,130000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 6, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 2: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_6 Case 3: Forward <BOF-|--|S1|--curpos-a---M1----|--S2--|--M2-- */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 3: start");
	Test9_6_FromBetweenS1AndAppendForward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0,65000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 3: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_6 Case 4: Forward <BOF-|--|S1|---a-curpos--M1----|--S2--|--M2-- */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 4: start");
	Test9_6_FromBetweenAppendAndS2Forward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0,75000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 4: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_6 Case 5: Backward <BOF-|--|S1|---a-curpos--M1----|--S2--|--M2-- */

	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 5: start");
	Test9_6_FromBetweenAppendAndS2Backward();

	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0,75000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 4, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_6 Case 5: end");


}


/*===========================================================================*/
static void asmTest9_7(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_7");

	ASM_TEST_LOG_FN_ENTRY();

	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

	/* Test9_7 scenario: SFRB <BOF|--{-S1-|--M2--|-- 

	start substitution position: <30000, 60000>
	append position: No append point							*/

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_7 Case 1:  SFRB <BOF|-curpos-{-S1-|--M2--|--  */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 1: start");

	Test9_7_FromBOFForward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 0);
	VerifyFromPosition_Forward(&nPositionOffset,1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 1: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_7 Case 2:  SFRB <BOF|--{-S1-|-curpos--M2--  */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 2: start");

	Test9_7_FromM2Forward();
	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0,70000);//tbd update position
	VerifyFromPosition_Forward(&nPositionOffset,1, 1, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 2: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_7 Case 3:  SFRB <BOF|--{-S1-|-curpos--M2--|--  */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 3: start");

	Test9_7_FromM2Backward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
	
	nPositionOffset = i32_to_xint64_t(0, 70000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 3: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_7 Case 4:  SFRB <BOF|-curpos-{-S1-|---M2--|--  */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 4: start");

	Test9_7_FromBOFBackward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 0);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_7 Case 4: end");

}

/*===========================================================================*/
static void asmTest9_8(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest9_8");

	ASM_TEST_LOG_FN_ENTRY();

	memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

	/* Test9_8 scenario: SFRB <---[S1--BOF|-S1-]--M2--|-- 

	start substitution position: <30000, 60000>
	append position: No append point							*/

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_8 Case 1:  SFRB <---[S1--BOF|-curpos--S1-]--M2--|--   */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_8 Case 1: start");

	Test9_8_FromBOFForward();

	/* verify entries type from curPos forward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

	nPositionOffset = i32_to_xint64_t(0, 40000);
	VerifyFromPosition_Forward(&nPositionOffset,1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_8 Case 1: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_8 Case 2:  SFRB <---[S1--BOF|-curpos--S1-]--M2--|--  */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_8 Case 2: start");

	Test9_8_FromM2Backward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
	entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 70000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 3, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_8 Case 2: end");

	/*-----------------------------------------------------------------------------------------*/
	/* Test9_8 Case 3:  SFRB <BOF|-curpos-{-S1-|---M2--|--  */
	ASM_TEST_LOG_LOW_REPORT_0("Test9_8 Case 3: start");

	Test9_8_FromBOFBackward();

	/* verify entries type from curPos backward */
	entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	additionalDataArr[0] = MASK_VERIFY_DATA_SKIPPED;
	entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

	nPositionOffset = i32_to_xint64_t(0, 40000);
	VerifyFromPosition_Backward(&nPositionOffset, 1, 2, entriesArr, additionalDataArr);

	ClearTestData();
	ASM_TEST_LOG_LOW_REPORT_0("Test9_8 Case 3: end");

}

static void Test9_9_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_9_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_9 scenario: <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    GC2 position: <20000,25000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* S1_in (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (ByPrev) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC2_in (ByPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC2 boundaries */
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,25000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,25000);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_out (next from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC2_out (next from BOS) */
    ///maybe doesn't recognize that it is the same handle as prev. GC2_out
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* BOF (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (next from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[8], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (next from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[9], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_9_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_9_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_9 scenario: <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    GC2 position: <20000,25000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1_out get boundary data */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

//     /* GC1_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchNext) */
//     /* no need to call MSM */
//     returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
//     returnAssignHandle.bIs_dummy_handle=true;
// 
    /* GC1_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
//     returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
//     returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC2_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from FetchNext from BOS) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);
    /* GC2_out get boundary data */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,25000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,25000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC2_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

//     /* GC2_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchNext) */
//     returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
//     returnAssignHandle.bIs_dummy_handle=true;

    /* GC2_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

//     returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
//     returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,25000);//tbd
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,25000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_out with status=MSM_INDEXER_STATUS_OK (for FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out with status=MSM_INDEXER_STATUS_OK (for FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[8], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[9], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* EOF */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[10], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_9_FromM2Forward(void)
{

    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_9_FromM2Forward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_9 scenario: <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    GC2 position: <20000,25000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* GC1_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC2_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from FetchNext from BOS) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);
    /* GC2_out get boundary data */
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,25000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,25000);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC2_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC2_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=true;

    /* GC2_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,25000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,25000);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_out with status=MSM_INDEXER_STATUS_OK (for FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out with status=MSM_INDEXER_STATUS_OK (for FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* EOF */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}


/*===========================================================================*/
/* Two GC-holes, assignment after GC2 */
static void asmTest9_9(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_9");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_9 scenario: <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    GC2 position: <20000,25000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/

    /* Test9_9 Case 1:  <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4-   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 1: start");

    Test9_9_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[6] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    //nPositionOffset[1] = i32_to_xint64_t(0,10000);
    //nPositionOffset[2] = i32_to_xint64_t(0,25000);
    nPositionOffset[1] = i32_to_xint64_t(0,10000);
    nPositionOffset[2] = i32_to_xint64_t(0,25000);
    VerifyFromPosition_Forward(nPositionOffset,3, 7, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_9 Case 2:  <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4-   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 2: start");

    Test9_9_FromM2Forward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i32_to_xint64_t(0,10000);
    nPositionOffset[1] = i32_to_xint64_t(0,25000);
    VerifyFromPosition_Forward(nPositionOffset, 2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 2: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_9 Case 3:  <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4-   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 3: start");

    Test9_9_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[7] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
    entriesArr[6] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[5] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i32_to_xint64_t(0, 130000);
    nPositionOffset[1] = i32_to_xint64_t(0,19999);
    nPositionOffset[2] = i32_to_xint64_t(0,4999);
    VerifyFromPosition_Backward(nPositionOffset, 3, 8, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 3: end");

    //tbd-add this
//     /*-----------------------------------------------------------------------------------------*/
//     /* Test9_9 Case 4:  <---|BOF--M1--|GC1|--M2---|GC2|-M3-|S1|-M4-   */
//     ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 4: start");
// 
//     Test9_9_FromM2Backward();
// 
//     /* verify entries type from curPos forward */
//     entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
//     entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
//     entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
//     additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
//     entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
// 
//     nPositionOffset = i32_to_xint64_t(0, 27000);
//     VerifyFromPosition_Backward(nPositionOffset, 4, entriesArr, additionalDataArr);
// 
//     ClearTestData();
//     ASM_TEST_LOG_LOW_REPORT_0("Test9_9 Case 4: end");

}

static void Test9_10_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_10_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_10 scenario: <---|BOF--M1--|GC1|--M2--|S1|--M3--|GC2|-M4---- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    start substitution position: <30000, 60000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);
    /* GC1_out get boundary data */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchNext) */
    /* no need to call MSM */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;

    /* GC1_in with status=MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT (from FetchByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* S1_out (from FetchNext from BOS)*/
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (from FetchNext)*/
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in (from FetchNext)*/
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* GC2_out (from FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);
    /* GC2_out get boundary data */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,80000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,80000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,70000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,70000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC2_in (from FetchNext, no call to MSM) */

    /* GC2_in (from FetchByPos) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[8], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[9], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[10], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* Two GC-holes, assignment between GC1 and GC2 */
static void asmTest9_10(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_10");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_10 scenario: <---|BOF--M1--|GC1|--M2--|S1|--M3--|GC2|-M4---- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    start substitution position: <30000, 60000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_10 Case 1:  <---|BOF--M1--|GC1|--M2--|S1|--M3--|GC2|-M4----   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_10 Case 1: start");

    Test9_10_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[5] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[6] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,10000);
    nPositionOffset[2] = i32_to_xint64_t(0,80000);
    VerifyFromPosition_Forward(nPositionOffset,3, 7, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_10 Case 1: end");

    //tbd - add backward

}


static void Test9_12_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_12_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_12 scenario: <---|BOF--M1-[S1out--|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <50000,70000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,50000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,70000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,70000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,50000);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,70000);//tbd
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,70000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_12_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_12_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_12 scenario: <---|BOF--M1-[S1out--|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <50000,70000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,50000);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,70000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,70000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* S1_out (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_out (FetchNext from spot boundary) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,50000);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,70000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,70000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_11_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_11_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_11 scenario: <---|BOF--M1--|S1|--M2--|GC1|--M3---

    BOF position: <0,0>
    GC1 position: <70000,90000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

        ASM_INDEX_EVENT_TYPE_RASP_EVENT,

        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

        MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,70000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,70000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,90000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,90000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,70000);
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,70000);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,90000);
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,90000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_11_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_11_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_11 scenario: <---|BOF--M1--|S1|--M2--|GC1|--M3---

    BOF position: <0,0>
    GC1 position: <70000,90000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,70000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,70000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,90000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,90000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* GC1_out (ByPosition) */
//     returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
//     returnAssignHandle.bIs_dummy_handle=true;
//     AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
//         ASM_INDEX_EVENT_TYPE_RASP_EVENT,
//         ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
//         i64zero, i64zero, i64zero, i64zero,
//         returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);
// 
//     /* GC1 boundaries */
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,70000);
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,70000);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,90000);
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,90000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_in (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

        ASM_INDEX_EVENT_TYPE_RASP_EVENT,

        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchPrev) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    ASM_TEST_LOG_FN_EXIT("end");
}
/*===========================================================================*/
/* One GC-hole, assignment before GC1 */
static void asmTest9_11(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_11");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_11 scenario: <---|BOF--M1--|S1|--M2--|GC1|--M3--- 

    BOF position: <0,0>
    GC1 position: <70000,90000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_11 scenario: <---|BOF--M1--|S1|--M2--|GC1|--M3---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_11 Case 1: start");

    Test9_11_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,90000);
    VerifyFromPosition_Forward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_11 Case 1: end");

    //tbd - returns first entry from the playlist but fails to get prev transition. Is it legal to ask for ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(endSegmentPosition)?
    /*-----------------------------------------------------------------------------------------*/
    /* Test9_11 scenario: <---|BOF--M1--|S1|--M2--|GC1|--M3---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_11 Case 2: start");

    Test9_11_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,70000);
    VerifyFromPosition_Backward(nPositionOffset,2, 6, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_11 Case 2: end");


}

/*===========================================================================*/
/* One GC-hole, S1_out before GC1, S1_in lost */
static void asmTest9_12(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_12");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_12 scenario: <---|BOF--M1-[S1out--|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <50000,70000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_12 scenario: <---|BOF--M1-[S1out--|GC1|--M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_12 Case 1: start");

    Test9_12_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,70000);
    VerifyFromPosition_Forward(nPositionOffset,2, 4, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_12 Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_12 scenario: <---|BOF--M1-[S1out--|GC1|--M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_12 Case 2: start");

    Test9_12_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,49000);
    VerifyFromPosition_Backward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_12 Case 2: end");


}

static void Test9_13_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_13_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_13 scenario: <---|BOF--M1-|GC1|--S1_in]-M2--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_in (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

        ASM_INDEX_EVENT_TYPE_RASP_EVENT,

        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

        ASM_INDEX_EVENT_TYPE_RASP_EVENT,

        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

        MSM_INDEXER_STATUS_OK, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_13_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_13_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_13 scenario: <---|BOF--M1-|GC1|--S1_in]-M2--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* S1_in (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 

        ASM_INDEX_EVENT_TYPE_RASP_EVENT,

        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 

        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 

        MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_in (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* BOF (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
//     pEnd_boundary.assign_handle=returnAssignHandle;
//     pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);//tbd
//     pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
//     pStart_boundary.assign_handle=returnAssignHandle;
//     pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
//     pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
//     AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* One GC-hole, S1_in after GC1, S1_out lost */
static void asmTest9_13(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_13");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_13 scenario: <---|BOF--M1-|GC1|--S1_in]-M2--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_13 scenario: <---|BOF--M1-|GC1|--S1_in]-M2---    */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_13 Case 1: start");

    Test9_13_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,50000);
    VerifyFromPosition_Forward(nPositionOffset,2, 4, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_13 Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_13 scenario: <---|BOF--M1-|GC1|--S1_in]-M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_13 Case 2: start");

    Test9_13_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,19999);
    VerifyFromPosition_Backward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_13 Case 2: end");
}
static void Test9_14_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_14_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_14 scenario: <---|BOF--M1--|S1|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <60001,80000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,60000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,60000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,80000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,80000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_14_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_14_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_14 scenario: <---|BOF--M1--|S1|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <60001,80000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,60000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,60000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,80000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,80000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* S1_in (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchPrev) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* S1 adjacent to GC1 (B2B S1|GC) */
static void asmTest9_14(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_14");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_14 scenario: <---|BOF--M1--|S1|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <60001,80000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_14 scenario: <---|BOF--M1--|S1|GC1|--M2---    */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14 Case 1: start");

    Test9_14_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,80000);
    VerifyFromPosition_Forward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14 Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_14 scenario: <---|BOF--M1--|S1|GC1|--M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14 Case 2: start");

    Test9_14_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,60000);
    VerifyFromPosition_Backward(nPositionOffset,2, 6, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14 Case 2: end");
}

static void Test9_14a_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_14a_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_14a scenario: <---|BOF--M1--|S1|M|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <60015,80000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,60015);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,60015);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,80000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,80000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_14a_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_14a_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_14a scenario: <---|BOF--M1--|S1|M|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <60015,80000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,60015);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,60015);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,80000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,80000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* S1_in (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchPrev) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* S1 adjacent to GC1 (B2B S1|GC) */
static void asmTest9_14a(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_14a");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_14a scenario: <---|BOF--M1--|S1|M|GC1|--M2--- 

    BOF position: <0,0>
    GC1 position: <60015,80000>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_14a scenario: <---|BOF--M1--|S1|M|GC1|--M2---    */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14a Case 1: start");

    Test9_14a_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,80000);
    VerifyFromPosition_Forward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14a Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_14a scenario: <---|BOF--M1--|S1|M|GC1|--M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14a Case 2: start");

    Test9_14a_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,60014);
    VerifyFromPosition_Backward(nPositionOffset,2, 6, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_14a Case 2: end");
}

static void Test9_15_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_15_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_15 scenario: <---|BOF--M1--|GC1|S1|--M2--- 

    BOF position: <0,0>
    GC1 position: <20000,29999>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,29999);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,29999);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* S1_out (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);
    
    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_15_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_15_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_15 scenario: <---|BOF--M1--|GC1|S1|--M2--- 

    BOF position: <0,0>
    GC1 position: <20000,29999>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* S1_in (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchPrev) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_in (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,29999);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,29999);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_out (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1-out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}
/*===========================================================================*/
/* GC1 adjacent to S1 (B2B GC|S1) */
static void asmTest9_15(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_15");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_15 scenario: <---|BOF--M1--|GC1|S1|--M2--- 

    BOF position: <0,0>
    GC1 position: <20000,29999>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_15 scenario: <---|BOF--M1--|GC1|S1|--M2---    */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15 Case 1: start");

    Test9_15_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,29999);
    VerifyFromPosition_Forward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15 Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_15 scenario: <---|BOF--M1--|GC1|S1|--M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15 Case 2: start");

    Test9_15_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,20000);
    VerifyFromPosition_Backward(nPositionOffset,2, 6, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15 Case 2: end");
}

static void Test9_15a_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_15a_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_15 scenario: <---|BOF--M1--|GC1|M|S1|--M2--- 

    BOF position: <0,0>
    GC1 position: <20000,29985>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,29985);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,29985);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* S1_out (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_15a_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_15a_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_15 scenario: <---|BOF--M1--|GC1|M|S1|--M2--- 

    BOF position: <0,0>
    GC1 position: <20000,29985>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* S1_in (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchPrev) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_in (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,29985);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,29985);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_out (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1-out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}
/*===========================================================================*/
/* GC1 adjacent to S1 (B2B GC|S1) */
static void asmTest9_15a(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_15a");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_15a scenario: <---|BOF--M1--|GC1|M|S1|--M2--- 

    BOF position: <0,0>
    GC1 position: <20000,29985>
    start substitution position: <30000, 60000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_15a scenario: <---|BOF--M1--|GC1|M|S1|--M2---    */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15 Case 1: start");

    Test9_15a_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,29985);
    VerifyFromPosition_Forward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15a Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_15 scenario: <---|BOF--M1--|GC1|S1|--M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15a Case 2: start");

    Test9_15a_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,20000);
    VerifyFromPosition_Backward(nPositionOffset,2, 6, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_15a Case 2: end");
}

static void Test9_16_FromBOFUntilGC1Forward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_16_FromBOFUntilGC1Forward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_16 scenario: <---|BOF--|GC1|----|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);
    /* GC1_out get boundary data */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out with status=MSM_INDEXER_STATUS_END_OF_SEGMENT (from FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_16_FromGC2EndBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_16_FromGC2EndBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_16 scenario: <---|BOF--|GC1|----|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */
    
    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
    
    /* GC2_in (ByPosition)*/
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
    /* GC2_out get boundary data */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,80000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,80000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,70000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,70000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);
    
    /* GC1_in (ByPosition)*/
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC2_out (FetchNext from BOS) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* Read GC1_out, read GC2_in, merge unknown region between them */
static void asmTest9_16(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_16");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_16 scenario: <---|BOF--|GC1|----|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_16 scenario: <---|BOF--|GC1|----|GC2|--    */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_16 Case 1: start");

    Test9_16_FromBOFUntilGC1Forward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;

    nPositionOffset[0] = i64zero;
    VerifyFromPosition_Forward(nPositionOffset,1, 2, entriesArr, additionalDataArr);

    Test9_16_FromGC2EndBackward();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);
    /* verify entries type from curPos backward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,80000);
    nPositionOffset[1] = i32_to_xint64_t(0,70000);
    nPositionOffset[2] = i32_to_xint64_t(0,4900);
    VerifyFromPosition_Backward(nPositionOffset,3, 6, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_16 Case 1: end");
}

static void Test9_17_FromS1InBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_17_FromS1InBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_17 scenario: <---|BOF--|GC1|--|S1|--|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    S1 position: <30000,60000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    /* S1_in (ByPosition)*/
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (GetPrev) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_in */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
    /* GC1 Boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_out (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (ByPosition) */


    ASM_TEST_LOG_FN_EXIT("end");

}
/*===========================================================================*/
/* Read GC1_out, read S1_in, merge unknown region between them */
static void asmTest9_17(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_17");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_17 scenario: <---|BOF--|GC1|--|S1|--|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    S1 position: <30000,60000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_17 scenario: <---|BOF--|GC1|--|S1|--|GC2|--     */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_17 Case 1: start");

    Test9_16_FromBOFUntilGC1Forward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;

    nPositionOffset[0] = i64zero;
    VerifyFromPosition_Forward(nPositionOffset,1, 2, entriesArr, additionalDataArr);

    Test9_17_FromS1InBackward();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);
    /* verify entries type from curPos backward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,65000);
    nPositionOffset[1] = i32_to_xint64_t(0,4900);
    VerifyFromPosition_Backward(nPositionOffset,2, 6, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_17 Case 1: end");
}

static void Test9_18_FromS1UntilEOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_18_FromS1UntilEOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_18 scenario: <---|BOF--|GC1|--|S1|--|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    S1 position: <30000,60000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* S1_out */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* GC2_out */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC2 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,80000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,80000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,70000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,70000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC2_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* EOF (from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* EOF */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_18_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_18_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_18 scenario: <---|BOF--|GC1|--|S1|--|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    S1 position: <30000,60000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
    AsmMsmStubsClearAssignmentData();
    AsmMsmStubsClearBoundaryParamsData();

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);
    /* GC1 Boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,5000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,5000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,10000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,10000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* S1_out (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* Read S1_out till EOF, then read from BOF, merge unknown region between them */
static void asmTest9_18(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_18");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_18 scenario: <---|BOF--|GC1|--|S1|--|GC2|-- 

    BOF position: <0,0>
    GC1 position: <5000,10000>
    S1 position: <30000,60000>
    GC2 position: <70000,80000>
    append position: No append point
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_18 scenario: <---|BOF--|GC1|--|S1|--|GC2|--     */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_18 Case 1: start");

    Test9_18_FromS1UntilEOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i32_to_xint64_t(0,30000);
    nPositionOffset[1] = i32_to_xint64_t(0,80000);
    VerifyFromPosition_Forward(nPositionOffset,2, 4, entriesArr, additionalDataArr);

    Test9_18_FromBOFForward();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);
    /* verify entries type from curPos forward */
    //entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[5] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[5] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[6] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i32_to_xint64_t(0,0);
    nPositionOffset[1] = i32_to_xint64_t(0,10000);
    nPositionOffset[2] = i32_to_xint64_t(0,80000);
    VerifyFromPosition_Forward(nPositionOffset,3, 7, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_18 Case 1: end");

}

static void Test9_19_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_19_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_19 scenario: <---|BOF--M1--append--M2-|GC1|--M3--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    append position: <15000>
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* Append (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 15000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* Append (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 15000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_out */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_19_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_19_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_19 scenario: <---|BOF--M1--append--M2-|GC1|--M3--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    append position: <15000>
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* EOF (FetchNext from BOS) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    /* Append (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 15000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* BOF (FetchPrev) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* Append (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 15000);
    nPacket = i32_to_xint64_t(0, 750000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* One GC-hole, append before GC-hole */
static void asmTest9_19(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[2]; 

    DIAG_DECLARE_FUNCTION("asmTest9_19");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_19 scenario: <---|BOF--M1--append--M2-|GC1|--M3--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    append position: <10000>
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_19 scenario: <---|BOF--M1--append--M2-|GC1|--M3---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_19 Case 1: start");

    Test9_19_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,50000);
    VerifyFromPosition_Forward(nPositionOffset,2, 3, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_19 Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_19 scenario: <---|BOF--M1--append--M2-|GC1|--M3---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_19 Case 2: start");

    Test9_19_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,20000);
    VerifyFromPosition_Backward(nPositionOffset,2, 4, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_19 Case 2: end");
}

static void Test9_20_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_20_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_20 scenario: <---|BOF--M1--|GC1|---M2--append---M3--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    append position: <60000>
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* Append (FetchNext from BOS) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* Append (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

static void Test9_20_FromEOFBackward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_20_FromEOFBackward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_20 scenario: <---|BOF--M1--|GC1|---M2---append---M3---

    BOF position: <0,0>
    GC1 position: <20000,50000>
    append position: <60000>
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* Append (ByPosition) */
    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i64zero;

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
        ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_in (FetchPrev from Append) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,20000);
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,20000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);
    pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* BOF (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* GC1_out (FetchNext from BOF) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);


    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* One GC-hole, append after GC-hole */
static void asmTest9_20(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[2]; 

    DIAG_DECLARE_FUNCTION("asmTest9_20");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_20 scenario: <---|BOF--M1--|GC1|---M2---append---M3--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    append position: <60000>
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_20 scenario: <---|BOF--M1--|GC1|---M2---append---M3---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_20 Case 1: start");

    Test9_20_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,50000);
    VerifyFromPosition_Forward(nPositionOffset,2, 3, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_20 Case 1: end");

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_19 scenario: <---|BOF--M1---|GC1|----M2---append---M3---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_20 Case 2: start");

    Test9_20_FromEOFBackward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

    nPositionOffset[0] = i32_to_xint64_t(0,130000);
    nPositionOffset[1] = i32_to_xint64_t(0,20000);
    VerifyFromPosition_Backward(nPositionOffset,2, 4, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_20 Case 2: end");
}

static void Test9_21_FromGC1Forward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_21_FromGC1Forward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_21 scenario: <---|BOF--|GC1|--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* Set position inside GC-hole - read correct status from MDI */
static void asmTest9_21(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_ID	 nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
    ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
    ASM_TEST_FETCH_LISTENER_MSG		 msg;

    DIAG_DECLARE_FUNCTION("asmTest9_21");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_21 scenario: <---|BOF--|GC1|--- 

    BOF position: <0,0>
    GC1 position: <20000,50000>
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_21 scenario: <---|BOF--|GC1|---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_21 Case 1: start");

    Test9_21_FromGC1Forward();

    /* verify cannot read data */
    ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
        i32_to_xint64_t(0,25000),
        ASM_TEST9_FetchListener,
        &eFetchStatus, &nEntryID, NULL));

    ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

    ASM_TEST_Time_DelayMilli(250U);

    ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
        ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

    ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_21 Case 1: end");

}

static void Test9_22_FromBOFForward(void)
{
    xint64_t nPts = i64zero;
    xint64_t nPacket = i64zero;
    xint64_t nDuration = i64zero;
    xint64_t nPositionOffset = i64zero;
    MSM_INDEXER_BOUNDARY pStart_boundary;
    MSM_INDEXER_BOUNDARY pEnd_boundary;
    MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
    xint64_t vfile_end_offset;
    xint64_t vfile_start_offset=i64zero;

    DIAG_DECLARE_FUNCTION("Test9_22_FromBOFForward");

    ASM_TEST_LOG_FN_ENTRY();

    /* Test9_22 scenario: <---|BOF--M1-[S1out--|GC1|-S1in]-M2--- 

    BOF position: <0,0>
    GC1 position: <40000,50000>
    start substitution position: <30000, 60000>
    EOF position: <0,130000> */

    CreateAndRunPlayback1();

    ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

    vfile_end_offset = i32_to_xint64_t(0, 130000);
    AsmMsmMfsStubsSetVfileData(vfile_start_offset,
        vfile_end_offset,
        MSM_MFS_STATUS_OK,
        MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    /* S1_out (FetchNext from BOF) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* S1_out (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x05651EE4);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, 
        nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

    /* GC1_out (FetchNext) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_END_OF_SEGMENT, 0U);

    /* GC1 boundaries */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    pEnd_boundary.assign_handle=returnAssignHandle;
    pEnd_boundary.position_by_packet=i32_to_xint64_t(0,40000);//tbd
    pEnd_boundary.position_by_time=i32_to_xint64_t(0,40000);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    pStart_boundary.assign_handle=returnAssignHandle;
    pStart_boundary.position_by_packet=i32_to_xint64_t(0,50000);//tbd
    pStart_boundary.position_by_time=i32_to_xint64_t(0,50000);
    AsmMsmStubsSetBoundaryParamsData(&pStart_boundary,&pEnd_boundary,MSM_INDEXER_STATUS_OK);

    /* GC1_in (ByPosition) */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        i64zero, i64zero, i64zero, i64zero,
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT, 0U);

    /* S1_in (from BOS) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);

    /* S1_in (FetchNext) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);

    returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        0x21, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
        nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
        MSM_INDEXER_STATUS_OK, 0U);
    

    /* EOF (FetchNext) */
    MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
        ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, 
        nPts, nPositionOffset, nPacket, nDuration, returnAssignHandle,
        MSM_INDEXER_STATUS_END_OF_FILE, 0U);

    ASM_TEST_LOG_FN_EXIT("end");

}

/*===========================================================================*/
/* GC-hole starts and ends in the middle of S1 */
static void asmTest9_22(void)
{
    ASM_COMMON_PLAYLIST_ENTRY_TYPE entriesArr[MAX_TEST_PLAYLIST_ENTRIES];
    xint64_t nPositionOffset[3]; 

    DIAG_DECLARE_FUNCTION("asmTest9_22");

    ASM_TEST_LOG_FN_ENTRY();

    memset(additionalDataArr, 0, sizeof(uint8_t)*MAX_TEST_PLAYLIST_ENTRIES);

    /* Test9_22 scenario: <---|BOF--M1-[S1out--|GC1|-S1in]-M2--- 

    BOF position: <0,0>
    GC1 position: <40000,50000>
    start substitution position: <30000, 60000>
    EOF position: <0,130000> */

    /*-----------------------------------------------------------------------------------------*/
    /* Test9_22 scenario: <---|BOF--M1-[S1out--|GC1|-S1in]-M2---   */
    ASM_TEST_LOG_LOW_REPORT_0("Test9_22 Case 1: start");

    Test9_22_FromBOFForward();

    /* verify entries type from curPos forward */
    entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
    entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
    entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
    entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
    additionalDataArr[3] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
    entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

    nPositionOffset[0] = i64zero;
    nPositionOffset[1] = i32_to_xint64_t(0,50000);
    VerifyFromPosition_Forward(nPositionOffset,2, 5, entriesArr, additionalDataArr);

    ClearTestData();
    ASM_TEST_LOG_LOW_REPORT_0("Test9_22 Case 1: end");

//     /*-----------------------------------------------------------------------------------------*/
//     /* Test9_12 scenario: <---|BOF--M1-[S1out--|GC1|--M2---   */
//     ASM_TEST_LOG_LOW_REPORT_0("Test9_12 Case 2: start");
// 
//     Test9_12_FromEOFBackward();
// 
//     /* verify entries type from curPos forward */
//     entriesArr[0] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
//     entriesArr[1] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
//     additionalDataArr[1] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL | MASK_VERIFY_DATA_SKIPPED_GAP;
//     entriesArr[2] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
//     additionalDataArr[2] = MASK_VERIFY_DATA_SKIPPED | MASK_VERIFY_DATA_SKIPPED_ONLY_TAIL;
//     entriesArr[3] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
//     entriesArr[4] = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
// 
//     nPositionOffset[0] = i32_to_xint64_t(0,130000);
//     nPositionOffset[1] = i32_to_xint64_t(0,49000);
//     VerifyFromPosition_Backward(nPositionOffset,2, 5, entriesArr, additionalDataArr);
// 
//     ClearTestData();
//     ASM_TEST_LOG_LOW_REPORT_0("Test9_12 Case 2: end");

}

static void Test9_7_FromBOFBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_7_FromBOFBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  BOF|-curpos-{-S1|--M1---- */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    /* BOF */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (called from BOF to determine second region from BOF)*/
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (FetchNext() for second boundary)*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_8_FromBOFBackward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_8_FromBOFBackward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  BOF|-curpos--S1|--M1---- */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_start_offset = i32_to_xint64_t(0, 40000);
	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1-in with MSM_INDEXER_STATUS_BEGINNING_OF_FILE */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (called from BOF to determine second region from BOF)*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (FetchNext() for second boundary)*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_7_FromM2Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_7_FromM2Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  BOF|----{--S1|-curpos-M1---- */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1-in with MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID,0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* MSM_INDEXER_STATUS_BEGINNING_OF_FILE from FetchPrev() */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (called from BOF to determine second region from BOF)*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_8_FromM2Backward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_8_FromM2Backward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  BOF|----{--S1|-curpos-M1---- */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_start_offset = i32_to_xint64_t(0, 40000);
	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1-in with MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID,0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* MSM_INDEXER_STATUS_BEGINNING_OF_FILE from FetchPrev() */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (called from BOF to determine second region from BOF)*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}


static void Test9_7_FromM2Forward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_7_FromM2Forward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  BOF|----{--S1|-curpos-M1---- */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* S1-in with MSM_INDEXER_STATUS_OK */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}
static void Test9_7_FromBOFForward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_7_FromBOFForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario:  BOF|--curpos--{--S1|--M1---- */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);
    
    /* BOF */
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (called from BOF to determine second region from BOF) */
    nPts = i32_to_xint64_t(0, 0x058E51C4);
    nPositionOffset = i32_to_xint64_t(0, 60000);
    nPacket = i32_to_xint64_t(0, 3000000);
    nDuration = i32_to_xint64_t(0, 2700000);
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (FetchNext()) */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void Test9_8_FromBOFForward(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("Test9_8_FromBOFForward");

	ASM_TEST_LOG_FN_ENTRY();

	/* Forward scenario: --[S1-BOF|--curpos---S1]--M1---- */

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	vfile_start_offset = i32_to_xint64_t(0, 40000);
	vfile_end_offset = i32_to_xint64_t(0, 100000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

    /* BOF */
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (called from BOF to determine second region from BOF) */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* S1-in with MSM_INDEXER_STATUS_OK (FetchNext()) */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, 
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

	/* no more data in cache */
	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
		ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_TEST_LOG_FN_EXIT("end");
}





