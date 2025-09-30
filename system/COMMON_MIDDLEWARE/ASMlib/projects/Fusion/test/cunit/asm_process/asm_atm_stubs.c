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

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_common.h"
#include "asm_test_debug.h"
#include "asm_test_common.h"
#include "asm_test_utils.h"
#include "atm_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

#define ASM_ATM_STUBS_MAX_SESSIONS (30U)
#define ASM_ATM_STUBS_MAX_CURSORS (5U)
#define ASM_ATM_STUBS_MAX_CONTEXTS ASM_ATM_STUBS_MAX_SESSIONS
#define ASM_ATM_STUBS_MAX_REPORTS (10U)

typedef struct _ASM_ATM_STUB_SESSION
{
	ATM_COMMON_HANDLE m_hPlaylist;
	uint8_t* m_pRulesPayload;
	uint32_t m_nPayloadLength;
	ATM_COMMON_AD_ENTRY_DATA *m_pAdArray;
	uint16_t m_nMaxArraySize;
	ATM_COMMON_EVAL_RULES_CALLBACK m_pCallback;
	bool m_bIsAborted;
}ASM_ATM_STUB_SESSION;

typedef struct _ASM_ATM_STUB_CONTEXT
{
	ATM_COMMON_HANDLE m_hContext;
	ATM_COMMON_CONTEXT_TYPE m_eType;
	ATM_COMMON_HANDLE m_pCursors[ASM_ATM_STUBS_MAX_CURSORS];
}ASM_ATM_STUB_CONTEXT;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ASM_ATM_STUB_SESSION AsmAtmStubsSessions[ASM_ATM_STUBS_MAX_SESSIONS];

static uint32_t AsmAtmStubsInitializedCounter = 0U;

static ATM_COMMON_HANDLE AsmAtmStubsNextHandle = 0U;

static bool ATM_AbortAsyncCompletion = false;

static uint32_t nInstancesCommonCounter = 0U;

static ASM_ATM_STUB_CONTEXT AsmAtmStubsContexts[ASM_ATM_STUBS_MAX_CONTEXTS];

static uint32_t AsmAtmStubsLastContextHandle = 0U;

static uint32_t AsmAtmStubsLastCursorHandle = 0U;

static uint32_t AsmAtmPromoBufferLen = 0u;
static uint8_t* AsmAtmPromoBuffer = NULL;

