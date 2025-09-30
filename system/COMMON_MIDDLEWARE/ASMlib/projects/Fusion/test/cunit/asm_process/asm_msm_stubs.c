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
#include "msm_indexer.h"
#include "msm_rasp.h"
#include "asm_test_msm.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_record_info.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASM_MSM_STUBS_MAX_SAVED_DATA_ENTRIES 10

ASM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int playback_index_counter=0;
static int record_index_counter=0;
static ASM_TEST_STUBS_MSM_TEST_STATUS AsmTestStubsFunc;
static ASM_TEST_STUBS_MSM_TEST_PARAMS AsmTestStubsParams;
static ASM_TEST_STUBS_MSM_TEST_RASP_PARAMS AsmTestStubsRaspParams;
static ASM_TEST_STUBS_MSM_TEST_BOUNDARY_PARAMS AsmTestStubsBoundaryParams;

static MSM_INDEXER_CLOSE_LISTENER		AsmMsmStubsCloseListener = (MSM_INDEXER_CLOSE_LISTENER)NULL;
static MSM_INDEXER_HANDLE				AsmMsmStubsCloseListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
static MSM_INDEXER_USER_COOKIE			AsmMsmStubsCloseListenerCookie = 0U;

static MSM_INDEXER_CACHE_WINDOW_LISTENER	AsmMsmStubsBufWindowListener = NULL;
static MSM_INDEXER_HANDLE				AsmMsmStubsBufWindowListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
static MSM_INDEXER_USER_COOKIE			AsmMsmStubsBufWindowListenerCookie = 0U;

static MSM_INDEXER_ASSIGNMENT_LISTENER	AsmMsmStubsAssignStoreListener = NULL;
static MSM_INDEXER_HANDLE				AsmMsmStubsAssignStoreListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
static MSM_INDEXER_USER_COOKIE			AsmMsmStubsAssignStoreListenerCookie = 0U;

static MSM_RASP_EVENT_LISTENER	AsmMsmStubsRaspEventListener=NULL;
static MSM_RASP_FREE_LISTENER	AsmMsmStubsRaspFreeListener=NULL;
static MSM_RASP_USER_COOKIE    	AsmMsmStubsRaspListenerCookie = 0U;
static MSM_RASP_HANDLE		    AsmMsmStubsRaspHandle=MSM_RASP_INVALID_RASP_HANDLE;

static AsmTestMplSaveDataCallback AsmTestMplSaveDataCallback_func=NULL;

static uint8_t rules[39] = {/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE};

static uint32_t rules_length=39;

static char rasp_payload[] =
{0x0,0x0,0x0,0x30, /* MSM_RASP_HEADER_SIZE, 00110000 - includes adaptation_field_control */
0x8,  /* MSM_RASP_ADAPTATION_FIELD_SIZE */
0x14, /* flag - 00010100 */
0x0,0x0,0x0,0x0,0x0,0x0, /* MSM_RASP_PCR_DATA */
0x0 /* splice countdown */
};

static uint32_t AsmTestMsmStubsSavedDataLen[ASM_MSM_STUBS_MAX_SAVED_DATA_ENTRIES];
static uint8_t AsmTestMsmStubsSavedData[ASM_MSM_STUBS_MAX_SAVED_DATA_ENTRIES][ASMLIB_SD_MAX_RECORDED_INFO_SIZE];
static uint32_t currentIndex=0u;

static bool dummyCurrentRecordPosition = false;
static xint64_t dummyTime;
static bool dummyKeepUntilReset = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void AsmMsmStubsGetRules(uint32_t nRulesId, uint8_t** ppRules, 
								uint32_t* pnRulesLength);

static void AsmMsmStubsSaveUchar(
     uint8_t **pBuffer, 
     uint8_t *p_one_uchar);
static void AsmMsmStubsSaveUlong(
     uint8_t **pBuffer, 
     uint32_t *p_one_ulong);
static void AsmMsmStubsSaveXI64(
     uint8_t **pBuffer, 
     xint64_t *p_one_xi64);

static uint32_t GetCurrentIndex(void);
static uint32_t GetNextIndex(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



SYSTEM_STATUS MSM_INDEXER_Init (void)
{
	return AsmTestStubsFunc.MSM_INDEXER_Init_Status;
}

SYSTEM_STATUS MSM_INDEXER_Terminate (void)
{
	return AsmTestStubsFunc.MSM_INDEXER_Terminate_Status;
}


SYSTEM_STATUS MSM_INDEXER_CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE MCM_handle,
												  uint8_t			   *pIndex_name,
												  MSM_INDEXER_INDEX_TYPE   indexType,
												  MSM_INDEXER_HANDLE   *pIndex_handle)
{
	record_index_counter++;
	*pIndex_handle=record_index_counter;
	return AsmTestStubsFunc.MSM_INDEXER_CreateIndexByMCMHandle_Status;
}

SYSTEM_STATUS MSM_INDEXER_RegisterAssignCloseListener(
								 MSM_INDEXER_HANDLE				index_handle,
								 MSM_INDEXER_CLOSE_LISTENER		close_listener,
								 MSM_INDEXER_USER_COOKIE        cookie)
{
	AsmMsmStubsCloseListener = close_listener;
	AsmMsmStubsCloseListenerHandle = index_handle;
	AsmMsmStubsCloseListenerCookie = cookie;
	return AsmTestStubsFunc.MSM_INDEXER_RegisterAssignCloseListener_Status;
}


