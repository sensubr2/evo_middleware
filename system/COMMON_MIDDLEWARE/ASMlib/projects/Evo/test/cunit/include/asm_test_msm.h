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



#ifndef _ASM_TEST_MSM_H_
#define _ASM_TEST_MSM_H_

#include "nds/xstd.h"

#include "msm_indexer.h"
#include "msm_rasp.h"


#define ASM_MSM_STUBS_MAX_ASSIGNMENTS (13U)

typedef struct _ASM_TEST_STUBS_MSM_TEST_STATUS
{
	SYSTEM_STATUS MSM_INDEXER_Init_Status;
	SYSTEM_STATUS MSM_INDEXER_Terminate_Status;
	SYSTEM_STATUS MSM_INDEXER_CreateIndexByMCMHandle_Status;
	SYSTEM_STATUS MSM_INDEXER_RegisterAssignCloseListener_Status;
	SYSTEM_STATUS MSM_INDEXER_RegisterCacheWindowListener_Status;
	SYSTEM_STATUS MSM_INDEXER_RegisterAssignStoreListener_Status;
	SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignCloseListener_Status;
	SYSTEM_STATUS MSM_INDEXER_UnRegisterCacheWindowListener_Status;
	SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignStoreListener_Status;
	SYSTEM_STATUS MSM_INDEXER_OpenIndexByMCMHandle_Status;
	SYSTEM_STATUS MSM_INDEXER_CloseIndex_Status;
	SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByPacket_Status;
	SYSTEM_STATUS MSM_INDEXER_CACHE_GetNextAssignDataByHandle_Status;
	SYSTEM_STATUS MSM_INDEXER_CACHE_GetPrevAssignDataByHandle_Status;
	SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataByHandle_Status;
	SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataAtTime_Status;
	SYSTEM_STATUS MSM_INDEXER_GetLastStartPosition_Status;
    SYSTEM_STATUS MSM_INDEXER_GetBoundariesBeforeHandle_Status;
    SYSTEM_STATUS MSM_INDEXER_GetBoundariesAfterHandle_Status;
	SYSTEM_STATUS MSM_RASP_Init_Status;
	SYSTEM_STATUS MSM_RASP_Terminate_Status;
	SYSTEM_STATUS MSM_RASP_RegisterRaspListeners_Status;
	SYSTEM_STATUS MSM_RASP_RegisterRaspFilterListeners_Status;
	SYSTEM_STATUS MSM_RASP_UnRegisterRaspListeners_Status;
	SYSTEM_STATUS MSM_RASP_AddRaspEvent_Status;
	SYSTEM_STATUS MSM_RASP_RemRaspEvent_Status;
}ASM_TEST_STUBS_MSM_TEST_STATUS;

typedef struct _ASM_TEST_STUBS_MSM_TEST_PARAMS
{
	MSM_INDEXER_LINKED_ASSIGNMENT m_Assignment[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
	SYSTEM_STATUS m_nAssignmentStatus[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
	unsigned int m_nDelay[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
	MSM_INDEXER_ASSIGNMENT_POSITION m_AssignmentPosition[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
	bool is_return_data_set[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
}ASM_TEST_STUBS_MSM_TEST_PARAMS;

typedef struct _ASM_TEST_STUBS_MSM_TEST_BOUNDARY_PARAMS
{
    MSM_INDEXER_BOUNDARY pStart_boundary[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
    MSM_INDEXER_BOUNDARY pEnd_boundary[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
    SYSTEM_STATUS nReturnStatus[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
    bool is_return_data_set[ASM_MSM_STUBS_MAX_ASSIGNMENTS];
}ASM_TEST_STUBS_MSM_TEST_BOUNDARY_PARAMS;

typedef struct _ASM_TEST_STUBS_MSM_TEST_RASP_PARAMS
{
	MSM_RASP_EVENT_INFO		m_RaspEventInfo;
}ASM_TEST_STUBS_MSM_TEST_RASP_PARAMS;

void ASM_MSM_STUBS_Init(void);

ASM_TEST_STUBS_MSM_TEST_STATUS* ASM_MSM_STUBS_GetFuncStatuses(void);

ASM_TEST_STUBS_MSM_TEST_PARAMS* ASM_MSM_STUBS_GetFuncParams(void);

void AsmMsmStubsCallCloseListenerClbk(void);

void AsmMsmStubsCallRaspFreeListenerClbk(void);

void AsmMsmStubsCallBufWindowListenerClbk(void);

void AsmMsmStubsCallAssignStoreListenerClbk(void);

void AsmMsmStubsCallRASPListenerClbk(void);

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
								  unsigned int nDelay);

void AsmMsmStubsClearAssignmentData(void);
void AsmMsmStubsClearAssignmentData(void);

void AsmMsmStubsSetBoundaryParamsData(MSM_INDEXER_BOUNDARY *pStart_boundary,MSM_INDEXER_BOUNDARY *pEnd_boundary,SYSTEM_STATUS returnStatus);
void AsmMsmStubsClearBoundaryParamsData(void);

void AsmMsmStubsSetRaspData(xint64_t nPosition,
							xint64_t nPacketNumber);
void AsmMsmStubsClearRaspData(void);

void AsmMsmStubsSetRecordPosition(xint64_t nPosition);

void AsmMsmStubsSetAndKeepRecordPosition(xint64_t nPosition);

void AsmMsmStubsResetRecordPosition(void);

typedef void (*AsmTestMplSaveDataCallback)(ASM_COMMON_SESSION_HANDLE hSession,
										   const uint32_t				data_length,
										   const uint8_t	   			*pData,
										   const xint64_t				position_by_time);

void ASM_MSM_STUBS_RegisterForSaveDataCallback(AsmTestMplSaveDataCallback   pCallbackFunc);

void AsmMsmStubsSetMSMRASPReturnStatuses(SYSTEM_STATUS nInitReturnStatus,
									  SYSTEM_STATUS nTermReturnStatus,
									  SYSTEM_STATUS nRegisterReturnStatus,
									  SYSTEM_STATUS nUnregisterReturnStatus,
									  SYSTEM_STATUS nAddReturnStatus,
									  SYSTEM_STATUS nRemReturnStatus);
void AsmMsmStubsSetMSMIndexReturnStatuses(SYSTEM_STATUS nInitReturnStatus,
										  SYSTEM_STATUS nTermReturnStatus,
										  SYSTEM_STATUS nCreateIndexReturnStatus,
										  SYSTEM_STATUS nCloseIndexReturnStatus,
										  SYSTEM_STATUS nSaveAssignmentReturnStatus,
										  SYSTEM_STATUS nOpenIndexReturnStatus,
										  SYSTEM_STATUS nGetLastStartPositionStatus);

#endif  /* _ASM_TEST_VGV_H_ */