static ASM_ATM_STUB_VIEWING_REPORT AsmAtmStubsViewingReports[ASM_ATM_STUBS_MAX_REPORTS];
static ASM_ATM_STUB_SESSION_REPORT AsmAtmStubsSessionReports[ASM_ATM_STUBS_MAX_REPORTS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static char* printATMContextType(ATM_COMMON_CONTEXT_TYPE eConType);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

SYSTEM_STATUS ATM_API_Init(void)
{
	uint32_t i = 0U;
	uint32_t j = 0U;

	DIAG_DECLARE_FUNCTION("ATM_API_Init");
	ASM_TEST_LOG_FN_ENTRY();
	if(AsmAtmStubsInitializedCounter == 0U)
	{
		for(i=0; i<ASM_ATM_STUBS_MAX_SESSIONS; i++)
		{
			AsmAtmStubsSessions[i].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
		}

		for(i=0; i<ASM_ATM_STUBS_MAX_CONTEXTS; i++)
		{
			AsmAtmStubsContexts[i].m_hContext = ATM_COMMON_HANDLE_INVALID;
			for(j=0; j<ASM_ATM_STUBS_MAX_CURSORS; j++)
			{
				AsmAtmStubsContexts[i].m_pCursors[j] = ATM_COMMON_HANDLE_INVALID;
			}
		}

		for(i=0; i<ASM_ATM_STUBS_MAX_REPORTS; i++)
		{
			AsmAtmStubsViewingReports[i].m_eSessionType = ATM_COMMON_REPORT_SESSION_TYPE_NONE;
			AsmAtmStubsSessionReports[i].sessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_NONE;
		}

		AsmAtmStubsNextHandle= 0U;
		AsmAtmStubsLastContextHandle = 0U;
		AsmAtmStubsLastCursorHandle = 0U;
	}

	AsmAtmStubsInitializedCounter++;

	ATM_AbortAsyncCompletion = false;

	nInstancesCommonCounter = 0U;

	return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS ATM_API_Term(void)
{
	DIAG_DECLARE_FUNCTION("ATM_API_Term");
	ASM_TEST_LOG_FN_ENTRY();
	if(AsmAtmStubsInitializedCounter > 0U)
	{
		AsmAtmStubsInitializedCounter--;
		return ASM_COMMON_STATUS_OK;
	}
	else
	{
		return ASM_COMMON_STATUS_FAILURE;
	}
}


SYSTEM_STATUS ATM_API_EvaluateRulesData(ATM_COMMON_HANDLE				context_handle,
										ATM_COMMON_HANDLE				cursor_handle,
										uint8_t * rules_payload,
										uint32_t payload_length,
										ATM_COMMON_AD_ENTRY_DATA *ad_array,
										uint16_t max_array_size,
										ATM_COMMON_EVAL_RULES_CALLBACK callback,
										ATM_COMMON_HANDLE *playlist_handle,SYSTEMLOCATOR_Handle m_hSourceLocator)
{
	uint32_t i = 0U;
	uint32_t j = 0U;
	bool bFound = false;

	DIAG_DECLARE_FUNCTION("ATM_API_EvaluateRulesData");

	*playlist_handle = ATM_COMMON_HANDLE_INVALID;

	ASM_TEST_LOG_LOW_REPORT_1("context_handle =%d", context_handle);
	ASM_TEST_LOG_LOW_REPORT_1("cursor_handle =%d", cursor_handle);


	for(i = 0U; i<ASM_ATM_STUBS_MAX_CONTEXTS && bFound == false; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext == context_handle)
		{
			for(j=0; j<ASM_ATM_STUBS_MAX_CURSORS; j++)
			{
				if(AsmAtmStubsContexts[i].m_pCursors[j] == cursor_handle)
				{
					bFound = true;
					break;
				}
			}
			break;
		}
	}

	if(bFound == true)
	{
		for(i=0U; i<ASM_ATM_STUBS_MAX_SESSIONS; i++)
		{
			if(AsmAtmStubsSessions[i].m_hPlaylist == ATM_COMMON_HANDLE_INVALID)
			{
				AsmAtmStubsSessions[i].m_hPlaylist = AsmAtmStubsNextHandle;
				AsmAtmStubsSessions[i].m_pRulesPayload = rules_payload;
				AsmAtmStubsSessions[i].m_nPayloadLength = payload_length;
				AsmAtmStubsSessions[i].m_pAdArray = ad_array;
				AsmAtmStubsSessions[i].m_nMaxArraySize = max_array_size;
				AsmAtmStubsSessions[i].m_pCallback = callback;
				AsmAtmStubsSessions[i].m_bIsAborted = false;
				*playlist_handle = AsmAtmStubsNextHandle;
				AsmAtmStubsNextHandle++;
				nInstancesCommonCounter++;
				return ASM_COMMON_STATUS_OK;
			}
		}
	}

	return ASM_COMMON_STATUS_FAILURE;
}

SYSTEM_STATUS ATM_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle,
											   bool * is_abort)
{
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ATM_API_AbortRulesDataEvaluation");
	ASM_TEST_LOG_LOW_REPORT_1("playlist_handle =%d", playlist_handle);
	
	for(i=0U; i<ASM_ATM_STUBS_MAX_SESSIONS; i++)
	{
		if(AsmAtmStubsSessions[i].m_hPlaylist == playlist_handle)
		{
			if(ATM_AbortAsyncCompletion == false)
			{
				AsmAtmStubsSessions[i].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
				*is_abort = true;
				nInstancesCommonCounter--;
				ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter reduced to %d", nInstancesCommonCounter);
				return ASM_COMMON_STATUS_OK;
			}
			else
			{	
				AsmAtmStubsSessions[i].m_bIsAborted = true;
				*is_abort = false;
				return ASM_COMMON_STATUS_OK;
			}
		}
	}

	return ASM_COMMON_STATUS_FAILURE;
}