SYSTEM_STATUS MSM_INDEXER_RegisterNewAssignmentStoredListener(
	MSM_INDEXER_HANDLE					index_handle,
	MSM_INDEXER_ASSIGNMENT_LISTENER		assign_listener,
	MSM_INDEXER_USER_COOKIE				cookie)
{
	AsmMsmStubsAssignStoreListener = assign_listener;
	AsmMsmStubsAssignStoreListenerHandle = index_handle;
	AsmMsmStubsAssignStoreListenerCookie = cookie;

	return AsmTestStubsFunc.MSM_INDEXER_RegisterAssignStoreListener_Status;
}

SYSTEM_STATUS MSM_INDEXER_RegisterCacheWindowListener(
								 MSM_INDEXER_HANDLE					index_handle,
								 MSM_INDEXER_CACHE_WINDOW_LISTENER	cache_window_listener,
								 MSM_INDEXER_USER_COOKIE        	cookie)
{
	AsmMsmStubsBufWindowListener = cache_window_listener;
	AsmMsmStubsBufWindowListenerHandle = index_handle;
	AsmMsmStubsBufWindowListenerCookie = cookie;

	return AsmTestStubsFunc.MSM_INDEXER_RegisterCacheWindowListener_Status;
}

SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignCloseListener(
										MSM_INDEXER_HANDLE		index_handle)
{
	AsmMsmStubsCloseListener = NULL;
	AsmMsmStubsCloseListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
	AsmMsmStubsCloseListenerCookie = 0U;

	return AsmTestStubsFunc.MSM_INDEXER_UnRegisterAssignCloseListener_Status;
}
 
SYSTEM_STATUS MSM_INDEXER_UnRegisterCacheWindowListener(MSM_INDEXER_HANDLE			index_handle)
{
	AsmMsmStubsBufWindowListener = NULL;
	AsmMsmStubsBufWindowListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
	AsmMsmStubsBufWindowListenerCookie = 0U;

	return AsmTestStubsFunc.MSM_INDEXER_UnRegisterCacheWindowListener_Status;
}

SYSTEM_STATUS MSM_INDEXER_UnRegisterNewAssignmentStoredListener(MSM_INDEXER_HANDLE		index_handle)
{
	AsmMsmStubsAssignStoreListener = NULL;
	AsmMsmStubsAssignStoreListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
	AsmMsmStubsAssignStoreListenerCookie = 0U;

	return AsmTestStubsFunc.MSM_INDEXER_UnRegisterAssignStoreListener_Status;
}


SYSTEM_STATUS MSM_INDEXER_OpenIndexByMCMHandle (MCM_MEDIACONN_HANDLE	MCM_handle,
												uint8_t				   *pIndex_name,
												MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	playback_index_counter++;
	*pIndex_handle=playback_index_counter;
	return AsmTestStubsFunc.MSM_INDEXER_OpenIndexByMCMHandle_Status;
}

SYSTEM_STATUS MSM_INDEXER_CloseIndex (MSM_INDEXER_HANDLE	index_handle)
{
	return AsmTestStubsFunc.MSM_INDEXER_CloseIndex_Status;
}

SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByPacket(MSM_INDEXER_HANDLE	index_handle,
									 			  uint32_t				data_length,
												  const uint8_t		   *pData,
												  xint64_t				position_by_packet)
{
	uint32_t i=0U;

	DIAG_DECLARE_FUNCTION("MSM_INDEXER_SetNewAssignmentByPacket");
	
	ASM_TEST_LOG_LOW_REPORT_3("Start. index_handle=%d data_length=%d pData=%p",index_handle,
		data_length,pData);

	if (AsmTestStubsFunc.MSM_INDEXER_SetNewAssignmentByPacket_Status==MSM_INDEXER_STATUS_OK)
	{
		if (AsmTestMplSaveDataCallback_func!=NULL) 
		{
			i=GetNextIndex();
			AsmTestMsmStubsSavedDataLen[i]=data_length;
			memcpy(AsmTestMsmStubsSavedData[i],pData,data_length);
			AsmTestMplSaveDataCallback_func(index_handle,
				AsmTestMsmStubsSavedDataLen[i],
				AsmTestMsmStubsSavedData[i],
				position_by_packet);
		}
	}
	return AsmTestStubsFunc.MSM_INDEXER_SetNewAssignmentByPacket_Status;
	
}

SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataAtTime (
	const MSM_INDEXER_HANDLE 	   index_handle,
	const bool					   bReadFromDisk,
	const xint64_t				   position_by_time,
	MSM_INDEXER_LINKED_ASSIGNMENT   *assignment_data)
{
	uint32_t i = 0;

	DIAG_DECLARE_FUNCTION("MSM_INDEXER_CACHE_GetAssignDataAtTime");

	ASM_CHECK_TRUE(assignment_data != NULL);
	ASM_CHECK_TRUE(assignment_data->pData != NULL);

	assignment_data->data_length=0;
	assignment_data->position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);

	for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
	{
		if(AsmTestStubsParams.is_return_data_set[i])
		{
			if(AsmTestStubsParams.m_nDelay[i] != 0)
			{
				ASM_TEST_Time_Delay(AsmTestStubsParams.m_nDelay[i]);
			}

			assignment_data->assign_handle = AsmTestStubsParams.m_Assignment[i].assign_handle;
			assignment_data->position_by_packet = AsmTestStubsParams.m_Assignment[i].position_by_packet;
			assignment_data->data_length = AsmTestStubsParams.m_Assignment[i].data_length;

			memcpy(assignment_data->pData, AsmTestStubsParams.m_Assignment[i].pData, AsmTestStubsParams.m_Assignment[i].data_length);

			AsmTestStubsParams.m_Assignment[i].data_length = 0U;
			AsmTestStubsParams.is_return_data_set[i]=false;

			return AsmTestStubsParams.m_nAssignmentStatus[i];
		}
	}

	return AsmTestStubsFunc.MSM_INDEXER_CACHE_GetAssignDataAtTime_Status;
}

SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReadFromDisk,
	const MSM_INDEXER_ASSIGN_HANDLE		*assignHandle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*assignment_data)
{
	uint32_t i = 0;
	
	DIAG_DECLARE_FUNCTION("MSM_INDEXER_CACHE_GetAssignDataByHandle");

	ASM_CHECK_TRUE(assignment_data != NULL);
	ASM_CHECK_TRUE(assignment_data->pData != NULL);

	assignment_data->data_length=0;
	assignment_data->position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);

	for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
	{
		if(AsmTestStubsParams.is_return_data_set[i])
		{
			if(AsmTestStubsParams.m_nDelay[i] != 0)
			{
				ASM_TEST_Time_Delay(AsmTestStubsParams.m_nDelay[i]);
			}

			assignment_data->assign_handle = AsmTestStubsParams.m_Assignment[i].assign_handle;
			assignment_data->position_by_packet = AsmTestStubsParams.m_Assignment[i].position_by_packet;
			assignment_data->data_length = AsmTestStubsParams.m_Assignment[i].data_length;

			memcpy(assignment_data->pData, AsmTestStubsParams.m_Assignment[i].pData, AsmTestStubsParams.m_Assignment[i].data_length);

			AsmTestStubsParams.m_Assignment[i].data_length = 0U;
			AsmTestStubsParams.is_return_data_set[i]=false;

			return AsmTestStubsParams.m_nAssignmentStatus[i];
		}
	}

	return AsmTestStubsFunc.MSM_INDEXER_CACHE_GetAssignDataByHandle_Status;
}

SYSTEM_STATUS MSM_INDEXER_CACHE_GetNextAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReadFromDisk,
	const MSM_INDEXER_ASSIGN_HANDLE		*assignHandle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*assignment_data)
{
	uint32_t i = 0;

	DIAG_DECLARE_FUNCTION("MSM_INDEXER_CACHE_GetNextAssignDataByHandle");

	ASM_CHECK_TRUE(assignment_data != NULL);
	ASM_CHECK_TRUE(assignment_data->pData != NULL);

	assignment_data->data_length=0;
	assignment_data->position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);

	for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
	{
		if(AsmTestStubsParams.is_return_data_set[i])
		{
			if(AsmTestStubsParams.m_nDelay[i] != 0)
			{
				ASM_TEST_Time_Delay(AsmTestStubsParams.m_nDelay[i]);
			}

			assignment_data->assign_handle = AsmTestStubsParams.m_Assignment[i].assign_handle;
			assignment_data->position_by_packet = AsmTestStubsParams.m_Assignment[i].position_by_packet;
			assignment_data->data_length = AsmTestStubsParams.m_Assignment[i].data_length;

			memcpy(assignment_data->pData, AsmTestStubsParams.m_Assignment[i].pData, AsmTestStubsParams.m_Assignment[i].data_length);

			AsmTestStubsParams.m_Assignment[i].data_length = 0U;
			AsmTestStubsParams.is_return_data_set[i]=false;

			return AsmTestStubsParams.m_nAssignmentStatus[i];
		}
	}

	return AsmTestStubsFunc.MSM_INDEXER_CACHE_GetNextAssignDataByHandle_Status;
}
SYSTEM_STATUS MSM_INDEXER_CACHE_GetPrevAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReadFromDisk,
	const MSM_INDEXER_ASSIGN_HANDLE		*assignHandle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*assignment_data)
{
	uint32_t i = 0;

	DIAG_DECLARE_FUNCTION("MSM_INDEXER_CACHE_GetPrevAssignDataByHandle");

	ASM_CHECK_TRUE(assignment_data != NULL);
	ASM_CHECK_TRUE(assignment_data->pData != NULL);

	assignment_data->data_length=0;
	assignment_data->position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);

	for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
	{
		if(AsmTestStubsParams.is_return_data_set[i])
		{
			if(AsmTestStubsParams.m_nDelay[i] != 0)
			{
				ASM_TEST_Time_Delay(AsmTestStubsParams.m_nDelay[i]);
			}

			assignment_data->assign_handle = AsmTestStubsParams.m_Assignment[i].assign_handle;
			assignment_data->position_by_packet = AsmTestStubsParams.m_Assignment[i].position_by_packet;
			assignment_data->data_length = AsmTestStubsParams.m_Assignment[i].data_length;

			memcpy(assignment_data->pData, AsmTestStubsParams.m_Assignment[i].pData, AsmTestStubsParams.m_Assignment[i].data_length);

			AsmTestStubsParams.m_Assignment[i].data_length = 0U;
			AsmTestStubsParams.is_return_data_set[i]=false;

			return AsmTestStubsParams.m_nAssignmentStatus[i];
		}
	}

	return AsmTestStubsFunc.MSM_INDEXER_CACHE_GetPrevAssignDataByHandle_Status;
}

