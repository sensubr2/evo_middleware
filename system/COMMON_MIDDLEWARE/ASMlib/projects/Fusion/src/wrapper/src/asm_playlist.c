/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_debug.h" 
#include "asm_common.h"
#include "asmlib_playlist.h" 
#include "asm_playlist.h" 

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
SYSTEM_STATUS ASM_PLAYLIST_Init(void)
{
	return ASMLIB_PLAYLIST_Init();
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_Terminate(void)
{
	return ASMLIB_PLAYLIST_Terminate();
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_RegisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession,
											 ASM_COMMON_PLAYLIST_UPDATED_LISTENER fn_playlistUpdate, 
											 const void* pUserData)
{
	return ASMLIB_PLAYLIST_RegisterForUpdate(hSession, fn_playlistUpdate, pUserData);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_UnregisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession)
{
	return ASMLIB_PLAYLIST_UnregisterForUpdate(hSession);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetStartingEntryID(ASM_COMMON_SESSION_HANDLE hSession,
											  ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryId)
{
	return ASMLIB_PLAYLIST_GetStartingEntryID(hSession, pnEntryId);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetNextTransition(ASM_COMMON_SESSION_HANDLE hSession,
											 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
											 bool *pbTrasitionIsValid,
											 ASM_COMMON_TRANSITION_INFO *pNextTransition)
{
	return ASMLIB_PLAYLIST_GetNextTransition(hSession, nEntryId, pbTrasitionIsValid, pNextTransition);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetPrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
											 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
											 bool *pbTrasitionIsValid,
											 ASM_COMMON_TRANSITION_INFO *pPrevTransition)
{
	return ASMLIB_PLAYLIST_GetPrevTransition(hSession, nEntryId, pbTrasitionIsValid, pPrevTransition);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_FreeEntry(ASM_COMMON_SESSION_HANDLE hSession,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId)
{
	return ASMLIB_PLAYLIST_FreeEntry(hSession, nEntryId);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_FreeUntilEntry(ASM_COMMON_SESSION_HANDLE hSession,
									 	  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId)
{
	return ASMLIB_PLAYLIST_FreeUntilEntry(hSession, nEntryId);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetEntryInfo(ASM_COMMON_SESSION_HANDLE hSession,
										ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
										ASM_COMMON_PLAYLIST_ENTRY_INFO* pInfo)
{
	return ASMLIB_PLAYLIST_GetEntryInfo(hSession, nEntryId, pInfo);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_Clear(ASM_COMMON_SESSION_HANDLE hSession)
{
	return ASMLIB_PLAYLIST_Clear(hSession);
}

SYSTEM_STATUS ASM_PLAYLIST_ViewingReport(ASM_COMMON_SESSION_HANDLE hSession,
										 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
										 ASM_COMMON_VIEWING_EVENT_TYPE eEventType,
										 const ASM_COMMON_VIEWING_REPORT_INFO* pViewingInfo)
{
	return ASMLIB_PLAYLIST_ViewingReport(hSession, nEntryID, eEventType, pViewingInfo);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_FetchStartingEntryIDAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
														  xint64_t nPositionOffset,
														  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
														  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
														  ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID,
														  const void* pUserData)
{
	return ASMLIB_PLAYLIST_FetchStartingEntryIDAtPosition(hSession, nPositionOffset, pfnCallback,
		peFetchStatus, pnEntryID,pUserData);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_FetchNextTransition(ASM_COMMON_SESSION_HANDLE hSession,
											   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
											   ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
											   ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
											   const void* pUserData)
{
	return ASMLIB_PLAYLIST_FetchNextTransition(hSession, nEntryID, pfnCallback, peFetchStatus, pUserData);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_FetchPrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
											   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
											   ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
											   ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
											   const void* pUserData)
{
	return ASMLIB_PLAYLIST_FetchPrevTransition(hSession, nEntryID, pfnCallback, peFetchStatus, pUserData);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_FetchCancel(ASM_COMMON_SESSION_HANDLE hSession,
									   ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnFetchCancelled,
									   const void* pUserData)
{
	return ASMLIB_PLAYLIST_FetchCancel(hSession, pfnFetchCancelled, pUserData);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_LookAhead(ASM_COMMON_SESSION_HANDLE hSession,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,			
									 ASM_COMMON_PLAYLIST_FETCH_DIRECTION eDirection)
{
	return ASMLIB_PLAYLIST_LookAhead(hSession, nEntryID, eDirection);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_LookAheadStop(ASM_COMMON_SESSION_HANDLE hSession,
										 ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnLookAheadCancelled,
										 const void* pUserData)
{
	return ASMLIB_PLAYLIST_LookAheadStop(hSession, pfnLookAheadCancelled, pUserData);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetEntryIDByPosition(ASM_COMMON_SESSION_HANDLE hSession,
												 xint64_t nPosition, 
												 ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	return ASMLIB_PLAYLIST_GetEntryIDByPosition(hSession, nPosition, pnEntryID);
}


/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetPrevEntryIDByNearestPosition(ASM_COMMON_SESSION_HANDLE hSession,
														   xint64_t   nShrecPosition, 
														   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	return ASMLIB_PLAYLIST_GetPrevEntryIDByNearestPosition(hSession, nShrecPosition, pnEntryID);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetNextEntryIDByNearestPosition(ASM_COMMON_SESSION_HANDLE hSession,
														   xint64_t   nShrecPosition, 
														   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	return ASMLIB_PLAYLIST_GetNextEntryIDByNearestPosition(hSession, nShrecPosition, pnEntryID);
}


/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_TrimEntries(ASM_COMMON_SESSION_HANDLE hSession,
										xint64_t nTrimStartOffset,
										xint64_t nTrimEndOffset)
{
	return ASMLIB_PLAYLIST_TrimEntries(hSession,nTrimStartOffset,nTrimEndOffset);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_ConvertTransition(ASM_COMMON_SESSION_HANDLE hSession,
											 bool bBeforeTransitionPoint,
											 ASM_COMMON_PLAYLIST_ENTRY_ID nConvertEntryID,
											 ASM_COMMON_PLAYLIST_ENTRY_TYPE eConvertEntryType,
											 ASM_COMMON_TRANSITION_INFO *pTransition)
{
	return ASMLIB_PLAYLIST_ConvertTransition(hSession, bBeforeTransitionPoint,
										  nConvertEntryID, eConvertEntryType, pTransition);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_SynchronizeLivePosition(ASM_COMMON_SESSION_HANDLE hSession,
												   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
												   xint64_t nSAOffset) {

	return ASMLIB_PLAYLIST_SynchronizeLivePosition(hSession,nEntryID,nSAOffset);
}


/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_SetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   xint64_t nOffset) {

	return ASMLIB_PLAYLIST_SetLastViewedOffset(hSession,nEntryID,nOffset);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_PLAYLIST_GetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   xint64_t *nOffset,
								 	 	 	   bool *bOffsetSet) {
	return ASMLIB_PLAYLIST_GetLastViewedOffset(hSession,nEntryID,nOffset,bOffsetSet);
}