void ASM_ATM_STUB_Notify(uint32_t nTestNumber, uint32_t nPos)
{
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	DIAG_DECLARE_FUNCTION("ASM_ATM_STUB_Notify");

	ASM_TEST_LOG_LOW_REPORT_1("Before nInstancesCommonCounter =%d", nInstancesCommonCounter);

	if (AsmAtmStubsSessions[nPos].m_hPlaylist == ATM_COMMON_HANDLE_INVALID)
	{
		ASM_TEST_LOG_LOW_REPORT_0("already aborted, don't notify");	
		return;
	}
	if(nPos < 30U)
	{
		switch (nTestNumber)
		{
		case 0:
			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 0U, E_ATM_COMMON_REQUEST_STATE_ERROR);

			nInstancesCommonCounter--; /* no instance to release */
			ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter =%d", nInstancesCommonCounter);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;

		case 1:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 10000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 10000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 8U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 2:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 2U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 12U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 1002:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 2U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 29981U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 12U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 3:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 3U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 30U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 300U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 23U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 4:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 4U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 40U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 400U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 304U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 5:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 5U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 50U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 500U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 405U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 6:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 6U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 60U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 600U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 506U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 7:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 7U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 70U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 700U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 607U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 8:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 8U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 80U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 800U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 708U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 9:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 9U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 90U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 900U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 10000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 10000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 809U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 101:
			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 0U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			nInstancesCommonCounter--; /* no instance to release */
			ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter =%d", nInstancesCommonCounter);
			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 102:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 102U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 602U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 602U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 26000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 26000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 602U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 201:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 201U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20120U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 201200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 201U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 1201:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 201U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20120U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 201200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30018U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 201U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 202:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 202U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20220U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 202200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 202U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 1202:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 202U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20220U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 202200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 29982U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 202U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 203:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 203U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20320U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 203200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 203U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 1203:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 203U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 20320U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 203200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30019U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 203U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 210:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 210U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 21020U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 210200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 210U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 1210:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 210U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 21020U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 210200U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30019U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 30000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 210U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 302:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 2U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 2U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 2U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 10000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 10000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 22U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pAdArray[1].campaign_id = 3U;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].ad_id = 33U;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].ad_instance_id = 333U;
			nInstancesCommonCounter++; /* second instance for this atm handle */
			ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter =%d", nInstancesCommonCounter);
			AsmAtmStubsSessions[nPos].m_pAdArray[1].duration = 10000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].out_pts = i32_to_xint64_t(0, 10000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[1].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 33U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[1].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pAdArray[2].campaign_id = 4U;
			AsmAtmStubsSessions[nPos].m_pAdArray[2].ad_id = 44U;
			AsmAtmStubsSessions[nPos].m_pAdArray[2].ad_instance_id = 444U;
			nInstancesCommonCounter++; /* third instance for this atm handle */
			ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter =%d", nInstancesCommonCounter);
			AsmAtmStubsSessions[nPos].m_pAdArray[2].duration = 10000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[2].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[2].out_pts = i32_to_xint64_t(0, 10000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[2].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 44U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[2].syslocator_handle = hEventLocator;


			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 3U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 30201:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 5U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 5U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 5U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 15000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 15000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 55U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pAdArray[1].campaign_id = 6U;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].ad_id = 66U;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].ad_instance_id = 666U;
			nInstancesCommonCounter++; /* second instance for this atm handle */
			ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter =%d", nInstancesCommonCounter);
			AsmAtmStubsSessions[nPos].m_pAdArray[1].duration = 15000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[1].out_pts = i32_to_xint64_t(0, 15000U*90U);
			AsmAtmStubsSessions[nPos].m_pAdArray[1].in_pts = i64zero;

			ASMTestCreateEventLocator(1U, 66U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[1].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 2U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 1301:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 10000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 0x927C0);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i32_to_xint64_t(1, 0xFFFB6C20);

			ASMTestCreateEventLocator(1U, 8U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 1308:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 8U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 80U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 800U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i32_to_xint64_t(0, 0x249F00);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i32_to_xint64_t(1, 0xFFFB6C20);

			ASMTestCreateEventLocator(1U, 708U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = hEventLocator;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;
		case 2001:
			AsmAtmStubsSessions[nPos].m_pAdArray[0].campaign_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_id = 1U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_instance_id = 0xFFFFFFFFU;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].duration = 30000U;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].ad_type = E_ATM_COMMON_AD_TYPE_LIVE;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].out_pts = i64zero;
			AsmAtmStubsSessions[nPos].m_pAdArray[0].in_pts = i64zero;

			nInstancesCommonCounter--; /* no instance to release */
			ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter =%d", nInstancesCommonCounter);
			AsmAtmStubsSessions[nPos].m_pAdArray[0].syslocator_handle = SYSTEMLOCATOR_NULL_HANDLE;

			AsmAtmStubsSessions[nPos].m_pCallback(AsmAtmStubsSessions[nPos].m_hPlaylist,
				AsmAtmStubsSessions[nPos].m_pAdArray, 1U, E_ATM_COMMON_REQUEST_STATE_SUCCESS);

			AsmAtmStubsSessions[nPos].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
			return;

		default:
			ASM_CHECK_TRUE(false);
			return;
		}
	}	

	ASM_CHECK_TRUE(false);
}