void MSM_INDEXER_GetInvalid64(xint64_t 		*pData64)
{
	*pData64=i32_to_xint64_t(0x7FFFFFFF,0xFFFFFFFF);
}
bool MSM_INDEXER_IsInvalid64 (const xint64_t 		*pData64)
{
	xint64_t invalid_xi64_value;

	invalid_xi64_value=i32_to_xint64_t(0x7FFFFFFF,0xFFFFFFFF);
	return (xint64_t_cmp(pData64, &invalid_xi64_value) == 0) ? true : false;

}
SYSTEM_STATUS MSM_INDEXER_CACHE_IsSameHandle (
	const MSM_INDEXER_ASSIGN_HANDLE			*pHandle1,
	const MSM_INDEXER_ASSIGN_HANDLE 		*pHandle2,
	bool									*pbIs_same)
{

	*pbIs_same=(xint64_t_cmp(&pHandle1->position_by_packet, &pHandle2->position_by_packet) == 0) ? true : false;
	return MSM_INDEXER_STATUS_OK;
}

SYSTEM_STATUS MSM_INDEXER_GetLastStartPosition(MCM_MEDIACONN_HANDLE MCM_handle,
                                               MSM_INDEXER_ASSIGNMENT_POSITION *pLastStartPosition)
{
	int i;

	DIAG_DECLARE_FUNCTION("MSM_INDEXER_GetLastStartPosition");

	ASM_CHECK_TRUE(pLastStartPosition != NULL);

	pLastStartPosition->position_by_time=i64zero;
	pLastStartPosition->position_by_packet=i64zero;
	
	for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
	{
		if(AsmTestStubsParams.is_return_data_set[i])
		{
			if(AsmTestStubsParams.m_nDelay[i] != 0)
			{
				ASM_TEST_Time_Delay(AsmTestStubsParams.m_nDelay[i]);
			}
		
			pLastStartPosition->position_by_time=AsmTestStubsParams.m_AssignmentPosition[i].position_by_time;
			pLastStartPosition->position_by_packet=AsmTestStubsParams.m_AssignmentPosition[i].position_by_packet;

			AsmTestStubsParams.m_AssignmentPosition[i].position_by_time=i64zero;
			AsmTestStubsParams.m_AssignmentPosition[i].position_by_packet=i64zero;
			AsmTestStubsParams.is_return_data_set[i]=false;

			return AsmTestStubsParams.m_nAssignmentStatus[i];
		}
	}
	
	return AsmTestStubsFunc.MSM_INDEXER_GetLastStartPosition_Status;

}

SYSTEM_STATUS MSM_INDEXER_GetBoundariesBeforeHandle(const MSM_INDEXER_HANDLE		index_handle,
                                                    const MSM_INDEXER_ASSIGN_HANDLE	*pAssign_handle,
                                                    MSM_INDEXER_BOUNDARY			*pEnd_boundary,
                                                    MSM_INDEXER_BOUNDARY			*pStart_boundary)
{
    int i;

    memset(pStart_boundary, 0,  sizeof(MSM_INDEXER_BOUNDARY));
    memset(pEnd_boundary, 0,  sizeof(MSM_INDEXER_BOUNDARY));

    for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
    {
        if(AsmTestStubsBoundaryParams.is_return_data_set[i])
        {
            memcpy(pStart_boundary,&AsmTestStubsBoundaryParams.pStart_boundary[i],sizeof(MSM_INDEXER_BOUNDARY));
            memcpy(pEnd_boundary,&AsmTestStubsBoundaryParams.pEnd_boundary[i],sizeof(MSM_INDEXER_BOUNDARY));
            AsmTestStubsBoundaryParams.is_return_data_set[i]=false;

            return AsmTestStubsBoundaryParams.nReturnStatus[i];
        }
    }

    return AsmTestStubsFunc.MSM_INDEXER_GetBoundariesBeforeHandle_Status;
}

SYSTEM_STATUS MSM_INDEXER_GetBoundariesAfterHandle(	const MSM_INDEXER_HANDLE		index_handle,
                                                   const MSM_INDEXER_ASSIGN_HANDLE	*pAssign_handle,
                                                   MSM_INDEXER_BOUNDARY			*pStart_boundary,
                                                   MSM_INDEXER_BOUNDARY			*pEnd_boundary)
{
    int i;

    memset(pStart_boundary, 0,  sizeof(MSM_INDEXER_BOUNDARY));
    memset(pEnd_boundary, 0,  sizeof(MSM_INDEXER_BOUNDARY));

    for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
    {
        if(AsmTestStubsBoundaryParams.is_return_data_set[i])
        {
            memcpy(pStart_boundary,&AsmTestStubsBoundaryParams.pStart_boundary[i],sizeof(MSM_INDEXER_BOUNDARY));
            memcpy(pEnd_boundary,&AsmTestStubsBoundaryParams.pEnd_boundary[i],sizeof(MSM_INDEXER_BOUNDARY));
            AsmTestStubsBoundaryParams.is_return_data_set[i]=false;

            return AsmTestStubsBoundaryParams.nReturnStatus[i];
        }
    }

    return AsmTestStubsFunc.MSM_INDEXER_GetBoundariesAfterHandle_Status;
}


/* RASP API's */

SYSTEM_STATUS MSM_RASP_Init (void)
{
	return AsmTestStubsFunc.MSM_RASP_Init_Status;
}

SYSTEM_STATUS MSM_RASP_Terminate (void)
{
	return AsmTestStubsFunc.MSM_RASP_Terminate_Status;
}


