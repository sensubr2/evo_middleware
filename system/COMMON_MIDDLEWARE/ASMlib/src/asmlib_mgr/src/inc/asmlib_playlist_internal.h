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

#ifndef _ASMLIB_PLAYLIST_INTERNAL_H_
#define _ASMLIB_PLAYLIST_INTERNAL_H_

/**
@mainpage ASMLIB - ASMLIB ICD Main Page
*/

/** 
* @defgroup ASMLIB Interface
* @addtogroup ASMLIB  
*		  This provides the ASMLIB Interface.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "memman_api.h"
#include "systemconfig.h"

/* project include files */
#include "asm_common.h"
#include "asmlib.h"
#include "asmlib_internal.h"
#include "atm_common.h"
#include "asmlib_common.h"
#include "asmlib_mpl_api.h"
#include "asmlib_sd_signaling_info.h" 
#include "asmlib_so.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASMLIB_PLAYLIST_MANAGE_FLAGS_NONE						(0x00U)
#define ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED	(0x01U)
#define ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED		(0x02U)
#define ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY				(0x04U)


typedef enum _ASMLIB_MSG_TYPE_PLAYLIST
{
	E_ASMLIB_MSG_TYPE_PLAYLIST_UNDEF = ASMLIB_MSG_TYPE_PLAYLIST_RANGE_START,

	E_ASMLIB_MSG_TYPE_PLAYLIST_RULES_EVALUATED,
	E_ASMLIB_MSG_TYPE_PLAYLIST_CHECK_SPOT,
	E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_DESTROY,
	E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_CLEAR,
	E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_DATA_RECEIVED,
	E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_COMPLETION,
	E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_CONTENT_PREPARED,
	E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_STOPPED,
	E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED,
	E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_COMPLETION,
	E_ASMLIB_MSG_TYPE_PLAYLIST_INDEX_AVAILABLE,

	E_ASMLIB_MSG_TYPE_PLAYLIST_LAST

}ASMLIB_MSG_TYPE_PLAYLIST;

typedef struct _ASMLIB_DATA_STORED_MSG
{
	ASMLIB_SHARED_SESSION_HANDLE m_hSharedSession;
	ASMLIB_SO_SPOT_ID m_nSpotID;
}ASMLIB_DATA_STORED_MSG;

typedef struct __ASMLIB_PLAYLIST_INTERNAL_INFO
{
	ASMLIB_SD_MATCH_ID m_nMatchID;
	ASM_COMMON_PLAYLIST_ENTRY_TYPE m_eType;
    bool		m_isGAP;
	ASMLIB_METADATA_INDEX m_hStartPointMetadataID;
	ASMLIB_METADATA_INDEX m_hEndPointMetadataID;
}ASMLIB_PLAYLIST_INTERNAL_INFO;

typedef struct _ASMLIB_PLAYLIST_INDEX_AVAILABLE_MSG
{
	ASMLIB_SHARED_SESSION_HANDLE m_hSharedSession;
	ASMLIB_SO_PLAYLIST_ENTRY* m_pEntryBeforeTransition;
	ASMLIB_SO_PLAYLIST_ENTRY* m_pEntryAfterTransition;
}ASMLIB_PLAYLIST_INDEX_AVAILABLE_MSG;