SYSTEM_STATUS ASM_ATM_STUB_NotifyAbort(void)
{
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION(__func__);
	
	for(i=0U; i<ASM_ATM_STUBS_MAX_SESSIONS; i++)
	{
		if((AsmAtmStubsSessions[i].m_hPlaylist != ATM_COMMON_HANDLE_INVALID))
		{
			if(AsmAtmStubsSessions[i].m_bIsAborted == true)
			{
				if(AsmAtmStubsSessions[i].m_pCallback != NULL)
				{
					AsmAtmStubsSessions[i].m_pCallback(AsmAtmStubsSessions[i].m_hPlaylist,
						AsmAtmStubsSessions[i].m_pAdArray, 0U, E_ATM_COMMON_REQUEST_STATE_ABORTED);
					AsmAtmStubsSessions[i].m_hPlaylist = ATM_COMMON_HANDLE_INVALID;
					nInstancesCommonCounter--;
					return ASM_COMMON_STATUS_OK;
				}
				else
				{	
					return ASM_COMMON_STATUS_FAILURE;
				}
			}
		}
	}

	return ASM_COMMON_STATUS_FAILURE;

}

void ASM_ATM_STUB_SetAsyncAbortCompletion(bool bAsyncCompletion)
{
	ATM_AbortAsyncCompletion = bAsyncCompletion;
}

uint32_t ASM_ATM_STUB_GetNumOfEvaluateRequests(void)
{
	uint32_t nRequests = 0U;
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_SESSIONS; i++)
	{
		if(AsmAtmStubsSessions[i].m_hPlaylist != ATM_COMMON_HANDLE_INVALID)
		{
			nRequests++;
		}
	}
	return nRequests;
}

SYSTEM_STATUS ATM_API_ReleaseInstance(uint32_t ad_instance_id)
{
	DIAG_DECLARE_FUNCTION("ATM_API_ReleaseInstance");

	nInstancesCommonCounter--;

	ASM_TEST_LOG_LOW_REPORT_1("After release nInstancesCommonCounter =%d", nInstancesCommonCounter);

	return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS ASM_ATM_STUB_CheckAllInstancesReleased(void)
{
	DIAG_DECLARE_FUNCTION("ASM_ATM_STUB_CheckAllInstancesReleased");

	ASM_TEST_LOG_LOW_REPORT_1("nInstancesCommonCounter =%d", nInstancesCommonCounter);

	if(nInstancesCommonCounter == 0U)
	{
		return ASM_COMMON_STATUS_OK;
	}
	else
	{
		return ASM_COMMON_STATUS_FAILURE;
	}
}
uint32_t ASM_ATM_STUBS_GetNumOfContexts(void)
{
	uint32_t nContexts = 0U;
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_CONTEXTS; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext != ATM_COMMON_HANDLE_INVALID)
		{
			nContexts++;
		}
	}
	return nContexts;
}

uint32_t ASM_ATM_STUBS_GetNumOfContextsByType(ATM_COMMON_CONTEXT_TYPE eType)
{
	uint32_t nContexts = 0U;
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_CONTEXTS; i++)
	{
		if((AsmAtmStubsContexts[i].m_hContext != ATM_COMMON_HANDLE_INVALID) &&
			(eType == AsmAtmStubsContexts[i].m_eType))
		{
			nContexts++;
		}
	}
	return nContexts;
}