SYSTEM_STATUS MSM_RASP_RegisterRaspFilterListeners(MCM_MEDIACONN_HANDLE		MCM_handle,
											 MSM_RASP_EVENT_LISTENER	rasp_event_listener,
											 MSM_RASP_FREE_LISTENER		rasp_free_listener,
											 MSM_RASP_USER_COOKIE		cookie,
											 MSM_RASP_FILTER			filter,
											 MSM_RASP_HANDLE		   *pRasp_handle)
{
	AsmMsmStubsRaspEventListener=rasp_event_listener;
	AsmMsmStubsRaspFreeListener=rasp_free_listener;
	AsmMsmStubsRaspListenerCookie=cookie;
	*pRasp_handle=1u;
	AsmMsmStubsRaspHandle=*pRasp_handle;
	return AsmTestStubsFunc.MSM_RASP_RegisterRaspFilterListeners_Status;
}

SYSTEM_STATUS MSM_RASP_UnRegisterRaspListeners(MSM_RASP_HANDLE		rasp_handle)
{
	AsmMsmStubsRaspEventListener=NULL;
	AsmMsmStubsRaspFreeListener=NULL;
	AsmMsmStubsRaspListenerCookie=0u;
	AsmMsmStubsRaspHandle=MSM_RASP_INVALID_RASP_HANDLE;
	return AsmTestStubsFunc.MSM_RASP_UnRegisterRaspListeners_Status;
}


SYSTEM_STATUS MSM_RASP_AddRaspEvent(MSM_RASP_HANDLE		rasp_handle,
									MSM_RASP_PID		pid,
									MSM_RASP_EVENT_TYPE rasp_event_type,
									MSM_RASP_EVENT		rasp_event_mask,
									MSM_RASP_EVENT		payload_mask)
{
	return AsmTestStubsFunc.MSM_RASP_AddRaspEvent_Status;
}

SYSTEM_STATUS MSM_RASP_RemRaspEvent(MSM_RASP_HANDLE		rasp_handle,
									MSM_RASP_PID		pid,         
									MSM_RASP_EVENT_TYPE rasp_event_type,
									MSM_RASP_EVENT		rasp_event_mask, 
									MSM_RASP_EVENT		payload_mask)
{
	return AsmTestStubsFunc.MSM_RASP_RemRaspEvent_Status;
}

SYSTEM_STATUS MSM_RASP_GetCurrentRecordPosition(MCM_MEDIACONN_HANDLE        MCM_handle,
												xint64_t                    *pTime,
												xint64_t                    *pPacket_number) 
{
	if (dummyCurrentRecordPosition)
	{
		*pTime = dummyTime; 						/* in milliseconds */
		*pPacket_number =  (*pTime)*90;
		if (!dummyKeepUntilReset)
		{
			dummyCurrentRecordPosition = false;
		}
	}
	else
	{
		*pTime = 1*1000; 						/* one second in milliseconds */
		*pPacket_number =  (*pTime)*90;
	}

	return MSM_RASP_STATUS_OK;
}

void AsmMsmStubsSetRecordPosition(xint64_t nPosition)
{	
	dummyCurrentRecordPosition = true;
	dummyTime = nPosition;
}

void AsmMsmStubsSetAndKeepRecordPosition(xint64_t nPosition)
{	
	dummyCurrentRecordPosition = true;
	dummyTime = nPosition;
	dummyKeepUntilReset = true;
}

void AsmMsmStubsResetRecordPosition(void)
{	
	dummyCurrentRecordPosition = false;
	dummyKeepUntilReset = false;
}


void ASM_MSM_STUBS_Init(void)
{
	AsmMsmStubsCloseListener = NULL;
	AsmMsmStubsCloseListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
	AsmMsmStubsCloseListenerCookie = 0U;

	AsmMsmStubsBufWindowListener = NULL;
	AsmMsmStubsBufWindowListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
	AsmMsmStubsBufWindowListenerCookie = 0U;

	AsmMsmStubsAssignStoreListener=NULL;
	AsmMsmStubsAssignStoreListenerHandle = MSM_INDEXER_ILLEGAL_HANDLE;
	AsmMsmStubsAssignStoreListenerCookie = 0U;

	AsmMsmStubsRaspEventListener=NULL;
	AsmMsmStubsRaspFreeListener=NULL;
	AsmMsmStubsRaspListenerCookie=0u;
	AsmMsmStubsRaspHandle=MSM_RASP_INVALID_RASP_HANDLE;
 
	AsmTestStubsFunc.MSM_INDEXER_Init_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_Terminate_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_CreateIndexByMCMHandle_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_RegisterAssignCloseListener_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_RegisterCacheWindowListener_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_RegisterAssignStoreListener_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_UnRegisterAssignCloseListener_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_UnRegisterCacheWindowListener_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_UnRegisterAssignStoreListener_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_OpenIndexByMCMHandle_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_CloseIndex_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_GetLastStartPosition_Status = MSM_INDEXER_STATUS_OK;
    AsmTestStubsFunc.MSM_INDEXER_GetBoundariesBeforeHandle_Status = MSM_INDEXER_STATUS_OK;
    AsmTestStubsFunc.MSM_INDEXER_GetBoundariesAfterHandle_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_SetNewAssignmentByPacket_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_CACHE_GetAssignDataAtTime_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_CACHE_GetAssignDataByHandle_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_CACHE_GetNextAssignDataByHandle_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_INDEXER_CACHE_GetPrevAssignDataByHandle_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_RASP_Init_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_RASP_Terminate_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_RASP_RegisterRaspFilterListeners_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_RASP_UnRegisterRaspListeners_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_RASP_AddRaspEvent_Status = MSM_INDEXER_STATUS_OK;
	AsmTestStubsFunc.MSM_RASP_RemRaspEvent_Status = MSM_INDEXER_STATUS_OK;

	memset(&AsmTestStubsParams, 0, sizeof(AsmTestStubsParams));

    memset(&AsmTestStubsBoundaryParams, 0, sizeof(AsmTestStubsBoundaryParams));

	memset(&AsmTestStubsRaspParams, 0, sizeof(AsmTestStubsRaspParams));

	AsmMsmStubsClearRaspData();/* clean time_offset and packet_number */
	AsmTestStubsRaspParams.m_RaspEventInfo.rasp_event_descriptor=MSM_RASP_SPLICING_POINT_FLAG;
	AsmTestStubsRaspParams.m_RaspEventInfo.pPacket_payload=rasp_payload;
	AsmTestStubsRaspParams.m_RaspEventInfo.payload_length=sizeof(rasp_payload);

}

