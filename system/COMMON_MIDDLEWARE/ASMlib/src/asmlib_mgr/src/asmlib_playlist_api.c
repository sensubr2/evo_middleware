/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asmlib_common.h"
#include "asm_debug.h" 
#include "asmlib_playlist.h" 
#include "asmlib_playlist_internal.h" 
#include "asmlib_fetch.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_Init(void)
{
	return ASMLIB_PLAYLIST_INTERNAL_Init();
}

SYSTEM_STATUS ASMLIB_PLAYLIST_Terminate(void)
{
	return ASMLIB_PLAYLIST_INTERNAL_Terminate();
}

SYSTEM_STATUS ASMLIB_PLAYLIST_RegisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession,
												ASM_COMMON_PLAYLIST_UPDATED_LISTENER fn_playlistUpdate, 
												const void* pUserData)
{
	return ASMLIB_PLAYLIST_INTERNAL_RegisterForUpdate(hSession, fn_playlistUpdate, pUserData);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_UnregisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession)
{
	return ASMLIB_PLAYLIST_INTERNAL_UnregisterForUpdate(hSession);
}


SYSTEM_STATUS ASMLIB_PLAYLIST_GetStartingEntryID(ASM_COMMON_SESSION_HANDLE hSession,
												 ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryId)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetStartingEntryID(hSession, pnEntryId);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_GetNextTransition(ASM_COMMON_SESSION_HANDLE hSession,
												ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
												bool *pbTrasitionIsValid,
												ASM_COMMON_TRANSITION_INFO *pNextTransition)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetNextTransition(hSession, nEntryId, pbTrasitionIsValid, pNextTransition);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_GetPrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
												ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
												bool *pbTrasitionIsValid,
												ASM_COMMON_TRANSITION_INFO *pPrevTransition)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetPrevTransition(hSession, nEntryId, pbTrasitionIsValid, pPrevTransition);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_FreeEntry(ASM_COMMON_SESSION_HANDLE hSession,
										ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId)
{
	return ASMLIB_PLAYLIST_INTERNAL_FreeEntry(hSession, nEntryId);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_FreeUntilEntry(ASM_COMMON_SESSION_HANDLE hSession,
										     ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId)
{
	return ASMLIB_PLAYLIST_INTERNAL_FreeUntilEntry(hSession, nEntryId);
}


SYSTEM_STATUS ASMLIB_PLAYLIST_GetEntryInfo(ASM_COMMON_SESSION_HANDLE hSession,
										   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
										   ASM_COMMON_PLAYLIST_ENTRY_INFO* pInfo)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetEntryInfo(hSession, nEntryId, pInfo);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_Clear(ASM_COMMON_SESSION_HANDLE hSession)
{
	return ASMLIB_PLAYLIST_INTERNAL_Clear(hSession);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_FetchStartingEntryIDAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
														  xint64_t nPositionOffset,
														  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
														  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
														  ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID,
														  const void* pUserData)
{
	return ASMLIB_FETCH_StartingEntryIDAtPosition(hSession, nPositionOffset, pfnCallback,
		peFetchStatus, pnEntryID, pUserData);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_FetchNextTransition(ASM_COMMON_SESSION_HANDLE hSession,
											   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
											   ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
											   ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
											   const void* pUserData)
{
	return ASMLIB_FETCH_NextTransition(hSession, nEntryID, pfnCallback, peFetchStatus, pUserData);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_FetchPrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
									 ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
									 ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
									 const void* pUserData)
{
	return ASMLIB_FETCH_PrevTransition(hSession, nEntryID, pfnCallback, peFetchStatus, pUserData);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_FetchCancel(ASM_COMMON_SESSION_HANDLE hSession,
									   ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnFetchCancelled,
									   const void* pUserData)
{
	return ASMLIB_FETCH_Cancel(hSession, pfnFetchCancelled, pUserData);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_LookAhead(ASM_COMMON_SESSION_HANDLE hSession,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,			
									 ASM_COMMON_PLAYLIST_FETCH_DIRECTION eDirection)
{
	return ASMLIB_FETCH_LOOK_AHEAD_Set(hSession, nEntryID, eDirection);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_LookAheadStop(ASM_COMMON_SESSION_HANDLE hSession,
										 ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnLookAheadCancelled,
										 const void* pUserData)
{
	return ASMLIB_FETCH_LOOK_AHEAD_Stop(hSession, pfnLookAheadCancelled, pUserData);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_GetEntryIDByPosition(ASM_COMMON_SESSION_HANDLE hSession,
												   xint64_t nPosition, 
												   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(hSession, nPosition, false, false, pnEntryID);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_GetPrevEntryIDByNearestPosition(ASM_COMMON_SESSION_HANDLE hSession,
														   xint64_t   nShrecPosition, 
														   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(hSession, nShrecPosition, true, true, pnEntryID);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_GetNextEntryIDByNearestPosition(ASM_COMMON_SESSION_HANDLE hSession,
														   xint64_t   nShrecPosition, 
														   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(hSession, nShrecPosition, true, false, pnEntryID);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_TrimEntries(ASM_COMMON_SESSION_HANDLE hSession,
										  xint64_t nTrimStartOffset,
										  xint64_t nTrimEndOffset)
{

	return ASMLIB_PLAYLIST_INTERNAL_TrimEntries(hSession,nTrimStartOffset,nTrimEndOffset);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_ConvertTransition(ASM_COMMON_SESSION_HANDLE hSession,
												 bool bBeforeTransitionPoint,
												 ASM_COMMON_PLAYLIST_ENTRY_ID nConvertEntryID,
												 ASM_COMMON_PLAYLIST_ENTRY_TYPE eConvertEntryType,
												 ASM_COMMON_TRANSITION_INFO *pTransition)
{
	return ASMLIB_PLAYLIST_INTERNAL_ConvertTransition(hSession, bBeforeTransitionPoint,
										nConvertEntryID, eConvertEntryType, pTransition);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_SynchronizeLivePosition(ASM_COMMON_SESSION_HANDLE		hSession,
													   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
													   xint64_t						nSAOffset)
{
	return ASMLIB_PLAYLIST_INTERNAL_SynchronizeLivePosition(hSession, nEntryID, nSAOffset);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_SetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   xint64_t nOffset)
{
	return ASMLIB_PLAYLIST_INTERNAL_SetLastViewedOffset(hSession,nEntryID,nOffset);
}

SYSTEM_STATUS ASMLIB_PLAYLIST_GetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   xint64_t *nOffset,
								 	 	 	   bool *bOffsetSet)
{
	return ASMLIB_PLAYLIST_INTERNAL_GetLastViewedOffset(hSession,nEntryID,nOffset,bOffsetSet);
}