uint32_t ASM_ATM_STUBS_GetNumOfCursors(void)
{
	uint32_t nCursors = 0U;
	uint32_t i = 0U;
	uint32_t j = 0U;

	DIAG_DECLARE_FUNCTION("ASM_ATM_STUBS_GetNumOfCursors");

	for(i=0U; i<ASM_ATM_STUBS_MAX_CONTEXTS; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext != ATM_COMMON_HANDLE_INVALID)
		{
			for(j=0; j<ASM_ATM_STUBS_MAX_CURSORS; j++)
			{
				if(AsmAtmStubsContexts[i].m_pCursors[j] != ATM_COMMON_HANDLE_INVALID)
				{
					ASM_TEST_LOG_LOW_REPORT_5("context #%d: h=%d, type=%s cursor #%d: h=%d",
											i+1, AsmAtmStubsContexts[i].m_hContext,
											printATMContextType(AsmAtmStubsContexts[i].m_eType),
											j+1, AsmAtmStubsContexts[i].m_pCursors[j]);
					nCursors++;
				}
			}
		}
	}
	return nCursors;
}

uint32_t ASM_ATM_STUB_GetNumOfViewingReports(void)
{
	uint32_t nReports = 0U;
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_REPORTS; i++)
	{
		if(AsmAtmStubsViewingReports[i].m_eSessionType != ATM_COMMON_REPORT_SESSION_TYPE_NONE)
		{
			nReports++;
		}
	}
	return nReports;
}


uint32_t ASM_ATM_STUB_GetNumOfSessionReports(void)
{
	uint32_t nReports = 0U;
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_REPORTS; i++)
	{
		if (AsmAtmStubsSessionReports[i].sessionEventType != E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_NONE)
		{
			nReports++;
		}
	}
	return nReports;
}

void ASM_ATM_STUB_PopNextSessionReport(ASM_ATM_STUB_SESSION_REPORT* pReport)
{
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_REPORTS; i++)
	{
		if (AsmAtmStubsSessionReports[i].sessionEventType != E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_NONE)
		{
			*pReport = AsmAtmStubsSessionReports[i];
			AsmAtmStubsSessionReports[i].sessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_NONE;
			break;
		}
	}
}



void ASM_ATM_STUB_PopNextViewingReport(ASM_ATM_STUB_VIEWING_REPORT* pReport)
{
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_REPORTS; i++)
	{
		if (AsmAtmStubsViewingReports[i].m_eSessionType != ATM_COMMON_REPORT_SESSION_TYPE_NONE)
		{
			*pReport = AsmAtmStubsViewingReports[i];
			AsmAtmStubsViewingReports[i].m_eSessionType = ATM_COMMON_REPORT_SESSION_TYPE_NONE;
			break;
		}
	}
}

uint32_t ASM_ATM_STUB_SetPromo(uint8_t* promoBuffer, uint32_t promoBufferLen)
{
	DIAG_DECLARE_FUNCTION("ASM_ATM_STUB_SetPromo");

	ASM_TEST_LOG_LOW_REPORT_1("SetPromo buffer len = 0x%x", promoBufferLen);

	AsmAtmPromoBufferLen = promoBufferLen;
	AsmAtmPromoBuffer = promoBuffer;
}


 SYSTEM_STATUS ATM_API_SessionReport( ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType,
									 ATM_COMMON_REPORT_SESSION_TYPE			sessionType,
									 ATM_COMMON_SESSION_HANDLE				sessionHandle)

 {

	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_REPORTS; i++)
	/* Search for an empty report entry */
	{
		if (AsmAtmStubsSessionReports[i].sessionEventType == E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_NONE)
		{
			AsmAtmStubsSessionReports[i].sessionEventType = sessionEventType; /* Start/Stop Session*/
			AsmAtmStubsSessionReports[i].sessionType = sessionType; /* Live/Playback */
			AsmAtmStubsSessionReports[i].sessionHandle = sessionHandle; /* ASM session handle */
			break;
		}

	}

	return ASM_COMMON_STATUS_OK;

 }

 SYSTEM_STATUS ATM_API_ViewingReport(ATM_COMMON_ASSET_TYPE				asset_type,
									 const ATM_COMMON_AD_INFO			*ad_info,
									 ATM_COMMON_VIEWING_EVENT_TYPE		viewing_event_type,
									 ATM_COMMON_REPORT_SESSION_TYPE		report_session_type,
									 const ATM_COMMON_AD_PLAYBACK_INFO	*playback_info)