void AsmMsmStubsCallCloseListenerClbk(void)
{
	if(AsmMsmStubsCloseListener != NULL)
	{
		AsmMsmStubsCloseListener(AsmMsmStubsCloseListenerHandle, AsmMsmStubsCloseListenerCookie);
	}
}

void AsmMsmStubsCallRaspFreeListenerClbk(void)
{
	if(AsmMsmStubsRaspFreeListener != NULL)
	{
		AsmMsmStubsRaspFreeListener(AsmMsmStubsRaspHandle, AsmMsmStubsRaspListenerCookie);
	}
}

void AsmMsmStubsCallBufWindowListenerClbk(void)
{
	if(AsmMsmStubsBufWindowListener != NULL)
	{
		AsmMsmStubsBufWindowListener(AsmMsmStubsBufWindowListenerHandle, AsmMsmStubsBufWindowListenerCookie);
	}
}

void AsmMsmStubsCallAssignStoreListenerClbk(void)
{
	MSM_INDEXER_ASSIGNMENT res_assignment;
	res_assignment.data_length=0;
	res_assignment.pData=NULL;
	res_assignment.position_by_time=i64zero;
	res_assignment.position_by_packet=i64zero;
	if(AsmMsmStubsAssignStoreListener != NULL)
	{
		AsmMsmStubsAssignStoreListener(AsmMsmStubsAssignStoreListenerHandle,res_assignment,AsmMsmStubsAssignStoreListenerCookie);
	}
}

static void AsmMsmStubsGetRules(uint32_t nRulesId, 
								uint8_t** ppRules, 
								uint32_t* pnRulesLength)
{
	switch(nRulesId)
	{
	case 1U:
		*ppRules = rules;
		*pnRulesLength = rules_length;
		break;
	default:
		*pnRulesLength = 0U;
		*ppRules = NULL;
		break;
	}
}

void AsmMsmStubsSetRaspData(xint64_t nPosition,
							xint64_t nPacketNumber)
{	
	AsmTestStubsRaspParams.m_RaspEventInfo.time=nPosition;
	AsmTestStubsRaspParams.m_RaspEventInfo.packet_number=nPacketNumber;
}

void AsmMsmStubsSetMSMRASPReturnStatuses(SYSTEM_STATUS nInitReturnStatus,
									  SYSTEM_STATUS nTermReturnStatus,
									  SYSTEM_STATUS nRegisterReturnStatus,
									  SYSTEM_STATUS nUnregisterReturnStatus,
									  SYSTEM_STATUS nAddReturnStatus,
									  SYSTEM_STATUS nRemReturnStatus)
{
	AsmTestStubsFunc.MSM_RASP_Init_Status = nInitReturnStatus;
	AsmTestStubsFunc.MSM_RASP_Terminate_Status = nTermReturnStatus;
	AsmTestStubsFunc.MSM_RASP_RegisterRaspFilterListeners_Status = nRegisterReturnStatus;
	AsmTestStubsFunc.MSM_RASP_UnRegisterRaspListeners_Status = nUnregisterReturnStatus;
	AsmTestStubsFunc.MSM_RASP_AddRaspEvent_Status = nAddReturnStatus;
	AsmTestStubsFunc.MSM_RASP_RemRaspEvent_Status = nRemReturnStatus;
}

void AsmMsmStubsSetMSMIndexReturnStatuses(SYSTEM_STATUS nInitReturnStatus,
										  SYSTEM_STATUS nTermReturnStatus,
										  SYSTEM_STATUS nCreateIndexReturnStatus,
										  SYSTEM_STATUS nCloseIndexReturnStatus,
										  SYSTEM_STATUS nSaveAssignmentReturnStatus,
										  SYSTEM_STATUS nOpenIndexReturnStatus,
										  SYSTEM_STATUS nGetLastStartPositionStatus)
{
	AsmTestStubsFunc.MSM_INDEXER_Init_Status = nInitReturnStatus;
	AsmTestStubsFunc.MSM_INDEXER_Terminate_Status = nTermReturnStatus;
	AsmTestStubsFunc.MSM_INDEXER_CreateIndexByMCMHandle_Status = nCreateIndexReturnStatus;
	AsmTestStubsFunc.MSM_INDEXER_CloseIndex_Status = nCloseIndexReturnStatus;
	AsmTestStubsFunc.MSM_INDEXER_SetNewAssignmentByPacket_Status=nSaveAssignmentReturnStatus;
	AsmTestStubsFunc.MSM_INDEXER_OpenIndexByMCMHandle_Status=nOpenIndexReturnStatus;
	AsmTestStubsFunc.MSM_INDEXER_GetLastStartPosition_Status=nGetLastStartPositionStatus;
}

