/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "nds/xstd.h"
#include "systemutil_thread.h"

/* project include files */
#include "asm_debug.h" 
#include "asm_common.h"
#include "asm_common_internal.h"
#include "asmlib_common.h"
#include "asmlib_internal.h"
#include "asmlib_playlist.h" 
#include "asmlib_playlist_internal.h" 
#include "asmlib_so.h"
#include "asmlib_mpl_api.h"
#include "asmlib_session_internal.h" 
#include "asm_mpl_session.h" 

/*****************************************************************************\
\Definitions
\*****************************************************************************/

typedef struct _ASMLIB_PL_ENTRY
{
	struct _ASMLIB_PL_ENTRY* m_pPrevEntry;
	struct _ASMLIB_PL_ENTRY* m_pNextEntry;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nEntryId;
	ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE m_eUseType;
	ASMLIB_SO_PLAYLIST_ENTRY* m_pSOEntry;
}ASMLIB_PL_ENTRY;

typedef struct _ASMLIB_PLAYLIST
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	ASMLIB_PL_ENTRY* m_pHead;
	ASMLIB_PL_ENTRY* m_pTail;
	uint32_t m_nListSize;
	ASM_COMMON_PLAYLIST_UPDATED_LISTENER m_pUpdateListener;
	void* m_pUserData;
	uint32_t m_nManageFlags;
}ASMLIB_PLAYLIST;