{
	uint32_t i = 0U;

	for(i=0U; i<ASM_ATM_STUBS_MAX_REPORTS; i++)
	/* Search for an empty report entry */
	{
		if (AsmAtmStubsViewingReports[i].m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_NONE)
		{
			AsmAtmStubsViewingReports[i].m_eEventType = viewing_event_type; /* Start/Stop/"Speed Change" */
			AsmAtmStubsViewingReports[i].m_eAssetType = asset_type; /* Main/SA */
			AsmAtmStubsViewingReports[i].m_eSessionType = report_session_type; /* Live/Playback */
			AsmAtmStubsViewingReports[i].m_nSpeed = playback_info->speed;
			AsmAtmStubsViewingReports[i].m_nOffset = playback_info->offset;
			AsmAtmStubsViewingReports[i].m_nTime = playback_info->time_sec;
			AsmAtmStubsViewingReports[i].m_nMilli = playback_info->time_milli;

			if (asset_type == ATM_COMMON_ASSET_TYPE_SA)
			/* Information relevant for SA only */
			{
				AsmAtmStubsViewingReports[i].m_nCampaignID = ad_info->campaign_id;
				AsmAtmStubsViewingReports[i].m_nAdID = ad_info->ad_id;
				AsmAtmStubsViewingReports[i].m_nInstanceID = ad_info->ad_instance_id;
				AsmAtmStubsViewingReports[i].m_nAvailID = ad_info->avail_id;
			}
			
			break;
		}

	}

	return ASM_COMMON_STATUS_OK;
}



SYSTEM_STATUS ATM_API_CreateContext(ATM_COMMON_HANDLE		*context_handle,
									const ATM_COMMON_CONTEXT_INFO	*context_info)
{
	uint32_t i = 0U;
	uint32_t j = 0U;
	bool bFound = false;

	for(i = 0U; i<ASM_ATM_STUBS_MAX_CONTEXTS; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext == ATM_COMMON_HANDLE_INVALID)
		{
			AsmAtmStubsContexts[i].m_hContext = AsmAtmStubsLastContextHandle;
			if(context_info->context_type == E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD)
			{
				AsmAtmStubsContexts[i].m_eType = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL;
			}
			else
			{
				AsmAtmStubsContexts[i].m_eType = context_info->context_type;
			}

			for(j=0; j<ASM_ATM_STUBS_MAX_CURSORS; j++)
			{
				AsmAtmStubsContexts[i].m_pCursors[j] = ATM_COMMON_HANDLE_INVALID;
			}

			bFound = true;
			break;
		}
	}

	if(bFound == true)
	{
		*context_handle = AsmAtmStubsLastContextHandle++;
		return ASM_COMMON_STATUS_OK;
	}
	else
	{
		*context_handle = ATM_COMMON_HANDLE_INVALID;
		return ASM_COMMON_STATUS_FAILURE;
	}
}

SYSTEM_STATUS ATM_API_DestroyContext(ATM_COMMON_HANDLE	context_handle)
{
	uint32_t i = 0U;
	uint32_t j = 0U;
	bool bCursorExists = false;
	bool bFound = false;

	for(i = 0U; i<ASM_ATM_STUBS_MAX_CONTEXTS; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext == context_handle)
		{
			for(j=0; j<ASM_ATM_STUBS_MAX_CURSORS; j++)
			{
				if(AsmAtmStubsContexts[i].m_pCursors[j] != ATM_COMMON_HANDLE_INVALID)
				{
					bCursorExists = true;
					break;
				}
			}
			if(bCursorExists == false)
			{
				AsmAtmStubsContexts[i].m_hContext = ATM_COMMON_HANDLE_INVALID;
			}
			bFound = true;
			break;
		}
	}

	if((bFound == true) && (bCursorExists == false))
	{
		return ASM_COMMON_STATUS_OK;
	}
	else
	{
		return ASM_COMMON_STATUS_FAILURE;
	}
}

SYSTEM_STATUS ATM_API_ChangeContextType(ATM_COMMON_HANDLE		context_handle,
										ATM_COMMON_CONTEXT_TYPE	new_type)
{
	uint32_t i = 0U;
	bool bFound = false;

	if(new_type == E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD)
	{
		new_type = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL;
	}
	for(i = 0U; i<ASM_ATM_STUBS_MAX_CONTEXTS; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext == context_handle)
		{
			AsmAtmStubsContexts[i].m_eType = new_type;
			bFound = true;
			break;
		}
	}

	if(bFound == true)
	{
		return ASM_COMMON_STATUS_OK;
	}
	else
	{
		return ASM_COMMON_STATUS_FAILURE;
	}
}