/* API */
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_Init(void);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_Terminate(void);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_RegisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_UPDATED_LISTENER fn_playlistUpdate, const void* pUserData);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UnregisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetStartingEntryID(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryId);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetNextTransition(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId, bool *pbTrasitionIsValid, ASM_COMMON_TRANSITION_INFO *pNextTransition);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetPrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId, bool *pbTrasitionIsValid, ASM_COMMON_TRANSITION_INFO *pPrevTransition);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_FreeEntry(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_FreeUntilEntry(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetEntryInfo(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId, ASM_COMMON_PLAYLIST_ENTRY_INFO* pInfo);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_Clear(ASM_COMMON_SESSION_HANDLE hSession);


SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ModuleInit(MEMMAN_API_MemoryPoolHandle* phMemoryPool,
	SYSTEMCONFIG_HANDLE hConfigFile);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ModuleTerm(void);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ReceiveMessage(ASMLIB_MSG_TYPE_PLAYLIST eEvent, 
	const void *pPayload, uint32_t nPayloadSize);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_CreatePlaylist(ASM_COMMON_SESSION_HANDLE hSession);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_DestroyPlaylist(ASM_COMMON_SESSION_HANDLE hSession);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SetManageFlags(ASM_COMMON_SESSION_HANDLE hSession,
	uint32_t nManageFlags);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ClearManageFlags(ASM_COMMON_SESSION_HANDLE hSession,
	uint32_t nManageFlags);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessRequestedSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
	ASMLIB_SO_SPOT_ID nSpotID, ASMLIB_METADATA_INDEX hSourceMetadataID);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SetRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
	ASMLIB_SO_SPOT_ID nSpotID, bool bRequestDriven);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID(ASM_COMMON_SESSION_HANDLE hSession, 
	ASMLIB_METADATA_INDEX hMetadataID, bool bSearchFromStart, ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetNextEntryID(ASM_COMMON_SESSION_HANDLE hSession, 
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID, ASM_COMMON_PLAYLIST_ENTRY_ID* pnNextEntryID);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetPrevEntryID(ASM_COMMON_SESSION_HANDLE hSession, 
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID, ASM_COMMON_PLAYLIST_ENTRY_ID* pnPrevEntryID);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetInfo(ASM_COMMON_SESSION_HANDLE hSession, 
	ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID, ASMLIB_PLAYLIST_INTERNAL_INFO* pInfo);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ConnectEntries(ASM_COMMON_SESSION_HANDLE hSession, 
	ASM_COMMON_PLAYLIST_ENTRY_ID nFirstEntryID, ASM_COMMON_PLAYLIST_ENTRY_ID nSecondEntryID);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_MergeEntries(ASM_COMMON_SESSION_HANDLE hSession, 
	ASM_COMMON_PLAYLIST_ENTRY_ID nFirstEntryID, ASM_COMMON_PLAYLIST_ENTRY_ID nSecondEntryID,
	bool bForwardDirection);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UpdateLatestKnownPosition(ASM_COMMON_SESSION_HANDLE hSession, 
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID, xint64_t nLatestKnownStreamPosition);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(ASM_COMMON_SESSION_HANDLE hSession,
															xint64_t nPosition, 															 
															bool lookForNearest,

															bool lookNearestBackward,
															ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_TrimEntries(ASM_COMMON_SESSION_HANDLE hSession,
												   xint64_t nTrimStartOffset,
												   xint64_t nTrimEndOffset);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ConvertTransition(ASM_COMMON_SESSION_HANDLE hSession,
											 bool bBeforeTransitionPoint,
											 ASM_COMMON_PLAYLIST_ENTRY_ID nConvertEntryID,
											 ASM_COMMON_PLAYLIST_ENTRY_TYPE eConvertEntryType,
											 ASM_COMMON_TRANSITION_INFO *pTransition);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SynchronizeLivePosition(ASM_COMMON_SESSION_HANDLE hSession,
															   ASM_COMMON_PLAYLIST_ENTRY_ID	nEntryID,
															   xint64_t	nPosition);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   	   	   	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   	   	   	   xint64_t nOffset);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   	   	   	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   	   	   	   xint64_t *nOffset,
								 	 	 	   	   	   	   bool *bOffsetSet);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_HandleStreamException(ASM_COMMON_SESSION_HANDLE hSession);

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_HandlePlaybackException(ASM_COMMON_SESSION_HANDLE hSession);

#endif      /* _ASMLIB_PLAYLIST_INTERNAL_H_ */