/*****************************************************************************\
\Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

static MEMMAN_API_MemoryPoolHandle* AsmMemoryPool = NULL;

static MEMMAN_API_Allocator* AsmPlaylistsAllocator = NULL;

static MEMMAN_API_Allocator* AsmPLEntriesAllocator = NULL;

static ASMLIB_PLAYLIST* Asmlib_Playlists = NULL;

static uint32_t Asmlib_Max_Playlists = 0U;

static uint32_t Asmlib_PL_MaxEntriesInPlaylist = 0U;

static uint32_t AsmlibNextEntryID = 0U;

static uint32_t Asmlib_PL_InitializedCounter = 0U;

static SYSTEMUTIL_THR_Mutex_t ASMLIB_Playlist_Mutex;

static bool IsB2BDisabled = false;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASMLIB_Playlist_Lock(bool *pbLocked);

static SYSTEM_STATUS ASMLIB_Playlist_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus);

static SYSTEM_STATUS ASMLIB_PL_Create(ASM_COMMON_SESSION_HANDLE hSession);

static SYSTEM_STATUS ASMLIB_PL_AttachEntry(ASM_COMMON_SESSION_HANDLE hSession, 
										   ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry, ASMLIB_PL_ENTRY** ppNewEntry);

static SYSTEM_STATUS ASMLIB_PL_InitPlaylist(ASMLIB_PLAYLIST* pPlaylist);

static SYSTEM_STATUS ASMLIB_PL_CreatePlaylist(ASM_COMMON_SESSION_HANDLE hSession,
											  uint32_t nMaxEntries, ASMLIB_PLAYLIST** ppPlaylist);

static SYSTEM_STATUS ASMLIB_PL_FindPlaylist(ASM_COMMON_SESSION_HANDLE hSession,
											ASMLIB_PLAYLIST** ppPlaylist);

static SYSTEM_STATUS ASMLIB_PL_DestroyPlaylist(ASMLIB_PLAYLIST* pPlaylist);

static SYSTEM_STATUS ASMLIB_PL_InsertEntry(ASMLIB_PLAYLIST* pPlaylist,
										   ASMLIB_PL_ENTRY* pPrecedingEntry, ASMLIB_PL_ENTRY** ppNewEntry);

static SYSTEM_STATUS ASMLIB_PL_InitEntry(ASMLIB_PL_ENTRY* pEntry);

static SYSTEM_STATUS ASMLIB_PL_DestroyEntry(ASMLIB_PLAYLIST* pPlaylist,
											ASMLIB_PL_ENTRY* pEntry);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_RemoveEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
														  ASMLIB_PLAYLIST* pPlaylist, ASMLIB_PL_ENTRY* pEntry);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_RemoveEntryFromSharedSession(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
																		   const ASMLIB_SO_PLAYLIST_ENTRY* pEntry);

static SYSTEM_STATUS ASMLIB_PL_GetFirstEntry(const ASMLIB_PLAYLIST* pPlaylist, 
											 ASMLIB_PL_ENTRY** ppEntry);

static SYSTEM_STATUS ASMLIB_PL_GetNextEntry(const ASMLIB_PL_ENTRY* pEntry,
											ASMLIB_PL_ENTRY** ppNextEntry);

static SYSTEM_STATUS ASMLIB_PL_GetLastEntry(const ASMLIB_PLAYLIST* pPlaylist, 
											ASMLIB_PL_ENTRY** ppEntry);

static SYSTEM_STATUS ASMLIB_PL_GetPrevEntry(const ASMLIB_PL_ENTRY* pEntry,
											ASMLIB_PL_ENTRY** ppPrevEntry);

static SYSTEM_STATUS ASMLIB_PL_FindEntry(const ASMLIB_PLAYLIST* pPlaylist,
										 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId, ASMLIB_PL_ENTRY** ppEntry);

static SYSTEM_STATUS ASMLIB_PLAYLIST_FillTransition(const ASMLIB_PLAYLIST* pPlaylist,
													const ASMLIB_PL_ENTRY* pBeforeTransitionEntry, const ASMLIB_PL_ENTRY* pAfterTransitionEntry, 
													ASM_COMMON_TRANSITION_INFO *pTransition);

static SYSTEM_STATUS ASMLIB_PL_FindEntryBySOEntry(const ASMLIB_PLAYLIST* pPlaylist, 
												  const ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry, ASMLIB_PL_ENTRY** ppEntry);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessAdsList(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
															 ASMLIB_SO_SPOT_ID nSpotID);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_PreProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
															ASMLIB_SO_SPOT_ID nSpotID, ASMLIB_METADATA_INDEX hSourceMetadataID, bool bStreaming,
															ASMLIB_SO_PLAYLIST_ENTRY** ppPrecedingEntry, bool* pbUpdatePreceding);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_PostProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessSubstitutions(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
																   ASMLIB_SO_SPOT_ID nSpotID, ASMLIB_METADATA_INDEX hSourceMetadataID);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessRegion(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															ASMLIB_SO_SPOT_ID nSpotID, ASMLIB_METADATA_INDEX hSourceMetadataID, ASMLIB_SD_REGION_TYPE eType);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															 ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry,
															 bool newIsPrev);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry(ASM_COMMON_SESSION_HANDLE hSession, 
															 ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry,
															 bool newIsPrev);

static SYSTEM_STATUS ASMLIB_PL_ClearPlaylist(ASMLIB_PLAYLIST* pPlaylist,
											 ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

static SYSTEM_STATUS ASMLIB_PL_AttachSOEntries(ASM_COMMON_SESSION_HANDLE hSession,
											   ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

static SYSTEM_STATUS ASMLIB_PL_ClearPointlessSO(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ConvertToStreamPoint(
												const ASM_COMMON_PLAYLIST_POINT_INFO *pStreamPoint,
												ASM_COMMON_PLAYLIST_POINT_INFO *pConvertedPoint);
												
static void ASMLIB_PL_PrintPlaylistData(const ASMLIB_PLAYLIST* pPlaylist);											

static SYSTEM_STATUS ASMLIB_PL_InheritPlaylist(ASM_COMMON_SESSION_HANDLE hSession, 
											   ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

static SYSTEM_STATUS ASMLIB_PL_AttachIsRequired(ASM_COMMON_SESSION_HANDLE hSession, 
												ASMLIB_SO_PLAYLIST_ENTRY* pCurrentEntry, 
												bool bNextEntryAdded,
												bool* pbAddEntry, bool* pbStop);

static SYSTEM_STATUS ASMLIB_PL_MainPadding(ASM_COMMON_SESSION_HANDLE hSession, 
										   ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

static SYSTEM_STATUS ASMLIB_PL_UpdateLatestKnownPosition(const ASMLIB_PL_ENTRY* pEntry,
														 xint64_t		  newLatestKnownPosition);

static SYSTEM_STATUS ASMLIB_PL_GetEntryBoundaries(const ASMLIB_PL_ENTRY* pCurrentEntry,
										   bool *is_entry_start_offset_found,
										   xint64_t *nEntryStartOffset,
										   bool *is_entry_end_offset_found,
										   xint64_t *nEntryEndOffset);

static int ASMLIB_PL_CmpOffsets(const xint64_t *nFirstOffset,
								const xint64_t *nSecondOffset);

static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_HandleIndexAvailable(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
																	ASMLIB_SO_PLAYLIST_ENTRY* pEntryBeforeTransition,
																	ASMLIB_SO_PLAYLIST_ENTRY* pEntryAfterTransition);

static SYSTEM_STATUS ASMLIB_PL_MergeEntries(ASM_COMMON_SESSION_HANDLE hSession, 
											ASMLIB_PLAYLIST* pPlaylist,
											ASM_COMMON_PLAYLIST_ENTRY_ID nFirstEntryID,
											ASM_COMMON_PLAYLIST_ENTRY_ID nSecondEntryID,
											bool bForwardDirection);
											
static SYSTEM_STATUS ASMLIB_PL_GetSharedRecordSession(ASM_COMMON_SESSION_HANDLE	 hSession,
													  ASM_COMMON_SESSION_HANDLE	 *pSharedRec);

static SYSTEM_STATUS CalcEntryEstimatedOffset(ASM_COMMON_SESSION_HANDLE hSession,
											  ASMLIB_SO_PLAYLIST_ENTRY* pEntry);



static char *AsmLibSessionType2Str(ASMLIB_SESSION_TYPE eSessionType);
static char *AsmLibMsgTypePlaylist2Str(ASMLIB_MSG_TYPE_PLAYLIST eEvent);


/*****************************************************************************\
\Functions
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_Init(void)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_Init");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	Asmlib_PL_InitializedCounter++;

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_Terminate(void)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_Terminate");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if(Asmlib_PL_InitializedCounter > 0U)
	{
		Asmlib_PL_InitializedCounter--;
	}
	else
	{
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		}
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_RegisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession,
														 ASM_COMMON_PLAYLIST_UPDATED_LISTENER fn_playlistUpdate, 
														 const void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_RegisterForUpdate");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSession=%d, callback = %p, userdata = %p", hSession, fn_playlistUpdate, pUserData);

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pPlaylist != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	pPlaylist->m_pUpdateListener = fn_playlistUpdate;
	pPlaylist->m_pUserData = (void*)pUserData;

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UnregisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_UnregisterForUpdate");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pPlaylist != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	pPlaylist->m_pUpdateListener = NULL;
	pPlaylist->m_pUserData = NULL;
	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetStartingEntryID(ASM_COMMON_SESSION_HANDLE hSession,
														  ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryId)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_PL_ENTRY* pEntry = NULL;
	ASMLIB_PL_ENTRY* pNextEntry = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;


	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetStartingEntryID");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, pnEntryId=%p", hSession, pnEntryId);

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (pnEntryId == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);
	if (pPlaylist==NULL)
	{
		status=ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}
	ASM_ERR_OK_GO(status);

	if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY)==0U)
	{
		status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pEntry);
		
		ASM_ERR_CHECK_RAISE_S(pEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
		ASM_ERR_OK_GO(status);

		/* for live session take the first entry with no end point stream offset */
		if (eSessionType == E_ASMLIB_SESSION_TYPE_LIVE)
		{
			status = ASMLIB_PL_GetNextEntry(pEntry, &pNextEntry);

			while (SYSTEM_STATUS_IS_OK(status) && (pNextEntry != NULL) )
			{
                ASM_LOG_LOW_REPORT_3("entry ID = %d, next entry id = %d, next entry flags = 0x%x", pEntry->m_nEntryId, pNextEntry->m_nEntryId, pNextEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags);
                ASM_LOG_LOW_REPORT_4("entry isSkipped = %d (%d), next entry isSkipped = %d (%d)", 
                    pEntry->m_pSOEntry->m_isSkipped, pEntry->m_pSOEntry->m_skipReason,
                    pNextEntry->m_pSOEntry->m_isSkipped, pNextEntry->m_pSOEntry->m_skipReason);

                /* make sure to skip entries which have both out and in indexes, or marked as skipped */
				if ( ((pNextEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U) ||
					 (pEntry->m_pSOEntry->m_isSkipped == true) ||
					 (pNextEntry->m_pSOEntry->m_isSkipped == true))
				{
                    pEntry = pNextEntry;
					status = ASMLIB_PL_GetNextEntry(pEntry, &pNextEntry);

				}
				else
				{
					break;
				}
			}
		}

		*pnEntryId = pEntry->m_nEntryId;/*lint !e613 pointer is checked at the beginning of the function */
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	if(pnEntryId != NULL)
	{
		ASM_LOG_MIL_2("Starting entry ID = %d, status = 0x%x", *pnEntryId, status);
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetNextTransition(ASM_COMMON_SESSION_HANDLE hSession,
														 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
														 bool *pbTrasitionIsValid,
														 ASM_COMMON_TRANSITION_INFO *pNextTransition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_PL_ENTRY* pEntry = NULL;
	ASMLIB_PL_ENTRY* pNextEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetNextTransition");

	ASM_LOG_FN_ENTRY();

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID == nEntryId) ||
		(pbTrasitionIsValid == NULL) || (pNextTransition == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pbTrasitionIsValid = false;/*lint !e613 pointer is checked at the beginning of the function */

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pPlaylist!=NULL ,status,ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY)!=0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryId, &pEntry);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pEntry!=NULL ,status,ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	status = ASMLIB_PL_GetNextEntry(pEntry, &pNextEntry);
	ASM_ERR_OK_GO(status);

	/* If there is not next entry, then the transition is not valid, just exit from the function */
	ASM_JMP_GO_S(pNextEntry != NULL);

	if((pEntry->m_pSOEntry == NULL) || (pNextEntry->m_pSOEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	if(pNextEntry->m_pSOEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
	{
		*pbTrasitionIsValid = true;/*lint !e613 pointer is checked at the beginning of the function */

		/* fill existing data */
		status = ASMLIB_PLAYLIST_FillTransition(pPlaylist, pEntry, pNextEntry, pNextTransition);
		ASM_ERR_OK_GO(status);
	}

	ASM_LOG_LOW_REPORT_4("hSession=%d, nEntryId=%d, next entry=%d, pbTrasitionIsValid=%d, ", 
				  		 hSession, nEntryId, pNextEntry->m_nEntryId, *pbTrasitionIsValid);

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetPrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
														 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
														 bool *pbTrasitionIsValid,
														 ASM_COMMON_TRANSITION_INFO *pPrevTransition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_PL_ENTRY* pEntry = NULL;
	ASMLIB_PL_ENTRY* pPrevEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetPrevTransition");
	ASM_LOG_FN_ENTRY();

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID == nEntryId) ||
		(pbTrasitionIsValid == NULL) || (pPrevTransition == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pbTrasitionIsValid = false;/*lint !e613 pointer is checked at the beginning of the function */

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY)!=0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryId, &pEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_GetPrevEntry(pEntry, &pPrevEntry);
	ASM_ERR_OK_GO(status);

	/* If there is not next entry, then the transition is not valid, just exit from the function */
	ASM_JMP_GO_S(pPrevEntry != NULL);

	if((pEntry->m_pSOEntry == NULL) || (pPrevEntry->m_pSOEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	if(pPrevEntry->m_pSOEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
	{
		*pbTrasitionIsValid = true;/*lint !e613 pointer is checked at the beginning of the function */
		/* fill existing data */
		status = ASMLIB_PLAYLIST_FillTransition(pPlaylist, pPrevEntry, pEntry, pPrevTransition);
		ASM_ERR_OK_GO(status);
	}
	ASM_LOG_LOW_REPORT_4("hSession=%d, nEntryId=%d, prev entry=%d, pbTrasitionIsValid=%d, ", 
				  		 hSession, nEntryId, pPrevEntry->m_nEntryId, *pbTrasitionIsValid);

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_FreeEntry(ASM_COMMON_SESSION_HANDLE hSession,
												 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_PL_ENTRY* pEntry = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_FreeEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, nEntryId=%d", hSession, nEntryId);

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID == nEntryId))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY)!=0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryId, &pEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PLAYLIST_INTERNAL_RemoveEntry(hSharedSession, pPlaylist, pEntry);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_MIL_3("hSession = %d, Free entry ID = %d, status = 0x%x", hSession, nEntryId, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_FreeUntilEntry(ASM_COMMON_SESSION_HANDLE hSession,
												     ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_PL_ENTRY* pEntry = NULL;
	ASMLIB_PL_ENTRY* pTempEntry = NULL;
	ASM_COMMON_PLAYLIST_ENTRY_ID nTempEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_FreeUntilEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, nEntryId=%d", hSession, nEntryId);

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID == nEntryId))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY)!=0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryId, &pEntry);
	ASM_ERR_OK_GO(status);

	/* free until is disallowed on last entry */
	if (pPlaylist->m_pTail == pEntry) {
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_LOG_ERROR_0("Given ID belongs to last playlist entry.");
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	/* loop and free all entries until given entry */
	status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pTempEntry);
	ASM_ERR_OK_GO(status);

	while (pTempEntry != NULL) {

		nTempEntryID = pTempEntry->m_nEntryId;

		ASM_LOG_LOW_REPORT_1("removing entry with ID = %d", nTempEntryID );

		status = ASMLIB_PLAYLIST_INTERNAL_RemoveEntry(hSharedSession, pPlaylist, pTempEntry);
		ASM_ERR_OK_GO(status);

		if (nEntryId == nTempEntryID) {
		    break;
		}

		status = ASMLIB_PL_GetNextEntry(pTempEntry, &pTempEntry);
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_MIL_3("hSession = %d, Free until entry ID = %d, status = 0x%x", hSession, nEntryId, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

static void ASMLIB_PLAYLIST_INTERNAL_GetEntrySkipReason(bool is_skipped, ASMLIB_SO_SKIP_REASON pSoSkipReason, ASM_COMMON_SKIP_REASON *pCommonSkipReason)
{
    if (!is_skipped)
    {
        *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_NONE;
    }
    else
    {
        switch(pSoSkipReason)
        {
        case E_ASMLIB_SO_SKIP_REASON_MISSED_OR_TOOLATE:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_MISSED_OR_TOOLATE;
            break;
        case E_ASMLIB_SO_SKIP_REASON_AD_NOT_FOUND:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_AD_NOT_FOUND;
            break;
        case E_ASMLIB_SO_SKIP_REASON_ATM_ERROR:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_ATM_ERROR;
            break;
        case E_ASMLIB_SO_SKIP_REASON_APPEND:	
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_APPEND;
            break;
        case E_ASMLIB_SO_SKIP_REASON_LIVE_CAMPAIGN:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_LIVE_CAMPAIGN;
            break;
        case E_ASMLIB_SO_SKIP_REASON_EXCEPTION:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_EXCEPTION;
            break;
        case E_ASMLIB_SO_SKIP_REASON_STREAM_EXCEPTION:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_STREAM_EXCEPTION;
            break;
        case E_ASMLIB_SO_SKIP_REASON_GAP:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_GAP;
            break;
        default:
            *pCommonSkipReason=E_ASM_COMMON_SKIP_REASON_NONE;
            break;
        }
    }
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetEntryInfo(ASM_COMMON_SESSION_HANDLE hSession,
													ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
													ASM_COMMON_PLAYLIST_ENTRY_INFO* pInfo)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_PL_ENTRY* pEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetEntryInfo");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSession=%d, nEntryId=%d, pInfo=%p", hSession, nEntryId, pInfo);

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID == nEntryId) || (pInfo == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY)!=0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryId, &pEntry);
	ASM_ERR_OK_GO(status);

	if(pEntry->m_pSOEntry == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	/*lint -e613 pointer is checked at the beginning of the function */
	pInfo->m_EntryData.m_nEntryId = pEntry->m_nEntryId;
	pInfo->m_EntryData.m_eEntryType = pEntry->m_pSOEntry->m_eType;
	pInfo->m_EntryData.m_hLocator = pEntry->m_pSOEntry->m_hLocator;
	pInfo->m_EntryData.m_bSkipped = pEntry->m_pSOEntry->m_isSkipped;
    ASMLIB_PLAYLIST_INTERNAL_GetEntrySkipReason(pEntry->m_pSOEntry->m_isSkipped, 
        pEntry->m_pSOEntry->m_skipReason, 
        &pInfo->m_EntryData.m_eSkipReason);
    
	pInfo->m_nValidFlags = 0U;
	pInfo->m_InPoint = pEntry->m_pSOEntry->m_InPointInfo;
	if(pInfo->m_InPoint.m_nValidFlags != 0U)
	{
		pInfo->m_nValidFlags |= ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT;
	}

	pInfo->m_OutPoint = pEntry->m_pSOEntry->m_OutPointInfo;
	if(pInfo->m_OutPoint.m_nValidFlags != 0U)
	{
		pInfo->m_nValidFlags |= ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT;
	}
	/*lint +e613 */

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_Clear(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_Clear");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(Asmlib_PL_InitializedCounter == 0U)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_Playlist_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
		ASM_ERR_OK_GO(status);

		if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED) == 0U)
		{
			pPlaylist->m_nManageFlags |= ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY;

			status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_PL_ClearPlaylist(pPlaylist, hSharedSession);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_PL_ClearPointlessSO(hSharedSession);
			ASM_ERR_OK_GO(status);
		}
		else
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			ASM_ERR_OK_GO(status);
		}
	}
	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_ViewingReport(ASM_COMMON_SESSION_HANDLE hSession,
											ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
											ASM_COMMON_VIEWING_EVENT_TYPE eEventType,
											const ASM_COMMON_VIEWING_REPORT_INFO* pViewingInfo)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pEntry = NULL;

	ATM_COMMON_AD_INFO adInfo;
	ATM_COMMON_ASSET_TYPE assetType = ATM_COMMON_ASSET_TYPE_NONE; 

	ATM_COMMON_VIEWING_EVENT_TYPE eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_NONE;
	ATM_COMMON_AD_PLAYBACK_INFO playbackInfo;
	char* substItemEvent = NULL;

	SYSTEMLOCATOR_Handle sourceLocator=SYSTEMLOCATOR_ILLEGAL_HANDLE; /* Source locator for live/RB/Playback session */

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_ViewingReport");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_4("hSession=%d, nEntryID = %d, eEventType = %d, pViewingInfo = %p", 
		hSession, nEntryID, eEventType, pViewingInfo);

		


	/* throw exceptions */
	ASM_ERR_CHECK_RAISE(Asmlib_PL_InitializedCounter > 0U, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eEventType > E_ASM_COMMON_VIEWING_EVENT_TYPE_NONE, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eEventType < E_ASM_COMMON_VIEWING_EVENT_TYPE_LAST, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pViewingInfo != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if (nEntryID == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
	/* Supporting cases where VRM has no entry id to supply, 
	   such as jumping to bookmark outside VRM window, and we want to report Main event */
	{
		assetType = ATM_COMMON_ASSET_TYPE_MAIN;
	}
	else
	{
		status = ASMLIB_Playlist_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_FindEntry(pPlaylist, nEntryID, &pEntry);
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(pEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE(pEntry->m_pSOEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		if (pEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
		{
			assetType = ATM_COMMON_ASSET_TYPE_SA;
		}

		/* If Entry Type is Main or if SA was marked skipped before, then Main asset is being played */
		if ( (pEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) || 
		     (pEntry->m_pSOEntry->m_isSkipped == true) )
		{
			assetType = ATM_COMMON_ASSET_TYPE_MAIN;
		}


	}


	if (assetType == ATM_COMMON_ASSET_TYPE_SA)
	{
		switch(eEventType)			
		{
			case E_ASM_COMMON_VIEWING_EVENT_TYPE_START:

				if (pEntry->m_pSOEntry->m_isSkipped)
				{
					/* skipped event is not expected to be set viewed, can happen since VRM keeps it for conversion */
					ASM_LOG_WARNING_1("Skipped entry [id %d] reported as viewed, ignore", nEntryID);
				}
				else
				{
					eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_START;
					substItemEvent = ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_START_DISPLAY;
					pEntry->m_pSOEntry->m_isViewed = true;			
				}
				break;

			case E_ASM_COMMON_VIEWING_EVENT_TYPE_STOP:
				eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP;
				substItemEvent = ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_STOP_DISPLAY;
				break;

			case E_ASM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE:
				eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE;
				substItemEvent = ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_SET_SPEED;
				break;

			case E_ASM_COMMON_VIEWING_EVENT_TYPE_SKIPPED:
				ASM_LOG_MIL_DYNAMIC_SPLICEPOINT_TOOLATE(pEntry->m_pSOEntry->m_nMatchID, pEntry->m_pSOEntry->m_nAdInstanceID,pEntry->m_pSOEntry->m_nCampaignID);
				/* ATM is not notified about skipped SA events */

				/* viewed event can't be marked as skipped */
				if (pEntry->m_pSOEntry->m_isViewed == false)
				{
					/* Skipped reported to Diag */
					substItemEvent = ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_SKIPPED;
					pEntry->m_pSOEntry->m_isSkipped = true;
					pEntry->m_pSOEntry->m_skipReason = E_ASMLIB_SO_SKIP_REASON_MISSED_OR_TOOLATE;
					ASM_LOG_LOW_REPORT_1("Non viewed entry [id %d] reported as skipped", nEntryID);
				}
				else
				{
					/* Skip report is ignored (and also not reported to DIAG) */
					ASM_LOG_LOW_REPORT_1("Viewed entry [id %d] reported as skipped and ignored", nEntryID);
				}
				break;
		case E_ASM_COMMON_VIEWING_EVENT_TYPE_FORCED_SKIPPED:
			/* Skipped reported to Diag */
			substItemEvent = ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_SKIPPED;
			pEntry->m_pSOEntry->m_isSkipped = true;
			pEntry->m_pSOEntry->m_skipReason = E_ASMLIB_SO_SKIP_REASON_EXCEPTION;
			ASM_LOG_LOW_REPORT_2("Entry [id %d] reported as forced skipped. is_viewed=%d. Reporting playback exception to ATM.", nEntryID, pEntry->m_pSOEntry->m_isViewed);
			
			eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION;

			break;
			default:
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
				break;
		}
		ASM_ERR_OK_GO(status);


		if (eAtmEventType != E_ATM_COMMON_VIEWING_EVENT_TYPE_NONE)
		/* Reporting Start/Stop/"Speed Change"/Exception to ATM */
		{
			adInfo.campaign_id = pEntry->m_pSOEntry->m_nCampaignID;
			adInfo.ad_id = pEntry->m_pSOEntry->m_nAdID;
			adInfo.ad_instance_id = pEntry->m_pSOEntry->m_nAdInstanceID;
			adInfo.avail_id = pEntry->m_pSOEntry->m_nMatchID;

			/* Retrieving the service locator for live/playback/RbPlayback session */
			status=ASM_MPL_Session_GetSourceLocatorFromSession(hSession,&sourceLocator);
			ASM_ERR_OK_GO(status);
			
			adInfo.source_locator=sourceLocator;
			ASM_LOG_LOW_REPORT_1("Retrieved:service Locator = 0x%d ",adInfo.source_locator);

			playbackInfo.speed = pViewingInfo->m_nSpeed;
			playbackInfo.offset = pViewingInfo->m_nPosition;
			playbackInfo.time_sec = pViewingInfo->m_nEventTimeSeconds;
			playbackInfo.time_milli = pViewingInfo->m_nEventMilli;

			/* Report event to ATM */
			status = ASMLIB_MPL_API_ViewingReport(assetType, hSession, &adInfo, eAtmEventType, &playbackInfo);
		}

		if (substItemEvent != NULL)
		{
			ASM_LOG_MIL_DYNAMIC_SUBST_ITEM_EVENT(hSession, 
				pEntry->m_pSOEntry->m_nMatchID,
				pEntry->m_pSOEntry->m_nCampaignID, 
				pEntry->m_pSOEntry->m_nAdInstanceID, 
				substItemEvent, 
				pViewingInfo->m_nPosition, 
				pViewingInfo->m_nSpeed);
		}

	}
	else if (assetType == ATM_COMMON_ASSET_TYPE_MAIN)
	{
		switch(eEventType)			
		{
			case E_ASM_COMMON_VIEWING_EVENT_TYPE_START:
				eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_START;
				break;
			case E_ASM_COMMON_VIEWING_EVENT_TYPE_STOP:
				eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP;
				break;
			case E_ASM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE:
				eAtmEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE;
				break;

			default:
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
				break;
		}
		ASM_ERR_OK_GO(status);

		playbackInfo.speed = pViewingInfo->m_nSpeed;
		playbackInfo.offset = pViewingInfo->m_nPosition;
		playbackInfo.time_sec = pViewingInfo->m_nEventTimeSeconds;
		playbackInfo.time_milli = pViewingInfo->m_nEventMilli;

		/* Reporting Start/Stop/"Speed Change" to ATM */
		status = ASMLIB_MPL_API_ViewingReport(assetType, hSession, NULL /*Main Event Has no Ad Info*/, eAtmEventType, &playbackInfo);

	}
	else
	{
		/* Else No report is issued */
	}



ASM_EXIT_POINT
	/* Unlock Only Here because pEntry points directly to Playlist entry.
	   Incase of Invalid Entry Unlock will do nothing (bLocked == false) */
	(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/* ASM Internal */

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ModuleInit(MEMMAN_API_MemoryPoolHandle* phMemoryPool,
												  SYSTEMCONFIG_HANDLE hConfigFile)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	SYSTEMUTIL_CTX_Context hContext;
	bool bLocked = false;
	uint32_t nMaxPlaylists = 0U;
	SYSTEMCONFIG_HANDLE	fileHandle = SYSTEMCONFIG_HANDLE_INVALID;


	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ModuleInit");

	ASM_LOG_FN_ENTRY();

	status = SYSTEMCONFIG_OpenFile(ASM_CONFIG_FILENAME, &fileHandle);
	if (SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMCONFIG_GetBooleanValue(fileHandle,
										 "FUSION_DYNAMIC_TSA",
										 "FUSION_DYNAMIC_TSA_B2B_DISABLED",
										 &IsB2BDisabled);

		ASM_LOG_LOW_REPORT_1("config value of IsB2BDisabled is %d", IsB2BDisabled);
	}
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_0("Unable read FUSION_DYNAMIC_TSA_B2B_DISABLED from systemcommon. Using Default");
		IsB2BDisabled = false;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
		ASMLIB_PLAYLIST_MAX_PLAYLISTS, &nMaxPlaylists);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_PLAYLISTS, status);

		/* In non debug version we still want to load default values */
		nMaxPlaylists = ASMLIB_PLAYLIST_MAX_PLAYLISTS_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
		ASMLIB_PLAYLIST_MAX_PLAYLIST_ENTRIES, &Asmlib_PL_MaxEntriesInPlaylist);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_PLAYLIST_ENTRIES, status);

		/* In non debug version we still want to load default values */
		Asmlib_PL_MaxEntriesInPlaylist = ASMLIB_PLAYLIST_MAX_PLAYLIST_ENTRIES_DEFAULT;
	}


	status = ASMLIB_GetContext(&hContext);
	ASM_ERR_OK_GO(status);

	status = SYSTEMUTIL_THR_MutexInit (&ASMLIB_Playlist_Mutex, NULL, hContext);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	AsmMemoryPool = phMemoryPool;

	AsmlibNextEntryID = 0U;
	Asmlib_PL_InitializedCounter = 0U;

	AsmPlaylistsAllocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,((uint32_t)sizeof(ASMLIB_PLAYLIST))*nMaxPlaylists/* elemSize */,
		1U/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

	if(AsmPlaylistsAllocator == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

	AsmPLEntriesAllocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,
														(uint32_t)sizeof(ASMLIB_PL_ENTRY),
														Asmlib_PL_MaxEntriesInPlaylist,
														0U  /* no increment */);
	ASM_ERR_CHECK_RAISE(AsmPLEntriesAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL);


	Asmlib_Playlists = MEMMAN_API_AllocElementP(AsmMemoryPool,AsmPlaylistsAllocator);
	if(Asmlib_Playlists == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

	Asmlib_Max_Playlists = nMaxPlaylists;

	for(i=0U; i<nMaxPlaylists; i++)
	{
		status = ASMLIB_PL_InitPlaylist(&(Asmlib_Playlists[i]));
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		if( !SYSTEM_STATUS_IS_OK(status))
		{
			if (Asmlib_Playlists != NULL)
			{
				(void)MEMMAN_API_FreeElementP(AsmMemoryPool, AsmPlaylistsAllocator, Asmlib_Playlists);
				Asmlib_Playlists = NULL;
			}
			if (AsmPlaylistsAllocator != NULL)
			{
				(void)MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmPlaylistsAllocator);
				AsmPlaylistsAllocator = NULL;
			}
			if (AsmPLEntriesAllocator != NULL)
			{
				(void)MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmPLEntriesAllocator);
				AsmPLEntriesAllocator = NULL;
			}

		}

		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
              if ( fileHandle != SYSTEMCONFIG_HANDLE_INVALID )
	{
		(void)SYSTEMCONFIG_CloseFile(fileHandle);
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ModuleTerm(void)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ModuleTerm");

	ASM_LOG_FN_ENTRY();

	if((AsmMemoryPool == NULL) || (Asmlib_Playlists == NULL) || (AsmPlaylistsAllocator == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if(Asmlib_PL_InitializedCounter > 0U)
	{
		ASM_LOG_ERROR_1("Not all clients terminated ASMLIB Playlist API! Counter = %d", Asmlib_PL_InitializedCounter);
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	for(i=0U; i<Asmlib_Max_Playlists; i++)
	{
		if(Asmlib_Playlists[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			/* we do not expect to get active playlists here */
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			}
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
	}

	temp_status = MEMMAN_API_FreeElementP(AsmMemoryPool, AsmPlaylistsAllocator, Asmlib_Playlists);
	if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
	{
		status = temp_status;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	temp_status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmPLEntriesAllocator);
	if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
	{
		status = temp_status;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	temp_status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmPlaylistsAllocator);
	if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
	{
		status = temp_status;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	Asmlib_Playlists = NULL;
	AsmPlaylistsAllocator = NULL;
	AsmPLEntriesAllocator = NULL;
	AsmMemoryPool = NULL;
	Asmlib_Max_Playlists = 0U;
	Asmlib_PL_MaxEntriesInPlaylist = 0U;

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);

	(void)SYSTEMUTIL_THR_MutexDestroy(&ASMLIB_Playlist_Mutex);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_CreatePlaylist(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	bool bLocked = false;
	bool bPLExisted = false;
	bool bSOCreated = false;
	bool bPLCreated = false;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	ASMLIB_PLAYLIST* pPlaylist = NULL;


	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_CreatePlaylist");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	/* Create a substitution object if it does not exists yet */
	status = ASMLIB_SO_Create(hSharedSession);
	ASM_ERR_OK_GO(status);
	bSOCreated = true;

	/* Create a playlist for this session if it does not exists yet */
	status = ASMLIB_PL_Create(hSession);
	if(status == ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS) 
	{
		bPLExisted = true;
	}
	ASM_ERR_OK_GO(status);
	bPLCreated = true;

	ASM_EXIT_POINT
		if(!SYSTEM_STATUS_IS_OK(status))
		{
			/* destroy everything that was created if status is not OK */
			if(bPLExisted == false)
			{
				if(bPLCreated == true)
				{
					temp_status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
					if(SYSTEM_STATUS_IS_OK(temp_status))
					{
						(void)ASMLIB_PL_DestroyPlaylist(pPlaylist);
					}
				}

				if(bSOCreated == true)
				{
					temp_status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
					if(SYSTEM_STATUS_IS_OK(temp_status) && (nSessionsNumber == 1U))
					{
						(void)ASMLIB_SO_Destroy(hSharedSession);
					}
				}
			}
		}

		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
		ASM_LOG_MIL_2("hSession = %d, status = 0x%x", hSession, status);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_LOG_FN_EXIT(status);
		return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_DestroyPlaylist(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	ASM_SESSION_COMPLETION_DATA data;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_DestroyPlaylist");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_ClearPlaylist(pPlaylist, hSharedSession);
	ASM_ERR_OK_GO(status);

	/* Destroy playlist itself */
	status = ASMLIB_PL_DestroyPlaylist(pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
	ASM_ERR_OK_GO(status);

	/* We expect that there is at least one session (the session itself) and 
	if it is only one, then it should be equal to the current */
	if((nSessionsNumber == 0U) || ((nSessionsNumber == 1U) && (phSessions[0] != hSession)))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_ClearPointlessSO(hSharedSession);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/* If there are more shared sessions, which use the substitution object, 
	then notify that the playlist only was destroyed*/
	data.m_hSession = hSession;
	data.m_nStatus = status;
	data.m_pUserData = NULL;

	status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_SESSION_PLAYLIST_DESTROYED, &data, sizeof(data));
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession = %d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SetManageFlags(ASM_COMMON_SESSION_HANDLE hSession,
													  uint32_t nManageFlags)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	bool bSpotsProcessingAllowed = false;
	bool bSubstitutionAllowed = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_SetManageFlags");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, nManageFlags = %d", hSession, nManageFlags);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	if(pPlaylist != NULL)
	{
		bSpotsProcessingAllowed = (((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED)!=0U) ? true : false);

		bSubstitutionAllowed = (((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED)!=0U) ? true : false);

		pPlaylist->m_nManageFlags |= nManageFlags;

		if((bSpotsProcessingAllowed == false) && 
			((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED) != 0U))
		{
			status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_SO_AllowProcessing(hSharedSession);
			ASM_ERR_OK_GO(status);


		}

		/* when the substitution is allowed - we can use already existing entries to substitute the main content, 
		so attach the entries to the playlist */
		if((bSubstitutionAllowed == false) &&
			((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED) != 0U))
		{
			/* TBD - maintain ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY for playback resume-suspend-resume */
			pPlaylist->m_nManageFlags &= ~((uint32_t)ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY);

			status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_PL_AttachSOEntries(hSession, hSharedSession);
			ASM_ERR_OK_GO(status);
		}
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_MIL_4("hSession = %d, nManageFlags = 0x%X, pPlaylist->m_nManageFlags = 0x%X, status = 0x%x",
			hSession, nManageFlags, (pPlaylist ? pPlaylist->m_nManageFlags : 0), status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ClearManageFlags(ASM_COMMON_SESSION_HANDLE hSession,
														uint32_t nManageFlags)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	bool bLocked = false;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	bool bProcessingAllowed = false;
	ASMLIB_PLAYLIST* pTempPlaylist = NULL;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ClearManageFlags");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, nManageFlags = %d", hSession, nManageFlags);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	/* exit silently in case PL not found, probably alreay destroyed  */
	ASM_ERR_CHECK_RAISE_S(!(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND), status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);
	ASM_ERR_OK_GO(status);


	if(pPlaylist != NULL)
	{
		pPlaylist->m_nManageFlags &= ~nManageFlags;

		if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED) == 0U)
		{
			status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
			ASM_ERR_OK_GO(status);

			/* Update sessions and notify clients if required about the new transition */
			for(i = 0U; i<nSessionsNumber; i++)
			{
				pTempPlaylist = NULL;
				status = ASMLIB_PL_FindPlaylist(hSession, &pTempPlaylist);
				if((SYSTEM_STATUS_IS_OK(status)) && (pTempPlaylist != NULL))
				{
					if((pTempPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED) != 0U)
					{
						bProcessingAllowed = true;
					}
				}
			}

			if(bProcessingAllowed == false)
			{
				status = ASMLIB_SO_ForbidProcessing(hSharedSession);
				ASM_ERR_OK_GO(status);
			}
		}
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_MIL_4("hSession = %d, nManageFlags = 0x%X, pPlaylist->m_nManageFlags = 0x%X, status = 0x%x",
			hSession, nManageFlags, (pPlaylist ? pPlaylist->m_nManageFlags : 0), status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ReceiveMessage(ASMLIB_MSG_TYPE_PLAYLIST eEvent, 
													  const void *pPayload, 
													  uint32_t nPayloadSize)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	char *type;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ReceiveMessage");

	type = AsmLibMsgTypePlaylist2Str(eEvent);
	ASM_LOG_LOW_REPORT_2("got event %d (%s)", eEvent, type);

	switch (eEvent)
	{
	case E_ASMLIB_MSG_TYPE_PLAYLIST_RULES_EVALUATED:
		status = ASMLIB_SO_RulesEvaluated((ASMLIB_ADS_ARRAY_DATA*)pPayload);
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_DESTROY:
		status = ASMLIB_SO_Destroy(*((ASMLIB_SHARED_SESSION_HANDLE*)pPayload));
		break;
		
	case E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_CLEAR:
		status = ASMLIB_SO_Clear(*((ASMLIB_SHARED_SESSION_HANDLE*)pPayload));
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_CHECK_SPOT:
		status = ASMLIB_PLAYLIST_INTERNAL_ProcessAdsList(((ASMLIB_DATA_STORED_MSG*)pPayload)->m_hSharedSession,
			((ASMLIB_DATA_STORED_MSG*)pPayload)->m_nSpotID);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_INDEX_AVAILABLE:
		status = ASMLIB_PLAYLIST_INTERNAL_HandleIndexAvailable(((ASMLIB_PLAYLIST_INDEX_AVAILABLE_MSG*)pPayload)->m_hSharedSession,
			((ASMLIB_PLAYLIST_INDEX_AVAILABLE_MSG*)pPayload)->m_pEntryBeforeTransition,
			((ASMLIB_PLAYLIST_INDEX_AVAILABLE_MSG*)pPayload)->m_pEntryAfterTransition);
		break;
	default:
		break;
	}

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessRequestedSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															ASMLIB_SO_SPOT_ID nSpotID, 
															ASMLIB_METADATA_INDEX hSourceMetadataID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	bool bIsProcessingAllowed = false;
	ASMLIB_SO_SPOT_INFO info;
	bool bIsReady = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ProcessRequestedSpot");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_MIL_2("hSharedSession=%d, nSpotID = %d", hSharedSession, nSpotID);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_IsProcessingAllowed(hSharedSession, &bIsProcessingAllowed);
	ASM_ERR_OK_GO(status);

	if(bIsProcessingAllowed == true)
	{
		memset(&info, 0, sizeof(info));
		status = ASMLIB_SO_GetSpotInfo(hSharedSession, nSpotID, &info);
		ASM_ERR_OK_GO(status);

		switch(info.m_eType)
		{
		case E_ASMLIB_SD_REGION_TYPE_MAIN:
		case E_ASMLIB_SD_REGION_TYPE_BOF:
			status = ASMLIB_PLAYLIST_INTERNAL_ProcessRegion(hSharedSession, nSpotID, hSourceMetadataID,info.m_eType);
			ASM_ERR_OK_GO(status);
			break;


		case E_ASMLIB_SD_REGION_TYPE_SPOT:
		case E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT:
        case E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT:

			if (info.m_eType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT)
			{
				ASM_LOG_LOW_REPORT_0("processing skipped spot" );
				status = ASMLIB_SO_SetSkipReason(hSharedSession,  nSpotID, E_ASMLIB_SO_SKIP_REASON_APPEND);
				ASM_ERR_OK_GO(status);
			}

            if (info.m_eType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT)
            {
                ASM_LOG_LOW_REPORT_0("processing GAP skipped spot" );
                status = ASMLIB_SO_SetSkipReason(hSharedSession,  nSpotID, E_ASMLIB_SO_SKIP_REASON_GAP);
                ASM_ERR_OK_GO(status);
            }

			status = ASMLIB_SO_IsReadyToProcess(hSharedSession, nSpotID, &bIsReady);
			ASM_ERR_OK_GO(status);


			if(bIsReady == true)
			{
				status = ASMLIB_PLAYLIST_INTERNAL_ProcessSubstitutions(hSharedSession, nSpotID, hSourceMetadataID);
			}
			else
			{
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			}
			ASM_ERR_OK_GO(status);
			break;

		case E_ASMLIB_SD_REGION_TYPE_APPEND:
			/* ignore append region */
			ASM_LOG_LOW_REPORT_0("ignoring append region");
			break;

        case E_ASMLIB_SD_REGION_TYPE_UNKNOWN:
            /* ignore E_ASMLIB_SD_REGION_TYPE_UNKNOWN region */
            ASM_LOG_LOW_REPORT_0("ignoring E_ASMLIB_SD_REGION_TYPE_UNKNOWN region");
            break;

		default:
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
			ASM_ERR_OK_GO(status);
			break;
		}

	}

	/*also if processing did not succeed we want to release the spot buffer and 
	its data related to the match id*/
	if((SYSTEM_STATUS_IS_OK(status)) && (bIsProcessingAllowed == true))
	{
		status = ASMLIB_SO_ReleaseSpotData(hSharedSession, nSpotID, false);
	}
	else
	{
		status = ASMLIB_SO_ReleaseSpotData(hSharedSession, nSpotID, true);
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_MIL_3("hSharedSession=%d, nSpotID= %d, status = 0x%x", hSharedSession, nSpotID, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
/* the function is must be here to lock Playlist when the driven flag is changed, 
otherwise it can be changed in the middle of playlist processing by ProcessAdsList and 
the external client will not know that it is already processed. So just lock playlist and call SO. */
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SetRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															ASMLIB_SO_SPOT_ID nSpotID, 
															bool bRequestDriven)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_SetRequestDrivenSpot");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_MIL_3("hSharedSession=%d, nSpotID = %d, bRequestDriven = %d", hSharedSession, nSpotID, bRequestDriven);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_SetRequestDrivenSpot(hSharedSession, nSpotID, bRequestDriven);

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID(ASM_COMMON_SESSION_HANDLE hSession, 
															 ASMLIB_METADATA_INDEX hMetadataID, 
															 bool bSearchFromStart,
															 ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pTempEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hMetadataID != ASMLIB_METADATA_INDEX_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnEntryID != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pnEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	if(bSearchFromStart == true)
	{
		status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pTempEntry);
	}
	else
	{
		status = ASMLIB_PL_GetLastEntry(pPlaylist, &pTempEntry);
	}
	ASM_ERR_OK_GO(status);

	while ((SYSTEM_STATUS_IS_OK(status)) && (pTempEntry != NULL) && 
		(pTempEntry->m_pSOEntry->m_hInPointMetadataID != hMetadataID) &&
		(pTempEntry->m_pSOEntry->m_hOutPointMetadataID != hMetadataID))
	{
		if(bSearchFromStart == true)
		{
			status = ASMLIB_PL_GetNextEntry(pTempEntry, &pTempEntry);
		}
		else
		{
			status = ASMLIB_PL_GetPrevEntry(pTempEntry, &pTempEntry);
		}
	}
	ASM_ERR_OK_GO(status);

	if(pTempEntry == NULL) 
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}
	else
	{
		*pnEntryID = pTempEntry->m_nEntryId;
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetNextEntryID(ASM_COMMON_SESSION_HANDLE hSession, 
													  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID, 
													  ASM_COMMON_PLAYLIST_ENTRY_ID* pnNextEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pTempEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetNextEntryID");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnNextEntryID != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pnNextEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryID, &pTempEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_GetNextEntry(pTempEntry, &pTempEntry);
	ASM_ERR_OK_GO(status);

	if(pTempEntry == NULL) 
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}
	else if(pTempEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}
	else
	{
		*pnNextEntryID = pTempEntry->m_nEntryId;
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetPrevEntryID(ASM_COMMON_SESSION_HANDLE hSession, 
													  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID, 
													  ASM_COMMON_PLAYLIST_ENTRY_ID* pnPrevEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pTempEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetNextEntryID");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnPrevEntryID != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pnPrevEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryID, &pTempEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_GetPrevEntry(pTempEntry, &pTempEntry);
	ASM_ERR_OK_GO(status);

	if(pTempEntry == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}
	else if(pTempEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}
	else
	{
		*pnPrevEntryID = pTempEntry->m_nEntryId;
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetInfo(ASM_COMMON_SESSION_HANDLE hSession, 
											   ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID, 
											   ASMLIB_PLAYLIST_INTERNAL_INFO* pInfo)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pTempEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetInfo");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pInfo != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindEntry(pPlaylist, nCurrentEntryID, &pTempEntry);
	ASM_ERR_OK_GO(status);

	pInfo->m_nMatchID = pTempEntry->m_pSOEntry->m_nMatchID;
	pInfo->m_eType = pTempEntry->m_pSOEntry->m_eType;
	pInfo->m_hStartPointMetadataID = pTempEntry->m_pSOEntry->m_hInPointMetadataID;
	pInfo->m_hEndPointMetadataID = pTempEntry->m_pSOEntry->m_hOutPointMetadataID;
    pInfo->m_isGAP = pTempEntry->m_pSOEntry->m_isGAP;

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ConnectEntries(ASM_COMMON_SESSION_HANDLE hSession, 
													  ASM_COMMON_PLAYLIST_ENTRY_ID nFirstEntryID,
													  ASM_COMMON_PLAYLIST_ENTRY_ID nSecondEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pFirstEntry = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	bool bRemoved = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ConnectEntries");

	ASM_LOG_FN_ENTRY();

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || 
		(nFirstEntryID == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID) || 
		(nSecondEntryID == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindEntry(pPlaylist, nFirstEntryID, &pFirstEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	if(pFirstEntry->m_pNextEntry != NULL)
	{
		/* if entry id is not equal it still can be an unknown entry */
		if(pFirstEntry->m_pNextEntry->m_nEntryId != nSecondEntryID) 
		{
			if (pFirstEntry->m_pNextEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
			{
				if((pFirstEntry->m_pNextEntry->m_pNextEntry != NULL) &&
					(pFirstEntry->m_pNextEntry->m_pNextEntry->m_nEntryId == nSecondEntryID))
				{
					status = ASMLIB_PLAYLIST_INTERNAL_RemoveEntryFromSharedSession(hSharedSession, 
						pFirstEntry->m_pNextEntry->m_pSOEntry);
					ASM_ERR_OK_GO(status);

					bRemoved = true;
				}
				else
				{
					status = ASM_COMMON_PLAYLIST_STATUS_FAILURE; 
					ASM_ERR_OK_GO(status);
				}
			}
			else
			{
				status = ASM_COMMON_PLAYLIST_STATUS_FAILURE; 
				ASM_ERR_OK_GO(status);
			}
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE; 
		ASM_ERR_OK_GO(status);
	}

	if(bRemoved == true)
	{
		status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pFirstEntry->m_pNextEntry->m_pSOEntry, false);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_MergeEntries(ASM_COMMON_SESSION_HANDLE hSession, 
													ASM_COMMON_PLAYLIST_ENTRY_ID nFirstEntryID,
													ASM_COMMON_PLAYLIST_ENTRY_ID nSecondEntryID,
													bool bForwardDirection)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_MergeEntries");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nFirstEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nSecondEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_MergeEntries(hSession, pPlaylist,
									nFirstEntryID,
									nSecondEntryID,
									bForwardDirection);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*=====================================================================================================
If nEntryID is not ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID - will update the requested entry
If nEntryID is ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID - will try to update latest entry in the playlist
======================================================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UpdateLatestKnownPosition(ASM_COMMON_SESSION_HANDLE hSession, 
																 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID, 
																 xint64_t nLatestKnownStreamPosition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pEntry = NULL;
	ASMLIB_PL_ENTRY* pLastEntry = NULL;
	xint64_t		 bofOffset = i64zero;  /* shrec start offset */
	xint64_t		 eofOffset = i64zero;  /* shrec end offset */
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_UpdateLatestKnownPosition");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	if (nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
	{
		status = ASMLIB_PL_FindEntry(pPlaylist, nEntryID, &pEntry);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_UpdateLatestKnownPosition(pEntry, nLatestKnownStreamPosition);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		/* update of latest entry from shrec offset is expected only for RB playback */
		status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
		ASM_ERR_OK_GO(status);

		ASM_ERR_CHECK_RAISE(eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

		/* check if latest entry need to be updated to latest available position */
		status = ASMLIB_PL_GetLastEntry(pPlaylist, &pLastEntry);
		ASM_ERR_OK_GO(status);

		status = ASM_MPL_MFS_GetFileBoundariesData(hSession, &bofOffset, &eofOffset);
		ASM_ERR_OK_GO(status);	

		status = ASMLIB_PL_UpdateLatestKnownPosition(pLastEntry, eofOffset);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================
*  @param[in] hSession ASM session handle.
*  @param[in] nPosition shrec position to look for in the session playlist.
*  @param[in] lookForNearest whether to look for nearest entry, if accurate entry not found
*  @param[in] lookNearestBackward whether to look for nearest entry backward or forward 
								  (relevant only if lookForNearest is true)
*  @param[out] pnEntryID the found entry, maybe nearest entry if lookForNearest is true 
===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(ASM_COMMON_SESSION_HANDLE hSession,
															xint64_t nPosition, 															
															bool lookForNearest,
															bool lookNearestBackward,
															ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pCurrentEntry = NULL;
	ASMLIB_PL_ENTRY* nearestEntry = NULL;
	xint64_t nSADuration = i64zero;
	xint64_t nEndPoint = i64zero;
	bool bIncludeLastPoint = false;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	int nResult = 0;
	bool is_zero = true;
	bool missingRelevantOffset = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition");

	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_2("searching for position: [high:%u low:%u]", 
		xint64_t_high(&nPosition),
		xint64_t_low(&nPosition));

	ASM_ERR_CHECK_RAISE( hSession != ASM_COMMON_SESSION_HANDLE_INVALID ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE( pnEntryID != NULL ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pnEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	ASM_ERR_CHECK_RAISE( ((eSessionType == E_ASMLIB_SESSION_TYPE_PLAYBACK) 
		|| (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
		|| (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD)), 
		status, ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED); 

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	ASMLIB_PL_PrintPlaylistData(pPlaylist);

	status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pCurrentEntry)	;
	ASM_ERR_OK_GO(status);

	ASM_ERR_CHECK_RAISE_S(pCurrentEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_LOG_LOW_REPORT_2("First entry [id %d, type %d]",pCurrentEntry->m_nEntryId, pCurrentEntry->m_pSOEntry->m_eType);

	/* look for an entry until it is not null or until it is found */
	while((pCurrentEntry != NULL) && ((*pnEntryID) == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID))
	{
		/* first find an entry is existing stream point offset */
		while((pCurrentEntry != NULL) && 
			((pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & 
			ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U))
		{
			pCurrentEntry  = pCurrentEntry->m_pNextEntry;

		}

		/* if no entry found, then exit */
		if (pCurrentEntry == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;

			if (lookForNearest && (lookNearestBackward == false))
			{
				ASM_LOG_LOW_REPORT_0("set next nearest to last");

				status = ASMLIB_PL_GetLastEntry(pPlaylist, &nearestEntry);
				ASM_ERR_OK_GO(status);
			}
			break;
		}

		ASM_LOG_LOW_REPORT_4("1. examining entry [id %d, type %d] stream point: [high:%d low:%d]",
							  pCurrentEntry->m_nEntryId, pCurrentEntry->m_pSOEntry->m_eType,
							  xint64_t_high(&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset),
							  xint64_t_low(&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset));

		/* if the first found entry has start offset bigger, than the supplied one - entry not found - exit */
		if (xint64_t_cmp(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset), &nPosition) > 0)
		{
			ASM_LOG_LOW_REPORT_0("position not found: entry exceeds position");
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;

			if (lookForNearest && (lookNearestBackward == false))
			{
				ASM_LOG_LOW_REPORT_1("set next nearest to %d", pCurrentEntry->m_nEntryId);
				nearestEntry = pCurrentEntry;
			}
			break;
		}

		/* Go through the existing entries with existing stream point offset data until we reach EOL */
		while ((pCurrentEntry != NULL) &&
			((pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & 
			ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U) )
		{
			ASM_LOG_LOW_REPORT_4("2. examining entry [id %d, type %d] stream point: [high:%d low:%d]",
								pCurrentEntry->m_nEntryId, pCurrentEntry->m_pSOEntry->m_eType,
								xint64_t_high(&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset),
								xint64_t_low(&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset));

			bIncludeLastPoint = false;

			/* If the stream position is equal to the search position - return the entry */
			if(xint64_t_cmp(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset), &nPosition) == 0)
			{
                if(pCurrentEntry->m_pSOEntry->m_isGAP && 
                    ((pCurrentEntry->m_pSOEntry->m_pPrevEntry==NULL) || (pCurrentEntry->m_pSOEntry->m_pNextEntry==NULL) ||
                    (pCurrentEntry->m_pSOEntry->m_pPrevEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF) || (pCurrentEntry->m_pSOEntry->m_pNextEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)))
                {
                    ASM_LOG_LOW_REPORT_1("position found at start offset of entry %d but it is first/last GAP entry.Not including it!", pCurrentEntry->m_nEntryId);
                    status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
                    ASM_ERR_OK_GO(status);
                }
                else
                {
                    ASM_LOG_LOW_REPORT_1("position found at start offset of entry %d", pCurrentEntry->m_nEntryId);
                    *pnEntryID = pCurrentEntry->m_nEntryId;
                }
                break;
			}
			
			/* If an entry has out point offset or if it has valid m_nLatestKnownStreamPosition check 
			if the given position is inside this entry */
			if ((pCurrentEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) &&
				( (pCurrentEntry->m_pNextEntry == NULL) ||
				( (pCurrentEntry->m_pNextEntry != NULL) &&
				  (pCurrentEntry->m_pNextEntry->m_pSOEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION))))
			{
				ASM_LOG_LOW_REPORT_0("try use latest known position");			
				is_zero = IS_ZERO((&(pCurrentEntry->m_pSOEntry->m_nLatestKnownStreamPosition)));
			}

			if(((pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nValidFlags & 
				ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U) || (!is_zero))
			{
				/* If the entry is a substitution, the we need to calculate its duration and add it 
				to the stream point offset to know end point offset of the entry */
				if(pCurrentEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
				{
					nSADuration = xint64_t_sub(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nOffset),
										&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nOffset));				

					nEndPoint = xint64_t_add(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset), 
						&(nSADuration));

					ASM_LOG_LOW_REPORT_4("out point offset: [high:%d low:%u],in point offset: [high:%d low:%u]",
										 xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nOffset)),
										 xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nOffset)),
										 xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nOffset)),
										 xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nOffset)));

					ASM_LOG_LOW_REPORT_2("substitution duration: [high:%u low:%u]",xint64_t_high(&nSADuration), xint64_t_low(&nSADuration));
				}
				else
				{
					/* If the entry is the main asset, then its Out point is already stream point, so just take it.
					If the out point does not exists, then there must be (according to the condition above)
					a valid m_nLatestKnownStreamPosition avriable. So just use it */
					if(pCurrentEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
					{
						if(!is_zero)
						{					
							/* becuase the latest known position is surely part of the main, and after 
							it there is not another known entry yet, we include this point into comparasion as well */
							nEndPoint = pCurrentEntry->m_pSOEntry->m_nLatestKnownStreamPosition;

							bIncludeLastPoint = true;
						}
						else if((pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nValidFlags & 
							ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
						{
							nEndPoint = pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nOffset;
						}
						else
						{
						   /*MISHRA*/
						}
					}
					else
					{
						/* we do not expect to receive other entry types here:
						  BOF cannot be NEXT entry in any case */
						status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
						ASM_ERR_OK_GO(status);
					}
				}

				/* if next entry is EOF, include this entry last position in comparison 
				   unless it is GC hole spot - in this case we want to force fetch from requested position */
				if((pCurrentEntry->m_pNextEntry == NULL) && ( pCurrentEntry->m_pSOEntry->m_isGAP == false))
				{
					bIncludeLastPoint = true; /* EOF */
				}


				ASM_LOG_LOW_REPORT_2("compare to end point: [high:%u low:%u]", 
					xint64_t_high(&nEndPoint), 	
					xint64_t_low(&nEndPoint));

				if(xint64_t_cmp(&nEndPoint, &(pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset)) < 0)
				{
					/* we do not expect to receive End point less then the starting stream point */
					ASM_LOG_ERROR_0("Unexpected end point value less then starting offset");
					status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
					ASM_ERR_OK_GO(status);
				}

				/* If the end point is bigger, than the searched position, then we found the entry.
				If the nPosition is equal to the nEndPoint, then it will point to the next entry - 
				in most cases client will search entry to start playback in the forward direction, 
				so it seems to be right to point to the start of the next entry instead of the 
				end of the current one */
				nResult = xint64_t_cmp(&(nEndPoint), &nPosition);


				if(((bIncludeLastPoint == false) && (nResult > 0))||
					((bIncludeLastPoint == true) && (nResult >= 0)))

				{
					ASM_LOG_LOW_REPORT_1("position is found at entry %d", pCurrentEntry->m_nEntryId);
					*pnEntryID = pCurrentEntry->m_nEntryId;
					break;
				}
				else
				{
					pCurrentEntry = pCurrentEntry->m_pNextEntry;
					missingRelevantOffset = false;
					nearestEntry = NULL;
					ASM_LOG_LOW_REPORT_0("clear nearest entry");
				}
			}
			else
			{
				/* if there is no valid out point and Latest known position in the entry, 
				then exit from this loop and in the external one the next entry with 
				an existing Stream point will be found 
				In case the requested position falls inside entry with no offset, keep relevant data */
				if (pCurrentEntry->m_pNextEntry != NULL)
				{
					ASM_LOG_LOW_REPORT_0("may be missing relevant offset");
					missingRelevantOffset = true;
				}

				if ( lookForNearest && lookNearestBackward )
				{
					/* if will not be found, look for nearest with position less than requested position */
					nearestEntry = pCurrentEntry;
					ASM_LOG_LOW_REPORT_1("set prev nearest to %d", pCurrentEntry->m_nEntryId);
				}

				pCurrentEntry = pCurrentEntry->m_pNextEntry;

				break;
			}
		}
	}

	if((*pnEntryID) == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
	{
		if ( missingRelevantOffset == false)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
		else
		{
			if ( lookForNearest && (nearestEntry != NULL) )
			{
				/* return the nearest found entry 
				(previous or next to the exception entries, depends on lookNearestBackward */
				*pnEntryID = nearestEntry->m_nEntryId;
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
			}
			else
			{
				/* entry could not be found because of missing offset */
				status = ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA;
			}
		}
	}
	
	if((*pnEntryID) == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
	{
		/* Fix for MID-6554 - There is a corner case where the last entry in the playlist is not the last in
		the shrec. To cater for this we call ASM_MPL_MFS_GetFileBoundariesData to check whether the requested
		shrec position is within the file boundaries. */
		xint64_t		 bofOffset = i64zero;  /* shrec start offset */
		xint64_t		 eofOffset = i64zero;  /* shrec end offset */

		status = ASM_MPL_MFS_GetFileBoundariesData(hSession, &bofOffset, &eofOffset);
		ASM_LOG_LOW_REPORT_1("status = 0x%x", status);
		ASM_LOG_LOW_REPORT_4("vfile start [high:%u low:%u],  end [high:%u low:%u]",
			xint64_t_high(&bofOffset), xint64_t_low(&bofOffset), 
			xint64_t_high(&eofOffset), xint64_t_low(&eofOffset));

		if ((xint64_t_cmp( &nPosition, &eofOffset) <= 0) &&
			   (xint64_t_cmp( &nPosition, &bofOffset) >= 0))
		{
			if (lookForNearest == false)
			{
				if (ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA != status)
				{
					status = ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA;
					ASM_LOG_WARNING_0("Entry not found but Position is within shrec file bounds - return ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA");
				}
			}
			else
			{
				status = ASMLIB_PL_GetLastEntry(pPlaylist, &pCurrentEntry); 
				/* If the previous entry with a good stream point offset is within X seconds of the requested position we are good to go 
				For now ignore the value of X just provide the previous */
				ASM_ERR_OK_GO(status);
				ASM_ERR_GO(pCurrentEntry!=NULL);

				/* find last entry with an existing stream point offset */
				while((pCurrentEntry != NULL) && 
					((pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & 
					ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U))
				{
					pCurrentEntry  = pCurrentEntry->m_pPrevEntry;
				}
				if (NULL != pCurrentEntry)
				{
					*pnEntryID = pCurrentEntry->m_nEntryId;
					ASM_LOG_WARNING_4("Entry not found but Position is within shrec file bounds - Returning entry [id %d, type %d] stream point: [high:%d low:%d]",
								pCurrentEntry->m_nEntryId, pCurrentEntry->m_pSOEntry->m_eType,
								xint64_t_high(&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset),
								xint64_t_low(&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset));
			   }
			   else
			   {
				   /* ensure we have the required status return value */
				   status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
				   ASM_LOG_WARNING_0("could not find last complete entry - return ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND");
			   }
			}
		}
		else
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
			ASM_LOG_WARNING_0("Entry not found and position is not within shrec file bounds - return ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND");
		}
	}

	ASM_LOG_LOW_REPORT_1("status = 0x%x", status);

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
/* Handling MCM exception on record connection */ 
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_HandleStreamException(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool				bLocked = false;
	ASMLIB_PLAYLIST		*pPlaylist = NULL;
	ASMLIB_PL_ENTRY		*pPLEntry = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_HandleStreamException");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	/* mark current and future substitution as skipped */
	status = ASMLIB_PL_GetLastEntry(pPlaylist, &pPLEntry);
	ASM_ERR_OK_GO(status);

	while (pPLEntry != NULL)
	{
		if (pPLEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
		{
			pPLEntry->m_pSOEntry->m_isSkipped = true;
			ASM_LOG_LOW_REPORT_1("SO entry id %d marked as skipped", pPLEntry->m_pSOEntry->m_nSOEntryID);

			if ( pPLEntry->m_pSOEntry->m_skipReason == E_ASMLIB_SO_SKIP_REASON_NONE )
			{
				pPLEntry->m_pSOEntry->m_skipReason = E_ASMLIB_SO_SKIP_REASON_STREAM_EXCEPTION;
			}
		}

		if ((pPLEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
		{
			break;
		}
		
		pPLEntry = pPLEntry->m_pPrevEntry;
	}

	/* start from current entry till end of playlist and update sessions with all skipped entries 
	That is because RB playback may have missing entries if index will not be received due signal loss etc. */
	if (pPLEntry == NULL)
	{
		status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pPLEntry);
		ASM_ERR_OK_GO(status);
	}

	
	while (pPLEntry != NULL)
	{
		if (pPLEntry->m_pNextEntry != NULL)
		{
			ASM_LOG_LOW_REPORT_2("notify transition from SO entry id %d to %d", 
								pPLEntry->m_pSOEntry->m_nSOEntryID, pPLEntry->m_pNextEntry->m_pSOEntry->m_nSOEntryID);

			/* notify transition from current to next */
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pPLEntry->m_pNextEntry->m_pSOEntry, false);
			ASM_ERR_OK_GO(status);
		}

		pPLEntry = pPLEntry->m_pNextEntry;
	}


	ASM_EXIT_POINT
	(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
/* Handling MDI error case on playback session */ 
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_HandlePlaybackException(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pCurrentEntry = NULL;
	ASMLIB_PL_ENTRY* pPrevEntry = NULL;
	ASMLIB_PL_ENTRY* pNextEntry = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SO_PLAYLIST_ENTRY* pNewSOEntry = NULL;
	xint64_t		 bofOffset = i64zero;  /* shrec start offset */
	xint64_t		 eofOffset = i64zero;  /* shrec end offset */
	xint64_t		 startOffset = i64zero;
	xint64_t		 duration = i64zero;
	xint64_t		 *pNextPts = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_HandlePlaybackException");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_MFS_GetFileBoundariesData(hSession, &bofOffset, &eofOffset);
	ASM_ERR_OK_GO(status);	

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	/* Make sure list starts with <BOF-|-M-| where streamPoint offest is the bof offset */ 

		status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pCurrentEntry);
		ASM_ERR_OK_GO(status);

	if ( (pCurrentEntry != NULL) && 
		 (pCurrentEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF))
	{
		ASM_LOG_LOW_REPORT_0("Playlist already starts with BOF");
	}
	else
		{
		status=ASMLIB_PL_MainPadding(hSession, hSharedSession);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pCurrentEntry);
		ASM_ERR_OK_GO(status);

		/* add BOF entry in the beginning of the playlist */
		if ( (pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0U)
	{
			pNextPts = &pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nPTS;
		}

		status = ASMLIB_SO_CreateDefaultBOF(hSharedSession,	&bofOffset, pNextPts, &pNewSOEntry);
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(pNewSOEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

		/* Update every shared session with this new ad (attach it into playlist and notify clients if required) */
		status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewSOEntry, true);
		ASM_ERR_OK_GO(status);
	}


	/* if last is not main, add main after it */
	status = ASMLIB_PL_GetLastEntry(pPlaylist, &pCurrentEntry);
	ASM_ERR_OK_GO(status);
	ASM_ERR_GO(pCurrentEntry!=NULL);

	if (pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{

		if ((pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)!=0U)
		{
			if(xint64_t_cmp(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset), &eofOffset) < 0)
		{
			ASM_LOG_LOW_REPORT_0("Last entry is substitution. Creating main entry.");

			/* add main entry in the end of the list */
			status = ASMLIB_SO_InsertEntry(hSharedSession, pCurrentEntry->m_pSOEntry, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET,
											SYSTEMLOCATOR_NULL_HANDLE, &pNewSOEntry);
			ASM_ERR_OK_GO(status);
			ASM_ERR_CHECK_RAISE(pNewSOEntry != NULL ,status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

			duration = i32_to_xint64_t(0, pCurrentEntry->m_pSOEntry->m_nDuration);
			startOffset = xint64_t_add(&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset, &duration);

			status = ASMLIB_SO_SetEntryPoints(pNewSOEntry,
												&startOffset, /* calculate stream offset? */
												&duration, 
												NULL,
												&pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nPTS,
												&eofOffset);
			ASM_ERR_OK_GO(status);

			/* Update every shared session with this new Main (attach it into playlist and notify clients if required) */
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewSOEntry, false);
			ASM_ERR_OK_GO(status);
	}
		}

	status = ASMLIB_PL_GetLastEntry(pPlaylist, &pCurrentEntry);
	ASM_ERR_OK_GO(status);
	ASM_ERR_GO(pCurrentEntry!=NULL);
	}

	ASM_ERR_CHECK_RAISE(pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET ,status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	/* update last main latest known offset */
	status = ASMLIB_PL_UpdateLatestKnownPosition(pCurrentEntry, eofOffset);
	ASM_ERR_OK_GO(status);


	/* remove unknown entries */
	status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pCurrentEntry);
	while ((SYSTEM_STATUS_IS_OK(status)) && (pCurrentEntry != NULL))
	{
		status = ASMLIB_PL_GetNextEntry(pCurrentEntry, &pNextEntry);
		status = ASMLIB_PL_GetPrevEntry(pCurrentEntry, &pPrevEntry);
		/* if unknown entry, remove it */
		if (pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
		{
			ASM_ERR_CHECK_RAISE(pPrevEntry!=NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
			ASM_ERR_CHECK_RAISE(pNextEntry!=NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
			/* remove unknown entry */
			status = ASMLIB_PL_MergeEntries(hSession, pPlaylist,
											pPrevEntry->m_nEntryId,
											pNextEntry->m_nEntryId,
											true);
			ASM_ERR_OK_GO(status);

			ASMLIB_PL_PrintPlaylistData(pPlaylist);


		}

		pCurrentEntry=pNextEntry;

	}
	ASM_ERR_OK_GO(status);


	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
static int ASMLIB_PL_CmpOffsets(const xint64_t *nFirstOffset,
								const xint64_t *nSecondOffset)
{
	xint64_t BOL_offset=ASM_COMMON_BOL_OFFSET;
	xint64_t EOL_offset=ASM_COMMON_EOL_OFFSET;
	int result;

	if (xint64_t_cmp(nFirstOffset, nSecondOffset)==0)
	{
		result=0;
	}
	else
	{
		if (xint64_t_cmp(&BOL_offset, nFirstOffset)==0)
		{
			result=-1;
		}
		else if (xint64_t_cmp(&BOL_offset, nSecondOffset)==0)
		{
			result=1;
		}
		else if(xint64_t_cmp(&EOL_offset, nFirstOffset)==0)
		{
			result=1;
		}
		else if(xint64_t_cmp(&EOL_offset, nSecondOffset)==0)
		{
			result=-1;
		}
		else
		{
			result=xint64_t_cmp(nFirstOffset, nSecondOffset);
		}
	}

	return result;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_GetEntryBoundaries(const ASMLIB_PL_ENTRY* pCurrentEntry,
								  bool *is_entry_start_offset_found,
								  xint64_t *nEntryStartOffset,
								  bool *is_entry_end_offset_found,
								  xint64_t *nEntryEndOffset)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	xint64_t nSADuration;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_GetEntryBoundaries");

	ASM_ERR_CHECK_RAISE(((pCurrentEntry!=NULL) &&
		(is_entry_end_offset_found!=NULL) &&
		(nEntryStartOffset!=NULL) && 
		(is_entry_end_offset_found!=NULL) && 
		(nEntryEndOffset!=NULL)) ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	
	*is_entry_start_offset_found=false;
	*is_entry_end_offset_found=false;
	*nEntryStartOffset=i64zero;
	*nEntryEndOffset=i64zero;

	ASM_ERR_CHECK_RAISE(((pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) 
		|| (pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)) ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if((pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & 
		ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
	{
		/* start offset is the stream point */
		*nEntryStartOffset=pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset;
		*is_entry_start_offset_found=true;
	}
	if ((pCurrentEntry->m_pNextEntry!=NULL) && 
		((pCurrentEntry->m_pNextEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & 
		ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)!=0U))
	{
		*nEntryEndOffset=pCurrentEntry->m_pNextEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset;
		*is_entry_end_offset_found=true;
	}
	else
	{/* end point differs according to entry type */	
		switch(pCurrentEntry->m_pSOEntry->m_eType)
		{
		case E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION:
			if(*is_entry_start_offset_found)
			{
				/* If the entry is a substitution, the we need to calculate its duration and add it 
				to the stream point offset to know end point offset of the entry */
				if(((pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nValidFlags & 
					ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U))
				{
					nSADuration = xint64_t_sub(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nOffset),
						&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nOffset));

					*nEntryEndOffset = xint64_t_add(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset), 
						&(nSADuration));
					*is_entry_end_offset_found=true;
				}
				else
				{
					ASM_LOG_LOW_REPORT_0("Unknown substitution end point.");
				}
			}
			else
			{
				ASM_LOG_LOW_REPORT_0("Unknown substitution end point.");
			}
			break;
		case E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET:
			/* If the entry is the main asset, then its Out point is already stream point, so just take it.
			It can't be that there is no time offset for start of main entry for record/RB-playback. */
			if((pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nValidFlags & 
				ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
			{					
				*nEntryEndOffset = pCurrentEntry->m_pSOEntry->m_OutPointInfo.m_nOffset;
				*is_entry_end_offset_found=true;
			}
			else
			{
				ASM_LOG_WARNING_0("Unknown main entry end point.");
			}
			break;
		default:
			break;
		}/* switch */
	}

	ASM_EXIT_POINT


	return status; 

}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_TrimEntries(ASM_COMMON_SESSION_HANDLE hSession,
                                                   xint64_t nTrimStartOffset,
                                                   xint64_t nTrimEndOffset)
{
    SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
    bool bLocked = false;
    ASMLIB_PLAYLIST* pPlaylist = NULL;
    ASMLIB_PL_ENTRY* pCurrentEntry = NULL;
    ASMLIB_PL_ENTRY* pNextEntry = NULL;
    xint64_t nEntryStartOffset = i64zero;
    xint64_t nEntryEndOffset = i64zero;
    xint64_t BOL_offset=ASM_COMMON_BOL_OFFSET;
    xint64_t EOL_offset=ASM_COMMON_EOL_OFFSET;
    ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
    ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
    bool is_entry_start_offset_found=false;
    bool is_entry_end_offset_found=false;
    bool is_need_remove=false;
    int  cmpResult1;
    int  cmpResult2;
    int  cmpResult3;
    int  cmpResult4;

    DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_TrimEntries");

    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_5("For session=%d trim entries nTrimStartOffset:[high:%d low:%u] nTrimEndOffset:[high:%d low:%u]", 
        hSession,
        xint64_t_high(&nTrimStartOffset),
        xint64_t_low(&nTrimStartOffset),
        xint64_t_high(&nTrimEndOffset),
        xint64_t_low(&nTrimEndOffset));

    ASM_ERR_CHECK_RAISE( hSession != ASM_COMMON_SESSION_HANDLE_INVALID ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((ASMLIB_PL_CmpOffsets(&nTrimStartOffset,&nTrimEndOffset)<0) ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
    /* illegal to trim from BOL to EOL */
    cmpResult1 = ASMLIB_PL_CmpOffsets(&nTrimStartOffset,&BOL_offset);
    cmpResult2 = ASMLIB_PL_CmpOffsets(&nTrimEndOffset,&EOL_offset);
    ASM_ERR_CHECK_RAISE(((cmpResult1 != 0) || (cmpResult2 != 0)), status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

    status = ASMLIB_Playlist_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
    ASM_ERR_OK_GO(status);

    ASM_ERR_CHECK_RAISE(((eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK) || (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD)), 
        status, ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED);

    status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
    ASM_ERR_CHECK_RAISE(((SYSTEM_STATUS_IS_OK(status)) && (pPlaylist!=NULL)), 
        status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

    status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pCurrentEntry);
    ASM_ERR_CHECK_RAISE(((SYSTEM_STATUS_IS_OK(status)) && (pCurrentEntry!=NULL)), 
        status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

    /* if there is no entry found, then exit */
    ASM_JMP_GO(pCurrentEntry!=NULL);

    /* go over the entries in the playlist with start point less than trim nTrimEndOffset */
    while(pCurrentEntry != NULL)
    {
        ASM_ERR_GO(pCurrentEntry->m_pSOEntry!=NULL);

        ASM_ASSERT((pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) ||
            (pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET));
       
        status=ASMLIB_PL_GetEntryBoundaries(pCurrentEntry,
            &is_entry_start_offset_found,
            &nEntryStartOffset,
            &is_entry_end_offset_found,
            &nEntryEndOffset);
        ASM_ERR_OK_GO(status);

        ASM_LOG_LOW_REPORT_8("entry [id %d, type %d] is_entry_start_set=%d nEntryStartOffset:[high:%d low:%u] is_entry_end_set=%d nEntryEndOffset:[high:%d low:%u]", 
            pCurrentEntry->m_nEntryId, pCurrentEntry->m_pSOEntry->m_eType,
            is_entry_start_offset_found,
            xint64_t_high(&nEntryStartOffset), 
            xint64_t_low(&nEntryStartOffset),
            is_entry_end_offset_found,
            xint64_t_high(&nEntryEndOffset), 
            xint64_t_low(&nEntryEndOffset));

        is_need_remove=false;
        if (!is_entry_start_offset_found && !is_entry_end_offset_found)
        {
            /* if no start and no end: if BOL, stop (because no end offset exist in the file yet), 
            if EOL - if not first entry, remove (s.t. only first entry will be left) 
            if valid range - stop */
            if (ASMLIB_PL_CmpOffsets(&BOL_offset, &nTrimStartOffset)==0)
            {
                break;
            }
            else if (ASMLIB_PL_CmpOffsets(&EOL_offset, &nTrimEndOffset)==0)
            {
                if(pCurrentEntry->m_pPrevEntry!=NULL)
                {
                    is_need_remove=true;
                }
            }
            else
            {
                break;
            }
        }
        else if(is_entry_start_offset_found && is_entry_end_offset_found)
        /* both start and end of entry found */
        {
            if (pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
            {
                /* if trim start or trim end is inside S, it is illegal */
                cmpResult1 = ASMLIB_PL_CmpOffsets(&nTrimStartOffset,&nEntryStartOffset);
                cmpResult2 = ASMLIB_PL_CmpOffsets(&nTrimStartOffset,&nEntryEndOffset);
                cmpResult3 = ASMLIB_PL_CmpOffsets(&nTrimEndOffset,&nEntryStartOffset);
                cmpResult4 = ASMLIB_PL_CmpOffsets(&nTrimEndOffset,&nEntryEndOffset);

                ASM_ERR_CHECK_RAISE( ((cmpResult1 <= 0 ) || (cmpResult2 >= 0))  &&
                                     ((cmpResult3 <= 0 ) || (cmpResult4 >= 0)) 
                                     ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
            }

            /* if the entry has start offset bigger, than the trim range end - finish */
            ASM_JMP_GO(ASMLIB_PL_CmpOffsets(&nEntryStartOffset, &nTrimEndOffset)<=0);

            /* if the entry is in the given range, trim it */

            /* in range if(entry.start>=startOffset && entry.start<endOffset) 
            or if(entry.end>startOffset && entry.end<=endOffset) */
            cmpResult1 = ASMLIB_PL_CmpOffsets(&nEntryStartOffset,&nTrimStartOffset);
            cmpResult2 = ASMLIB_PL_CmpOffsets(&nEntryStartOffset,&nTrimEndOffset);
            cmpResult3 = ASMLIB_PL_CmpOffsets(&nEntryEndOffset,&nTrimStartOffset);
            cmpResult4 = ASMLIB_PL_CmpOffsets(&nEntryEndOffset,&nTrimEndOffset);

            if( ((cmpResult1 >= 0) && (cmpResult2 < 0)) ||
                ((cmpResult3 > 0) && (cmpResult4 <= 0)) )
            {
                /* ----Trim_start---Entry_start---Trim_end------- */
                /* ----Trim_start---Entry_end---Trim_end------- */
                ASM_LOG_LOW_REPORT_1("Entry found to trim: %d", pCurrentEntry->m_nEntryId);

                if (pCurrentEntry->m_pSOEntry->m_eType==E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
                {
                    cmpResult1 = ASMLIB_PL_CmpOffsets(&nEntryStartOffset,&nTrimStartOffset);
                    cmpResult2 = ASMLIB_PL_CmpOffsets(&nEntryStartOffset,&nTrimEndOffset);
                    cmpResult3 = ASMLIB_PL_CmpOffsets(&nEntryEndOffset,&nTrimStartOffset);
                    cmpResult4 = ASMLIB_PL_CmpOffsets(&nEntryEndOffset,&nTrimEndOffset);

                    /* both start and end of the spot must be inside the range, otherwise we get trim inside the spot */
                    ASM_ERR_CHECK_RAISE(( ((cmpResult1 >= 0) &&	(cmpResult2 < 0)) 	&&
                                           ((cmpResult3 > 0) && (cmpResult4 <= 0)) )
                                        ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

                    is_need_remove=true;
                }
                else /* main */
                {
                    cmpResult1 = ASMLIB_PL_CmpOffsets(&nEntryStartOffset,&nTrimStartOffset);
                    cmpResult2 = ASMLIB_PL_CmpOffsets(&nEntryStartOffset,&nTrimEndOffset);
                    cmpResult3 = ASMLIB_PL_CmpOffsets(&nEntryEndOffset,&nTrimStartOffset);
                    cmpResult4 = ASMLIB_PL_CmpOffsets(&nEntryEndOffset,&nTrimEndOffset);

                    /* if whole main entry is inside the range, remove it, 
                    otherwise update main's offsets (or leave if not-updated - decide about the strategy) */
                    if( ((cmpResult1 >= 0) && (cmpResult2 <= 0)) &&
                        ((cmpResult3 >= 0) && (cmpResult4 <= 0)) )
                    {
                        is_need_remove=true;
                    }
                    else
                    {
                        ASM_LOG_WARNING_0("Main entry is trimmed in the middle.Not updating boundaries.");
                    }

                }/* main */
            }/* trim */
        } /*both ends found*/
        /* end offset is set */
        else if (!is_entry_start_offset_found)
        {
            /* end offset defined, start offset not */

            /* if (BOL,endOffset) - compare end offsets to decide */
            if (ASMLIB_PL_CmpOffsets(&BOL_offset, &nTrimStartOffset)==0)
            {
                if (ASMLIB_PL_CmpOffsets(&nEntryEndOffset, &nTrimEndOffset)<=0)
                {
                    is_need_remove=true;
                }
                else
                {
                    break;
                }
            }
            else if (ASMLIB_PL_CmpOffsets(&EOL_offset, &nTrimEndOffset)==0)
            {
                /* if (startOffset,EOL) - if not first entry, remove */
                if (pCurrentEntry->m_pPrevEntry!=NULL)
                {
                    is_need_remove=true;
                }
            }
            else
            {
                /* if valid range, compare end offsets (probably this entry is after TrimStartOffset, VRM could't ask for trim_offset that still didn't happened)*/
                if (ASMLIB_PL_CmpOffsets(&nEntryEndOffset, &nTrimEndOffset)<=0)
                {
                    is_need_remove=true;
                }
                else
                {
                    break;
                }

            }
        }
        else
        {
            /* start offset defined, end offset not */

            /* if (BOL,endOffset) - stop (if end offset still didn't arrive, we leave it - (both for main and S?)) */
            if (ASMLIB_PL_CmpOffsets(&BOL_offset, &nTrimStartOffset)==0)
            {
                /* print error for subst. if it is not start offset exactly */
                if(pCurrentEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
                {
                    ASM_ERR_CHECK_RAISE((ASMLIB_PL_CmpOffsets(&nEntryStartOffset, &nTrimEndOffset)==0)
                        ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
                }
                break;
            }
            else if (ASMLIB_PL_CmpOffsets(&EOL_offset, &nTrimEndOffset)==0)
            {
                /* if (startOffset,EOL) - compare start offsets */
                if (ASMLIB_PL_CmpOffsets(&nEntryStartOffset, &nTrimStartOffset)>=0)
                {
                   is_need_remove=true;
                }

            }
            else
            {
                /* if valid range, stop */
                break;

            }
        }

        if (is_need_remove)
        {
            ASM_LOG_LOW_REPORT_1("Removes entry id=%d",pCurrentEntry->m_nEntryId);

            status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
            ASM_ERR_OK_GO(status);
            pNextEntry=pCurrentEntry->m_pNextEntry; /* save the pointer to the next entry */
            status=ASMLIB_PLAYLIST_INTERNAL_RemoveEntry(hSharedSession,
                pPlaylist,
                pCurrentEntry);
            ASM_ERR_OK_GO(status);
            pCurrentEntry=pNextEntry;
        }
        else
        {
            pCurrentEntry  = pCurrentEntry->m_pNextEntry;
        }

    }  /*while*/

    status = ASM_COMMON_PLAYLIST_STATUS_OK;

    ASM_EXIT_POINT
    ASM_LOG_LOW_REPORT_1("status = 0x%x", status);
    (void)ASMLIB_Playlist_Unlock(&bLocked, &status);
    ASM_LOG_FN_EXIT(status);
    return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SynchronizeLivePosition(ASM_COMMON_SESSION_HANDLE		hSession,
															   ASM_COMMON_PLAYLIST_ENTRY_ID		nEntryID,
															   xint64_t							nPosition) {

	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pLivePlaylist = NULL;
	ASMLIB_PL_ENTRY *pEntry = NULL;
	ASM_COMMON_SESSION_HANDLE hRecSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION_TYPE	eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	xint64_t recPosition = i64zero;
	xint64_t offset = i64zero;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_SynchronizeLivePosition");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_4("hSession=%d, nEntryID=%d, nPosition: [high:%u low:%u]",
						  hSession,nEntryID,xint64_t_high(&nPosition),xint64_t_low(&nPosition));

	ASM_ERR_CHECK_RAISE( hSession != ASM_COMMON_SESSION_HANDLE_INVALID ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE( nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID ,status, ASM_COMMON_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	/* confirm that this is a live session */
	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_CHECK_RAISE( eSessionType == E_ASMLIB_SESSION_TYPE_LIVE ,status, ASM_COMMON_STATUS_INVALID_PARAMS);

	status = ASMLIB_PL_FindPlaylist(hSession, &pLivePlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindEntry(pLivePlaylist, nEntryID, &pEntry);
	ASM_ERR_OK_GO(status);

	/* do not calculate stream point offset if this entry already has offset bigger than 0 set  */	
	if ((pEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U) {
		/* check if index value is negetive (scenario of more than one pasue inside the same substitution */
		if ( xint64_t_cmp(&pEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset, &offset) >= 0)
		{
			ASM_LOG_LOW_REPORT_1("Offset of stream point already set, won't override 0x%x",hSession);
			ASM_GO_NP();
		}
		else
		{
			ASM_LOG_LOW_REPORT_0("Offset of stream point already set but is negative, override ");
		}
	}

	/* do not calculate stream point offset if the entry is marked as skipped (probably offset not set because of a stream exception)  */	
	ASM_ERR_CHECK_RAISE_S(pEntry->m_pSOEntry->m_isSkipped == false, status, ASM_COMMON_PLAYLIST_STATUS_OK);
	
	status = ASMLIB_PL_GetSharedRecordSession(hSession, &hRecSession);
	ASM_ERR_OK_GO(status);
	
	if (hRecSession != ASM_COMMON_SESSION_HANDLE_INVALID) {
								  
		/* get the pause position in the shrec, for RB off it is the same as the last start recording position (we will not reach here for RB ON) */
		status = ASM_MPL_Session_GetLastStartPosition(hRecSession, &recPosition);

		ASM_LOG_LOW_REPORT_2("Recording Position: [high:%u low:%u]",xint64_t_high(&recPosition),xint64_t_low(&recPosition));

		ASM_ERR_OK_GO(status);

		/* calculate stream point offset of SA entry, this might be negative value */
		offset = xint64_t_sub(&recPosition, &nPosition);

		ASM_LOG_LOW_REPORT_2("storing offset: [high:%d low:%d]",xint64_t_high(&offset),xint64_t_low(&offset));

		/* store the point in relevant SO entries */
		status = ASMLIB_SO_StoreCalculatedIndexInExisitngItem(pEntry->m_pSOEntry,offset);
		ASM_ERR_OK_GO(status);

		/* TODO: seems reasonable to call HandleIndexAvailable() here.
		 * Further, consider the case where Resume() For the playback is called previous to SynchronizeLivePosition().
		 * Assume that VRM has yet to call Free() on the main entry (in live session) that precedes the substitution.
		 * In this the inheritance only took the first main entry and the substitution is lacking from the playback playlist.
		 * The call to HandleIndexAvailable() will results the substitution to be attached to the playback playlist as desired.
		 *
		 *  One more point, since both HandleIndexAvailable() and SynchronizeLivePosition() lock on the non recursive semaphore calling HandleIndexAvailable()
		 *  will result in a deadlock. To avoid the deadlock add to HandleIndexAvailable a boolean parameter, block.
		status = ASMLIB_PLAYLIST_INTERNAL_HandleIndexAvailable(hSharedSession,
															   pEntry->m_pSOEntry->m_pPrevEntry,
															   pEntry->m_pSOEntry);

		ASM_ERR_OK_GO(status);
		*/

	}
	else {
		ASM_LOG_ERROR_1("Could not locate record session that is shared with given live session = 0x%x", hSession);
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT

	(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_SetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   	   	   	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   	   	   	   xint64_t nOffset)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY *pEntry = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_SetLastViewedOffset");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_4("hSession=%d, nEntryID=%d, nOffset: [high:%d low:%d]",
						 hSession,nEntryID,xint64_t_high(&nOffset),xint64_t_low(&nOffset));

	ASM_ERR_CHECK_RAISE( hSession != ASM_COMMON_SESSION_HANDLE_INVALID ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE( nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID ,status, ASM_COMMON_STATUS_INVALID_PARAMS);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_FindEntry(pPlaylist, nEntryID, &pEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_SetLastViewedOffset(hSharedSession,pEntry->m_pSOEntry, nOffset);
	ASM_ERR_OK_GO(status);
		
ASM_EXIT_POINT

	(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_GetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   	   	   	   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   	   	   	   xint64_t *nOffset,
								 	 	 	   	   	   	   bool *bOffsetSet)
{
	    SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
		bool bLocked = false;
		ASMLIB_PLAYLIST* pPlaylist = NULL;
		ASMLIB_PL_ENTRY *pEntry = NULL;
		ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;


		DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_GetLastViewedOffset");
		ASM_LOG_FN_ENTRY();

		ASM_LOG_LOW_REPORT_4("hSession=%d, nEntryID=%d, nOffset=0x%x, bOffsetSet=0x%x",
							 hSession,nEntryID,nOffset,bOffsetSet);

		ASM_ERR_CHECK_RAISE( hSession != ASM_COMMON_SESSION_HANDLE_INVALID ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE( nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID ,status, ASM_COMMON_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE( nOffset != NULL ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE( bOffsetSet != NULL ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_Playlist_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_FindEntry(pPlaylist, nEntryID, &pEntry);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_GetLastViewedOffset(hSharedSession,pEntry->m_pSOEntry,nOffset,bOffsetSet);
		ASM_ERR_OK_GO(status);

		ASM_EXIT_POINT

		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
		ASM_LOG_FN_EXIT(status);
		return status;
}												   
/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_UpdateLatestKnownPosition(const ASMLIB_PL_ENTRY* pEntry,
														 xint64_t		  newLatestKnownPosition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	int32_t		  compareResult = 0;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_UpdateLatestKnownPosition");

	/* we would like to update only if the new value is not zero */
	if(!IS_ZERO((&newLatestKnownPosition)))
	{
		/* we would like to update only main entries where in point is known and out point is not known */
		if((pEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) 
			&& ((pEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
			&& ((pEntry->m_pSOEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U))
		{
			compareResult = xint64_t_cmp(&(pEntry->m_pSOEntry->m_InPointInfo.m_nOffset), &newLatestKnownPosition);
			/* we would like to update the latest known position only to a bigger value */
			if ( (xint64_t_cmp(&(pEntry->m_pSOEntry->m_nLatestKnownStreamPosition), &newLatestKnownPosition) < 0) &&
			 	 ( compareResult < 0))
			{
				ASM_LOG_LOW_REPORT_2("Latest known stream position before update is [high:%u low:%u]", 
															xint64_t_high(&pEntry->m_pSOEntry->m_nLatestKnownStreamPosition), 	
															xint64_t_low(&pEntry->m_pSOEntry->m_nLatestKnownStreamPosition));

				pEntry->m_pSOEntry->m_nLatestKnownStreamPosition = newLatestKnownPosition;
				ASM_LOG_LOW_REPORT_3("Latest known stream position of entry %d now updated to [high:%u low:%u]", 
															pEntry->m_nEntryId,
															xint64_t_high(&newLatestKnownPosition), 	
															xint64_t_low(&newLatestKnownPosition));

				status = ASMLIB_SO_UpdateDuration(pEntry->m_pSOEntry);
				ASM_ERR_OK_GO(status);

			}
		}
	}

	ASM_EXIT_POINT
		ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ConvertTransition(ASM_COMMON_SESSION_HANDLE hSession,
											 bool bBeforeTransitionPoint,
											 ASM_COMMON_PLAYLIST_ENTRY_ID nConvertEntryID,
											 ASM_COMMON_PLAYLIST_ENTRY_TYPE eConvertEntryType,
											 ASM_COMMON_TRANSITION_INFO *pTransition)
{
	SYSTEM_STATUS		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool				bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ConvertTransition");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pTransition != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eConvertEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET, status, ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED);
	
	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if (bBeforeTransitionPoint)
	{
		/* convert entry before transition */
		pTransition->m_BeforeTransitionEntryData.m_eEntryType = eConvertEntryType;	
		pTransition->m_BeforeTransitionEntryData.m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;	

		/* convert entry id can be illegal for <S2, S3> before transition 
		in the following case: 	|--S1--|--S2 (skipped)--|- S3 -| */
		if (nConvertEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
		{
			pTransition->m_BeforeTransitionEntryData.m_nEntryId = nConvertEntryID;	
		}

		status = ASMLIB_PLAYLIST_INTERNAL_ConvertToStreamPoint(&pTransition->m_StreamPoint,
												&pTransition->m_BeforeTransitionEntryOutPoint);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		/* convert entry after transition */
		pTransition->m_AfterTransitionEntryData.m_eEntryType = eConvertEntryType;
		pTransition->m_AfterTransitionEntryData.m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;	

		/* convert entry id can be illegal for after transition between two SAs */
		if (nConvertEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
		{
			pTransition->m_AfterTransitionEntryData.m_nEntryId = nConvertEntryID;	
		}

		status = ASMLIB_PLAYLIST_INTERNAL_ConvertToStreamPoint(&pTransition->m_StreamPoint,
													&pTransition->m_AfterTransitionEntryInPoint);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT

	(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ConvertToStreamPoint(
											const ASM_COMMON_PLAYLIST_POINT_INFO *pStreamPoint,
											ASM_COMMON_PLAYLIST_POINT_INFO *pConvertedPoint)
{
	SYSTEM_STATUS	status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ConvertToStreamPoint");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pStreamPoint != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pConvertedPoint != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	/* override pts and offset with stream point values */
	pConvertedPoint->m_nValidFlags = ASM_COMMON_PLAYLIST_POINT_FLAG_NONE;

	if (pStreamPoint->m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)
	{
		pConvertedPoint->m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		pConvertedPoint->m_nPTS = pStreamPoint->m_nPTS;
	}

	if (pStreamPoint->m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)
	{
		pConvertedPoint->m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		pConvertedPoint->m_nOffset = pStreamPoint->m_nOffset;
	}

	if (pStreamPoint->m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET)
	{
		pConvertedPoint->m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
		pConvertedPoint->m_nPacket = pStreamPoint->m_nPacket;
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_RemoveEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
														  ASMLIB_PLAYLIST* pPlaylist,
														  ASMLIB_PL_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_RemoveEntry");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pPlaylist != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	pSOEntry = pEntry->m_pSOEntry;

	status = ASMLIB_SO_DetachEntry(pEntry->m_pSOEntry, pEntry->m_eUseType);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PL_DestroyEntry(pPlaylist, pEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_DestroyEntry(hSharedSession, pSOEntry);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
		ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_RemoveEntryFromSharedSession(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
																		   const ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i = 0U;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pPLEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_RemoveEntryFromSharedSession");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
	ASM_ERR_OK_GO(status);

	for(i = 0U; i<nSessionsNumber; i++)
	{

		status = ASMLIB_PL_FindPlaylist(phSessions[i], &pPlaylist);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_FindEntryBySOEntry(pPlaylist, pEntry, &pPLEntry);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PLAYLIST_INTERNAL_RemoveEntry(hSharedSession, pPlaylist, pPLEntry);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_PreProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
															ASMLIB_SO_SPOT_ID nSpotID, 
															ASMLIB_METADATA_INDEX hSourceMetadataID,
															bool bStreaming,
															ASMLIB_SO_PLAYLIST_ENTRY** ppPrecedingEntry,
															bool* pbUpdatePreceding)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry = NULL;
	bool bUnkEntryIsRequired = false;
	ASMLIB_SO_SPOT_INFO info;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_PreProcessing");

	ASM_LOG_FN_ENTRY();

	*pbUpdatePreceding = false;

	if((bStreaming == false) && ((*ppPrecedingEntry) != NULL) && 
		((*ppPrecedingEntry)->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) && 
		(((*ppPrecedingEntry)->m_InPointInfo.m_nValidFlags & (uint32_t)ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) == 0U) 
		&& (((*ppPrecedingEntry)->m_OutPointInfo.m_nValidFlags & (uint32_t)ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) == 0U) &&
        (((*ppPrecedingEntry)->m_InPointInfo.m_nValidFlags & (uint32_t)ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U) 
        && (((*ppPrecedingEntry)->m_OutPointInfo.m_nValidFlags & (uint32_t)ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U))
	{
		memset(&info, 0, sizeof(info));

		status = ASMLIB_SO_GetSpotInfo(hSharedSession, nSpotID, &info);
		ASM_ERR_OK_GO(status);

		/* There is a streaming live Main asset without borders. The playback items must be inserted before the item */
		(*ppPrecedingEntry) = NULL;
	}

	if(((*ppPrecedingEntry) != NULL) && ((*ppPrecedingEntry)->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF))
	{
		status = ASMLIB_SO_PrepareProcessing(hSharedSession, (*ppPrecedingEntry), nSpotID, hSourceMetadataID, 
			bStreaming, &bUnkEntryIsRequired, pbUpdatePreceding);
		ASM_ERR_OK_GO(status);

		if(bUnkEntryIsRequired == true)
		{
			if(((*ppPrecedingEntry)->m_pNextEntry != NULL) && ((*ppPrecedingEntry)->m_pNextEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF))
			{

				(*ppPrecedingEntry) = (*ppPrecedingEntry)->m_pNextEntry;
			}
			else
			{
				/* create an unknown entry */
				status = ASMLIB_SO_InsertEntry(hSharedSession, (*ppPrecedingEntry),
					E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF, SYSTEMLOCATOR_NULL_HANDLE, &pNewEntry);
				ASM_ERR_OK_GO(status);

				ASM_LOG_LOW_REPORT_0("PL: created unknown entry ");

				/* connect the unknown entry to the sessions */
				status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewEntry, false);
				ASM_ERR_OK_GO(status);

				(*ppPrecedingEntry) = pNewEntry;
				pNewEntry = NULL;
			}
		}
	}

	ASM_EXIT_POINT
		ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_PostProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bUnkEntryIsRequired = false;
	ASMLIB_SO_PLAYLIST_ENTRY* pRemoveEntry = NULL;
	ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_PostProcessing");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_SO_PostProcessing(hSharedSession,  pPrecedingEntry, &bUnkEntryIsRequired, &pRemoveEntry);
	ASM_ERR_OK_GO(status);

	if(pRemoveEntry != NULL)
	{
		status = ASMLIB_PLAYLIST_INTERNAL_RemoveEntryFromSharedSession(hSharedSession, pRemoveEntry);
		ASM_ERR_OK_GO(status);
	}

	if(bUnkEntryIsRequired == true)
	{
		status = ASMLIB_SO_InsertEntry(hSharedSession, pPrecedingEntry, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF, SYSTEMLOCATOR_NULL_HANDLE, &pNewEntry);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		pNewEntry = pPrecedingEntry->m_pNextEntry;
	}

	/* it can be null if the preceding entry is the last one */ 
	if(pNewEntry != NULL)
	{
		status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewEntry, false);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessSubstitutions(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
																   ASMLIB_SO_SPOT_ID nSpotID, 
																   ASMLIB_METADATA_INDEX hSourceMetadataID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ATM_COMMON_AD_ENTRY_DATA* pAdsArray = NULL;
	uint16_t nAdsArraySize = 0U;
	ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry = NULL;
	uint16_t i = 0U;
	xint64_t nNextStreamPtsPoint = i64zero;
	xint64_t nNextStreamOffsetPoint = i64zero;
	ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry = NULL;
	bool bPrecedingEntryIsLast = false;
	bool bUpdatePreceding= false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ProcessSubstitutions");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_SO_GetAdsList(hSharedSession, nSpotID, &pAdsArray, &nAdsArraySize);
	ASM_ERR_OK_GO(status);

	/* Find an entry after which these ads should be added */
	status = ASMLIB_SO_GetPrecedingEntry(hSharedSession, nSpotID, &pPrecedingEntry,
		&bPrecedingEntryIsLast, &nNextStreamPtsPoint, &nNextStreamOffsetPoint);

	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_READY)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PLAYLIST_INTERNAL_PreProcessing(hSharedSession,nSpotID, hSourceMetadataID,
		false, &pPrecedingEntry, &bUpdatePreceding);
	ASM_ERR_OK_GO(status);

	/* We would like to start processing only if there is at least one Ad expected to be inserted into playlist */
	if(nAdsArraySize > 0U)
	{
		pNewEntry = NULL;
		for(i=0U; i<nAdsArraySize; i++)
		{
			if ( pAdsArray[i].ad_type == (uint32_t)E_ATM_COMMON_AD_TYPE_LIVE)
			{
				/* for live  campaigns create skipped spot */
				status = ASMLIB_SO_CreateRequestedSkippedSpot(hSharedSession, nSpotID, pPrecedingEntry, 
											&nNextStreamPtsPoint, &nNextStreamOffsetPoint, &pNewEntry);
				ASM_ERR_OK_GO(status);

			}
			else
			{
				/* create SO transition for every new ad */
				status = ASMLIB_SO_CreateRequestedAdTransition(hSharedSession, nSpotID, pPrecedingEntry, 
					&(pAdsArray[i]), &nNextStreamPtsPoint, &nNextStreamOffsetPoint, &pNewEntry);
				ASM_ERR_OK_GO(status);
			}

			/* Update every shared session with this new ad (attach it into playlist and notify clients if required) */
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewEntry, false);
			ASM_ERR_OK_GO(status);

			pPrecedingEntry = pNewEntry;
			pNewEntry = NULL;
		}
	}
	else
	{
		/* get duration from splice info since ads array is empty */
		status = ASMLIB_SO_CreateRequestedSkippedSpot(hSharedSession, nSpotID, pPrecedingEntry, 
				&nNextStreamPtsPoint, &nNextStreamOffsetPoint, &pNewEntry);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewEntry, false);
		ASM_ERR_OK_GO(status);

		pPrecedingEntry = pNewEntry;
		pNewEntry = NULL;
	}

	status = ASMLIB_PLAYLIST_INTERNAL_PostProcessing(hSharedSession, pPrecedingEntry);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT

		ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessRegion(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															ASMLIB_SO_SPOT_ID nSpotID,
															ASMLIB_METADATA_INDEX hSourceMetadataID,
															ASMLIB_SD_REGION_TYPE eType)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry = NULL;
	bool bPrecedingEntryIsLast = false;
	ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry = NULL;
	bool bUpdatePreceding = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ProcessRegion");

	ASM_LOG_FN_ENTRY();

	/* find a preceding entry and prepare unknow entry if needed. BOF does not have 
	any preceding entries, so the code should not executed for it */
	if(eType != E_ASMLIB_SD_REGION_TYPE_BOF)
	{
		/* Find an entry after which these ads should be added */
		status = ASMLIB_SO_GetPrecedingEntry(hSharedSession, nSpotID,&pPrecedingEntry,
			&bPrecedingEntryIsLast, NULL, NULL);

		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_READY)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
		}
		ASM_ERR_OK_GO(status);
		status = ASMLIB_PLAYLIST_INTERNAL_PreProcessing(hSharedSession,nSpotID, hSourceMetadataID,
			false, &pPrecedingEntry, &bUpdatePreceding);
		ASM_ERR_OK_GO(status);
	}

	/* create the items */
	switch (eType)
	{
	case E_ASMLIB_SD_REGION_TYPE_MAIN:
		status = ASMLIB_SO_CreateRequestedMainAsset(hSharedSession, nSpotID, pPrecedingEntry, 
			bUpdatePreceding, hSourceMetadataID, &pNewEntry);
		ASM_ERR_OK_GO(status);
		break;
	case E_ASMLIB_SD_REGION_TYPE_BOF:
		status = ASMLIB_SO_CreateRequestedBOF(hSharedSession, nSpotID, &pNewEntry);
		ASM_ERR_OK_GO(status);
		break;
	default:
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
		ASM_ERR_OK_GO(status);
	}

	ASM_ERR_CHECK_RAISE(pNewEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	/* Update every shared session with this new ad (attach it into playlist and notify clients if required) */
	status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewEntry, false);
	ASM_ERR_OK_GO(status);

	pPrecedingEntry = pNewEntry;
	pNewEntry = NULL;

	/* connect the entry to the next one. Create unknown entry if required */
	status = ASMLIB_PLAYLIST_INTERNAL_PostProcessing(hSharedSession, pPrecedingEntry);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
		ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_ProcessAdsList(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
															 ASMLIB_SO_SPOT_ID nSpotID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	bool bIsProcessingAllowed = false;
	ATM_COMMON_AD_ENTRY_DATA* pAdsArray = NULL;
	uint16_t nAdsArraySize = 0U;
	ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry = NULL;
	bool bPrecedingEntryIsLast = false;
	uint16_t i = 0U;
	xint64_t nNextStreamPtsPoint = i64zero;
	ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry = NULL;
	bool bUpdatePreceding = false;
	bool bIsReady = false;
	ASMLIB_SO_SPOT_INFO info;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_ProcessAdsList");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_MIL_2("hSharedSession=%d, nSpotID = %d", hSharedSession, nSpotID);

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_GetSpotInfo(hSharedSession, nSpotID, &info);
	ASM_ERR_OK_GO(status);
	ASM_JMP_GO_S(info.m_bIsRequestDriven == false);
	ASM_JMP_GO_S(info.m_bHasStreamData == true);

	status = ASMLIB_SO_IsReadyToProcess(hSharedSession, nSpotID, &bIsReady);
	if((SYSTEM_STATUS_IS_OK(status)) && (bIsReady == true))
	{
		status = ASMLIB_SO_IsProcessingAllowed(hSharedSession, &bIsProcessingAllowed);
		ASM_ERR_OK_GO(status);

		if(bIsProcessingAllowed == true)
		{
			status = ASMLIB_SO_GetAdsList(hSharedSession, nSpotID, &pAdsArray, &nAdsArraySize);
			ASM_ERR_OK_GO(status);

			/* We would like to start processing only if there is at least one Ad expected to be inserted into playlist */
			if(nAdsArraySize > 0U)
			{
				/* Find an entry after which these ads should be added */
				status = ASMLIB_SO_GetPrecedingEntry(hSharedSession, nSpotID,&pPrecedingEntry,
					&bPrecedingEntryIsLast, &nNextStreamPtsPoint, NULL);
				ASM_ERR_OK_GO(status);
				ASM_ERR_CHECK_RAISE(pPrecedingEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

				ASM_LOG_LOW_REPORT_3("pPrecedingEntry->m_nMatchID=%d, Entry type = %d, bPrecedingEntryIsLast = %d", 
					pPrecedingEntry->m_nMatchID, pPrecedingEntry->m_eType, bPrecedingEntryIsLast);

				if ( IsB2BDisabled )
				{
					ASM_ERR_CHECK_RAISE((pPrecedingEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION),
									status, ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED);
				}

				status = ASMLIB_PLAYLIST_INTERNAL_PreProcessing(hSharedSession, nSpotID, 
					ASMLIB_METADATA_INDEX_INVALID, true, &pPrecedingEntry, &bUpdatePreceding);
				ASM_ERR_OK_GO(status);

				for(i=0U; i<nAdsArraySize; i++)
				{
					/* create SO transition for every new ad */
					status = ASMLIB_SO_CreateTransition(hSharedSession, nSpotID, pPrecedingEntry, 
						bPrecedingEntryIsLast, &(pAdsArray[i]), &nNextStreamPtsPoint, &pNewEntry);
					ASM_ERR_OK_GO(status);

					/* Update every shared session with this new ad (attach it into playlist and notify clients if required) */
					status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewEntry, false);
					ASM_ERR_OK_GO(status);

					pPrecedingEntry = pNewEntry;
					pNewEntry = NULL;
				}

				/* When we exit from the list there is still one last trasition should be updated.
				When we exit there can be two cases:
				1. Preceding entry was last:
				----Main asset---/---Ad1---/---Ad2---...not updated transition
				In this case we need add a new Main asset after last Ad and update its In point only
				2. Preceidng entry was in the middle of list:
				----Main asset---/---Ad1---/---Ad2---...not updated transition...---Main asset---
				In this case we should only update transition between lat add and already existing Main asset entry
				*/
				if(bPrecedingEntryIsLast)
				{
					/* create a new entry if the preceding entry was last */
					status = ASMLIB_SO_CreateEntry(hSharedSession, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET,
						SYSTEMLOCATOR_NULL_HANDLE, &pNewEntry);
					ASM_ERR_OK_GO(status);
				}
				else
				{
					/* choose the next entry otherwise */
					pNewEntry = pPrecedingEntry->m_pNextEntry;
				}

				ASM_ERR_CHECK_RAISE(pNewEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

				/* Update SO transition between those two entries */
				status = ASMLIB_SO_UpdateTransition(hSharedSession, pPrecedingEntry, pNewEntry, &nNextStreamPtsPoint);
				ASM_ERR_OK_GO(status);

				status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewEntry, false);
				ASM_ERR_OK_GO(status);
			}
		}
	}
	ASM_EXIT_POINT

		if(bIsReady == true)
		{
			/*also if processing did not succeed we want to release the spot buffer and 
			its data related to the match id*/
			if((SYSTEM_STATUS_IS_OK(status)) && (bIsProcessingAllowed == true))
			{
				status = ASMLIB_SO_ReleaseSpotData(hSharedSession, nSpotID, false);
			}
			else
			{
				status = ASMLIB_SO_ReleaseSpotData(hSharedSession, nSpotID, true);
			}
		}

		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
		ASM_LOG_MIL_3("hSharedSession=%d, nSpotID = %d, status = 0x%x", hSharedSession, nSpotID, status);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_LOG_FN_EXIT(status);
		return status;
}

	
/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
															 ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry,
															 bool newIsPrev)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE	phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t					nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t					i = 0U;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_UpdateSessions");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
	ASM_ERR_OK_GO(status);

	ASM_LOG_LOW_REPORT_2("hSharedSession=%d nSessionsNumber=%d",hSharedSession,nSessionsNumber);
	
	/* When updating sessions, we must first update record session playlist. 
	Since substitution with no offset will get estimated offset when attached to record session.
	This estimated offset is required for update of RB playback session (if exists). 
	Substituion should be attached to RB playback session although has no real offset, 
	so VRM can give MSM switchdef perior to actual countdown.
	This is for a scenario of RB playback near live or user re-joins live (WP2546) */

	/* TEMP: for now until checking consequences of this change, make sure live session updates first */
	for(i = 0U; i<nSessionsNumber; i++)
	{	
		status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
		ASM_ERR_OK_GO(status);

		if (eSessionType == E_ASMLIB_SESSION_TYPE_LIVE)
		{
			ASM_LOG_LOW_REPORT_1("PL: check session num %d ",phSessions[i]);
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry(phSessions[i], pNewEntry, newIsPrev);
			if(!SYSTEM_STATUS_IS_OK(status))
			{
				/* Need to proceed to add the entry in other sessions even if this one fails */
				ASM_LOG_ERROR_1("ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry return status = 0x%x", status);
			}
			/*ASM_ERR_OK_GO(status); */
		}
	}

	for(i = 0U; i<nSessionsNumber; i++)
	{	
		status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
		ASM_ERR_OK_GO(status);

		if (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD)
		{
			ASM_LOG_LOW_REPORT_1("PL: check session num %d ",phSessions[i]);
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry(phSessions[i], pNewEntry, newIsPrev);
			if(!SYSTEM_STATUS_IS_OK(status))
			{
				/* Need to proceed to add the entry in other sessions even if this one fails */
				ASM_LOG_ERROR_1("ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry return status = 0x%x", status);
			}
			/*ASM_ERR_OK_GO(status);*/
		}
	}

	for(i = 0U; i<nSessionsNumber; i++)
	{		
		status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
		ASM_ERR_OK_GO(status);

		if ((eSessionType != E_ASMLIB_SESSION_TYPE_RECORD) && (eSessionType != E_ASMLIB_SESSION_TYPE_LIVE))
		{
			ASM_LOG_LOW_REPORT_1("PL: check session num %d ",phSessions[i]);
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry(phSessions[i], pNewEntry, newIsPrev);
			if(!SYSTEM_STATUS_IS_OK(status))
			{
				/* Need to proceed to add the entry in other sessions even if this one fails */
				ASM_LOG_ERROR_1("ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry return status = 0x%x", status);
			}
			/*ASM_ERR_OK_GO(status);*/		
		}
	}
	
	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry(ASM_COMMON_SESSION_HANDLE hSession, 
															 ASMLIB_SO_PLAYLIST_ENTRY* pNewEntry,
															 bool newIsPrev)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PL_ENTRY*			pNewPLEntry = NULL;
	ASMLIB_PLAYLIST*			pPlaylist = NULL;
	bool						bAddEntry = true;
	bool						bStop = false;
	bool						isRequested = false;
	bool 						playlistNotFoundIsNoError = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_UpdateSessionNewEntry");

	pNewPLEntry = NULL;

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("ASMLIB_PL_FindPlaylist returned error, status = 0x%x\n", status);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASMLIB_MPL_API_CheckSessionDestroyIsRequested(hSession, &isRequested);
	                if(!SYSTEM_STATUS_IS_OK(status))
	                {
	                	ASM_LOG_ERROR_1("ASMLIB_MPL_API_CheckSessionDestroyIsRequested return status = 0x%x", status);
	                }
	                if (SYSTEM_STATUS_IS_OK(status) && (!isRequested))
	                {
	                	ASM_LOG_ERROR_0("Playlist not found and session Destroy is also not requested");
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	                }
	                if(SYSTEM_STATUS_IS_OK(status) && isRequested)
	                {
	                	ASM_LOG_WARNING_0("Session Destroy is requested and playlist already destroyed and this call is because of race condition, ignore this warning!");
						status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
						/* Hmmm seems we better set some flag so that we do not assert because of this error - which is a warning, that can be ignored! :-) */
						playlistNotFoundIsNoError = true;
	                }
		}
                ASM_ERR_OK_GO(status);
       }

	if((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED) != 0U)
	{
		status = ASMLIB_PL_FindEntryBySOEntry(pPlaylist, pNewEntry, &pNewPLEntry);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			ASM_LOG_LOW_REPORT_1("PL: status not found 0x%x", status);

			status = ASMLIB_PL_AttachIsRequired(hSession, pNewEntry,false/*bNextEntryAdded*/, &bAddEntry, &bStop);
			ASM_ERR_OK_GO(status);

			ASM_LOG_LOW_REPORT_1("PL: bAddEntry 0x%x", bAddEntry);

			if ( bAddEntry == true )
			{
				/* Attach the SO entry to a corresponding playlist entry. If required the new playlist entry will be created */
				status = ASMLIB_PL_AttachEntry(hSession, pNewEntry, &pNewPLEntry);
				ASM_ERR_OK_GO(status);
				ASM_ERR_CHECK_RAISE(pNewPLEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

				status = ASMLIB_SO_AttachEntry(pNewEntry, pNewPLEntry->m_eUseType);
				ASM_ERR_OK_GO(status);

				ASM_LOG_LOW_REPORT_3("PL: New entry %d of type %d added to session %d", 
									 pNewPLEntry->m_nEntryId, pNewEntry->m_eType, hSession);
			}
		}
		ASM_ERR_OK_GO(status);

		if ( (pNewPLEntry != NULL) && (pPlaylist->m_pUpdateListener != NULL))
		{
			if(	((pPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED) != 0U) &&
				(pNewEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF) &&
				(pNewEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_EOF))
			{
				if (newIsPrev)
				{
					if ((pNewPLEntry->m_pNextEntry != NULL) && (pNewEntry->m_pNextEntry != NULL) &&
						(pNewEntry->m_pNextEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF))
					{
						/* notify clients about new transition */
						ASM_LOG_LOW_REPORT_2("PL: notifying about transition from %d to %d ", pNewPLEntry->m_nEntryId, pNewPLEntry->m_pNextEntry->m_nEntryId );

						pPlaylist->m_pUpdateListener(hSession, 
													pNewPLEntry->m_nEntryId,
													pNewPLEntry->m_pNextEntry->m_nEntryId,
													pPlaylist->m_pUserData);
					}
				}
				else
				{
					if ((pNewPLEntry->m_pPrevEntry != NULL) && (pNewEntry->m_pPrevEntry != NULL) &&
						(pNewEntry->m_pPrevEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF))
					{
						/* notify clients about new transition */
						ASM_LOG_LOW_REPORT_2("PL: notifying about transition from %d to %d ", pNewPLEntry->m_pPrevEntry->m_nEntryId, pNewPLEntry->m_nEntryId);

						pPlaylist->m_pUpdateListener(hSession, 
													pNewPLEntry->m_pPrevEntry->m_nEntryId,
													pNewPLEntry->m_nEntryId, 
													pPlaylist->m_pUserData);
					}
				}
			}
		}
	}
	
	ASM_EXIT_POINT
	if (((status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND) && (playlistNotFoundIsNoError == true)))
	{
		ASM_LOG_WARNING_0("Playlist not found, this is OK if session is being destroyed but probably indicates an error otherwise");
	}
	else
	{
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Playlist_Lock(bool *pbLocked)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Playlist_Lock");

	*pbLocked = false;

	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMUTIL_THR_MutexLock(&ASMLIB_Playlist_Mutex);
	}

	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = true;
	}

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Playlist_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Playlist_Unlock");

	if((SYSTEM_STATUS_IS_OK(status))&&(true == *pbLocked))
	{
		status = SYSTEMUTIL_THR_MutexUnlock(&ASMLIB_Playlist_Mutex);
	}

	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = false;
	}

	if((!SYSTEM_STATUS_IS_OK(status)) && SYSTEM_STATUS_IS_OK(*pStatus))
	{
		*pStatus = status;
	}
	return status;
}

/*===========================================================================*/
/* private functions */
static SYSTEM_STATUS ASMLIB_PL_Create(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_Create");

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		/* If the PL was not found, then create one */
		status = ASMLIB_PL_CreatePlaylist(hSession, Asmlib_PL_MaxEntriesInPlaylist, &pPlaylist);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;	
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_AttachEntry(ASM_COMMON_SESSION_HANDLE hSession, 
										   ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry,
										   ASMLIB_PL_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pPrevEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_AttachEntry");

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (pSOEntry == NULL) || (ppNewEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	*ppNewEntry = NULL;/*lint !e613 pointer is checked at the beginning of the function */

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	/* should we search first if the entry already exists in the playlist???*/

	if(pSOEntry->m_pPrevEntry != NULL)/*lint !e613 pointer is checked at the beginning of the function */
	{
		status = ASMLIB_PL_FindEntryBySOEntry(pPlaylist, pSOEntry->m_pPrevEntry, &pPrevEntry);/*lint !e613 pointer is checked at the beginning of the function */
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			/* we suppose, that the entry must be added to the start of the playlist. Is it always right??? */
			pPrevEntry = NULL;
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
		}
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_InsertEntry(pPlaylist, pPrevEntry, ppNewEntry);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_PL_InsertEntry(pPlaylist, NULL, ppNewEntry);
		ASM_ERR_OK_GO(status);
	}

	/* Currently for WP409 we just use entries as LOCKED */
	if(*ppNewEntry != NULL)
	{
		(*ppNewEntry)->m_nEntryId = AsmlibNextEntryID;
		AsmlibNextEntryID++;
		/* Todo change use type to InUse for record */
		(*ppNewEntry)->m_eUseType = E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_LOCKED;/* later we wil lneed to decide which type is used based on some information from ASMLIB MPL */
		(*ppNewEntry)->m_pSOEntry = pSOEntry;

		ASM_LOG_MIL_3("hSession=%d, nEntryId = %d, type = %d", hSession, (*ppNewEntry)->m_nEntryId, pSOEntry->m_eType);
		ASM_LOG_MIL_2("Prev entry = %d, Next entry = %d", 
			(((*ppNewEntry)->m_pPrevEntry == NULL) ? (-1) :(int32_t)((*ppNewEntry)->m_pPrevEntry->m_nEntryId)),
			(((*ppNewEntry)->m_pNextEntry == NULL) ? (-1) :(int32_t)((*ppNewEntry)->m_pNextEntry->m_nEntryId)));

		ASMLIB_PL_PrintPlaylistData(pPlaylist);
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;	
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_InitPlaylist(ASMLIB_PLAYLIST* pPlaylist)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	DIAG_DECLARE_FUNCTION("ASMLIB_PL_InitPlaylist");

	if(pPlaylist == NULL) 
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		pPlaylist->m_hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
		pPlaylist->m_pHead = NULL;
		pPlaylist->m_pTail = NULL;
		pPlaylist->m_nListSize = 0U;
		pPlaylist->m_pUpdateListener = NULL;
		pPlaylist->m_pUserData = NULL;
		pPlaylist->m_nManageFlags = ASMLIB_PLAYLIST_MANAGE_FLAGS_NONE;
	}

	ASM_EXIT_POINT
		return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_CreatePlaylist(ASM_COMMON_SESSION_HANDLE hSession,
											  uint32_t nMaxEntries,
											  ASMLIB_PLAYLIST** ppPlaylist)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_CreatePlaylist");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=0x%x, ppPlaylist = %p", hSession, ppPlaylist);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (ppPlaylist == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	/*lint -e613 pointer is checked at the beginning of the function */
	*ppPlaylist = NULL;

	for(i=0U; i<Asmlib_Max_Playlists; i++)
	{
		if(Asmlib_Playlists[i].m_hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			*ppPlaylist = (&(Asmlib_Playlists[i]));
			break;
		}
	}

	if(*ppPlaylist == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_PL_InitPlaylist(*ppPlaylist);
	ASM_ERR_OK_GO(status);

	(*ppPlaylist)->m_hSession = hSession;

	/*lint +e613 */

	ASM_EXIT_POINT

		if(ppPlaylist != NULL)
		{
			ASM_LOG_LOW_REPORT_2("status=0x%x, *ppPlaylist = %p", status, *ppPlaylist);
			if(((*ppPlaylist) != NULL) && (!SYSTEM_STATUS_IS_OK(status)))
			{
				(void)ASMLIB_PL_InitPlaylist(*ppPlaylist);
			}
		}

		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		ASM_LOG_FN_EXIT(status);
		return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_FindPlaylist(ASM_COMMON_SESSION_HANDLE hSession,
											ASMLIB_PLAYLIST** ppPlaylist)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_FindPlaylist");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=0x%x, ppPlaylist = %p", hSession, ppPlaylist);

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppPlaylist != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	/*lint -e613 pointer is checked at the beginning of the function */
	*ppPlaylist = NULL;

	for(i=0U; i<Asmlib_Max_Playlists; i++)
	{
		if(Asmlib_Playlists[i].m_hSession == hSession)
		{
			*ppPlaylist = (&(Asmlib_Playlists[i]));
			break;
		}
	}

	if(*ppPlaylist == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}
	/*lint +e613 */

	ASM_EXIT_POINT
		ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_DestroyPlaylist(ASMLIB_PLAYLIST* pPlaylist)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_DestroyPlaylist");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("pPlaylist = %p", pPlaylist);

	if(pPlaylist == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		if((pPlaylist->m_nListSize > 0U) || (pPlaylist->m_pHead != NULL) || (pPlaylist->m_pTail != NULL))
		{
			ASM_LOG_LOW_REPORT_3("All entries in the playlist should be destroyed before playlist destroy! m_nListSize = %d, m_pHead = %p, m_pTail = %p",
				pPlaylist->m_nListSize, pPlaylist->m_pHead, pPlaylist->m_pTail);
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			ASM_ERR_OK_GO(status);
		}

		status = ASMLIB_PL_InitPlaylist(pPlaylist);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_InsertEntry(ASMLIB_PLAYLIST* pPlaylist,
										   ASMLIB_PL_ENTRY* pPrecedingEntry,
										   ASMLIB_PL_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_InsertEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("pPlaylist =%p, pPrecedingEntry = %p, ppNewEntry= %p", 
		pPlaylist, pPrecedingEntry, ppNewEntry);

	if((ppNewEntry == NULL) || (pPlaylist == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppNewEntry = NULL;

		ASM_ERR_CHECK_RAISE(AsmPLEntriesAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		*ppNewEntry = MEMMAN_API_AllocElementP(AsmMemoryPool, AsmPLEntriesAllocator);

		ASM_ERR_CHECK_RAISE((*ppNewEntry) != NULL, status, ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL);

		status = ASMLIB_PL_InitEntry(*ppNewEntry);
		ASM_ERR_OK_GO(status);

		if(pPrecedingEntry == NULL)
		{
			if(pPlaylist->m_pHead != NULL)
			{
				(*ppNewEntry)->m_pNextEntry = pPlaylist->m_pHead;
				(*ppNewEntry)->m_pNextEntry->m_pPrevEntry = (*ppNewEntry);
				pPlaylist->m_pHead = (*ppNewEntry);
			}
			else
			{
				pPlaylist->m_pHead = (*ppNewEntry);
				pPlaylist->m_pTail = (*ppNewEntry);
				(*ppNewEntry)->m_pNextEntry = NULL;
				(*ppNewEntry)->m_pPrevEntry = NULL;
			}
		}
		else
		{
			if(pPlaylist->m_pTail == pPrecedingEntry)
			{
				pPlaylist->m_pTail->m_pNextEntry = (*ppNewEntry);
				(*ppNewEntry)->m_pPrevEntry = pPlaylist->m_pTail;
				pPlaylist->m_pTail=(*ppNewEntry);
			}
			else
			{
				(*ppNewEntry)->m_pNextEntry = pPrecedingEntry->m_pNextEntry;
				(*ppNewEntry)->m_pPrevEntry = pPrecedingEntry;
				pPrecedingEntry->m_pNextEntry = (*ppNewEntry);
				(*ppNewEntry)->m_pNextEntry->m_pPrevEntry = (*ppNewEntry);
			}
		}
		pPlaylist->m_nListSize++;
	}

	ASM_EXIT_POINT

		if((!SYSTEM_STATUS_IS_OK(status)) && (ppNewEntry != NULL))
		{
			/* if some logic will be added after ASMLIB_PL_InitEntry, which can change status, then should remove from linked list before destruction */
			if((*ppNewEntry != NULL) && (pPlaylist != NULL))
			{
				(void)MEMMAN_API_FreeElementP(AsmMemoryPool, AsmPLEntriesAllocator, (*ppNewEntry));
				*ppNewEntry = NULL;
			}
		}

		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_LOG_FN_EXIT(status);
		return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_InitEntry(ASMLIB_PL_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_InitEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("pEntry= %p", pEntry);

	if(pEntry == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		pEntry->m_pNextEntry = NULL;
		pEntry->m_pPrevEntry = NULL;
		pEntry->m_nEntryId = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
		pEntry->m_eUseType = E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NONE;
		pEntry->m_pSOEntry = NULL;
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_DestroyEntry(ASMLIB_PLAYLIST* pPlaylist,
											ASMLIB_PL_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_DestroyEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_MIL_2("pPlaylist =%p, pEntry= %p", pPlaylist, pEntry);

	if((pEntry == NULL) || (pPlaylist == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		ASM_ERR_CHECK_RAISE(AsmPLEntriesAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		if(pPlaylist->m_pHead == pPlaylist->m_pTail)
		{
			pPlaylist->m_pHead = NULL;
			pPlaylist->m_pTail = NULL;
		}
		else if (pPlaylist->m_pHead == pEntry)
		{
			pPlaylist->m_pHead = pEntry->m_pNextEntry;
			pPlaylist->m_pHead->m_pPrevEntry = NULL;
		}
		else if (pPlaylist->m_pTail == pEntry)
		{
			pPlaylist->m_pTail = pEntry->m_pPrevEntry;
			pPlaylist->m_pTail->m_pNextEntry = NULL;
		}
		else
		{
			pEntry->m_pPrevEntry->m_pNextEntry = pEntry->m_pNextEntry;
			pEntry->m_pNextEntry->m_pPrevEntry = pEntry->m_pPrevEntry;
		}
		pPlaylist->m_nListSize--;

		status = MEMMAN_API_FreeElementP(AsmMemoryPool, AsmPLEntriesAllocator, pEntry);
		ASM_ERR_OK_GO(status);	
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_MIL_2("pPlaylist =%p, status = 0x%x", pPlaylist, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_GetFirstEntry(const ASMLIB_PLAYLIST* pPlaylist, 
											 ASMLIB_PL_ENTRY** ppEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_GetFirstEntry");

	if((ppEntry == NULL) || (pPlaylist == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppEntry = pPlaylist->m_pHead;
	}

	ASM_EXIT_POINT

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_GetNextEntry(const ASMLIB_PL_ENTRY* pEntry,
											ASMLIB_PL_ENTRY** ppNextEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_GetNextEntry");

	if((pEntry == NULL) || (ppNextEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppNextEntry = pEntry->m_pNextEntry;
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_GetLastEntry(const ASMLIB_PLAYLIST* pPlaylist, 
											ASMLIB_PL_ENTRY** ppEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_GetLastEntry");

	if((ppEntry == NULL) || (pPlaylist == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppEntry = pPlaylist->m_pTail;
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_GetPrevEntry(const ASMLIB_PL_ENTRY* pEntry,
											ASMLIB_PL_ENTRY** ppPrevEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_GetPrevEntry");

	if((pEntry == NULL) || (ppPrevEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppPrevEntry = pEntry->m_pPrevEntry;
	}

	ASM_EXIT_POINT
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_FindEntry(const ASMLIB_PLAYLIST* pPlaylist,
										 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId,
										 ASMLIB_PL_ENTRY** ppEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PL_ENTRY* pTempEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_FindEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("pPlaylist =%p, nEntryId = %d, ppEntry= %p", pPlaylist, nEntryId, ppEntry);

	if((ppEntry == NULL) || (pPlaylist == NULL) || (nEntryId == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppEntry = NULL;

		status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pTempEntry);
		ASM_ERR_OK_GO(status);

		if(pTempEntry == NULL) 
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
		ASM_ERR_OK_GO(status);
		ASM_LOG_LOW_REPORT_1("ASMLIB_PL_GetFirstEntry returned %d", pTempEntry->m_nEntryId );
		while ((SYSTEM_STATUS_IS_OK(status)) && (pTempEntry != NULL) && (pTempEntry->m_nEntryId != nEntryId))
		{
			status = ASMLIB_PL_GetNextEntry(pTempEntry, &pTempEntry);
			if (pTempEntry==NULL)
			{
				break;
			}
		}
		ASM_ERR_OK_GO(status);

		if(pTempEntry == NULL) 
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
		else
		{
			*ppEntry = pTempEntry;
		}
	}

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PLAYLIST_FillTransition(const ASMLIB_PLAYLIST* pPlaylist,
													const ASMLIB_PL_ENTRY* pBeforeTransitionEntry,
													const ASMLIB_PL_ENTRY* pAfterTransitionEntry, 
													ASM_COMMON_TRANSITION_INFO *pTransition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_FillTransition");

	if((pPlaylist == NULL) || (pBeforeTransitionEntry == NULL) || (pAfterTransitionEntry == NULL) || (pTransition == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	else
	{
		ASM_ERR_CHECK_RAISE(pBeforeTransitionEntry->m_pSOEntry != NULL,status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		pTransition->m_BeforeTransitionEntryData.m_nEntryId = pBeforeTransitionEntry->m_nEntryId;
		pTransition->m_BeforeTransitionEntryData.m_eEntryType = pBeforeTransitionEntry->m_pSOEntry->m_eType;
		pTransition->m_BeforeTransitionEntryData.m_hLocator = pBeforeTransitionEntry->m_pSOEntry->m_hLocator;
		pTransition->m_BeforeTransitionEntryData.m_nDuration = pBeforeTransitionEntry->m_pSOEntry->m_nDuration;
		pTransition->m_BeforeTransitionEntryData.m_bSkipped = pBeforeTransitionEntry->m_pSOEntry->m_isSkipped;
        ASMLIB_PLAYLIST_INTERNAL_GetEntrySkipReason(pTransition->m_BeforeTransitionEntryData.m_bSkipped, 
            pBeforeTransitionEntry->m_pSOEntry->m_skipReason, 
            &pTransition->m_BeforeTransitionEntryData.m_eSkipReason);
		
		ASM_ERR_CHECK_RAISE(pAfterTransitionEntry->m_pSOEntry != NULL,status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		pTransition->m_AfterTransitionEntryData.m_nEntryId = pAfterTransitionEntry->m_nEntryId;
		pTransition->m_AfterTransitionEntryData.m_eEntryType = pAfterTransitionEntry->m_pSOEntry->m_eType;
		pTransition->m_AfterTransitionEntryData.m_hLocator = pAfterTransitionEntry->m_pSOEntry->m_hLocator;
		pTransition->m_AfterTransitionEntryData.m_nDuration = pAfterTransitionEntry->m_pSOEntry->m_nDuration;
		pTransition->m_AfterTransitionEntryData.m_bSkipped = pAfterTransitionEntry->m_pSOEntry->m_isSkipped;
        ASMLIB_PLAYLIST_INTERNAL_GetEntrySkipReason(pTransition->m_AfterTransitionEntryData.m_bSkipped, 
            pAfterTransitionEntry->m_pSOEntry->m_skipReason, 
            &pTransition->m_AfterTransitionEntryData.m_eSkipReason);

		pTransition->m_BeforeTransitionEntryOutPoint = pBeforeTransitionEntry->m_pSOEntry->m_OutPointInfo;
		pTransition->m_AfterTransitionEntryInPoint = pAfterTransitionEntry->m_pSOEntry->m_InPointInfo;
		pTransition->m_StreamPoint = pAfterTransitionEntry->m_pSOEntry->m_StreamPointInfo;
	}

	ASM_EXIT_POINT

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_FindEntryBySOEntry(const ASMLIB_PLAYLIST* pPlaylist, 
												  const ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry, 
												  ASMLIB_PL_ENTRY** ppEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PL_ENTRY* pTempEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_FindEntryBySOEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("pPlaylist =%p, pSOEntry = %p, ppEntry= %p", pPlaylist, pSOEntry, ppEntry);

	if((ppEntry == NULL) || (pPlaylist == NULL) || (pSOEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppEntry = NULL;

		status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pTempEntry);
		ASM_ERR_OK_GO(status);

		while ((SYSTEM_STATUS_IS_OK(status)) && (pTempEntry != NULL) && (pTempEntry->m_pSOEntry != pSOEntry))
		{
			status = ASMLIB_PL_GetNextEntry(pTempEntry, &pTempEntry);
		}
		ASM_ERR_OK_GO(status);

		if(pTempEntry == NULL) 
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
		else
		{
			*ppEntry = pTempEntry;
		}
	}

	ASM_EXIT_POINT
		ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_ClearPlaylist(ASMLIB_PLAYLIST* pPlaylist,
											 ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PL_ENTRY* pEntry = NULL;
	ASMLIB_PL_ENTRY* pNextEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_ClearPlaylist");

	status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pEntry);
	ASM_ERR_OK_GO(status);

	/* First all the entries of the playlist should be destroyed */
	while (pEntry != NULL)
	{
		status = ASMLIB_PL_GetNextEntry(pEntry, &pNextEntry);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PLAYLIST_INTERNAL_RemoveEntry(hSharedSession, pPlaylist, pEntry);
		ASM_ERR_OK_GO(status);

		pEntry = pNextEntry;
	}

	ASM_EXIT_POINT
		return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_AttachSOEntries(ASM_COMMON_SESSION_HANDLE hSession,
											   ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t nEntries = 0U;
	ASMLIB_SO_PLAYLIST_ENTRY* pNewSOEntry = NULL;
	ASMLIB_PL_ENTRY* pNewPLEntry = NULL;
	bool bSOEntryCreated = false;
	bool bPLEntryCreated = false;
	bool bPLEntryAttached = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_AttachSOEntries");
	ASM_LOG_FN_ENTRY();

	status = ASMLIB_SO_GetEntriesCount(hSharedSession, &nEntries);
	ASM_ERR_OK_GO(status);

	if(nEntries > 0U)
	{
		status = ASMLIB_PL_InheritPlaylist(hSession, hSharedSession);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
		ASM_ERR_OK_GO(status);

		ASM_ERR_CHECK_RAISE(eSessionType!=E_ASMLIB_SESSION_TYPE_RB_PLAYBACK, status, ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED);

		/* Currently we create a main entry only for Live and for Record session 
		(TODO: Creation for Record session should be removed, when a processing for record sessions will not be requiered) */
		if((eSessionType == E_ASMLIB_SESSION_TYPE_LIVE) || (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD))
		{
			/* create a first entry in the substitution object and in the playlist */
			status = ASMLIB_SO_CreateEntry(hSharedSession, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET,
				SYSTEMLOCATOR_NULL_HANDLE, &pNewSOEntry);
			ASM_ERR_OK_GO(status);
			bSOEntryCreated = true;

			status = ASMLIB_PL_AttachEntry(hSession, pNewSOEntry, &pNewPLEntry);
			ASM_ERR_OK_GO(status);

			if(pNewPLEntry == NULL)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
				ASM_ERR_OK_GO(status);
			}
			else
			{
				ASM_ERR_OK_GO(status);
				bPLEntryCreated = true;

				status = ASMLIB_SO_AttachEntry(pNewSOEntry, pNewPLEntry->m_eUseType);
				ASM_ERR_OK_GO(status);
				bPLEntryAttached = true;
			}
		}
	}

	ASM_EXIT_POINT
		if(!SYSTEM_STATUS_IS_OK(status))
		{
			/* destroy everything that was created if status is not OK */
			if((bPLEntryAttached == true) && (pNewPLEntry != NULL))
			{
				(void)ASMLIB_SO_DetachEntry(pNewSOEntry, pNewPLEntry->m_eUseType);
			}
			if((bPLEntryCreated == true) && (pNewPLEntry != NULL))
			{
				temp_status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
				if(SYSTEM_STATUS_IS_OK(temp_status))
				{
					(void)ASMLIB_PL_DestroyEntry(pPlaylist,pNewPLEntry);
				}
			}
			if((bSOEntryCreated == true) && (pNewSOEntry != NULL))
			{
				(void)ASMLIB_SO_DestroyEntry(hSharedSession, pNewSOEntry);
			}
		}
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		return status;
}


/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_MainPadding(ASM_COMMON_SESSION_HANDLE hSession, 
										   ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS				status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SESSION_TYPE		    eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SO_PLAYLIST_ENTRY	*pNewSOEntry = NULL;
	ASMLIB_PL_ENTRY				*pNewPLEntry = NULL;
	ASMLIB_PL_ENTRY				*pFirstEntry = NULL;
	ASMLIB_PLAYLIST*			pPlaylist = NULL;
	xint64_t					bofOffset = i64zero;  /* shrec offset of the vfile start */
	xint64_t					eofOffset = i64zero;  /* shrec offset of the vfile end */
	xint64_t					offsetGap = i64zero; /* the gap between first entry offset and the shrec offset */
	xint64_t					zero = i64zero;
	int32_t						compareResult = 0;
	bool						bPLEntryAttached = false;
	bool						createMainPadding = false;
	bool						updateMainPadding = false;
	bool						updateLatestKnownPos = false;
	xint64_t					*pStartOffset = NULL;
	xint64_t					*pDuration = NULL;
	xint64_t					*pNextStreamPointPts = NULL;
	xint64_t					*pNextStreamPointOffset = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_MainPadding");

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_MFS_GetFileBoundariesData(hSession, &bofOffset, &eofOffset);
	ASM_ERR_OK_GO(status);	

	pStartOffset = &bofOffset;

	ASM_LOG_LOW_REPORT_4("vfile start [high:%u low:%u],  end [high:%u low:%u]",
		xint64_t_high(&bofOffset), xint64_t_low(&bofOffset), 
		xint64_t_high(&eofOffset), xint64_t_low(&eofOffset));

	status = ASMLIB_PL_GetFirstEntry(pPlaylist, &pFirstEntry);
	ASM_ERR_OK_GO(status);

	if (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
	{
		ASM_ERR_CHECK_RAISE( pFirstEntry != NULL ,status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);
		ASM_LOG_LOW_REPORT_1("first entry id is %d", pFirstEntry->m_nEntryId);
	}
	else
	{
		if (pFirstEntry == NULL)
		{
			ASM_LOG_LOW_REPORT_0("Playlist is empty! Creating main entry.");
			createMainPadding = true;
			updateLatestKnownPos = true;
		}
	}

	if (pFirstEntry != NULL)
	{
		if ((pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
		{
			ASM_LOG_LOW_REPORT_2("stream point offset [high:%d low:%d]",
				xint64_t_high(&pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset),
				xint64_t_low(&pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset));

			compareResult = xint64_t_cmp(&(pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset), &bofOffset);
			if (compareResult > 0)
			{
				if (pFirstEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
				{
					/* add main entry in the beginning of the list */
					createMainPadding = true;

					ASM_LOG_LOW_REPORT_0("create new main entry before starting subsitution entry, starting at bof");

					/* calc the gap between the offsets */
					offsetGap = xint64_t_sub(&(pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset), &bofOffset);

					pDuration = &offsetGap;
					pNextStreamPointOffset = &(pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset);
					pNextStreamPointPts = &(pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nPTS);
				}
				else
				{
					/* types other than SA and main are not expected (BOF not added in live/record playlist) */
					ASM_ERR_CHECK_RAISE(pFirstEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

					/* starting main entry already exists, need to update its stream offset to bof offset */
					ASM_LOG_LOW_REPORT_0("update main start offset to BOF offset");
					updateMainPadding = true;
				
					if ((pFirstEntry->m_pSOEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U)
					{
						updateLatestKnownPos = true;
					}
				}
			}
			else
			{
				if (compareResult < 0)
				{
					ASM_LOG_LOW_REPORT_0("start of first inherited entry is smaller than shrec start offset");
				}
				if (pFirstEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
				{
					/* for pause inside substitution add main with duration 0 */
					ASM_LOG_LOW_REPORT_0("probably pause inside substitution (unless mode is RB off)");
					createMainPadding = true; 
					pStartOffset = &(pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nOffset);
					pNextStreamPointPts = &(pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nPTS);	
				}		
			}
		}
		else
		{		
			/* must be SO starting entry, need to update its offset */
			ASM_ERR_CHECK_RAISE(pFirstEntry->m_pPrevEntry == NULL, status, ASM_COMMON_SESSION_STATUS_FAILURE);
			ASM_LOG_LOW_REPORT_0("starting entry without start offset");
		
			if (pFirstEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
			{
				ASM_LOG_LOW_REPORT_0("create main entry before starting subsitution and set its stream point offset");
				createMainPadding = true; 
				pNextStreamPointPts = &(pFirstEntry->m_pSOEntry->m_StreamPointInfo.m_nPTS);	
				/* do not update main entry start offset, otherwise GetEntryByPosition API request will fail since we will get list with decreasing offset */
				pStartOffset = NULL;				
			}
			else
			{
				ASM_ERR_CHECK_RAISE(pFirstEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

				ASM_LOG_LOW_REPORT_0("update main entry with no offset to bof offset ");

				/* The following code takes care of the following race condition:
				 * Consider Live pause in Substitution that follows a Main entry, where VRM has yet to free the main entry.
				 * In this case the offset for stream point of the main entry is not set but the out is (due to SynchronizeLivePosition())
				 * The offsets sets in the entries should increase monotonically (*) and so by setting the offset to the beginning of the vfile will violate (*).
				 * Also note that The importance of assuming (*) is apparent in the implementation of GetEntryByPosition()
				 */
				if ((pFirstEntry->m_pSOEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U) 
				{
					compareResult = xint64_t_cmp(&(pFirstEntry->m_pSOEntry->m_OutPointInfo.m_nOffset), &zero);

					if (compareResult >= 0) 
					{
						updateMainPadding = true;
					}
				}			
				else 
				{
					/* TODO: we should consider to set the start offset to -inf (minus infinity) because in live pause on substitution
					 * Resume() is called before SyncLivePos() and so only the main entry will be added (assuming VRM has yet to free it!).
					 * If we set here the offset to beginning of vfile, and later in SynchronizeLivePosition() we update the stream point offset
					 * of the substitution to negative value and call ASMLIB_PLAYLIST_INTERNAL_HandleIndexAvailable(), this call will take the subst. to the playback
					 * playlist and we end up with a list that has decreasing values of offsets. GetEntryByPosition() will therefore fail.
					 *
					 * exmaple:
					 * bofOffset = i32_to_xint64_t(0, 100000000);
					 * bofOffset = xint64_t_sub(&zero,&bofOffset);
					 *
					 */
					updateMainPadding = true;
					updateLatestKnownPos = true;
				}
			}
		}
	}
										
	if (createMainPadding == true)
	{
		/* add main entry in the beginning of the list */
		status = ASMLIB_SO_InsertEntry(hSharedSession, NULL, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET,
									SYSTEMLOCATOR_NULL_HANDLE, &pNewSOEntry);
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE( pNewSOEntry != NULL ,status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

		status = ASMLIB_PL_AttachEntry(hSession, pNewSOEntry, &pNewPLEntry);
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE( pNewPLEntry != NULL ,status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

		status = ASMLIB_SO_AttachEntry(pNewSOEntry, pNewPLEntry->m_eUseType);
		ASM_ERR_OK_GO(status);
		bPLEntryAttached = true;

		pFirstEntry = pNewPLEntry;

		if (eSessionType == E_ASMLIB_SESSION_TYPE_PLAYBACK)
		{
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pNewSOEntry, true);
			ASM_ERR_OK_GO(status);
		}
		updateMainPadding = true;
	}

	if (updateMainPadding == true)
	{
		status = ASMLIB_SO_SetEntryPoints(pFirstEntry->m_pSOEntry,
											pStartOffset, 
											pDuration, 
											pNextStreamPointPts, NULL,
											pNextStreamPointOffset);
		ASM_ERR_OK_GO(status);
	}

	if (updateLatestKnownPos == true)
	{
		status = ASMLIB_PL_UpdateLatestKnownPosition(pFirstEntry, eofOffset);
		ASM_ERR_OK_GO(status);
	}


	ASM_EXIT_POINT

		if (!SYSTEM_STATUS_IS_OK(status) )
		{
			if( pNewSOEntry != NULL)
			{
				if (pNewPLEntry != NULL)
				{
					if (bPLEntryAttached == true) 
					{
						(void)ASMLIB_SO_DetachEntry(pNewSOEntry, pNewPLEntry->m_eUseType);
					}
					(void)ASMLIB_PL_DestroyEntry(pPlaylist,pNewPLEntry);
				}
				(void)ASMLIB_SO_DestroyEntry(hSharedSession, pNewSOEntry);
			}
		}
		return status;
}


/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_ClearPointlessSO(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	bool bSoClean = false;
	uint32_t i = 0U;
	ASMLIB_PLAYLIST* pTempPlaylist = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_ClearPointlessSO");

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
	ASM_ERR_OK_GO(status);

	bSoClean = true;
	for(i=0U; i<nSessionsNumber; i++)
	{
		status = ASMLIB_PL_FindPlaylist(phSessions[i], &pTempPlaylist);
		if ((SYSTEM_STATUS_IS_OK(status)) && (pTempPlaylist!=NULL))
		{
			if((pTempPlaylist->m_nManageFlags & ASMLIB_PLAYLIST_MANAGE_FLAGS_PLAYLIST_EMPTY) == 0U)
			{
				ASM_LOG_LOW_REPORT_1("playlist still exists for session =%d", phSessions[i]);
				bSoClean = false;
				break;
			}
		}
		else
		{
			ASM_LOG_LOW_REPORT_1("playlist already deleted for session =%d", phSessions[i]);
		}
	}

	if(bSoClean == true)
	{
		status = ASMLIB_SO_Clear(hSharedSession);
		ASM_ERR_OK_GO(status);
	}

	status = ASM_COMMON_PLAYLIST_STATUS_OK;

	ASM_EXIT_POINT
		return status;
}

static SYSTEM_STATUS ASMLIB_PL_InheritPlaylist(ASM_COMMON_SESSION_HANDLE hSession, 
											   ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SO_PLAYLIST_ENTRY* pCurrentEntry = NULL;
	ASMLIB_SO_PLAYLIST_ENTRY* pOldEntry = NULL;
	bool bStop = false;
	bool bAddEntry = false;
	bool bNextEntryAdded = false;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pNewEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_InheritPlaylist");

	ASM_LOG_MIL_2("Inherit playlist from Shared session %d, to session %d", hSharedSession, hSession);

	/*	Inheritance rules:
	1. Live session must inherit only last entries until entry with existing stream index offset
	   Why? because index offset presence indicates that the stream point reflects past time and thereof irrelevant for live.
	2. Record session inherits all entries
	3. RB Playback session inherits all the entries besides the last ones without Start point index offset
	4. Playback session is not valid here 
	*/

	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	ASM_ERR_CHECK_RAISE(eSessionType != E_ASMLIB_SESSION_TYPE_PLAYBACK, status, ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED);

	status = ASMLIB_PL_FindPlaylist(hSession, &pPlaylist);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_GetLastEntry(hSharedSession, &pCurrentEntry);
	ASM_ERR_OK_GO(status);

	while ((pCurrentEntry != NULL) && (bStop == false))
	{
		status = ASMLIB_PL_AttachIsRequired(hSession, pCurrentEntry,bNextEntryAdded, &bAddEntry, &bStop);
		ASM_ERR_OK_GO(status);

		if(bAddEntry == true)
		{
			status = ASMLIB_PL_AttachEntry(hSession, pCurrentEntry, &pNewEntry);
			ASM_ERR_OK_GO(status);

			if(pNewEntry == NULL)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
				ASM_ERR_OK_GO(status);
			}
			else
			{
				ASM_LOG_LOW_REPORT_1("PL: entry id %d attached", pNewEntry->m_nEntryId);
				status = ASMLIB_SO_AttachEntry(pCurrentEntry, pNewEntry->m_eUseType);
				ASM_ERR_OK_GO(status);
			}
		}
		pOldEntry = pCurrentEntry;

		status = ASMLIB_SO_GetPrevEntry(pOldEntry, &pCurrentEntry);
		ASM_ERR_OK_GO(status);

		bNextEntryAdded = bAddEntry;
	}

	if (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
	{
		/* check if need to pad beginning of playlist with main entry */
		status = ASMLIB_PL_MainPadding(hSession, hSharedSession);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		ASM_LOG_MIL_1("Playlist inherited with status = 0x%x", status);
	return status;
}


static SYSTEM_STATUS ASMLIB_PL_AttachIsRequired(ASM_COMMON_SESSION_HANDLE hSession,
												ASMLIB_SO_PLAYLIST_ENTRY* pCurrentEntry, 
												bool bNextEntryAdded,
												bool* pbAddEntry, 
												bool* pbStop)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_AttachIsRequired");

	*pbAddEntry = false;
	*pbStop = false;

	ASM_ERR_CHECK_RAISE(pCurrentEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);
	
	switch(eSessionType)
	{
	case E_ASMLIB_SESSION_TYPE_LIVE:

		/* For live session, take all items without index offset set.
		   Also take exactly one item with index offset set if such exists.
		   Despite the above, take at least two items (if at least two items exist) */
		*pbAddEntry = true;

		if ((pCurrentEntry->m_pNextEntry != NULL) &&
		    ((pCurrentEntry->m_pNextEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)) {
			*pbStop = true;
		}
		break;
	case E_ASMLIB_SESSION_TYPE_RECORD:
		/* 2. Record session inherits all entries */
		*pbAddEntry = true;
		*pbStop = false;
		
		/* for substitution calculate estimated offset, except if it is the first entry which 
   		   means it's stream point offset is already in the past */
		if ( (pCurrentEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) &&
			(pCurrentEntry->m_isSkipped == false))
		{			
			/* offset or estimated offset may already exist, for example: scenario of second pause
			inside same entry with RB off */
			if ( ((pCurrentEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U) &&
				 ((pCurrentEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0U))
			{
				/* calculate estimated offset */
				status = CalcEntryEstimatedOffset(hSession, pCurrentEntry);
				ASM_ERR_OK_GO(status);			
			}
		}		
		break;
	case E_ASMLIB_SESSION_TYPE_RB_PLAYBACK:

		/* 3. RB Playback session inheritance explained:
		 * 	  Mark S the most right entry with valid offset in its stream point.
		  	  If S exists inherit S and all the entries to the left of S, otherwise solely inherit the left most entry */
		if (bNextEntryAdded || (pCurrentEntry->m_pPrevEntry == NULL)) 
		{
			*pbAddEntry = true;
		}
		else if( ((pCurrentEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U) ||
				((pCurrentEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0U))
		{ 
			*pbAddEntry = true;
		}
		else
		{
			/* entry with no offset which is not the first entry and is not after skipped entry, in not inherited */
			if (pCurrentEntry->m_pPrevEntry != NULL)
			{
				/* if previous is skipped substitution, add anyway */
				if ((pCurrentEntry->m_pPrevEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) &&
					(pCurrentEntry->m_pPrevEntry->m_isSkipped == true))
				{
					*pbAddEntry = true;
				}
			}
		}
		
		*pbStop = false;
		break;
	case E_ASMLIB_SESSION_TYPE_PLAYBACK:
		*pbAddEntry = true;
		break;
	default:
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
		break;
	}

	ASM_EXIT_POINT

	return status;
}



static SYSTEM_STATUS ASMLIB_PLAYLIST_INTERNAL_HandleIndexAvailable(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
																	ASMLIB_SO_PLAYLIST_ENTRY* pEntryBeforeTransition,
																	ASMLIB_SO_PLAYLIST_ENTRY* pEntryAfterTransition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i = 0U;
	ASMLIB_PLAYLIST* pPlaylist = NULL;
	ASMLIB_PL_ENTRY* pEntryBefore = NULL;
	ASMLIB_PL_ENTRY* pEntryAfter = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	bool 				refreshIndex = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_PLAYLIST_INTERNAL_HandleIndexAvailable");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_Playlist_Lock(&bLocked);
	ASM_ERR_OK_GO(status);	

	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE((pEntryBeforeTransition != NULL) || (pEntryAfterTransition != NULL) , status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
	ASM_ERR_OK_GO(status);

	for(i = 0U; i<nSessionsNumber; i++)
	{
		pEntryBefore = NULL;
		pEntryAfter = NULL;

		status = ASMLIB_PL_FindPlaylist(phSessions[i], &pPlaylist);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
		ASM_ERR_OK_GO(status);

		/* for RB playback session send update notification, since estimated offset was now replaces with RASP index */
		if (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
		{
			refreshIndex = true;
		}
		
		if(pEntryBeforeTransition != NULL)
		{
			status = ASMLIB_PL_FindEntryBySOEntry(pPlaylist, pEntryBeforeTransition, &pEntryBefore);		

			if ((status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND) && (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK) )
			{
				ASM_LOG_WARNING_0("entry should have been attached already");

				status = ASMLIB_PL_AttachEntry(phSessions[i], pEntryBeforeTransition, &pEntryBefore);
				ASM_ERR_OK_GO(status);
				ASM_ERR_CHECK_RAISE( pEntryBefore != NULL ,status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

				ASM_LOG_LOW_REPORT_1("attached entry before transition, id %d ", pEntryBefore->m_nEntryId); 

				/* increase counter of SO entry use type */
				status = ASMLIB_SO_AttachEntry(pEntryBeforeTransition, pEntryBefore->m_eUseType);
			}
			ASM_ERR_OK_GO(status);
		}

		if(pEntryAfterTransition != NULL)
		{
			status = ASMLIB_PL_FindEntryBySOEntry(pPlaylist, pEntryAfterTransition, &pEntryAfter);		

			/* for RB playback session attach now the entry */
			if ((status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND) && (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK) )
			{
				status = ASMLIB_PL_AttachEntry(phSessions[i], pEntryAfterTransition, &pEntryAfter);
				ASM_ERR_OK_GO(status);
				ASM_ERR_CHECK_RAISE( pEntryAfter != NULL ,status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

				ASM_LOG_LOW_REPORT_1("attached entry after transition, id %d ", pEntryAfter->m_nEntryId); 			

				/* increase counter of SO entry use type */
				status = ASMLIB_SO_AttachEntry(pEntryAfterTransition, pEntryAfter->m_eUseType);
			}
			ASM_ERR_OK_GO(status);
		}

        ASMLIB_PL_PrintPlaylistData(pPlaylist);

		/* We should send notifiaction about playlist update only if there is 
		an updated transition (not for the last or first entry) */
		if((pEntryBefore != NULL) && (pEntryAfter != NULL) && (refreshIndex == true) && (pPlaylist->m_pUpdateListener != NULL))
		{
			ASM_ERR_CHECK_RAISE(pEntryBefore->m_pNextEntry == pEntryAfter, status, ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);

			pPlaylist->m_pUpdateListener(phSessions[i], pEntryBefore->m_nEntryId, pEntryAfter->m_nEntryId, pPlaylist->m_pUserData);
		}
	}

	ASM_EXIT_POINT
		(void)ASMLIB_Playlist_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*===========================================================================*/
static void ASMLIB_PL_PrintPlaylistData(const ASMLIB_PLAYLIST* pPlaylist)
{
	ASMLIB_PL_ENTRY* pCurrentEntry = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	char *type;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_PrintPlaylistData");
	
	if (pPlaylist != NULL)
	{	
		ASMLIB_MPL_API_GetSessionType(pPlaylist->m_hSession, &eSessionType);

		type = AsmLibSessionType2Str(eSessionType);
		ASM_LOG_LOW_REPORT_0("--------------------------------------------------------------------------------------------");
		ASM_LOG_LOW_REPORT_5("General Playlist Data: m_hSession =%u, m_nListSize =%u, m_nManageFlags =0x%x, session type =%d (%s)", pPlaylist->m_hSession, pPlaylist->m_nListSize, pPlaylist->m_nManageFlags, eSessionType, type);
		ASM_LOG_LOW_REPORT_0("--------------------------------------------------------------------------------------------");
		pCurrentEntry = pPlaylist->m_pHead;
		while(pCurrentEntry != NULL)
		{
			ASM_LOG_LOW_REPORT_2("PL Entry Info: m_nEntryId =%u, m_eUseType =%d", pCurrentEntry->m_nEntryId, pCurrentEntry->m_eUseType);
			if (pCurrentEntry->m_pSOEntry != NULL)
			{
				ASM_LOG_LOW_REPORT_5("SO Entry Info1: m_nSOEntryID=%d m_nMatchID =%u, m_eType =%d, m_nAdInstanceID =%u, m_nDuration =%u, ",
				pCurrentEntry->m_pSOEntry->m_nSOEntryID, 
                pCurrentEntry->m_pSOEntry->m_nMatchID,
                pCurrentEntry->m_pSOEntry->m_eType, 
                pCurrentEntry->m_pSOEntry->m_nAdInstanceID,
                pCurrentEntry->m_pSOEntry->m_nDuration);
			
				ASM_LOG_LOW_REPORT_5("\t\t\t\t m_isViewed =%d, m_isSkipped =%d (%d), m_nLatestKnownStreamPosition(%d,%u)",
				pCurrentEntry->m_pSOEntry->m_isViewed, 
                pCurrentEntry->m_pSOEntry->m_isSkipped, 
                pCurrentEntry->m_pSOEntry->m_skipReason,
				xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_nLatestKnownStreamPosition)), 
                xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_nLatestKnownStreamPosition)));\
				
				
				ASM_LOG_LOW_REPORT_7("m_InPointInfo Info: m_nValidFlags =%u, m_nPTS =(%d,%u), m_nOffset =(%d,%u), m_nPacket =(%d,%u)", 
				pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags,
				(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nPTS)):-1,
				(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nPTS)):0U,
				(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nOffset)):-1, 
				(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nOffset)):0U,
				(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nPacket)):-1,
				(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_InPointInfo.m_nPacket)):0U);	
				
				ASM_LOG_LOW_REPORT_7("m_OutPointInfo  Info: m_nValidFlags =%u, m_nPTS =(%d,%u), m_nOffset =(%d,%u), m_nPacket =(%d,%u)", 
				pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nValidFlags,
				(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nPTS)):-1,
				(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nPTS)):0U,
				(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nOffset)):-1, 
				(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nOffset)):0U,
				(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nPacket)):-1,
				(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_OutPointInfo .m_nPacket)):0U);					
				
				ASM_LOG_LOW_REPORT_9("m_StreamPointInfo  Info: m_nValidFlags =%u, m_nPTS =(%d,%u), m_nOffset =(%d,%u), m_nPacket =(%d,%u), estimated m_nOffset =(%d,%u)", 
				pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags,
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nPTS)):-1,
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nPTS)):0U,
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nOffset)):-1, 
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nOffset)):0U,
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nPacket)):-1,
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nPacket)):0U,
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET)?xint64_t_high(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nOffset)):-1, 
				(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET)?xint64_t_low(&(pCurrentEntry->m_pSOEntry->m_StreamPointInfo .m_nOffset)):0U);
				ASM_LOG_LOW_REPORT_0("-----------------");
				
			}
			pCurrentEntry = pCurrentEntry->m_pNextEntry;
		}
	}
	
	return;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_PL_MergeEntries(ASM_COMMON_SESSION_HANDLE hSession, 
											ASMLIB_PLAYLIST* pPlaylist,
											ASM_COMMON_PLAYLIST_ENTRY_ID nFirstEntryID,
											ASM_COMMON_PLAYLIST_ENTRY_ID nSecondEntryID,
											bool bForwardDirection)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PL_ENTRY* pFirstEntry = NULL;
	ASMLIB_PL_ENTRY* pSecondEntry = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i = 0U;
	ASMLIB_SO_PLAYLIST_ENTRY* pSOEnrty = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_MergeEntries");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_PL_FindEntry(pPlaylist, nFirstEntryID, &pFirstEntry);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	if(pFirstEntry->m_pSOEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
		ASM_ERR_OK_GO(status);
	}

	/* remove in the middle unknown entries */
	if(bForwardDirection == true)
	{
		pSecondEntry = pFirstEntry->m_pNextEntry;
	}
	else
	{
		pSecondEntry = pFirstEntry->m_pPrevEntry;
	}

	if(pSecondEntry != NULL) 
	{
		/* if entry id is not equal it still can be an unknown entry */
		if(pSecondEntry->m_nEntryId != nSecondEntryID) 
		{
			if (pSecondEntry->m_pSOEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
			{
				if(((bForwardDirection == true) && (pSecondEntry->m_pNextEntry != NULL) && 
					(pSecondEntry->m_pNextEntry->m_nEntryId == nSecondEntryID)) || 
					((bForwardDirection == false) && (pSecondEntry->m_pPrevEntry != NULL) && 
					(pSecondEntry->m_pPrevEntry->m_nEntryId == nSecondEntryID)))
				{
					status = ASMLIB_PLAYLIST_INTERNAL_RemoveEntryFromSharedSession(hSharedSession, 
						pSecondEntry->m_pSOEntry);
					ASM_ERR_OK_GO(status);
				}
				else
				{
					status = ASM_COMMON_PLAYLIST_STATUS_FAILURE; 
					ASM_ERR_OK_GO(status);
				}
			}
			else
			{
				status = ASM_COMMON_PLAYLIST_STATUS_FAILURE; 
				ASM_ERR_OK_GO(status);
			}
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE; 
		ASM_ERR_OK_GO(status);
	}

	if(bForwardDirection == true)
	{
		pSecondEntry = pFirstEntry->m_pNextEntry;
	}
	else
	{
		pSecondEntry = pFirstEntry->m_pPrevEntry;
	}

	ASM_ERR_CHECK_RAISE(pSecondEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	pSOEnrty = pSecondEntry->m_pSOEntry;
	pPlaylist = NULL;
	pSecondEntry = NULL;

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
	ASM_ERR_OK_GO(status);

	for(i = 0U; i<nSessionsNumber; i++)
	{
		status = ASMLIB_PL_FindPlaylist(phSessions[i], &pPlaylist);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_FindEntryBySOEntry(pPlaylist, pSOEnrty, &pSecondEntry);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_DetachEntry(pSOEnrty, pSecondEntry->m_eUseType);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PL_DestroyEntry(pPlaylist, pSecondEntry);
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_MergeEntries(hSharedSession, pFirstEntry->m_pSOEntry, pSOEnrty, bForwardDirection);
	ASM_ERR_OK_GO(status);

	if(bForwardDirection == true)
	{
		if(pFirstEntry->m_pNextEntry != NULL)
		{
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pFirstEntry->m_pNextEntry->m_pSOEntry, false);
		}
		else
		{
			ASM_LOG_WARNING_0("Next playlist entry does not exist.");
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, NULL, false);
		}
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_PLAYLIST_INTERNAL_UpdateSessions(hSharedSession, pFirstEntry->m_pSOEntry, false);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT
		
	ASM_LOG_FN_EXIT(status);
	return status;
}

static SYSTEM_STATUS ASMLIB_PL_GetSharedRecordSession(ASM_COMMON_SESSION_HANDLE	 hSession,
													  ASM_COMMON_SESSION_HANDLE	 *pSharedRec)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION_TYPE	eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_PL_GetSharedRecordSession");
	
	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber);
	ASM_ERR_OK_GO(status);

	/* look for the record session that this live is shared with */
	for(i = 0U; i<nSessionsNumber; i++)
	{
		status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
		ASM_ERR_OK_GO(status);

		if (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD) {
			*pSharedRec = phSessions[i];
			break;
		}
	}
	
	ASM_EXIT_POINT
	return status;
}

static SYSTEM_STATUS CalcEntryEstimatedOffset(ASM_COMMON_SESSION_HANDLE hSession,
											  ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{	
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE hRecSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	xint64_t currentPosition = i64zero;

	DIAG_DECLARE_FUNCTION("CalcEntryEstimatedOffset");

	status = ASMLIB_PL_GetSharedRecordSession(hSession, &hRecSession);
	ASM_ERR_OK_GO(status);

	if (hRecSession != ASM_COMMON_SESSION_HANDLE_INVALID) 
	{
		/* get the current shrec recording position */
		status = ASM_MPL_INDEX_GetCurrentRecordingPosition(hRecSession, &currentPosition);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			/* not recording yet (playlist inheritance is done before actual record start) */
			ASM_LOG_LOW_REPORT_0("no recording yet, estimated offset could not be calculated");
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
		}
		else
		{
			ASM_LOG_LOW_REPORT_2("Recording Position: [high:%u low:%u]",xint64_t_high(&currentPosition),xint64_t_low(&currentPosition));

			status = ASMLIB_SO_SetEstimatedOffset(pEntry, &currentPosition);
			ASM_ERR_OK_GO(status);
			
			ASM_LOG_MIL_3("REC entry added with estimated stream point offset(%d,%u), match_id=0x%x",
							xint64_t_high(&pEntry->m_StreamPointInfo.m_nOffset), 
							xint64_t_low(&pEntry->m_StreamPointInfo.m_nOffset),
							pEntry->m_nMatchID); 
		}
	}
	
	ASM_EXIT_POINT
	return status;
}



static char *AsmLibSessionType2Str(ASMLIB_SESSION_TYPE eSessionType)
{
	char *rv = "ILLEGAL VALUE";

	switch (eSessionType)
	{
	case E_ASMLIB_SESSION_TYPE_UNDEF:
		rv = "Undefined";
		break;
	case E_ASMLIB_SESSION_TYPE_LIVE:
		rv = "Live";
		break;
	case E_ASMLIB_SESSION_TYPE_PLAYBACK:
		rv = "Playback";
		break;
	case E_ASMLIB_SESSION_TYPE_RECORD:
		rv = "Record";
		break;
	case E_ASMLIB_SESSION_TYPE_RB_PLAYBACK:
		rv = "RBPlayback";
		break;
	default:
		break;
	}

	return rv;
}


static char *AsmLibMsgTypePlaylist2Str(ASMLIB_MSG_TYPE_PLAYLIST eEvent)
{
	char *rv = "ILLEGAL VALUE";

	switch (eEvent)
	{
	case E_ASMLIB_MSG_TYPE_PLAYLIST_RULES_EVALUATED:
		rv = "Rules evaluated";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_CHECK_SPOT:
		rv = "Check spot";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_DESTROY:
		rv = "Continue SO destroy";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_CLEAR:
		rv = "Continue SO clear";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_DATA_RECEIVED:
		rv = "Fetch data received";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_COMPLETION:
		rv = "Fetch request completion";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_CONTENT_PREPARED:
		rv = "Fetch content prepared";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_STOPPED:
		rv = "Fetch request stopped";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED:
		rv = "Fetch error occurred";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_COMPLETION:
		rv = "Fetch completion";
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_INDEX_AVAILABLE:
		rv = "Index available";
		break;
	default:
		break;
	}

	return rv;
}





