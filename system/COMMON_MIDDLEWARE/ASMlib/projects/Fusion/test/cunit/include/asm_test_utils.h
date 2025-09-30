/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASM_TEST_UTILS_H_
#define _ASM_TEST_UTILS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "systemlocator.h"
#include "systemobject.h"
/* project include files */
#include "atm_common.h"
#include "asm_deviceman.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _ASM_TEST_SESSION_DESTROY_NOTIFICATION
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	SYSTEM_STATUS m_nStatus;
	void* m_pUserData;
}ASM_TEST_SESSION_DESTROY_NOTIFICATION;


typedef struct _ASM_ATM_STUB_VIEWING_REPORT
{
	ATM_COMMON_ASSET_TYPE	m_eAssetType; /* Main/SA */
	ATM_COMMON_REPORT_SESSION_TYPE m_eSessionType; /* Live/Playback */
	ATM_COMMON_VIEWING_EVENT_TYPE m_eEventType; /* Start/Stop/"Speed Change" */
	uint32_t m_nCampaignID;
	uint32_t m_nAdID;
	uint32_t m_nInstanceID;
	uint32_t m_nAvailID;
	int32_t m_nSpeed;
	xint64_t m_nOffset;
	SYSTEMTIME_TIMEDATE m_nTime;
	uint32_t m_nMilli;
}ASM_ATM_STUB_VIEWING_REPORT;

typedef struct _ASM_ATM_STUB_SESSION_REPORT
{
	ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType;
    ATM_COMMON_REPORT_SESSION_TYPE			sessionType;
	ATM_COMMON_SESSION_HANDLE				sessionHandle;
	SYSTEMTIME_TIMEDATE m_nTime;
	uint32_t m_nMilli;
}ASM_ATM_STUB_SESSION_REPORT;


void ASMTestCreateServiceLocator(uint32_t nConfigVersion, 
	SYSTEMLOCATOR_Handle *phServiceLocator);

void ASMTestCreateEventLocator(uint32_t nConfigVersion, 
	uint32_t nEventID, SYSTEMLOCATOR_Handle *phEventLocator);

void ASMTestCreateShrecLocator(uint8_t* path_shrec, 
	SYSTEMLOCATOR_Handle *phShrecLocator);

void ASMTestCreateVFileLocator(uint8_t* vfile_path, 
	SYSTEMLOCATOR_Handle *phVFileLocator);
	
void ASMTestCreateDecoderLocator(SYSTEMLOCATOR_Handle *phDecoderLocator);
							   
SYSTEM_STATUS ASMTestCreateSCTEMsoObject(SYSTEMOBJECT_HANDLE *sci_mso_handle,
                          uint32_t rules_pid,
                          uint32_t splice_pid);	
						  
void ASMTestCheckMCMSAINotification(MCM_MEDIACONN_HANDLE h_media_connection,
                     uint8_t* expectedPromoBuffer, uint32_t expectedPromoBufferSize, bool expectingPromo);

void InitAndRegisterMCM(void);
void UnregisterAndTermMCM(void);
void InitASMSession(void);
void TermASMSession(void);
						  
void CreateAndRunRecord1(void);
void StopAndDestroyRecord1(void);
void StopAndDestroyRecord1WithMPLError(void);
void StopRecord1(void);
void PrepareAndRunRecord1(void);
void SaveDataWithErrorRecord1(void);
ASM_COMMON_SESSION_HANDLE GetRecord1SessionHandle(void);
MCM_MEDIACONN_HANDLE GetRecord1McConnection(void);
void CreateAndRunRecord2(void);
void StopAndDestroyRecord2(void);
ASM_COMMON_SESSION_HANDLE GetRecord2SessionHandle(void);

void CreateAndRunLive1(void);
MCM_MEDIACONN_HANDLE GetLive1McConnection(void);
void StopAndDestroyLive1(void);
void StopAndDestroyLive1AsyncPart1(void);
void StopAndDestroyLive1AsyncPart2(void);

ASM_COMMON_SESSION_HANDLE GetLive1SessionHandle(void);
void CreateAndRunLive2(void);
void StopAndDestroyLive2(void);
ASM_COMMON_SESSION_HANDLE GetLive2SessionHandle(void);
void CreateAndRunLive1NoSCTE(void);						  

ASM_COMMON_SESSION_HANDLE GetPlay1SessionHandle(void);
void CreateAndRunPlayback1(void);
void StopAndDestroyPlayback1(void);

ASM_COMMON_SESSION_HANDLE GetRbPlay1SessionHandle(void);
void CreateRbPlayback1(void);
void StopAndDestroyRbPlayback1(void);

void ResumeLiveSession1(void);

void SuspendLiveSession1(void);

void ASM_ATM_STUB_Notify(uint32_t nTestNumber, uint32_t nPos);

SYSTEM_STATUS ASM_ATM_STUB_NotifyAbort(void);

void ASM_ATM_STUB_SetAsyncAbortCompletion(bool bAsyncCompletion);

uint32_t ASM_ATM_STUB_GetNumOfEvaluateRequests(void);

SYSTEM_STATUS ASM_ATM_STUB_CheckAllInstancesReleased(void);

uint32_t ASM_ATM_STUBS_GetNumOfContexts(void);

uint32_t ASM_ATM_STUBS_GetNumOfContextsByType(ATM_COMMON_CONTEXT_TYPE eType);

uint32_t ASM_ATM_STUBS_GetNumOfCursors(void);

uint32_t ASM_ATM_STUB_GetNumOfViewingReports(void);
uint32_t ASM_ATM_STUB_GetNumOfSessionReports(void);
void ASM_ATM_STUB_PopNextViewingReport(ASM_ATM_STUB_VIEWING_REPORT* pReport);
void ASM_ATM_STUB_PopNextSessionReport(ASM_ATM_STUB_SESSION_REPORT* pReport);
void ASM_ATM_STUB_SetPromoInfo(uint8_t *promoBuffer, uint32_t promoBufferLen);
SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(uint32_t nTestRulesNumber);

SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(uint32_t nTestSpliceNumber);

SYSTEM_STATUS SFM_TEST_API_MPEG_CheckNoSignaling(bool *pNoSignaling);

void ASM_TEST_SFM_SetTriggerWithErrorTag(bool bError);

void SFM_TEST_ReceiveMessage(uint32_t event, 
									  const void *payload, 
									  uint32_t payloadsize);
#endif /*_ASM_TEST_UTILS_H_*/