SYSTEM_STATUS ATM_API_CreateEvaluationCursor(ATM_COMMON_HANDLE	*cursor_handle,
											 ATM_COMMON_HANDLE	context_handle)
{
	uint32_t i = 0U;
	uint32_t j = 0U;
	bool bFound = false;

	for(i = 0U; i<ASM_ATM_STUBS_MAX_CONTEXTS && bFound == false; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext == context_handle)
		{
			for(j=0; j<ASM_ATM_STUBS_MAX_CURSORS; j++)
			{
				if(AsmAtmStubsContexts[i].m_pCursors[j] == ATM_COMMON_HANDLE_INVALID)
				{
					AsmAtmStubsContexts[i].m_pCursors[j] = AsmAtmStubsLastCursorHandle;
					bFound = true;
					break;
				}
			}
		}
	}

	if(bFound == true)
	{
		*cursor_handle = AsmAtmStubsLastCursorHandle++;
		return ASM_COMMON_STATUS_OK;
	}
	else
	{
		*cursor_handle = ATM_COMMON_HANDLE_INVALID;
		return ASM_COMMON_STATUS_FAILURE;
	}
}

SYSTEM_STATUS ATM_API_DestroyEvaluationCursor(ATM_COMMON_HANDLE	cursor_handle)
{
	uint32_t i = 0U;
	uint32_t j = 0U;
	bool bFound = false;

	for(i = 0U; i<ASM_ATM_STUBS_MAX_CONTEXTS && bFound == false; i++)
	{
		if(AsmAtmStubsContexts[i].m_hContext != ATM_COMMON_HANDLE_INVALID)
		{
			for(j=0; j<ASM_ATM_STUBS_MAX_CURSORS; j++)
			{
				if(AsmAtmStubsContexts[i].m_pCursors[j] == cursor_handle)
				{
					AsmAtmStubsContexts[i].m_pCursors[j] = ATM_COMMON_HANDLE_INVALID;
					bFound = true;
					break;
				}
			}
		}
	}

	if(bFound == true)
	{
		return ASM_COMMON_STATUS_OK;
	}
	else
	{
		return ASM_COMMON_STATUS_FAILURE;
	}
}

SYSTEM_STATUS ATM_API_GetPromoData(uint32_t campaign_id, uint8_t *promo_data, uint32_t *promo_data_length)
{
	int i = 0;
	SYSTEM_STATUS status = ATM_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ATM_API_GetPromoData");

	ASM_TEST_LOG_LOW_REPORT_1("ATM_API_GetPromoData called with campaign_id = 0x%x", campaign_id);

	if(AsmAtmPromoBuffer)
	{
		ASM_TEST_LOG_LOW_REPORT_1("Setting Promo of length = 0x%x", AsmAtmPromoBufferLen);
		for(i = 0; i < AsmAtmPromoBufferLen; i++)
		{
		       promo_data[i] =	AsmAtmPromoBuffer[i];
		}
		*promo_data_length = AsmAtmPromoBufferLen;
		AsmAtmPromoBuffer = NULL;
		AsmAtmPromoBufferLen = 0;
	}
	else
	{
		ASM_TEST_LOG_LOW_REPORT_0("Promo not found");
		*promo_data_length = 0;
		status = ATM_STATUS_NOT_FOUND;
	}		
		 
	return status;
}

static char* printATMContextType(ATM_COMMON_CONTEXT_TYPE eConType)
{
	switch (eConType) {
		case E_ATM_COMMON_CONTEXT_TYPE_INVALID:
			return "E_ATM_COMMON_CONTEXT_TYPE_INVALID";
		case E_ATM_COMMON_CONTEXT_TYPE_GLOBAL:
			return "E_ATM_COMMON_CONTEXT_TYPE_GLOBAL";
		case E_ATM_COMMON_CONTEXT_TYPE_LOCAL:
			return "E_ATM_COMMON_CONTEXT_TYPE_LOCAL";
		case E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD:
			return "E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD";
		default:
			return "INVALID INPUT";
	}
}