void AsmMsmStubsSetBoundaryParamsData(MSM_INDEXER_BOUNDARY *pStart_boundary,MSM_INDEXER_BOUNDARY *pEnd_boundary, SYSTEM_STATUS returnStatus)
{
    int i=0;

    for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
    {
        if(!AsmTestStubsBoundaryParams.is_return_data_set[i])
        {
            AsmTestStubsBoundaryParams.is_return_data_set[i]=true;
            memcpy(&AsmTestStubsBoundaryParams.pStart_boundary[i], pStart_boundary, sizeof(MSM_INDEXER_BOUNDARY));
            memcpy(&AsmTestStubsBoundaryParams.pEnd_boundary[i], pEnd_boundary, sizeof(MSM_INDEXER_BOUNDARY));
            AsmTestStubsBoundaryParams.nReturnStatus[i]=returnStatus;
            break;
        }
    }
    
}

void AsmMsmStubsClearBoundaryParamsData()
{
    memset(&AsmTestStubsBoundaryParams,0,sizeof(AsmTestStubsBoundaryParams));
}

void AsmMsmStubsSetAssignmentData(uint8_t* pBufferOrig, 
								  uint32_t nBufferLength, 
								  uint32_t eEventType,
								  uint32_t in_match_id,
								  uint32_t out_match_id,
								  uint32_t nRulesId,
								  bool bSpliceValid,
								  bool bIndexValid,
								  xint64_t nPts,
								  xint64_t nPosition,
								  xint64_t nPacketNumber,
								  xint64_t nDuration, //in pts units - 90kHz
								  MSM_INDEXER_ASSIGN_HANDLE hCurrent,
								  SYSTEM_STATUS nReturnStatus,
								  unsigned int nDelay)
{
	uint32_t nVar = 0U;
	uint8_t nChar=0u;
	uint8_t* pDataLengthPointer = NULL;
	uint32_t nDataLength = 0U;
	uint8_t* pRules = NULL;
	uint32_t nRulesLength = 0U;
	uint8_t* pBuffer=pBufferOrig;
	uint32_t i = 0U;

	if (!MSM_INDEXER_IsInvalid64(&hCurrent.position_by_packet))
	{
		if(pBuffer != NULL)
		{
			memset(pBuffer, 0, nBufferLength);

			//data_version=0, size = 4
			AsmMsmStubsSaveUlong(
				&pBuffer, 
				&nVar);

			// write data format
			if (eEventType==ASM_INDEX_EVENT_TYPE_APPEND_EVENT)
			{
				nVar = (uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND;
			}
			else if (eEventType==ASM_INDEX_EVENT_TYPE_RASP_EVENT)
			{
				nVar = (uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI;
			}
			else
			{
				/* to create parsing error */
				nVar = (uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_INVALID;
			}
			AsmMsmStubsSaveUlong(
				&pBuffer, 
				&nVar);

			// save place for data length 4 bytes
			pDataLengthPointer = pBuffer;
			pBuffer += 4U;
			nDataLength = 0U;

			if (eEventType==ASM_INDEX_EVENT_TYPE_APPEND_EVENT)
			{
				AsmMsmStubsSaveXI64(
					&pBuffer, 
					&nPacketNumber);

				AsmMsmStubsSaveXI64(
					&pBuffer, 
					&nPosition);

				nDataLength += 16U/* time_offset and packet_number */;
				
			}
			else
			{
				// Build RSI mask 
				nVar = 0U;
				if(in_match_id != ASMLIB_SD_MATCH_ID_INVALID)
				{
					nVar |= E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN;
				}

				if(out_match_id != ASMLIB_SD_MATCH_ID_INVALID)
				{
					nVar |= E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT;
				}

				if(nRulesId != 0U)
				{
					nVar |= E_ASMLIB_SD_RSI_VALUE_RULES;
				}

				if(bSpliceValid == true)
				{
					nVar |= E_ASMLIB_SD_RSI_VALUE_SPLICE;
				}

				if(bIndexValid == true)
				{
					nVar |= E_ASMLIB_SD_RSI_VALUE_INDEX;
				}

				//Save the mask, size = 4

				AsmMsmStubsSaveUlong(
					&pBuffer, 
					&nVar);
				nDataLength += 4U;

				if(bIndexValid == true)
				{
					//save index
					nVar = E_ASMLIB_SD_RSI_TAG_INDEX;

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);
					nDataLength += 4U;

					//index length
					nVar = 24U; 

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);
					nDataLength += 4U;


					AsmMsmStubsSaveXI64(
						&pBuffer, 
						&nPts);

					AsmMsmStubsSaveXI64(
						&pBuffer, 
						&nPacketNumber);

					AsmMsmStubsSaveXI64(
						&pBuffer, 
						&nPosition);

					nDataLength += 24U;
				}

				if(in_match_id != ASMLIB_SD_MATCH_ID_INVALID)
				{
					nVar = E_ASMLIB_SD_RSI_TAG_MATCH_ID_IN;

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nVar = 4U; 

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nVar = in_match_id; 

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nDataLength += 12U;
				}

				if(out_match_id != ASMLIB_SD_MATCH_ID_INVALID)
				{
					nVar = E_ASMLIB_SD_RSI_TAG_MATCH_ID_OUT;

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nVar = 4U; 

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nVar = out_match_id; 

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nDataLength += 12U;
				}

				if(bSpliceValid == true)
				{
					nVar = E_ASMLIB_SD_RSI_TAG_SPLICE;

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nVar = 1 + sizeof(nPts) + sizeof(nDuration);  

					AsmMsmStubsSaveUlong(
						&pBuffer, 
						&nVar);

					nDataLength += (8U + nVar);

					nChar = E_ASMLIB_SD_POINT_INVALID;

					nChar |= E_ASMLIB_SD_POINT_OUT_POINT;

					AsmMsmStubsSaveUchar(
						&pBuffer, 
						&nChar);


					AsmMsmStubsSaveXI64(
						&pBuffer, 
						&nPts);


					AsmMsmStubsSaveXI64(
						&pBuffer, 
						&nDuration);
				}

				if(nRulesId != 0U)
				{
					AsmMsmStubsGetRules(nRulesId, &pRules, &nRulesLength);  

					if(nRulesLength > 0U)
					{
						nVar = E_ASMLIB_SD_RSI_TAG_RULES;
						AsmMsmStubsSaveUlong(
							&pBuffer, 
							&nVar);

						nVar = nRulesLength;
						AsmMsmStubsSaveUlong(
							&pBuffer, 
							&nVar);

						memcpy(pBuffer, pRules, nRulesLength);
						pBuffer += nRulesLength;

						nDataLength += (8U + nRulesLength);

					}
				}

	
			}// RSI data
			//Update data length field
			memcpy(pDataLengthPointer, &nDataLength, 4U);
			AsmMsmStubsSaveUlong(
				&pDataLengthPointer, 
				&nDataLength);
		} // buffer!=NULL
	}// valid posistion

	for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
	{
		if(!AsmTestStubsParams.is_return_data_set[i])
		{
			AsmTestStubsParams.is_return_data_set[i]=true;
			memset(&(AsmTestStubsParams.m_Assignment[i]), 0, sizeof(AsmTestStubsParams.m_Assignment[i]));
			AsmTestStubsParams.m_Assignment[i].data_length=nDataLength;
			if (AsmTestStubsParams.m_Assignment[i].data_length>0)
			{
				AsmTestStubsParams.m_Assignment[i].data_length = (12U + nDataLength);// 12 additional bytes for Version, data_format_tag and datalength itself
			}			
			AsmTestStubsParams.m_Assignment[i].pData = pBufferOrig;
			AsmTestStubsParams.m_Assignment[i].assign_handle = hCurrent;
			AsmTestStubsParams.m_Assignment[i].position_by_packet = nPacketNumber;
			AsmTestStubsParams.m_AssignmentPosition[i].position_by_packet = nPacketNumber;
			AsmTestStubsParams.m_AssignmentPosition[i].position_by_time = nPosition;
			
			AsmTestStubsParams.m_nAssignmentStatus[i] = nReturnStatus;
			AsmTestStubsParams.m_nDelay[i] = nDelay;
			break;
		}
	}

}
static void AsmMsmStubsSaveUchar(
     uint8_t **pBuffer, 
     uint8_t *p_one_uchar)
{
    *(*pBuffer)=*p_one_uchar;
	(*pBuffer)+=1;
 
    return;
}
static void AsmMsmStubsSaveUlong(
     uint8_t **pBuffer, 
     uint32_t *p_one_ulong)
{
    uint8_t oneChar;
	uint32_t ulong_data;
    int i;
    
	ulong_data = *p_one_ulong;
    
    for (i=0; i<4; i++)
    {
		oneChar = (uint8_t)((ulong_data & 0xFF000000) >> 24);
		ulong_data <<= 8;
		AsmMsmStubsSaveUchar(pBuffer, &oneChar); 
    }

    return;
}

static void AsmMsmStubsSaveXI64(
     uint8_t **pBuffer, 
     xint64_t *p_one_xi64)
{
    uint32_t low, high;
    
	high=xint64_t_high(p_one_xi64);
	low=xint64_t_low(p_one_xi64);
    
	AsmMsmStubsSaveUlong(pBuffer, &high); 
	AsmMsmStubsSaveUlong(pBuffer, &low); 

    return;
}

ASM_TEST_STUBS_MSM_TEST_STATUS* ASM_MSM_STUBS_GetFuncStatuses(void)
{
	return &AsmTestStubsFunc;
}

ASM_TEST_STUBS_MSM_TEST_PARAMS* ASM_MSM_STUBS_GetFuncParams(void)
{
	return &AsmTestStubsParams;
}

void AsmMsmStubsClearAssignmentData(void)
{
	uint32_t i = 0;
	
	for(i=0; i<ASM_MSM_STUBS_MAX_ASSIGNMENTS; i++)
	{
		AsmTestStubsParams.m_Assignment[i].data_length = 0U;
		AsmTestStubsParams.is_return_data_set[i]=false;
	}
}

void AsmMsmStubsClearRaspData()
{
	AsmTestStubsRaspParams.m_RaspEventInfo.time=i64zero;
	AsmTestStubsRaspParams.m_RaspEventInfo.packet_number=i64zero;
	
}

void AsmMsmStubsCallRASPListenerClbk(void)
{
	if(AsmMsmStubsRaspEventListener != NULL)
	{
		AsmMsmStubsRaspEventListener(AsmMsmStubsRaspHandle, 
										MSM_RASP_EVENT_TYPE_RASP,
										AsmTestStubsRaspParams.m_RaspEventInfo,
										AsmMsmStubsRaspListenerCookie);
	}

}

void ASM_MSM_STUBS_RegisterForSaveDataCallback(AsmTestMplSaveDataCallback   pCallbackFunc)
{
	AsmTestMplSaveDataCallback_func=pCallbackFunc;
}

static uint32_t GetCurrentIndex()
{
	return currentIndex;
}

static uint32_t GetNextIndex()
{
	currentIndex++;
	currentIndex = (currentIndex%ASM_MSM_STUBS_MAX_SAVED_DATA_ENTRIES);
	return currentIndex;
}



