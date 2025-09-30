/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "nds/xstd.h"
#include "systemutil_thread.h"
#include "memman_api.h"

/* project include files */
#include "asmlib_common.h"
#include "asmlib_sd.h"
#include "asmlib_so.h"
#include "asm_debug.h" 
#include "asmlib_playlist_internal.h"
#include "asmlib_fetch.h"
#include "asmlib_playlist.h"
#include "asm_mpl_session.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASMLIB_FETCH_INVALID_REGION (0xFFFFFFFF)

#define ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER (0xFFFFFFFF)

#define ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST (2U)

#define ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH (2U)

typedef enum __ASMLIB_FETCH_TYPE
{
	E_ASMLIB_FETCH_TYPE_NONE,
	E_ASMLIB_FETCH_TYPE_BY_POSITION,
	E_ASMLIB_FETCH_TYPE_BY_ENTRY,

	E_ASMLIB_FETCH_TYPE_LAST
}ASMLIB_FETCH_TYPE;

typedef enum __ASMLIB_FETCH_RESULT
{
	E_ASMLIB_FETCH_RESULT_NONE,

	E_ASMLIB_FETCH_RESULT_SUCCESS,
	E_ASMLIB_FETCH_RESULT_ERROR,
	E_ASMLIB_FETCH_RESULT_CANCELED,
	E_ASMLIB_FETCH_RESULT_STOPPED, /* BOF reached */
	E_ASMLIB_FETCH_RESULT_DATA_NOT_AVAILABLE,

	E_ASMLIB_FETCH_RESULT_LAST
}ASMLIB_FETCH_RESULT;

typedef enum __ASMLIB_FETCH_REGION_STATUS
{
	E_ASMLIB_FETCH_REGION_STATUS_NONE,
	E_ASMLIB_FETCH_REGION_STATUS_DEFINED,
	E_ASMLIB_FETCH_REGION_STATUS_PROCESSED,

	E_ASMLIB_FETCH_REGION_STATUS_LAST
}ASMLIB_FETCH_REGION_STATUS;

typedef struct __ASMLIB_FETCH_REGION_DESRIPTOR
{
	ASMLIB_SO_SPOT_ID m_nSpotID;
	bool m_bBoundaryIsMissing;
	bool m_bBoundaryIsNeeded;
	bool m_bContentIsReady;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nTargetEntryID;
	bool m_bProcessed;
}ASMLIB_FETCH_REGION_DESRIPTOR;

typedef struct __ASMLIB_FETCH_REQUEST
{
	ASMLIB_SD_FETCH_REQUEST_HANDLE m_hRequest;
	uint32_t m_nSequentialNumber;/* should be used to identify the order of active requests */
	ASMLIB_FETCH_REGION_DESRIPTOR m_pRegions[ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST];
	uint32_t m_nTargetRegionPosition;
	ASMLIB_METADATA_INDEX m_hSourceMetadataID;
	ASMLIB_METADATA_INDEX m_hRequestMetadataID;
	ASMLIB_SD_FETCH_RETURN_DATA_ORDER m_eRequestOrder;
	ASMLIB_SD_FETCH_REQUEST_STATUS m_eFetchStatus;
	xint64_t m_nLatestKnownStreamPosition;
}ASMLIB_FETCH_REQUEST;

typedef struct __ASMLIB_FETCH
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	ASMLIB_FETCH_TYPE m_eType;
	xint64_t m_nPosition;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nEntryID;
	ASMLIB_FETCH_DIRECTION m_eDirection;
	bool m_bMonitoring;
	ASMLIB_FETCH_REQUEST m_pRequests[ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH];
	ASMLIB_FETCH_REQUEST* m_pTargetRequest;
	ASMLIB_METADATA_INDEX m_hLastMetadataID;
	bool m_bCanceled;
	bool m_bFetchStopped;
	bool m_bTargetCompleted;
	ASMLIB_FETCH_RESULT m_eResult;
	SYSTEM_STATUS m_nErrorStatus;
}ASMLIB_FETCH;/*152 bytes*/

typedef struct __ASMLIB_FETCH_LOOK_AHEAD
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nCurrentEntryID;
	ASMLIB_FETCH_DIRECTION m_eCurrentDirection;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nRequestedEntryID;
	ASMLIB_FETCH_DIRECTION m_eRequestedDirection;
	bool m_bCancelRequested;
	ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK m_pfnStopCallback;
	void* m_pStopClbkUserData;
}ASMLIB_FETCH_LOOK_AHEAD;

typedef struct __ASMLIB_FETCH_WRAPPER_DATA
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	ASMLIB_FETCH_TYPE m_eType;
	xint64_t m_nPosition;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nEntryID;
	ASMLIB_FETCH_DIRECTION m_eDirection;
	ASM_COMMON_PLAYLIST_FETCH_LISTENER m_pfnFetchCallback;
	void* m_pFetchUserData;
	ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK m_pfnCancelCallback;
	void* m_pCancelClbkUserData;
}ASMLIB_FETCH_WRAPPER_DATA;

typedef struct __ASMLIB_FETCH_COMPLETION_DATA
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	ASMLIB_FETCH_RESULT m_eResult;
	SYSTEM_STATUS m_nErrorStatus;
}ASMLIB_FETCH_COMPLETION_DATA;

typedef struct __ASMLIB_FETCH_RAW_DATA
{
	ASMLIB_SD_FETCH_REQUEST_HANDLE m_hRequest;
	ASMLIB_METADATA_INDEX m_hMetadataID;
	ASMLIB_SD_EVENT_EXT* m_pPlaybackEventData;
}ASMLIB_FETCH_RAW_DATA;

typedef struct __ASMLIB_FETCH_REQUEST_COMPLETION_DATA
{
	ASMLIB_SD_FETCH_REQUEST_HANDLE m_hRequest;
	SYSTEM_STATUS m_nStatus;
	ASMLIB_SD_FETCH_REQUEST_STATUS m_nRequestStatus;
}ASMLIB_FETCH_REQUEST_COMPLETION_DATA;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DECLARE_LOGGING_ID

static ASMLIB_FETCH* AsmlibFetches = NULL;

static ASMLIB_FETCH_LOOK_AHEAD* AsmlibLookAheadFetches = NULL;

static ASMLIB_FETCH_WRAPPER_DATA* AsmlibFetchWrappers = NULL;

static SYSTEMUTIL_THR_Mutex_t ASMLIB_Fetch_Mutex;

static uint32_t AsmlibFetchInitCounter = 0U;

static uint32_t AsmlibFetchMaxPlaylists = 0U;

static MEMMAN_API_MemoryPoolHandle* AsmlibMemoryPool = NULL;

static MEMMAN_API_Allocator* AsmlibLookAheadAllocator = NULL;

static MEMMAN_API_Allocator* AsmlibFetchAllocator = NULL;

static MEMMAN_API_Allocator* AsmlibFetchWrapperAllocator = NULL;

static uint32_t AsmlibFetchLastRequestId = 0U;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_Create(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_FETCH_TYPE eFetchType, xint64_t nPosition, ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
	ASMLIB_FETCH_DIRECTION eDirection, bool bMonitoring);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_Cancel(ASM_COMMON_SESSION_HANDLE hSession);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleRequestAnswer(ASMLIB_FETCH_RAW_DATA* pPayload);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleRequestCompletion(const ASMLIB_FETCH_REQUEST_COMPLETION_DATA* pCompletionData);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleErrorOccured(ASM_COMMON_SESSION_HANDLE hSession);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleFetchStopped(ASM_COMMON_SESSION_HANDLE hSession);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleDataAvailable(ASMLIB_FETCH* pFetch);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_CompleteFetch(ASMLIB_FETCH* pFetch, bool* pbFetchCompleted);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_NotifyResult(const ASMLIB_FETCH* pFetch);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleContentReady(const ASMLIB_DATA_STORED_MSG* pData);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_PrepareNextRequest(ASMLIB_FETCH* pFetch, bool* pbRequest);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleExistingEntry(const ASMLIB_FETCH* pFetch, 
	ASM_COMMON_PLAYLIST_ENTRY_ID* pnConnectedEntryID);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_UpdateFetchToNextPartEnd(ASMLIB_FETCH* pFetch, 
	ASM_COMMON_PLAYLIST_ENTRY_ID nConnectedEntryID);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_UpdateStatus(ASMLIB_FETCH* pFetch);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_IsRequestNeeded(const ASMLIB_FETCH* pFetch, bool* pbRequest);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_GetNextRequestToProcess(ASMLIB_FETCH* pFetch, 
	ASMLIB_FETCH_REQUEST* pPrevRequest, bool bPrevRequestProcessed, 
	ASMLIB_FETCH_REQUEST** ppProcessRequest);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_CheckRequestProcessed(ASMLIB_FETCH* pFetch, 
	ASMLIB_FETCH_REQUEST* pProcessedRequest);

static SYSTEM_STATUS ASMLIB_Fetch_Lock(bool *pbLocked);

static SYSTEM_STATUS ASMLIB_Fetch_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus);

static void ASMLIB_FETCH_REGION_Init(ASMLIB_FETCH_REGION_DESRIPTOR* pFetchRegion);

static bool ASMLIB_FETCH_REGION_IsFree(const ASMLIB_FETCH_REGION_DESRIPTOR* pFetchRegion);

static SYSTEM_STATUS ASMLIB_FETCH_REGION_ProcessRequestData(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_FETCH_RAW_DATA* pFetchRequestData, ASMLIB_FETCH_REGION_DESRIPTOR* pFetchRegion,
	bool bFirstRegion, ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder, xint64_t nLatestKnownStreamPosition);

static SYSTEM_STATUS ASMLIB_FETCH_REGION_UpdateState(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
	ASMLIB_FETCH_REGION_DESRIPTOR* pRegion);

static bool ASMLIB_FETCH_REGION_IsReady(const ASMLIB_FETCH_REGION_DESRIPTOR* pRegion);

static SYSTEM_STATUS ASMLIB_FETCH_REGION_Process(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_FETCH_REGION_DESRIPTOR* pRegion, ASMLIB_METADATA_INDEX hSourceMetadataID, 
	ASMLIB_METADATA_INDEX hRequestMetadataID, bool bFirstRegion, ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder);

static SYSTEM_STATUS ASMLIB_FETCH_REGION_HandleTargetEntry(ASM_COMMON_SESSION_HANDLE hSession,
	const ASMLIB_FETCH_REGION_DESRIPTOR* pRegion, ASMLIB_METADATA_INDEX hSourceMetadataID, 
	ASMLIB_METADATA_INDEX hRequestMetadataID, bool bFirstRegion, ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder);

static void ASMLIB_FETCH_REQUEST_Init(ASMLIB_FETCH_REQUEST* pFetchRequest);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_Execute(const ASMLIB_FETCH* pFetch,
												  ASMLIB_METADATA_INDEX hSourceMetadataID,
												  ASMLIB_FETCH_DIRECTION eDirection,
												  ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder,
												  ASMLIB_FETCH_REQUEST* pFetchRequest, 
												  bool bTargetRequest,
												  bool bTargetFirst,
												  ASMLIB_SD_MATCH_ID uncompletedMatchId,
												  xint64_t			 previousTimeOffset,
												  xint64_t			 previousPts);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_ProcessRequestAnswer(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_FETCH_REQUEST* pRequest, ASMLIB_FETCH_RAW_DATA* pFetchRequestData, ASMLIB_SO_SPOT_ID* pnSpotID);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_UpdateRegionsState(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_FETCH_REQUEST* pRequest, ASMLIB_SO_SPOT_ID nSpotID);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_ProcessNextRegion(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_FETCH_REQUEST* pRequest, ASMLIB_FETCH_REGION_DESRIPTOR** ppProcessedRegion);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_MarkProcessedRegions(ASMLIB_FETCH_REQUEST* pRequest, 
	ASMLIB_SO_SPOT_ID nSpotID);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_IsTargetProcessed(const ASMLIB_FETCH_REQUEST* pRequest, bool* pbProcessed);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_IsProcessed(const ASMLIB_FETCH_REQUEST* pRequest, bool* pbProcessed);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_GetNumProcessedRegions(const ASMLIB_FETCH_REQUEST* pRequest, 
	uint32_t* pnNumber);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_ReleaseRegions(ASM_COMMON_SESSION_HANDLE hSession, 
	ASMLIB_FETCH_REQUEST* pRequest);

static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_TargetBoundariesDataMissing(const ASMLIB_FETCH_REQUEST* pRequest, bool* pbMissing);

static void ASMLIB_FETCH_SESSION_Init(ASMLIB_FETCH* pFetch);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindBySession(ASM_COMMON_SESSION_HANDLE hSession, ASMLIB_FETCH** ppFetch);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindRequestByHandle(ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest, 
	ASMLIB_FETCH** ppFetch, ASMLIB_FETCH_REQUEST** ppFetchRequest);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_GetPreviousRequestInfo(const ASMLIB_FETCH			 *pFetch,
																 bool						  bCheckForwardDirection,
																 ASMLIB_METADATA_INDEX		  sourceMetadataID,
																 ASMLIB_SO_SPOT_ID			  spotID,
																 ASMLIB_SD_MATCH_ID			  *uncompletedMatchId, 
																 xint64_t					  *previousTimeOffset,
																 xint64_t					  *previousPts);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_PrepareRequestData(const ASMLIB_FETCH* pFetch,
											bool					bCheckForwardDirection, 
											ASMLIB_METADATA_INDEX	*phSourceMetadataID, 
											bool					*pbTargetFirst,
											ASMLIB_FETCH_DIRECTION	*peRequestDirection, 
											ASMLIB_SD_MATCH_ID		*uncompletedMatchId, 
											xint64_t				*previousTimeOffset,
											xint64_t				*previousPts);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_CallNextRequest(ASMLIB_FETCH* pFetch);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindEarliestRequest(ASMLIB_FETCH* pFetch,
	ASMLIB_FETCH_REQUEST** ppEarliestRequest);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindNextRequest(ASMLIB_FETCH* pFetch,
	const ASMLIB_FETCH_REQUEST* pPrevRequest, ASMLIB_FETCH_REQUEST** ppNextRequest);

static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindLatestRequest(ASMLIB_FETCH* pFetch,
	ASMLIB_FETCH_REQUEST** ppLatestRequest);

static void ASMLIB_FETCH_RequestCompletedCallback(ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest,
	ASM_COMMON_SESSION_HANDLE hSession, ASMLIB_SD_FETCH_REQUEST_STATUS nRequestStatus,
	SYSTEM_STATUS nStatus);

static void ASMLIB_FETCH_DataCallback(ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest,
	ASM_COMMON_SESSION_HANDLE hSession, ASMLIB_METADATA_INDEX hTripletIndex, 
	ASMLIB_SD_EVENT_EXT *pData);

static bool ASMLIB_FETCH_UTIL_IsEqualType(ASMLIB_SD_REGION_TYPE eRegionType, 
	ASM_COMMON_PLAYLIST_ENTRY_TYPE ePlaylistEntryType, bool isGap);

static void ASMLIB_FETCH_LOOK_AHEAD_Init(ASMLIB_FETCH_LOOK_AHEAD *pLookAheadFetch);

static SYSTEM_STATUS ASMLIB_FETCH_LOOK_AHEAD_FindBySession(ASM_COMMON_SESSION_HANDLE hSession, 
	ASMLIB_FETCH_LOOK_AHEAD** ppLookAhead);

static void ASMLIB_FETCH_WRAPPER_DATA_Init(ASMLIB_FETCH_WRAPPER_DATA *pData);

static SYSTEM_STATUS ASMLIB_FETCH_WRAPPER_DATA_FindBySession(ASM_COMMON_SESSION_HANDLE hSession, 
	ASMLIB_FETCH_WRAPPER_DATA** ppData);

static SYSTEM_STATUS ASMLIB_FETCH_WRAPPER_DATA_AllocateEntry(ASM_COMMON_SESSION_HANDLE hSession, 
	ASMLIB_FETCH_WRAPPER_DATA** ppData);

static SYSTEM_STATUS ASMLIB_FETCH_HandleFetchCompletion(const ASMLIB_FETCH_COMPLETION_DATA* pData);

static SYSTEM_STATUS ASMLIB_FETCH_UTIL_ConvertDirection(ASM_COMMON_PLAYLIST_FETCH_DIRECTION eDirection, 
	ASMLIB_FETCH_DIRECTION* peConvertedDirection);

/*****************************************************************************\
  \Functions
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_Init(MEMMAN_API_MemoryPoolHandle* phMemoryPool,
								SYSTEMCONFIG_HANDLE hConfigFile)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEMUTIL_CTX_Context hContext;
	bool bLocked = false;
	bool bMutexCreated = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_Init");

	ASM_LOG_FN_ENTRY();

	if(AsmlibFetchInitCounter == 0U)
	{
		status = ASMLIB_GetContext(&hContext);
		ASM_ERR_OK_GO(status);

		status = SYSTEMUTIL_THR_MutexInit (&ASMLIB_Fetch_Mutex, NULL, hContext);
		ASM_ERR_OK_GO(status);

		bMutexCreated = true;

		status = ASMLIB_Fetch_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		AsmlibFetchLastRequestId = 0U;

		status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
			ASMLIB_PLAYLIST_MAX_PLAYLISTS, &AsmlibFetchMaxPlaylists);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_PLAYLISTS, status);

			/* In non debug version we still want to load default values */
			AsmlibFetchMaxPlaylists = ASMLIB_PLAYLIST_MAX_PLAYLISTS_DEFAULT;
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
		}

		AsmlibMemoryPool = phMemoryPool;

		AsmlibFetchAllocator = MEMMAN_API_CreateAllocatorP(AsmlibMemoryPool,((uint32_t)sizeof(ASMLIB_FETCH))*AsmlibFetchMaxPlaylists/* elemSize */,
			  1U/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

		if(AsmlibFetchAllocator == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}

		AsmlibFetches = MEMMAN_API_AllocElementP(AsmlibMemoryPool, AsmlibFetchAllocator);
		if(AsmlibFetches == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}

		for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
		{
			ASMLIB_FETCH_SESSION_Init(&(AsmlibFetches[i]));
		}

		AsmlibLookAheadAllocator = MEMMAN_API_CreateAllocatorP(AsmlibMemoryPool,((uint32_t)sizeof(ASMLIB_FETCH_LOOK_AHEAD))*AsmlibFetchMaxPlaylists/* elemSize */,
			  1U/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

		if(AsmlibLookAheadAllocator == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}

		AsmlibLookAheadFetches = MEMMAN_API_AllocElementP(AsmlibMemoryPool, AsmlibLookAheadAllocator);
		if(AsmlibLookAheadFetches == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}

		for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
		{
			ASMLIB_FETCH_LOOK_AHEAD_Init(&(AsmlibLookAheadFetches[i]));
		}

		AsmlibFetchWrapperAllocator = MEMMAN_API_CreateAllocatorP(AsmlibMemoryPool,((uint32_t)sizeof(ASMLIB_FETCH_WRAPPER_DATA))*AsmlibFetchMaxPlaylists/* elemSize */,
			  1U/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

		if(AsmlibFetchWrapperAllocator == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}

		AsmlibFetchWrappers = MEMMAN_API_AllocElementP(AsmlibMemoryPool, AsmlibFetchWrapperAllocator);
		if(AsmlibFetchWrappers == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}

		for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
		{
			ASMLIB_FETCH_WRAPPER_DATA_Init(&(AsmlibFetchWrappers[i]));
		}

		AsmlibFetchInitCounter++;
	}
	else
	{
		status = ASMLIB_Fetch_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		AsmlibFetchInitCounter++;
	}
	

ASM_EXIT_POINT
	if((!SYSTEM_STATUS_IS_OK(status)) && (AsmlibFetchInitCounter == 0U))
	{
		if((AsmlibMemoryPool != NULL) && (AsmlibFetchWrapperAllocator != NULL) && (AsmlibFetchWrappers != NULL))
		{
			(void)MEMMAN_API_FreeElementP(AsmlibMemoryPool, AsmlibFetchWrapperAllocator, AsmlibFetchWrappers);
		}

		if((AsmlibMemoryPool != NULL) && (AsmlibFetchWrapperAllocator != NULL))
		{
			(void)MEMMAN_API_DestroyAllocatorP(AsmlibMemoryPool, AsmlibFetchWrapperAllocator);
		}

		if((AsmlibMemoryPool != NULL) && (AsmlibLookAheadAllocator != NULL) && (AsmlibLookAheadFetches != NULL))
		{
			(void)MEMMAN_API_FreeElementP(AsmlibMemoryPool, AsmlibLookAheadAllocator, AsmlibLookAheadFetches);
		}

		if((AsmlibMemoryPool != NULL) && (AsmlibLookAheadAllocator != NULL))
		{
			(void)MEMMAN_API_DestroyAllocatorP(AsmlibMemoryPool, AsmlibLookAheadAllocator);
		}

		if((AsmlibMemoryPool != NULL) && (AsmlibFetchAllocator != NULL) && (AsmlibFetches != NULL))
		{
			(void)MEMMAN_API_FreeElementP(AsmlibMemoryPool, AsmlibFetchAllocator, AsmlibFetches);
		}

		if((AsmlibMemoryPool != NULL) && (AsmlibFetchAllocator != NULL))
		{
			(void)MEMMAN_API_DestroyAllocatorP(AsmlibMemoryPool, AsmlibFetchAllocator);
		}

		AsmlibFetchWrappers = NULL;
		AsmlibFetchWrapperAllocator = NULL;
		AsmlibLookAheadFetches = NULL;
		AsmlibLookAheadAllocator = NULL;
		AsmlibFetches = NULL;
		AsmlibFetchAllocator = NULL;
		AsmlibMemoryPool = NULL;
		AsmlibFetchMaxPlaylists = 0U;

		if(bMutexCreated == true)
		{
			(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

			(void)SYSTEMUTIL_THR_MutexDestroy(&ASMLIB_Fetch_Mutex);
		}
	}
	else
	{
			(void)ASMLIB_Fetch_Unlock(&bLocked, &status);
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_Term(void)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;
	ASMLIB_FETCH_REQUEST* pLatestRequest = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_Term");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if(AsmlibFetchInitCounter > 0U)
	{
		AsmlibFetchInitCounter--;

		if(AsmlibFetchInitCounter == 0U)
		{
			for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
			{
				if(AsmlibFetches[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
				{
					if(SYSTEM_STATUS_IS_OK(status))
					{
						status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
						ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
					}
					if(AsmlibFetches[i].m_bCanceled == false)
					{
						temp_status = ASMLIB_FETCH_SESSION_FindLatestRequest(&(AsmlibFetches[i]), &pLatestRequest);

						if (SYSTEM_STATUS_IS_OK(temp_status))
						{
							temp_status = ASMLIB_SD_FetchCancel(AsmlibFetches[i].m_hSession, pLatestRequest->m_hRequest);
							ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
						}
					}
				}

				ASMLIB_FETCH_SESSION_Init(&(AsmlibFetches[i]));
			}
		}

		temp_status = MEMMAN_API_FreeElementP(AsmlibMemoryPool, AsmlibFetchWrapperAllocator, AsmlibFetchWrappers);
		if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
		{
			status = temp_status;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		temp_status = MEMMAN_API_DestroyAllocatorP(AsmlibMemoryPool, AsmlibFetchWrapperAllocator);
		if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
		{
			status = temp_status;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		temp_status = MEMMAN_API_FreeElementP(AsmlibMemoryPool, AsmlibLookAheadAllocator, AsmlibLookAheadFetches);
		if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
		{
			status = temp_status;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		temp_status = MEMMAN_API_DestroyAllocatorP(AsmlibMemoryPool, AsmlibLookAheadAllocator);
		if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
		{
			status = temp_status;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}


		temp_status = MEMMAN_API_FreeElementP(AsmlibMemoryPool, AsmlibFetchAllocator, AsmlibFetches);
		if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
		{
			status = temp_status;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		temp_status = MEMMAN_API_DestroyAllocatorP(AsmlibMemoryPool, AsmlibFetchAllocator);
		if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
		{
			status = temp_status;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		AsmlibFetchWrapperAllocator = NULL;
		AsmlibFetchWrappers = NULL;
		AsmlibLookAheadFetches = NULL;
		AsmlibLookAheadAllocator = NULL;
		AsmlibFetches = NULL;
		AsmlibFetchAllocator = NULL;
		AsmlibMemoryPool = NULL;
		AsmlibFetchMaxPlaylists = 0U;

	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	(void)SYSTEMUTIL_THR_MutexDestroy(&ASMLIB_Fetch_Mutex);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_IsExists(ASM_COMMON_SESSION_HANDLE hSession,
									bool* pbExists)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH* pFetch = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_IsExists");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pbExists = false;

	status = ASMLIB_FETCH_SESSION_FindBySession(hSession, &pFetch);
	if(pFetch != NULL)
	{
		*pbExists = true;
	}

ASM_EXIT_POINT
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_StartingEntryIDAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
													 xint64_t nPositionOffset,
													 ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
													 ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
													 ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID,
													 const void* pUserData)
{
	SYSTEM_STATUS status        = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS cached_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH_WRAPPER_DATA* pData = NULL;
	ASMLIB_FETCH_LOOK_AHEAD* pLookAhead = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SESSION_EXCEPTION_TYPE	exceptionState;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_StartingEntryIDAtPosition");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pfnCallback != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(peFetchStatus != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnEntryID != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	*pnEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	/* Check if the session exists */
	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_LOOK_AHEAD_FindBySession(hSession, &pLookAhead);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_FETCH_WRAPPER_DATA_FindBySession(hSession, &pData);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		if (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
		{
			/* first check if need to update the latest known position, in case the playlist ends with endless main */
			status = ASMLIB_PLAYLIST_INTERNAL_UpdateLatestKnownPosition(hSession, ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, nPositionOffset);
			ASM_ERR_OK_GO(status);
		}

		status =  ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(hSession, nPositionOffset, false, false, pnEntryID);
		if((status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND) ||
			(status == ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA))
		{
			/* MC stuck investigation: Cache the status here as it will be overwritten
                         * by the following code. That looks quite suspicious as the original status should have
                         * been returned rather than overwritten by other checks */
			cached_status = status;

			if(eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
			{
				/* RB playback doesn't build playlist from Metedata, it inherits it from the RB */
				*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE;
			}
			else
			{
				status = ASMLIB_MPL_API_GetExceptionState(hSession, &exceptionState);
				ASM_ERR_OK_GO(status);

				if (exceptionState == E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE)
				{
					status = ASMLIB_FETCH_WRAPPER_DATA_AllocateEntry(hSession, &pData);
					ASM_ERR_OK_GO(status);

					pData->m_hSession = hSession;
					pData->m_eType = E_ASMLIB_FETCH_TYPE_BY_POSITION;
					pData->m_nPosition = nPositionOffset;
					pData->m_pfnFetchCallback = pfnCallback;
					pData->m_pFetchUserData = (void*)pUserData;

					status = ASMLIB_FETCH_SESSION_Create(hSession, E_ASMLIB_FETCH_TYPE_BY_POSITION, nPositionOffset,
						ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, E_ASMLIB_FETCH_DIRECTION_INVALID, false);
					ASM_ERR_OK_GO(status);

					*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING;
				}
				else
				{
					*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE;
				}
                        	/* MC stuck investigation: Print some diags here as this potentially will cause the mediaconnection to get stuck */
				ASM_LOG_WARNING_4("Potential mediaconnection stuck problem: [GetEntryIDByPosition status: 0x%x] [FetchStatus: 0x%x] "
                                	"[ExceptionState: 0x%x] [return_status: 0x%x]",
                                	cached_status, *peFetchStatus, exceptionState, status);
			}
		}
		else
		{
			ASM_ERR_OK_GO(status);
            *peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE;
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_NextTransition(ASM_COMMON_SESSION_HANDLE hSession,
										  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
										  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
										  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
										  const void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH_WRAPPER_DATA* pData = NULL;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO nextTransition;
	ASMLIB_FETCH_LOOK_AHEAD* pLookAhead = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SESSION_EXCEPTION_TYPE	exceptionState;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_NextTransition");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pfnCallback != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(peFetchStatus != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;

	/* Check if the session exists */
	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_LOOK_AHEAD_FindBySession(hSession, &pLookAhead);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_FETCH_WRAPPER_DATA_FindBySession(hSession, &pData);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASMLIB_PLAYLIST_GetNextTransition(hSession, nEntryID, &bTrasitionIsValid, &nextTransition);
		ASM_ERR_OK_GO(status);

		if(bTrasitionIsValid == false)
		{
			if (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
			{
				*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE;
			}
			else
			{
				status = ASMLIB_MPL_API_GetExceptionState(hSession, &exceptionState);
				ASM_ERR_OK_GO(status);

				if (exceptionState == E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE)
				{
					status = ASMLIB_FETCH_WRAPPER_DATA_AllocateEntry(hSession, &pData);
					ASM_ERR_OK_GO(status);

					pData->m_hSession = hSession;
					pData->m_eType = E_ASMLIB_FETCH_TYPE_BY_ENTRY;
					pData->m_nEntryID = nEntryID;
					pData->m_eDirection = E_ASMLIB_FETCH_DIRECTION_FORWARD;
					pData->m_pfnFetchCallback = pfnCallback;
					pData->m_pFetchUserData = (void*)pUserData;

					status = ASMLIB_FETCH_SESSION_Create(hSession, E_ASMLIB_FETCH_TYPE_BY_ENTRY, i64zero,
						nEntryID, E_ASMLIB_FETCH_DIRECTION_FORWARD, false);
					ASM_ERR_OK_GO(status);

					*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING;
				}
				else
				{
					*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE;
				}
			}
		}
		else
		{
			*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE;
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_PrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
										  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
										  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
										  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
										  const void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH_WRAPPER_DATA* pData = NULL;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO prevTransition;
	ASMLIB_FETCH_LOOK_AHEAD* pLookAhead = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SESSION_EXCEPTION_TYPE	exceptionState;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_PrevTransition");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pfnCallback != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(peFetchStatus != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;

	/* Check if the session exists */
	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_LOOK_AHEAD_FindBySession(hSession, &pLookAhead);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_FETCH_WRAPPER_DATA_FindBySession(hSession, &pData);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASMLIB_PLAYLIST_GetPrevTransition(hSession, nEntryID, &bTrasitionIsValid, &prevTransition);
		ASM_ERR_OK_GO(status);

		if(bTrasitionIsValid == false)
		{
			if (eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
			{
				*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE;
			}
			else
			{
				status = ASMLIB_MPL_API_GetExceptionState(hSession, &exceptionState);
				ASM_ERR_OK_GO(status);

				if (exceptionState == E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE)
				{
					status = ASMLIB_FETCH_WRAPPER_DATA_AllocateEntry(hSession, &pData);
					ASM_ERR_OK_GO(status);

					pData->m_hSession = hSession;
					pData->m_eType = E_ASMLIB_FETCH_TYPE_BY_ENTRY;
					pData->m_nEntryID = nEntryID;
					pData->m_eDirection = E_ASMLIB_FETCH_DIRECTION_BACKWARD;
					pData->m_pfnFetchCallback = pfnCallback;
					pData->m_pFetchUserData = (void*)pUserData;

					status = ASMLIB_FETCH_SESSION_Create(hSession, E_ASMLIB_FETCH_TYPE_BY_ENTRY, i64zero,
						nEntryID, E_ASMLIB_FETCH_DIRECTION_BACKWARD, false);
					ASM_ERR_OK_GO(status);

					*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING;
				}
				else
				{
					*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE;
				}
			}
		}
		else
		{
			*peFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE;
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_Cancel(ASM_COMMON_SESSION_HANDLE hSession,
								  ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnFetchCancelled,
								  const void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH_WRAPPER_DATA* pData = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_Cancel");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	/* Check if the session exists */
	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_WRAPPER_DATA_FindBySession(hSession, &pData);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_WARNING_0("No active fetch exists!");
		ASM_JMP_GO_S(SYSTEM_STATUS_IS_OK(status));
	}

	if(pData->m_pfnCancelCallback == NULL)
	{
		pData->m_pfnCancelCallback = pfnFetchCancelled;
		pData->m_pCancelClbkUserData = (void*)pUserData;

		status = ASMLIB_FETCH_SESSION_Cancel(hSession);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		if(pData != NULL)
		{
			pData->m_pfnCancelCallback = NULL;
			pData->m_pCancelClbkUserData = NULL;
		}
	}
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_LOOK_AHEAD_Set(ASM_COMMON_SESSION_HANDLE hSession,
										  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
										  ASM_COMMON_PLAYLIST_FETCH_DIRECTION eDirection)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;
	ASMLIB_FETCH_LOOK_AHEAD* pLookAhead = NULL;
	ASMLIB_FETCH* pFetch = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASMLIB_SESSION_EXCEPTION_TYPE	exceptionState;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_LOOK_AHEAD_Set");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eDirection != E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_NONE, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eDirection < E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_LAST, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	/* Check if the session exists */
	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_SESSION_FindBySession(hSession, &pFetch);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_LOOK_AHEAD_FindBySession(hSession, &pLookAhead);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		pLookAhead = NULL;
		/* we do not allow to start Look ahead, when there is an active Fetch call exists for the session */
		if(pFetch != NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			ASM_ERR_OK_GO(status);
		}
		else
		{
			status = ASMLIB_MPL_API_GetExceptionState(hSession, &exceptionState);
			ASM_ERR_OK_GO(status);

			/* for RB playback or playback with exception nothing to be done */
			if ((eSessionType != E_ASMLIB_SESSION_TYPE_RB_PLAYBACK) &&
				(exceptionState == E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE))
			{
				/* check if the entry exists */
				status = ASMLIB_PLAYLIST_GetEntryInfo(hSession,nEntryID,&info);
				ASM_ERR_OK_GO(status);

				/* allocate new entry for the look ahead */
				for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
				{
					if(AsmlibLookAheadFetches[i].m_hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
					{
						pLookAhead = &(AsmlibLookAheadFetches[i]);
						pLookAhead->m_hSession = hSession;
						pLookAhead->m_nCurrentEntryID = nEntryID;
						status = ASMLIB_FETCH_UTIL_ConvertDirection(eDirection, &(pLookAhead->m_eCurrentDirection));
						ASM_ERR_OK_GO(status);
						break;
					}
				}

				ASM_LOG_MIL_DYNAMIC_START_LOOKAHEAD_MODE(hSession);

				ASM_ERR_CHECK_RAISE(pLookAhead != NULL, status, ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL);

				status = ASMLIB_FETCH_SESSION_Create(hSession, E_ASMLIB_FETCH_TYPE_BY_ENTRY, i64zero,
					nEntryID, pLookAhead->m_eCurrentDirection, true);
				ASM_ERR_OK_GO(status);
			}
			else
			{
				/* for RB playback transition notification will be sent anyway for each new added entry */
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
			}
		}
	}
	else
	{
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		if(pLookAhead->m_pfnStopCallback != NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		}
		ASM_ERR_OK_GO(status);

		pLookAhead->m_nRequestedEntryID = nEntryID;
		status = ASMLIB_FETCH_UTIL_ConvertDirection(eDirection, &(pLookAhead->m_eRequestedDirection));
		ASM_ERR_OK_GO(status);

		if(pLookAhead->m_bCancelRequested == false)
		{
			status = ASMLIB_FETCH_SESSION_Cancel(hSession);
			ASM_ERR_OK_GO(status);

			pLookAhead->m_bCancelRequested = true;
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_LOOK_AHEAD_Stop(ASM_COMMON_SESSION_HANDLE hSession,
										   ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnLookAheadCancelled,
										   const void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH_LOOK_AHEAD* pLookAhead = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_LOOK_AHEAD_Stop");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);	

	/* Check if the session exists */
	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_LOOK_AHEAD_FindBySession(hSession, &pLookAhead);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		ASM_LOG_MIL_DYNAMIC_STOP_LOOKAHEAD_MODE(hSession);

		status = ASM_COMMON_PLAYLIST_STATUS_OK;
		pfnLookAheadCancelled(hSession, ASM_COMMON_PLAYLIST_STATUS_OK, pUserData);
		ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
	}
	ASM_ERR_OK_GO(status);	

	ASM_ERR_CHECK_RAISE(pLookAhead->m_pfnStopCallback == NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

	if(pLookAhead->m_pfnStopCallback == NULL)
	{
		pLookAhead->m_pfnStopCallback = pfnLookAheadCancelled;
		pLookAhead->m_pStopClbkUserData = (void*)pUserData;

		if(pLookAhead->m_bCancelRequested == false)
		{
			status = ASMLIB_FETCH_SESSION_Cancel(hSession);
			/* ASM_ERR_OK_GO(status); */

			/* NGDEV - 77803 Stability Issue. commenting failure in stage, because the chances of fetch cancel failure is possible if fetch is completed by other threds.  
			    So we should aasume there are no entries and go ahead with HALT request required for set position call 
			*/
			if (!SYSTEM_STATUS_IS_OK(status))
			{
                		ASM_LOG_WARNING_0("ASMLIB_FETCH_SESSION_Cancel returned not OK status!Calling done callback.");
                		ASM_LOG_MIL_DYNAMIC_STOP_LOOKAHEAD_MODE(hSession);

                		status = ASM_COMMON_PLAYLIST_STATUS_OK;
                		pfnLookAheadCancelled(hSession, ASM_COMMON_PLAYLIST_STATUS_OK, pUserData);
                		ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
            		}
			
			pLookAhead->m_bCancelRequested = true;
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FETCH_ReceiveMessage(ASMLIB_MSG_TYPE_PLAYLIST eEvent, 
										  const void *pPayload, 
										  uint32_t nPayloadSize)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	switch (eEvent)
	{
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_DATA_RECEIVED:
		status = ASMLIB_FETCH_SESSION_HandleRequestAnswer((ASMLIB_FETCH_RAW_DATA*)pPayload);
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_COMPLETION:
		status = ASMLIB_FETCH_SESSION_HandleRequestCompletion((ASMLIB_FETCH_REQUEST_COMPLETION_DATA*)pPayload);
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_CONTENT_PREPARED:
		status = ASMLIB_FETCH_SESSION_HandleContentReady((ASMLIB_DATA_STORED_MSG*)pPayload);
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_STOPPED:
		status = ASMLIB_FETCH_SESSION_HandleFetchStopped(*((ASM_COMMON_SESSION_HANDLE*)(pPayload)));
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED:
		status = ASMLIB_FETCH_SESSION_HandleErrorOccured(*((ASM_COMMON_SESSION_HANDLE*)(pPayload)));
		break;
	case E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_COMPLETION:
		status = ASMLIB_FETCH_HandleFetchCompletion((ASMLIB_FETCH_COMPLETION_DATA*)(pPayload));
		break;
	default:
		break;
	}

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_HandleFetchCompletion(const ASMLIB_FETCH_COMPLETION_DATA* pData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH_LOOK_AHEAD* pLookAhead = NULL;
	ASMLIB_FETCH_WRAPPER_DATA* pWrapperData = NULL;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = true;
	ASM_COMMON_TRANSITION_INFO transition;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_HandleFetchCompletion");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);	

	status = ASMLIB_FETCH_LOOK_AHEAD_FindBySession(pData->m_hSession, &pLookAhead);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASMLIB_FETCH_WRAPPER_DATA_FindBySession(pData->m_hSession, &pWrapperData);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
			ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
		}
		ASM_ERR_OK_GO(status);

		if(pWrapperData->m_pfnCancelCallback != NULL)
		{
			pWrapperData->m_pfnCancelCallback(pWrapperData->m_hSession, pData->m_nErrorStatus,
				pWrapperData->m_pFetchUserData);
		}
		else
		{
			switch(pData->m_eResult)
			{
			case E_ASMLIB_FETCH_RESULT_SUCCESS:
			case E_ASMLIB_FETCH_RESULT_STOPPED:
			case E_ASMLIB_FETCH_RESULT_ERROR:
				if (pData->m_eResult==E_ASMLIB_FETCH_RESULT_ERROR)
				{
					status=ASMLIB_PLAYLIST_INTERNAL_HandlePlaybackException(pWrapperData->m_hSession);
					ASM_ERR_OK_GO(status);

					ASM_LOG_LOW_REPORT_0("set session error state"); 

					/* keep session error state for future requests */
					status = ASMLIB_MPL_API_SetExceptionState(pData->m_hSession, E_ASMLIB_SESSION_EXCEPTION_TYPE_MDI);
					ASM_ERR_OK_GO(status);
				}
				if(pWrapperData->m_eType == E_ASMLIB_FETCH_TYPE_BY_POSITION)
				{
					status = ASMLIB_PLAYLIST_INTERNAL_GetEntryIDByPosition(pWrapperData->m_hSession,
						pWrapperData->m_nPosition, false, false, &nEntryID);

					if(SYSTEM_STATUS_IS_OK(status)) 
					{
						if(pWrapperData->m_pfnFetchCallback != NULL)
						{
							pWrapperData->m_pfnFetchCallback(pWrapperData->m_hSession, 
								E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE, ASM_COMMON_PLAYLIST_STATUS_OK,
								nEntryID, pWrapperData->m_pFetchUserData);
						}
					}
					else
					{
						if(pWrapperData->m_pfnFetchCallback != NULL)
						{
							pWrapperData->m_pfnFetchCallback(pWrapperData->m_hSession, 
								E_ASM_COMMON_PLAYLIST_FETCH_STATUS_ERROR, status, 
								ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, pWrapperData->m_pFetchUserData);
						}
					}
				}
				else
				{
					if(pWrapperData->m_eDirection == E_ASMLIB_FETCH_DIRECTION_FORWARD)
					{
						status = ASMLIB_PLAYLIST_GetNextTransition(pWrapperData->m_hSession,
							pWrapperData->m_nEntryID, &bTrasitionIsValid,&transition);
					}
					else
					{
						status = ASMLIB_PLAYLIST_GetPrevTransition(pWrapperData->m_hSession,
							pWrapperData->m_nEntryID, &bTrasitionIsValid,&transition);
					}

					if(SYSTEM_STATUS_IS_OK(status))
					{
						if(pWrapperData->m_pfnFetchCallback != NULL)
						{
							if (bTrasitionIsValid == false)
							{
								pWrapperData->m_pfnFetchCallback(pWrapperData->m_hSession, 
									E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE, ASM_COMMON_PLAYLIST_STATUS_OK,
									pWrapperData->m_nEntryID, pWrapperData->m_pFetchUserData);
							}
							else
							{
								pWrapperData->m_pfnFetchCallback(pWrapperData->m_hSession, 
									E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE, ASM_COMMON_PLAYLIST_STATUS_OK,
									pWrapperData->m_nEntryID, pWrapperData->m_pFetchUserData);
							}
						}
					}
					else
					{
						if(pWrapperData->m_pfnFetchCallback != NULL)
						{
							pWrapperData->m_pfnFetchCallback(pWrapperData->m_hSession, 
								E_ASM_COMMON_PLAYLIST_FETCH_STATUS_ERROR, status, 
								ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, pWrapperData->m_pFetchUserData);
						}
					}
				}

				status = ASM_COMMON_PLAYLIST_STATUS_OK;
				break;
			case E_ASMLIB_FETCH_RESULT_DATA_NOT_AVAILABLE:
				if(pWrapperData->m_pfnFetchCallback != NULL)
				{
					pWrapperData->m_pfnFetchCallback(pWrapperData->m_hSession, 
						E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE, ASM_COMMON_PLAYLIST_STATUS_OK, 
						pWrapperData->m_nEntryID, pWrapperData->m_pFetchUserData);
				}
				break;
			default:
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
				break;
			}
		}

		ASM_ERR_OK_GO(status);
	}
	else
	{
		ASM_ERR_OK_GO(status);

		if (pLookAhead->m_pfnStopCallback != NULL)
		{
			ASM_LOG_MIL_DYNAMIC_STOP_LOOKAHEAD_MODE(pLookAhead->m_hSession);

			pLookAhead->m_pfnStopCallback(pLookAhead->m_hSession, pData->m_nErrorStatus, 
				pLookAhead->m_pStopClbkUserData);

			ASMLIB_FETCH_LOOK_AHEAD_Init(pLookAhead);
		}
		else
		{
			switch(pData->m_eResult)
			{
			case E_ASMLIB_FETCH_RESULT_CANCELED:
				ASM_ERR_CHECK_RAISE(pLookAhead->m_bCancelRequested == true, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);
				pLookAhead->m_bCancelRequested = false;

				if(pLookAhead->m_nRequestedEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
				{
					pLookAhead->m_nCurrentEntryID = pLookAhead->m_nRequestedEntryID;
					pLookAhead->m_eCurrentDirection = pLookAhead->m_eRequestedDirection;
					pLookAhead->m_nRequestedEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
					pLookAhead->m_eRequestedDirection = E_ASMLIB_FETCH_DIRECTION_INVALID;

					status = ASMLIB_FETCH_SESSION_Create(pLookAhead->m_hSession, 
						E_ASMLIB_FETCH_TYPE_BY_ENTRY, i64zero,pLookAhead->m_nCurrentEntryID, 
						pLookAhead->m_eCurrentDirection, true);
				}
				else
				{
					status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
					ASM_ERR_OK_GO(status);
				}
				break;
			case E_ASMLIB_FETCH_RESULT_SUCCESS:
			case E_ASMLIB_FETCH_RESULT_STOPPED:
				ASMLIB_FETCH_LOOK_AHEAD_Init(pLookAhead);
				break;
			case E_ASMLIB_FETCH_RESULT_ERROR:
				 /* error may be recoverable, do not init lookahead  */
				ASM_LOG_LOW_REPORT_0("error occured, may recover ");
				break;
			case E_ASMLIB_FETCH_RESULT_DATA_NOT_AVAILABLE:
				ASM_LOG_WARNING_0("Allow E_ASMLIB_FETCH_RESULT_DATA_NOT_AVAILABLE - next is NULL - there isn't one");
				ASMLIB_FETCH_LOOK_AHEAD_Init(pLookAhead);
				break;

			default:
				ASMLIB_FETCH_LOOK_AHEAD_Init(pLookAhead);
				status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				break;
			}
			ASM_ERR_OK_GO(status);
		}
	}

ASM_EXIT_POINT
	if(pWrapperData != NULL)
	{
		ASMLIB_FETCH_WRAPPER_DATA_Init(pWrapperData);
	}
	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_Create(ASM_COMMON_SESSION_HANDLE hSession,
												 ASMLIB_FETCH_TYPE eFetchType,
												 xint64_t nPosition,
												 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
												 ASMLIB_FETCH_DIRECTION eDirection,
												 bool bMonitoring)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH* pFetch = NULL;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_Create");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_FETCH_SESSION_FindBySession(hSession, &pFetch);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}

	ASM_ERR_CHECK_RAISE(pFetch == NULL, status, ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS);

	for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
	{
		if(AsmlibFetches[i].m_hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			pFetch = &(AsmlibFetches[i]);
			break;
		}
	}

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL);

	ASMLIB_FETCH_SESSION_Init(pFetch);

	pFetch->m_hSession = hSession;
	pFetch->m_eType = eFetchType;
	pFetch->m_nPosition = nPosition;
	pFetch->m_nEntryID = nEntryID;
	pFetch->m_eDirection = eDirection;
	pFetch->m_bMonitoring = bMonitoring;

    if (eFetchType==E_ASMLIB_FETCH_TYPE_BY_ENTRY)
    {
        status = ASMLIB_FETCH_SESSION_UpdateFetchToNextPartEnd(pFetch, nEntryID);
        ASM_ERR_OK_GO(status);
    }		

	if(pFetch->m_bFetchStopped == true)
	{
		status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_STOPPED, 
			&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
	}
	else
	{
		status = ASMLIB_FETCH_SESSION_CallNextRequest(pFetch);
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_Cancel(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH* pFetch = NULL;
	bool bCanceled = false; 
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_Cancel");
    
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status=ASMLIB_FETCH_SESSION_FindBySession(hSession, &pFetch);
	/* ASM_ERR_OK_GO(status); */
	
	/* NGDEV - 77803 Stability Issue. commenting failure in stage, because the chances of fetch cancel failure is possible if fetch is completed by other threds.  
	    So we should aasume there are no entries and go ahead with HALT request required for set position call 
	*/
	if (pFetch==NULL)
	{
		ASM_LOG_WARNING_0("No active fetch exists!");
	}
	else
	{
		if(pFetch->m_bCanceled == false)
		{
			pFetch->m_bCanceled = true;

			/* cancel active requests */
			for(i=0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
			{
				if(pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
				{
					if(pFetch->m_pRequests[i].m_eFetchStatus == E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL)
					{
						status = ASMLIB_SD_FetchCancel(pFetch->m_hSession, pFetch->m_pRequests[i].m_hRequest);
						ASM_ERR_OK_GO(status);

						bCanceled = true;
					}
				}
			}

			if(bCanceled == false)
			{
				if(pFetch->m_eResult != E_ASMLIB_FETCH_RESULT_ERROR)
				{
					pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_CANCELED;
				}

				status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_STOPPED, 
											&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
				ASM_ERR_OK_GO(status);
			}
        	}
		else
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			ASM_ERR_OK_GO(status);
		}
	}

	ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleRequestAnswer(ASMLIB_FETCH_RAW_DATA* pPayload)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH* pFetch = NULL;
	ASMLIB_FETCH_REQUEST* pFetchRequest = NULL;
	ASMLIB_SO_SPOT_ID nSpotID = ASMLIB_SO_SPOT_ID_INVALID;
	uint32_t i = 0U;
	bool bFetchCompleted = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_HandleRequestAnswer");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pPayload != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_SESSION_FindRequestByHandle(pPayload->m_hRequest, &pFetch, &pFetchRequest);
	ASM_ERR_OK_GO(status);

	if((pFetch->m_bCanceled == false) && (pFetch->m_eResult != E_ASMLIB_FETCH_RESULT_ERROR))
	{
		status = ASMLIB_FETCH_REQUEST_ProcessRequestAnswer(pFetch->m_hSession, pFetchRequest, pPayload, &nSpotID);
		ASM_ERR_OK_GO(status);

		/* update all regions with the spot */
		if(nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
		{
			for(i=0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
			{
				if(pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
				{
					status = ASMLIB_FETCH_REQUEST_UpdateRegionsState(pFetch->m_hSession,
						&(pFetch->m_pRequests[i]), nSpotID);
				}
			}
		}

		pFetch->m_hLastMetadataID = pPayload->m_hMetadataID;

		status = ASMLIB_FETCH_SESSION_HandleDataAvailable(pFetch);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SD_FreeEvent(pPayload->m_pPlaybackEventData);
		pPayload->m_pPlaybackEventData = NULL;
		ASM_ERR_OK_GO(status);

		status = ASMLIB_FETCH_SESSION_CompleteFetch(pFetch, &bFetchCompleted);
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT

	if((!SYSTEM_STATUS_IS_OK(status)) && (pFetch != NULL))
	{
		(void)ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED, 
			&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
	}

	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleRequestCompletion(const ASMLIB_FETCH_REQUEST_COMPLETION_DATA* pCompletionData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH* pFetch = NULL;
	ASMLIB_FETCH_REQUEST* pFetchRequest = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_HandleRequestCompletion");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pCompletionData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_SESSION_FindRequestByHandle(pCompletionData->m_hRequest, &pFetch, &pFetchRequest);
	ASM_ERR_OK_GO(status);

	pFetchRequest->m_eFetchStatus = pCompletionData->m_nRequestStatus;

	switch(pFetchRequest->m_eFetchStatus)
	{
	case E_ASMLIB_SD_FETCH_REQUEST_STATUS_ERROR:
		if(pFetch->m_eResult != E_ASMLIB_FETCH_RESULT_ERROR)
		{
			pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_ERROR;
			pFetch->m_nErrorStatus = pCompletionData->m_nStatus;
		}

		/* update error case at session level */

		break;
	case E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED:
		if(pFetch->m_eResult != E_ASMLIB_FETCH_RESULT_ERROR)
		{
			if(pFetch->m_bCanceled == false)
			{
				pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_ERROR;
				pFetch->m_nErrorStatus = ASM_COMMON_PLAYLIST_STATUS_FAILURE; /*unexpected cancel error*/
			}
			else
			{
				pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_CANCELED;
			}
		}
		break;
	case E_ASMLIB_SD_FETCH_REQUEST_STATUS_COMPLETED:
		if(pFetch->m_bCanceled == true)
		{
			pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_CANCELED;
		}
		break;
	case E_ASMLIB_SD_FETCH_REQUEST_STATUS_DATA_NOT_AVAILABLE:
		if(pFetch->m_eResult != E_ASMLIB_FETCH_RESULT_ERROR)
		{
			if(pFetch->m_bCanceled == true)
			{
				pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_CANCELED;
			}
			else
			{
                pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_DATA_NOT_AVAILABLE;
			}
		}
		break;
	default:
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
		break;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_SESSION_HandleDataAvailable(pFetch);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT

	if((!SYSTEM_STATUS_IS_OK(status)) && (pFetch != NULL))
	{
		(void)ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED, 
			&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
	}

	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleErrorOccured(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_FETCH* pFetch = NULL;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_HandleErrorOccured");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_SESSION_FindBySession(hSession, &pFetch);
	ASM_ERR_OK_GO(status);

	if(pFetch->m_eResult != E_ASMLIB_FETCH_RESULT_ERROR)
	{
		pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_ERROR;
		pFetch->m_nErrorStatus = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}

	for(i=0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
	{
		if(pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
		{
			if(pFetch->m_pRequests[i].m_eFetchStatus == E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL)
			{
				status = ASMLIB_SD_FetchCancel(pFetch->m_hSession, pFetch->m_pRequests[i].m_hRequest);
			}
		}
	}

	status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_STOPPED, 
		&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}

	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleFetchStopped(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	bool bFetchCompleted = false;
	ASMLIB_FETCH* pFetch = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_HandleFetchStopped");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_SESSION_FindBySession(hSession, &pFetch);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_SESSION_CompleteFetch(pFetch, &bFetchCompleted);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}

	if((!SYSTEM_STATUS_IS_OK(status)) && (hSession != ASM_COMMON_SESSION_HANDLE_INVALID))
	{
		(void)ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED, 
			&(hSession), sizeof(hSession));
	}

	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_GetNextRequestToProcess(ASMLIB_FETCH* pFetch, 
																  ASMLIB_FETCH_REQUEST* pPrevRequest, 
																  bool bPrevRequestProcessed,
																  ASMLIB_FETCH_REQUEST** ppProcessRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bNextRequest = false;
	uint32_t num = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_GetNextRequestToProcess");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppProcessRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppProcessRequest = NULL;

	if(pPrevRequest == NULL)
	{
		status = ASMLIB_FETCH_SESSION_FindEarliestRequest(pFetch, ppProcessRequest);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
		}
	}
	else
	{
		if(bPrevRequestProcessed == true)
		{
			status = ASMLIB_FETCH_REQUEST_GetNumProcessedRegions(pPrevRequest, &num);
			ASM_ERR_OK_GO(status);

			if(num >= ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST)
			{
				bNextRequest = true;
			}
			else
			{
				*ppProcessRequest = pPrevRequest;
			}	
		}
		else
		{
			bNextRequest = true;
		}

		while (bNextRequest == true)
		{
			*ppProcessRequest = NULL;
			status = ASMLIB_FETCH_SESSION_FindNextRequest(pFetch, pPrevRequest, ppProcessRequest);
			if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
			}

			if(*ppProcessRequest != NULL)
			{
				status = ASMLIB_FETCH_REQUEST_GetNumProcessedRegions((*ppProcessRequest), &num);
				ASM_ERR_OK_GO(status);

				if(num == 0U)
				{
					*ppProcessRequest = NULL;
					bNextRequest = false;
				}
				else
				{
					if((num > 0U) && (num < ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST))
					{
						bNextRequest = false;
					}
					else /*(num >= ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST)*/
					{
						pPrevRequest = *ppProcessRequest;
					}
				}
			}
			else
			{
				bNextRequest = false;
			}
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_CheckRequestProcessed(ASMLIB_FETCH* pFetch, 
																ASMLIB_FETCH_REQUEST* pProcessedRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bProcessed = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_CheckRequestProcessed");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pProcessedRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if((pFetch->m_bTargetCompleted == false) && (pFetch->m_pTargetRequest == pProcessedRequest))
	{
		status = ASMLIB_FETCH_REQUEST_IsTargetProcessed(pFetch->m_pTargetRequest, 
			&(pFetch->m_bTargetCompleted));
		ASM_ERR_OK_GO(status);

		if(pFetch->m_bTargetCompleted == true)
		{
			pFetch->m_pTargetRequest = NULL;
		}
	}

	if(pProcessedRequest->m_eFetchStatus == E_ASMLIB_SD_FETCH_REQUEST_STATUS_COMPLETED)
	{
		status = ASMLIB_FETCH_REQUEST_IsProcessed(pProcessedRequest, &bProcessed);
		ASM_ERR_OK_GO(status);

		if(bProcessed == true)
		{
			ASMLIB_FETCH_REQUEST_Init(pProcessedRequest);
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleDataAvailable(ASMLIB_FETCH* pFetch)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_REQUEST* pPrevRequest = NULL;
	ASMLIB_FETCH_REQUEST* pProcessRequest = NULL;
	ASMLIB_FETCH_REGION_DESRIPTOR* pProcessedRegion = NULL;
	bool bFetchCompleted = false;
	bool bRequest = false;
	bool bRegionProcessed = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_HandleDataAvailable");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_FETCH_SESSION_GetNextRequestToProcess(pFetch, pPrevRequest, bRegionProcessed,&pProcessRequest);
	ASM_ERR_OK_GO(status);

	while(pProcessRequest != NULL)
	{
		ASM_LOG_LOW_REPORT_1("proccesing next request h %d ", pProcessRequest->m_hRequest ); 

		pProcessedRegion = NULL;

		status = ASMLIB_FETCH_REQUEST_ProcessNextRegion(pFetch->m_hSession, pProcessRequest, &pProcessedRegion);
		ASM_ERR_OK_GO(status);

		if(pProcessedRegion != NULL)
		{
			bRegionProcessed = true;

			if(pProcessedRegion->m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
			{
				for(i=0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
				{
					if(pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
					{
						status = ASMLIB_FETCH_REQUEST_MarkProcessedRegions(&(pFetch->m_pRequests[i]), 
							pProcessedRegion->m_nSpotID);
						ASM_ERR_OK_GO(status);
					}
				}
			}
		}
		else
		{
			bRegionProcessed = false;
		}

		pPrevRequest = pProcessRequest;
		status = ASMLIB_FETCH_SESSION_GetNextRequestToProcess(pFetch, pPrevRequest, 
			bRegionProcessed,&pProcessRequest);
		ASM_ERR_OK_GO(status);

		status =  ASMLIB_FETCH_SESSION_CheckRequestProcessed(pFetch, pPrevRequest);
		ASM_ERR_OK_GO(status);
	}

	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}
	ASM_ERR_OK_GO(status);


	status = ASMLIB_FETCH_SESSION_CompleteFetch(pFetch, &bFetchCompleted);
	ASM_ERR_OK_GO(status);

	if(bFetchCompleted == false)
	{
		/* Call next fetch request if required */
		status = ASMLIB_FETCH_SESSION_PrepareNextRequest(pFetch, &bRequest);
		ASM_ERR_OK_GO(status);

		if(bRequest == true)
		{
			status = ASMLIB_FETCH_SESSION_CallNextRequest(pFetch);
			ASM_ERR_OK_GO(status);
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_CompleteFetch(ASMLIB_FETCH* pFetch, bool* pbFetchCompleted)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_REQUEST* pEarliestRequest = NULL;
	ASMLIB_FETCH_REQUEST* pLatestRequest = NULL;
	bool bExistingRequest = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_CompleteFetch");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbFetchCompleted != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pbFetchCompleted = false;

	if(pFetch->m_bFetchStopped == true)
	{
		for(i=0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
		{
			if(pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
			{
				bExistingRequest = true;
				break;
			}
		}
	}

	if((pFetch->m_bTargetCompleted == true) || /* We can complete the fetch if the Target request is completed */
		(pFetch->m_eResult == E_ASMLIB_FETCH_RESULT_DATA_NOT_AVAILABLE) || /* If request data is not available */
		(pFetch->m_eResult == E_ASMLIB_FETCH_RESULT_ERROR) || /* If an error in the fetch occured */
		(pFetch->m_eResult == E_ASMLIB_FETCH_RESULT_CANCELED) || /* If the request was cancelled */
		/* In the case of monitoring we can stop the monitoring if the fetch reached BOF (fetch stopped) 
		and there are not existing active requests */
		((pFetch->m_bFetchStopped == true) && (bExistingRequest == false)))
	{
		status = ASMLIB_FETCH_SESSION_FindLatestRequest(pFetch, &pLatestRequest);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
		}
		ASM_ERR_OK_GO(status);

		if((pLatestRequest == NULL) ||
			(pLatestRequest->m_eFetchStatus != E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL))
		{
			*pbFetchCompleted = true;
			do
			{
				pEarliestRequest = NULL;

				status = ASMLIB_FETCH_SESSION_FindEarliestRequest(pFetch, &pEarliestRequest);
				if(SYSTEM_STATUS_IS_OK(status))
				{
					if(pEarliestRequest->m_eFetchStatus != E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL)
					{
						status = ASMLIB_FETCH_REQUEST_ReleaseRegions(pFetch->m_hSession, pEarliestRequest);

						ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

						if(SYSTEM_STATUS_IS_OK(temp_status))
						{
							temp_status = status;
						}

						ASMLIB_FETCH_REQUEST_Init(pEarliestRequest);
					}
					else
					{
						*pbFetchCompleted = false;
						break;
					}
				}
			}
			while(pEarliestRequest != NULL);

			if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
			}
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}
	}

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_ERROR;
		pFetch->m_nErrorStatus = status;

		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}

	if(*pbFetchCompleted == true)
	{
		if(pFetch->m_eResult == E_ASMLIB_FETCH_RESULT_NONE)
		{
			if(pFetch->m_bFetchStopped == true)
			{
				pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_STOPPED;
			}
			else
			{
				pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_SUCCESS;
			}
		}
		status = ASMLIB_FETCH_SESSION_NotifyResult(pFetch);
		ASM_ERR_OK_GO(status);

		ASMLIB_FETCH_SESSION_Init(pFetch);
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_NotifyResult(const ASMLIB_FETCH* pFetch)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_COMPLETION_DATA data;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_NotifyResult");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	data.m_hSession = pFetch->m_hSession;
	data.m_eResult = pFetch->m_eResult;
	data.m_nErrorStatus = pFetch->m_nErrorStatus;

	status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_COMPLETION, 
		&data, sizeof(data));

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleContentReady(const ASMLIB_DATA_STORED_MSG* pData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER] = {0};
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i = 0U;
	uint32_t j = 0U;
	ASMLIB_FETCH* pFetch = NULL;
	bool bFound = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_HandleContentReady");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pData->m_hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pData->m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_Fetch_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessions(pData->m_hSharedSession, phSessions, &nSessionsNumber);
	ASM_ERR_OK_GO(status);

	for(i=0U; i<nSessionsNumber; i++)
	{
		pFetch = NULL;
		status = ASMLIB_FETCH_SESSION_FindBySession(phSessions[i], &pFetch);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
			continue; /*lint !e960 continue statement here will create a better coding structure than without it*/
		}
		ASM_ERR_OK_GO(status);

		/* pFetch cannot be NULL here */
		if(pFetch != NULL)
		{
			/* currently we do not expect that there can be more then 1 shared session with active fetching, 
			so we need to add here some protection for future possibility to that */
			if(bFound == true)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				ASM_ERR_OK_GO(status);
				break;
			}
			else
			{
				bFound = true;
			}

			for(j=0U; j<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; j++)
			{
				if(pFetch->m_pRequests[j].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
				{
					ASM_LOG_LOW_REPORT_3("check for update on request %d <h:%d serial:%d >",
						i, pFetch->m_pRequests[j].m_hRequest, pFetch->m_pRequests[j].m_nSequentialNumber); 

					status = ASMLIB_FETCH_REQUEST_UpdateRegionsState(phSessions[i], 
						&(pFetch->m_pRequests[j]), pData->m_nSpotID);
					ASM_ERR_OK_GO(status);
				}
			}

			status = ASMLIB_FETCH_SESSION_HandleDataAvailable(pFetch);
			ASM_ERR_OK_GO(status);
		}
	}

	ASM_EXIT_POINT
 
	/* do not send error in case the content is not relevant anymore (probably already processed) */
	if((!SYSTEM_STATUS_IS_OK(status)) && (pFetch != NULL) && (status != ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND) )
	{
		(void)ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED, 
			&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
	}

	(void)ASMLIB_Fetch_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_PrepareNextRequest(ASMLIB_FETCH* pFetch, 
															 bool* pbRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	bool bFound = false;
	ASMLIB_FETCH_REQUEST* pLatestRequest = NULL;
	ASM_COMMON_PLAYLIST_ENTRY_ID nConnectedEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_PrepareNextRequest");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pbRequest = false;

	if(pFetch->m_hLastMetadataID != ASMLIB_METADATA_INDEX_INVALID)
	{
		for(i=0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
		{
			if(pFetch->m_pRequests[i].m_hRequest == ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
			{
				bFound = true;
				break;
			}
		}

		if(bFound == true)
		{
			status = ASMLIB_FETCH_SESSION_FindLatestRequest(pFetch, &pLatestRequest);
			if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
			}
			ASM_ERR_OK_GO(status);

			if((pLatestRequest == NULL) || (pLatestRequest->m_eFetchStatus == E_ASMLIB_SD_FETCH_REQUEST_STATUS_COMPLETED))
			{
				if(pFetch->m_eType !=  E_ASMLIB_FETCH_TYPE_BY_POSITION)
				{
					status = ASMLIB_FETCH_SESSION_HandleExistingEntry(pFetch, &nConnectedEntryID);
					ASM_ERR_OK_GO(status);

					if(nConnectedEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
					{
						status = ASMLIB_FETCH_SESSION_UpdateFetchToNextPartEnd(pFetch, nConnectedEntryID);
						ASM_ERR_OK_GO(status);
					}
				}

				if(pFetch->m_bFetchStopped == false)
				{
					status = ASMLIB_FETCH_SESSION_UpdateStatus(pFetch);
					ASM_ERR_OK_GO(status);

					if(pFetch->m_bFetchStopped == true)
					{
						status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_STOPPED, 
							&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
					}
					else
					{
						status = ASMLIB_FETCH_SESSION_IsRequestNeeded(pFetch, pbRequest);
						ASM_ERR_OK_GO(status);
						ASM_LOG_LOW_REPORT_1("next request needed? %d ", *pbRequest); 
					}
				}

			}
		}
	}
ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_HandleExistingEntry(const ASMLIB_FETCH* pFetch, 
															  ASM_COMMON_PLAYLIST_ENTRY_ID* pnConnectedEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID nNeighborEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_HandleExistingEntry");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnConnectedEntryID != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if(pFetch->m_hLastMetadataID == ASMLIB_METADATA_INDEX_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	*pnConnectedEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	if(pFetch->m_eDirection == E_ASMLIB_FETCH_DIRECTION_FORWARD)
	{
		/* find latest entry first */
		status = ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID(pFetch->m_hSession, 
			pFetch->m_hLastMetadataID, false, &nEntryID);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
			ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
		}
		ASM_ERR_OK_GO(status);

		status = ASMLIB_PLAYLIST_INTERNAL_GetNextEntryID(pFetch->m_hSession, nEntryID, &nNeighborEntryID);
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
			ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
		}
		ASM_ERR_OK_GO(status);
	}
	else 
	{
		if(pFetch->m_eDirection == E_ASMLIB_FETCH_DIRECTION_BACKWARD)
		{
		/* find earliest entry first */
			status = ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID(pFetch->m_hSession, 
				pFetch->m_hLastMetadataID, true, &nEntryID);
			if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
				ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
			}
			ASM_ERR_OK_GO(status);

			status = ASMLIB_PLAYLIST_INTERNAL_GetPrevEntryID(pFetch->m_hSession, nEntryID, &nNeighborEntryID);
			if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
			{
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
				ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
			}
			ASM_ERR_OK_GO(status);
		}
		else
		{
			/* is it possible to reach this point with current direction??? */
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}
	}

	*pnConnectedEntryID = nNeighborEntryID;

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_UpdateFetchToNextPartEnd(ASMLIB_FETCH* pFetch, 
																   ASM_COMMON_PLAYLIST_ENTRY_ID nConnectedEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID nNeighborEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASMLIB_PLAYLIST_INTERNAL_INFO info;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_UpdateFetchToNextPartEnd");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nConnectedEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pFetch->m_eType != E_ASMLIB_FETCH_TYPE_BY_POSITION, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	nCurrentEntryID = nConnectedEntryID;
	while (SYSTEM_STATUS_IS_OK(status))
	{
		if(pFetch->m_eDirection == E_ASMLIB_FETCH_DIRECTION_BACKWARD)
		{
			status = ASMLIB_PLAYLIST_INTERNAL_GetPrevEntryID(pFetch->m_hSession, nCurrentEntryID, &nNeighborEntryID);
		}
		else /* forward or current(which is not expected here) */
		{
			status = ASMLIB_PLAYLIST_INTERNAL_GetNextEntryID(pFetch->m_hSession, nCurrentEntryID, &nNeighborEntryID);
		}

		if(SYSTEM_STATUS_IS_OK(status))
		{
			nCurrentEntryID = nNeighborEntryID;
		}
	}
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PLAYLIST_INTERNAL_GetInfo(pFetch->m_hSession, nCurrentEntryID, &info);
	ASM_ERR_OK_GO(status);

	if((info.m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF) ||
	   info.m_isGAP) 
	{
		ASM_LOG_LOW_REPORT_1("fetch stopped by bof or GC hole gap (m_isGAP %d)", info.m_isGAP);
		pFetch->m_bFetchStopped = true;
	}
	else
	{
		/* if found then define this Entry as starting one */
		pFetch->m_nEntryID = nCurrentEntryID;
		/* LastMetadataID should be set as invalid - needed for CallNextRequest to choose the right first hSourceMetadataID */
		pFetch->m_hLastMetadataID = ASMLIB_METADATA_INDEX_INVALID;
		/* TODO: In the case the entry was created by Live Viewing there can be case when the Metadata ID does not exist. 
		Then The CallNextRequest function should request FetchByPositionFirst... */

	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_UpdateStatus(ASMLIB_FETCH* pFetch)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SO_SPOT_ID nSpotID = ASMLIB_SO_SPOT_ID_INVALID;
	ASMLIB_SO_SPOT_INFO info;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASMLIB_PLAYLIST_INTERNAL_INFO entry_info;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_UpdateStatus");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if((pFetch->m_bFetchStopped == false) && (pFetch->m_hLastMetadataID != ASMLIB_METADATA_INDEX_INVALID))
	{
		status = ASMLIB_MPL_API_GetSharedSessionHandle(pFetch->m_hSession,&hSharedSession);
		ASM_ERR_OK_GO(status);

		/* fetch can be stopped only backwards by BOF (there is no EOF for forward stop) 
		and can be stopped also forward by GC hole */
		if((pFetch->m_eDirection == E_ASMLIB_FETCH_DIRECTION_BACKWARD) ||
			(pFetch->m_eDirection == E_ASMLIB_FETCH_DIRECTION_FORWARD))
		{
			status = ASMLIB_SO_FindSpotByMetadataID(hSharedSession, pFetch->m_hLastMetadataID, false, &nSpotID);
			if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
			{
				/* the spot can be already processed */
				status = ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID(pFetch->m_hSession, 
						pFetch->m_hLastMetadataID, true, &nEntryID);
				/* here we do not expect to receve not found already, so exit if there is an error */
				ASM_ERR_OK_GO(status);

				memset(&entry_info, 0, sizeof(entry_info));

				status = ASMLIB_PLAYLIST_INTERNAL_GetInfo(pFetch->m_hSession, nEntryID, &entry_info);
				ASM_ERR_OK_GO(status);

				if( (entry_info.m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF) ||
				     entry_info.m_isGAP )
				{
					ASM_LOG_LOW_REPORT_1("fetch stopped by bof or GC hole gap entry (m_isGAP %d)", entry_info.m_isGAP);
					pFetch->m_bFetchStopped = true;
				}
			}
			else
			{
				ASM_ERR_OK_GO(status);
				
				memset((void*)(&info), 0, sizeof(info));
				status = ASMLIB_SO_GetSpotInfo(hSharedSession, nSpotID, &info);
				ASM_ERR_OK_GO(status);

				if((info.m_eType == E_ASMLIB_SD_REGION_TYPE_BOF) || 
				   (info.m_eType == E_ASMLIB_SD_REGION_TYPE_UNKNOWN))
				{
					ASM_LOG_LOW_REPORT_1("fetch stopped by bof or GC hole gap, spot type %d", info.m_eType);
					pFetch->m_bFetchStopped = true;
				}
			}
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_IsRequestNeeded(const ASMLIB_FETCH* pFetch, 
														  bool* pbRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bMissing = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_IsRequestNeeded");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pbRequest = false;

	if((pFetch->m_bCanceled == false) && (pFetch->m_bFetchStopped == false) && 
		(pFetch->m_eResult == E_ASMLIB_FETCH_RESULT_NONE))
	{
		if(pFetch->m_bMonitoring == true)
		{
			*pbRequest = true;
		}
		else
		{
			if(pFetch->m_bTargetCompleted == false)
			{
				if(pFetch->m_pTargetRequest == NULL)
				{
					status = ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA;
					ASM_ERR_OK_GO(status);
				}

				status = ASMLIB_FETCH_REQUEST_TargetBoundariesDataMissing(pFetch->m_pTargetRequest, &bMissing);
				ASM_ERR_OK_GO(status);

				if(bMissing == true)
				{
					*pbRequest = true;
				}
			}
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Fetch_Lock(bool *pbLocked)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Fetch_Lock");

	*pbLocked = false;

	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMUTIL_THR_MutexLock(&ASMLIB_Fetch_Mutex);
	}

	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = true;
	}

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Fetch_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Fetch_Unlock");

	if((SYSTEM_STATUS_IS_OK(status))&&(true == *pbLocked))
	{
		status = SYSTEMUTIL_THR_MutexUnlock(&ASMLIB_Fetch_Mutex);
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
static void ASMLIB_FETCH_REGION_Init(ASMLIB_FETCH_REGION_DESRIPTOR* pFetchRegion)
{
	pFetchRegion->m_bProcessed = false;
	pFetchRegion->m_nSpotID = ASMLIB_SO_SPOT_ID_INVALID;
	pFetchRegion->m_bBoundaryIsMissing = false;
	pFetchRegion->m_bBoundaryIsNeeded = false;
	pFetchRegion->m_bContentIsReady = false;
	pFetchRegion->m_nTargetEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
}

/*===========================================================================*/
static bool ASMLIB_FETCH_REGION_IsFree(const ASMLIB_FETCH_REGION_DESRIPTOR* pFetchRegion)
{
	if ((pFetchRegion->m_nSpotID == ASMLIB_SO_SPOT_ID_INVALID) && 
		(pFetchRegion->m_nTargetEntryID == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID) &&
		(pFetchRegion->m_bProcessed == false))
	{
		return true;
	}
	else
	{
		return false;
	}
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REGION_ProcessRequestData(ASM_COMMON_SESSION_HANDLE hSession,
															ASMLIB_FETCH_RAW_DATA* pFetchRequestData,
															ASMLIB_FETCH_REGION_DESRIPTOR* pFetchRegion,
															bool bFirstRegion,
															ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder,
															xint64_t nLatestKnownStreamPosition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASMLIB_SO_SPOT_ID nSpotID = ASMLIB_SO_SPOT_ID_INVALID;
	bool bSearchFromStart = false;
	ASMLIB_PLAYLIST_INTERNAL_INFO entryInfo;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REGION_ProcessRequestData");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetchRequestData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_LOG_LOW_REPORT_6("request h %d, MetadataID %d, bFirstRegion %d, eOrder %d, nLatestKnownStreamPosition (%d,%u)",
		pFetchRequestData->m_hRequest, pFetchRequestData->m_hMetadataID,
		bFirstRegion, eOrder,
		xint64_t_high(&nLatestKnownStreamPosition), xint64_t_low(&nLatestKnownStreamPosition));

	ASM_ERR_CHECK_RAISE(pFetchRegion != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eOrder != E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eOrder != E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eOrder < E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_LAST, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if(((((uint32_t)(pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.event_type_mask)) & 
		(uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT) != 0U) &&
		(pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type != E_ASMLIB_SD_REGION_TYPE_SPOT))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
	}
	ASM_ERR_OK_GO(status);

	/* There can be two entries with the same metadata ID , so we need to choose the nearest to the interesting point. */
	if(bFirstRegion == true) 
	{
		if(eOrder == E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD)
		{
			bSearchFromStart = true;
		}
		else
		{
			bSearchFromStart = false;
		}
	}
	else
	{
		if(eOrder == E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD)
		{
			bSearchFromStart = false;
		}
		else
		{
			bSearchFromStart = true;
		}
	}

	/* search for an entry in the playlist with the same metadata id*/
	status = ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID(hSession, pFetchRequestData->m_hMetadataID, bSearchFromStart, &nEntryID);
	/* TODO: In the case when there is a backgroud recording and a Life viewing on a channel, 
	then SO will create entries without MetadataID (it can be changed to get MetadataID with IndexInfo).
	In such case already existing entries will not be found by the ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID function above.
	The CreateSpot function will return Already_Exists error, which should be handled appropriately then.*/

	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
		nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	}
	ASM_ERR_OK_GO(status);
	
	if(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
	{
		memset(&entryInfo, 0, sizeof(entryInfo));

		status = ASMLIB_PLAYLIST_INTERNAL_GetInfo(hSession, nEntryID, &entryInfo);
		ASM_ERR_OK_GO(status);

		/* if we found an entry with the same Metadata ID it still can be another side of the same transition point. 
		In such case we must create new spot, so check if the found EntryID is the same with the requested one. 
		Entry is NOT same if data request is related to Spot and MatchID is NOT equal or if data request type 
		is NOT spot and the found entry type is different. */
		if(!(((ASMLIB_FETCH_UTIL_IsEqualType(pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type, entryInfo.m_eType, entryInfo.m_isGAP) == false) &&
			
			((pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type != E_ASMLIB_SD_REGION_TYPE_SPOT) &&
			  (pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type != E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT))) ||

              ((pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) &&
              (pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.match_id != entryInfo.m_nMatchID)) ||

			(((pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SPOT) ||
			  (pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) ) && 
			(pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.match_id != entryInfo.m_nMatchID))))
		{
			pFetchRegion->m_nTargetEntryID = nEntryID;

			ASM_LOG_LOW_REPORT_1("An entry ID = %d already exists with the data corresponding to the request data!", nEntryID);

			if(pFetchRequestData->m_pPlaybackEventData->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_MAIN)
			{
				status = ASMLIB_PLAYLIST_INTERNAL_UpdateLatestKnownPosition(hSession, nEntryID, nLatestKnownStreamPosition);
				ASM_ERR_OK_GO(status);
			}

			status = ASMLIB_SD_FreeEvent(pFetchRequestData->m_pPlaybackEventData);
			pFetchRequestData->m_pPlaybackEventData = NULL;
			ASM_ERR_OK_GO(status);
		}
	}

	if(pFetchRegion->m_nTargetEntryID == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
	{
		/* The function will start Rules evaluation automatically if exists in the data. 
		This function should search internally spots with the same MatchID/MetadataID with 
		appropriate point (for non-spots) if exists and add this information to the spot. 
		Spot can has other point information in such case or it can be created by STREAM source, 
		then it should be converted to Request driven as well.*/
		status = ASMLIB_SO_CreateSpot(hSession, pFetchRequestData->m_hMetadataID, 
			pFetchRequestData->m_pPlaybackEventData, nLatestKnownStreamPosition, &nSpotID);

		/* TODO: In the case when there is a backgroud recording and a Life viewing on a channel, 
		then SO will create entries without MetadataID (it can be changed to get MetadataID with IndexInfo).
		In such case already existing entries will not be found by the ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID function above.
		The CreateSpot function will return Already_Exists error, which should be handled appropriately then.*/


		
        if (status == ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS)
        {
            /* entry with same match id already exists 
            This is a case of GC hole, same point gets different metadataIDs
            when reaching after end of segment */
            ASM_LOG_LOW_REPORT_0("entry already exists with corresponding data ");
            /* Note that ASMLIB_SO_CreateSpot would have already freed m_pPlaybackEventData in this case */
            pFetchRequestData->m_pPlaybackEventData = NULL;
        }
        else 
        {		
            /* The event data is in the ownership of SO  from this point and can be deleted at 
            any point of time, so it should not be accesed from Fetch component anymore */
            pFetchRequestData->m_pPlaybackEventData = NULL;

            ASM_ERR_OK_GO(status);

            pFetchRegion->m_nSpotID = nSpotID;
            ASM_ERR_CHECK_RAISE(pFetchRegion->m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID, 
                status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);
        }
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REGION_UpdateState(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
													 ASMLIB_FETCH_REGION_DESRIPTOR* pRegion)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SO_SPOT_INFO info;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REGION_UpdateState");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pRegion != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if((pRegion->m_nTargetEntryID == ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID) && 
		(pRegion->m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID))
	{
        memset((void*)(&info), 0, sizeof(info));

        status = ASMLIB_SO_GetSpotInfo(hSharedSession, pRegion->m_nSpotID, &info);
        ASM_ERR_OK_GO(status);

        pRegion->m_bContentIsReady = info.m_bContentIsReady;
        pRegion->m_bBoundaryIsNeeded = info.m_bBoundaryIsNeeded;

        pRegion->m_bBoundaryIsMissing = true;
        if((info.m_StartPoint.m_bIndexIsSet == true) && 
            (info.m_EndPoint.m_bIndexIsSet == true))
        {
            ASM_LOG_LOW_REPORT_0("both start and end point indexes found set");
            pRegion->m_bBoundaryIsMissing = false;
        }

        ASM_LOG_LOW_REPORT_5("region of spotId %d, type %d ContentIsReady %d, bBoundaryIsNeeded %d, BoundaryIsMissing %d ", 
            pRegion->m_nSpotID, info.m_eType, pRegion->m_bContentIsReady, pRegion->m_bBoundaryIsNeeded, pRegion->m_bBoundaryIsMissing);

	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static bool ASMLIB_FETCH_REGION_IsReady(const ASMLIB_FETCH_REGION_DESRIPTOR* pRegion)
{
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REGION_IsReady");

	if((pRegion->m_bProcessed == false) && ((pRegion->m_nTargetEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID) || 
		((pRegion->m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID) && (pRegion->m_bContentIsReady == true) && 
		((pRegion->m_bBoundaryIsMissing == false) || (pRegion->m_bBoundaryIsNeeded == false)))))
	{
		return true;
	}
	else
	{
		return false;
	}
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REGION_Process(ASM_COMMON_SESSION_HANDLE hSession,
												 ASMLIB_FETCH_REGION_DESRIPTOR* pRegion,
												 ASMLIB_METADATA_INDEX hSourceMetadataID, 
												 ASMLIB_METADATA_INDEX hRequestMetadataID, 
												 bool bFirstRegion,
												 ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REGION_Process");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pRegion != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hRequestMetadataID != ASMLIB_METADATA_INDEX_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eOrder != E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eOrder < E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_LAST, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);
	
	if(pRegion->m_nTargetEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
	{

		status = ASMLIB_FETCH_REGION_HandleTargetEntry(hSession, pRegion, hSourceMetadataID, 
			hRequestMetadataID, bFirstRegion, eOrder);
		ASM_ERR_OK_GO(status);

		pRegion->m_bProcessed = true;
	}
	else 
	{
		if (pRegion->m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
		{
			if(ASMLIB_FETCH_REGION_IsReady(pRegion))
			{
				/* creates a new entry or updates a main entry and frees the Spot */
				status = ASMLIB_PLAYLIST_INTERNAL_ProcessRequestedSpot(hSharedSession, pRegion->m_nSpotID, hSourceMetadataID);
				ASM_ERR_OK_GO(status);

				pRegion->m_bProcessed = true;
			}
		}
		else
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}
	}
	
ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REGION_HandleTargetEntry(ASM_COMMON_SESSION_HANDLE hSession,
														   const ASMLIB_FETCH_REGION_DESRIPTOR* pRegion,
														   ASMLIB_METADATA_INDEX hSourceMetadataID, 
														   ASMLIB_METADATA_INDEX hRequestMetadataID, 
														   bool bFirstRegion,
														   ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASMLIB_PLAYLIST_INTERNAL_INFO sourceEntryInfo;
	ASMLIB_PLAYLIST_INTERNAL_INFO targetEntryInfo;
	bool bSourceStartPoint = false;
	bool bTargetStartPoint = false;
	ASMLIB_METADATA_INDEX hRelevantMetadataID = ASMLIB_METADATA_INDEX_INVALID;
	bool bSearchFromStart = false;
	bool bForwardDirection = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REGION_HandleTargetEntry");

	ASM_LOG_FN_ENTRY();

	/* we must to check if the spot must be merged with another one */
	if(hSourceMetadataID != ASMLIB_METADATA_INDEX_INVALID)
	{
		/* There can be two entries with the same metadata ID, so we need to choose the nearest to the interesting point. 
		In this case we will search the Source entry, so the search direction is opposite to the request search direction*/
		if(bFirstRegion == true) 
		{
			if(eOrder == E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD)
			{
				bSearchFromStart = false;
			}
			else
			{
				bSearchFromStart = true;
			}
			hRelevantMetadataID = hSourceMetadataID;
		}
		else
		{
			if(eOrder == E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD)
			{
				bSearchFromStart = true;
			}
			else
			{
				bSearchFromStart = false;
			}
			hRelevantMetadataID = hRequestMetadataID;
		}

		status = ASMLIB_PLAYLIST_INTERNAL_FindEntryByMetadataID(hSession, hRelevantMetadataID, bSearchFromStart, &nEntryID);

		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
			nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
		}
		ASM_ERR_OK_GO(status);

		
		if((nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID) && (nEntryID != pRegion->m_nTargetEntryID))
		{
			memset(&sourceEntryInfo, 0, sizeof(sourceEntryInfo));
			memset(&targetEntryInfo, 0, sizeof(targetEntryInfo));

			status = ASMLIB_PLAYLIST_INTERNAL_GetInfo(hSession, nEntryID, &sourceEntryInfo);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_PLAYLIST_INTERNAL_GetInfo(hSession, pRegion->m_nTargetEntryID, &targetEntryInfo);
			ASM_ERR_OK_GO(status);

			if(sourceEntryInfo.m_hStartPointMetadataID != ASMLIB_METADATA_INDEX_INVALID)
			{
				if(hRelevantMetadataID == sourceEntryInfo.m_hStartPointMetadataID)
				{
					bSourceStartPoint = true;
				}
				if(hRequestMetadataID == targetEntryInfo.m_hStartPointMetadataID)
				{
					bTargetStartPoint = true;
				}

				if(bSourceStartPoint == bTargetStartPoint)
				{
					/* NOTE: later here should be added mechanism of playback exceptions handling - 
					the case is possible if only one part of spot data is stored*/
					status = ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA;
					ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
					ASM_ERR_OK_GO(status);
				}
			}

			if((sourceEntryInfo.m_eType != targetEntryInfo.m_eType) ||
				((sourceEntryInfo.m_eType == targetEntryInfo.m_eType) && 
				(sourceEntryInfo.m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)))
			{
				/* actually, entries must be connected already, but for sure call the function meantime */
				if(bSearchFromStart == true)
				{
					status = ASMLIB_PLAYLIST_INTERNAL_ConnectEntries(hSession, nEntryID, pRegion->m_nTargetEntryID);
					ASM_ERR_OK_GO(status);
				}
				else
				{
					status = ASMLIB_PLAYLIST_INTERNAL_ConnectEntries(hSession, pRegion->m_nTargetEntryID, nEntryID);
					ASM_ERR_OK_GO(status);
				}
			}
			else
			{
				if(bFirstRegion == true)
				{
					bForwardDirection = !bSearchFromStart;
					/* direction of merge is opposite to the bSearchFromStart value */ 
					status = ASMLIB_PLAYLIST_INTERNAL_MergeEntries(hSession, nEntryID, 
						pRegion->m_nTargetEntryID, bForwardDirection);
					ASM_ERR_OK_GO(status);
				}
				else
				{
					/* Second region is always back-to-back to the first region in a transition 
					and cannot be merged to the first one */
					status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
					ASM_ERR_OK_GO(status);
				}
			}
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static void ASMLIB_FETCH_REQUEST_Init(ASMLIB_FETCH_REQUEST* pFetchRequest)
{
	uint32_t i = 0U;

	pFetchRequest->m_hRequest = ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID;
	pFetchRequest->m_nSequentialNumber = ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER;
	pFetchRequest->m_nTargetRegionPosition = ASMLIB_FETCH_INVALID_REGION;
	for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
	{
		ASMLIB_FETCH_REGION_Init(&(pFetchRequest->m_pRegions[i]));
	}

	pFetchRequest->m_hSourceMetadataID = ASMLIB_METADATA_INDEX_INVALID;
	pFetchRequest->m_hRequestMetadataID = ASMLIB_METADATA_INDEX_INVALID;
	pFetchRequest->m_eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID;
	pFetchRequest->m_eFetchStatus = E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL;
	pFetchRequest->m_nLatestKnownStreamPosition = i64zero;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_Execute(const ASMLIB_FETCH* pFetch,
												  ASMLIB_METADATA_INDEX hSourceMetadataID,
												  ASMLIB_FETCH_DIRECTION eDirection,/* This request direction, "current" for first request at position */
												  ASMLIB_SD_FETCH_RETURN_DATA_ORDER eOrder,
												  ASMLIB_FETCH_REQUEST* pFetchRequest,
												  bool bTargetRequest,
												  bool bTargetFirst,
												  ASMLIB_SD_MATCH_ID uncompletedMatchId,
												  xint64_t			 previousTimeOffset,
												  xint64_t			 previousPts)
{
	
	SYSTEM_STATUS				status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool						bReadFromDisk = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_Execute");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pFetch->m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pFetch->m_eType != E_ASMLIB_FETCH_TYPE_NONE, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pFetch->m_eType < E_ASMLIB_FETCH_TYPE_LAST, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pFetchRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eOrder != E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eOrder < E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_LAST, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);


	if(pFetch->m_eType == E_ASMLIB_FETCH_TYPE_BY_POSITION)
	{
		bReadFromDisk = true;
	}

	if((pFetch->m_eType == E_ASMLIB_FETCH_TYPE_BY_POSITION) && (hSourceMetadataID == ASMLIB_METADATA_INDEX_INVALID))
	{
		status = ASMLIB_SD_FetchDataAtPosition(pFetch->m_hSession, pFetch->m_nPosition, true, false, eOrder,
			ASMLIB_FETCH_RequestCompletedCallback, ASMLIB_FETCH_DataCallback, 
			&(pFetchRequest->m_hRequest)); 
		ASM_ERR_OK_GO(status);

		pFetchRequest->m_nLatestKnownStreamPosition = pFetch->m_nPosition;
	}
	else
	{
		if(hSourceMetadataID != ASMLIB_METADATA_INDEX_INVALID)
		{
			status = ASMLIB_SD_FetchDataByHandle(pFetch->m_hSession, hSourceMetadataID, eDirection, 
												bReadFromDisk, pFetch->m_bMonitoring,
												uncompletedMatchId,
												previousTimeOffset,
												previousPts,
												eOrder,
												ASMLIB_FETCH_RequestCompletedCallback,
												ASMLIB_FETCH_DataCallback,
												&(pFetchRequest->m_hRequest));
		}
		else
		{
			status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		}
		ASM_ERR_OK_GO(status);
	}

	/* define in which of regions will be located the target spot */
	if((bTargetRequest == true) && (pFetch->m_bMonitoring == false))
	{
		if(bTargetFirst == true)
		{
			pFetchRequest->m_nTargetRegionPosition = 0U;
		}
		else
		{
			pFetchRequest->m_nTargetRegionPosition = 1U;
		}
	}

	pFetchRequest->m_eRequestOrder = eOrder;
	pFetchRequest->m_hSourceMetadataID = hSourceMetadataID;
	pFetchRequest->m_nSequentialNumber = AsmlibFetchLastRequestId++;

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_ProcessRequestAnswer(ASM_COMMON_SESSION_HANDLE hSession,
															   ASMLIB_FETCH_REQUEST* pRequest,
															   ASMLIB_FETCH_RAW_DATA* pFetchRequestData,
															   ASMLIB_SO_SPOT_ID* pnSpotID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_REGION_DESRIPTOR* pRegion = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	uint32_t i = 0U;
	bool bFirstRegion = false;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_ProcessRequestAnswer");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pFetchRequestData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnSpotID != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pnSpotID = ASMLIB_SO_SPOT_ID_INVALID;

	pRequest->m_hRequestMetadataID = pFetchRequestData->m_hMetadataID;

	for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
	{
		if(ASMLIB_FETCH_REGION_IsFree(&(pRequest->m_pRegions[i])))
		{
			pRegion = &(pRequest->m_pRegions[i]);
			if(i == 0U)
			{
				bFirstRegion = true;
			}
			break;
		}
	}

	ASM_ERR_CHECK_RAISE(pRegion != NULL, status, ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL);

	ASMLIB_FETCH_REGION_Init(pRegion);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_REGION_ProcessRequestData(hSession, pFetchRequestData, pRegion, 
		bFirstRegion, pRequest->m_eRequestOrder, pRequest->m_nLatestKnownStreamPosition);
	ASM_ERR_OK_GO(status);

	*pnSpotID = pRegion->m_nSpotID;

ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(status) && (pFetchRequestData != NULL))
	{
		if(pFetchRequestData->m_pPlaybackEventData != NULL)
		{
			(void)ASMLIB_SD_FreeEvent(pFetchRequestData->m_pPlaybackEventData);
			pFetchRequestData->m_pPlaybackEventData = NULL;
		}
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_UpdateRegionsState(ASM_COMMON_SESSION_HANDLE hSession,
															 ASMLIB_FETCH_REQUEST* pRequest,
															 ASMLIB_SO_SPOT_ID nSpotID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_REGION_DESRIPTOR* pRegion = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	uint32_t i = 0U;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_UpdateRegionsState");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nSpotID != ASMLIB_SO_SPOT_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
	{
		if(pRequest->m_pRegions[i].m_nSpotID == nSpotID)
		{
			ASM_LOG_LOW_REPORT_2("region %d matches spot id %d", i, nSpotID);
			if (pRequest->m_pRegions[i].m_bProcessed == true)
			{
				/* can happen if E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_CONTENT_PREPARED msg entered the queue just after data available
				but is handled only after the spot is already processed */
				ASM_LOG_LOW_REPORT_0("region already processed, ignore update");
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
			}
			else
			{
				pRegion = &(pRequest->m_pRegions[i]);
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
				break;
			}
		}
	}
	ASM_ERR_OK_GO(status);

	if(pRegion != NULL)
	{
		status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_FETCH_REGION_UpdateState(hSharedSession, pRegion);
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_ProcessNextRegion(ASM_COMMON_SESSION_HANDLE hSession,
															ASMLIB_FETCH_REQUEST* pRequest,
															ASMLIB_FETCH_REGION_DESRIPTOR** ppProcessedRegion)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_REGION_DESRIPTOR* pRegion = NULL;
	uint32_t i = 0U;
	bool bFirstRegion = false;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_ProcessNextRegion");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppProcessedRegion != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppProcessedRegion = NULL;

	for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
	{
		if((ASMLIB_FETCH_REGION_IsFree(&(pRequest->m_pRegions[i])) == false) &&
			(pRequest->m_pRegions[i].m_bProcessed == false))
		{
			if(ASMLIB_FETCH_REGION_IsReady(&(pRequest->m_pRegions[i])))
			{
				pRegion = &(pRequest->m_pRegions[i]);
				if(i == 0U)
				{
					bFirstRegion = true;
				}
			}
			/* in any case we must exit here - we should process only first region in request */
			break;
		}
	}

	if(pRegion != NULL)
	{
		status = ASMLIB_FETCH_REGION_Process(hSession, pRegion, pRequest->m_hSourceMetadataID,
			pRequest->m_hRequestMetadataID, bFirstRegion, pRequest->m_eRequestOrder);
		ASM_ERR_OK_GO(status);

		if(pRegion->m_bProcessed == true)
		{
			*ppProcessedRegion = pRegion;
		}
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_MarkProcessedRegions(ASMLIB_FETCH_REQUEST* pRequest,
															   ASMLIB_SO_SPOT_ID nSpotID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_MarkProcessedRegions");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(nSpotID != ASMLIB_SO_SPOT_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
	{
		if(pRequest->m_pRegions[i].m_nSpotID == nSpotID)
		{
			ASM_LOG_LOW_REPORT_2("region %d of request %d is marked processed", 
								 i, pRequest->m_hRequest);

			pRequest->m_pRegions[i].m_bProcessed = true;
			break;
		}
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_IsTargetProcessed(const ASMLIB_FETCH_REQUEST* pRequest,
															bool* pbProcessed)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_IsTargetProcessed");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbProcessed != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pbProcessed = false;

	ASM_LOG_LOW_REPORT_2("target region of request %d is  %d", pRequest->m_hRequest,pRequest->m_nTargetRegionPosition);

	if(pRequest->m_nTargetRegionPosition == ASMLIB_FETCH_INVALID_REGION)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	if(pRequest->m_nTargetRegionPosition < ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST)
	{
		if(ASMLIB_FETCH_REGION_IsFree(&(pRequest->m_pRegions[pRequest->m_nTargetRegionPosition])) == false)
		{
			*pbProcessed = pRequest->m_pRegions[pRequest->m_nTargetRegionPosition].m_bProcessed;
			ASM_LOG_LOW_REPORT_1("target is processed = %d", *pbProcessed);
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_IsProcessed(const ASMLIB_FETCH_REQUEST* pRequest,
													  bool* pbProcessed)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_IsProcessed");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbProcessed != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pbProcessed = true;

	if(pRequest->m_eFetchStatus == E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL)
	{
		*pbProcessed = false;
	}
	else
	{
		for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
		{
			if((ASMLIB_FETCH_REGION_IsFree(&(pRequest->m_pRegions[i])) == false) &&
				(pRequest->m_pRegions[i].m_bProcessed == false))
			{
				*pbProcessed = false;
				break;
			}
		}
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_GetNumProcessedRegions(const ASMLIB_FETCH_REQUEST* pRequest, 
																 uint32_t* pnNumber)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_GetNumProcessedRegions");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnNumber != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pnNumber = 0U;

	for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
	{
		if((ASMLIB_FETCH_REGION_IsFree(&(pRequest->m_pRegions[i])) == false) &&
			(pRequest->m_pRegions[i].m_bProcessed == true))
		{
			(*pnNumber)++;
		}
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_ReleaseRegions(ASM_COMMON_SESSION_HANDLE hSession, 
														 ASMLIB_FETCH_REQUEST* pRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	bool bFirstRegion = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_ReleaseRegions");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	for(i = 0U; i<ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST;i++)
	{
		if(ASMLIB_FETCH_REGION_IsFree(&(pRequest->m_pRegions[i])) == false) 
		{
			if (pRequest->m_pRegions[i].m_bProcessed == false)
			{
				if(pRequest->m_pRegions[i].m_nTargetEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID)
				{
					bFirstRegion = (i == 0U)?true:false;
					temp_status = ASMLIB_FETCH_REGION_HandleTargetEntry(hSession, &(pRequest->m_pRegions[i]), 
						pRequest->m_hSourceMetadataID, pRequest->m_hRequestMetadataID, bFirstRegion, 
						pRequest->m_eRequestOrder);
				}
				else
				{
					if(pRequest->m_pRegions[i].m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
					{
						temp_status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
						if(SYSTEM_STATUS_IS_OK(temp_status))
						{
							temp_status = ASMLIB_PLAYLIST_INTERNAL_SetRequestDrivenSpot(hSharedSession, 
								pRequest->m_pRegions[i].m_nSpotID, false);
						}
					}
				}
				/* do not exit here, in any case we would like to release all regions before exit */
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
				if(SYSTEM_STATUS_IS_OK(status))
				{
					status =  temp_status;
				}
			}

			ASMLIB_FETCH_REGION_Init(&(pRequest->m_pRegions[i]));
		}
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_REQUEST_TargetBoundariesDataMissing(const ASMLIB_FETCH_REQUEST* pRequest, 
																	  bool* pbMissing)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_REQUEST_TargetBoundariesDataMissing");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbMissing != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*pbMissing = true;

	if(pRequest->m_nTargetRegionPosition == ASMLIB_FETCH_INVALID_REGION)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	if(pRequest->m_nTargetRegionPosition < ASMLIB_FETCH_MAX_REGIONS_PER_REQUEST)
	{
		if((pRequest->m_pRegions[pRequest->m_nTargetRegionPosition].m_nTargetEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID) ||
			(pRequest->m_pRegions[pRequest->m_nTargetRegionPosition].m_bBoundaryIsNeeded == false) ||
			(pRequest->m_pRegions[pRequest->m_nTargetRegionPosition].m_bBoundaryIsMissing == false))
		{
			*pbMissing = false;
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static void ASMLIB_FETCH_SESSION_Init(ASMLIB_FETCH* pFetch)
{
	uint32_t i = 0U;

	pFetch->m_hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	pFetch->m_eType = E_ASMLIB_FETCH_TYPE_NONE;
	pFetch->m_nPosition = i64zero;
	pFetch->m_nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	pFetch->m_eDirection = E_ASMLIB_FETCH_DIRECTION_INVALID;
	pFetch->m_bMonitoring = false;
	pFetch->m_bCanceled = false;
	pFetch->m_bFetchStopped = false;
	pFetch->m_bTargetCompleted = false;
	pFetch->m_pTargetRequest = NULL;
	pFetch->m_hLastMetadataID = ASMLIB_METADATA_INDEX_INVALID;
	pFetch->m_eResult = E_ASMLIB_FETCH_RESULT_NONE;
	pFetch->m_nErrorStatus = ASM_COMMON_PLAYLIST_STATUS_OK;

	for(i=0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
	{
		ASMLIB_FETCH_REQUEST_Init(&(pFetch->m_pRequests[i]));
	}
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindBySession(ASM_COMMON_SESSION_HANDLE hSession,
														ASMLIB_FETCH** ppFetch)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_FindBySession");

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppFetch = NULL;

	for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
	{
		if(AsmlibFetches[i].m_hSession == hSession)
		{
			*ppFetch = &(AsmlibFetches[i]);
			break;
		}
	}

	if(*ppFetch == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	return status;
}
	
/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindRequestByHandle(ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest, 
															  ASMLIB_FETCH** ppFetch, 
															  ASMLIB_FETCH_REQUEST** ppFetchRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	uint32_t j = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_FindRequestByHandle");

	ASM_ERR_CHECK_RAISE(hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppFetchRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppFetch = NULL;
	*ppFetchRequest = NULL;

	for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
	{
		if(AsmlibFetches[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			for(j=0U; j<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; j++)
			{
				if(AsmlibFetches[i].m_pRequests[j].m_hRequest == hRequest)
				{
					*ppFetch = &(AsmlibFetches[i]);
					*ppFetchRequest = &(AsmlibFetches[i].m_pRequests[j]);
					break;
				}
			}

			if((*ppFetch) !=  NULL)
			{
				break;
			}
		}
	}

	if((*ppFetch == NULL) || (*ppFetchRequest == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	return status;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_GetPreviousRequestInfo(const ASMLIB_FETCH			 *pFetch,
																 bool						  bCheckForwardDirection,
																 ASMLIB_METADATA_INDEX		  sourceMetadataID,
																 ASMLIB_SO_SPOT_ID			  spotID,
																 ASMLIB_SD_MATCH_ID			  *uncompletedMatchId, 
																 xint64_t					  *previousTimeOffset,
																 xint64_t					  *previousPts)
{
	SYSTEM_STATUS					status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE	hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SO_SPOT_INFO				spotInfo;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_GetPreviousRequestInfo");

	ASM_LOG_FN_ENTRY();

	*uncompletedMatchId = ASMLIB_SD_MATCH_ID_INVALID;
	*previousTimeOffset = i64zero;
	*previousPts = i64zero;

	/* function should get info either by source id, entry id or by spot id, it is not legal to send more than one! */
	ASM_ERR_CHECK_RAISE( ! ( (sourceMetadataID != ASMLIB_METADATA_INDEX_INVALID) &&
							 (spotID != ASMLIB_SO_SPOT_ID_INVALID)), status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(pFetch->m_hSession, &hSharedSession);
	ASM_ERR_OK_GO(status);

	if (sourceMetadataID != ASMLIB_METADATA_INDEX_INVALID)
	{
		ASM_LOG_LOW_REPORT_0("get previous request info by source id");

		status = ASMLIB_SO_FindSpotByMetadataID(hSharedSession, sourceMetadataID, bCheckForwardDirection, &spotID);
		if(status != ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			ASM_ERR_OK_GO(status);
		}
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}


	if (spotID != ASMLIB_SO_SPOT_ID_INVALID)
	{
		ASM_LOG_LOW_REPORT_1("get spot info id %d", spotID);
	
		/* try getting info from spot buffer */
		status = ASMLIB_SO_GetSpotInfo(hSharedSession, spotID, &spotInfo);
		ASM_ERR_OK_GO(status);

		if((spotInfo.m_eType == E_ASMLIB_SD_REGION_TYPE_SPOT) ||
			(spotInfo.m_eType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) || /*tbd-needed here?*/
            (spotInfo.m_eType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
		{
			*uncompletedMatchId = spotInfo.m_nMatchID;

			if (bCheckForwardDirection == true)
			{
				*previousTimeOffset = spotInfo.m_StartPoint.m_nIndexOffset;
				*previousPts = spotInfo.m_StartPoint.m_nPts;
			}
			else
			{
				*previousTimeOffset = spotInfo.m_EndPoint.m_nIndexOffset;
				*previousPts = spotInfo.m_EndPoint.m_nPts;
			}
		}
	}

	ASM_LOG_LOW_REPORT_5("got info: uncompletedMatchId %d, previousTimeOffset (%d,%u), previousPts (%d,%u)", 
									*uncompletedMatchId,
									xint64_t_high(previousTimeOffset),
									xint64_t_low(previousTimeOffset),
									xint64_t_high(previousPts),
									xint64_t_low(previousPts));

	ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;

}
															 

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_PrepareRequestData(const ASMLIB_FETCH* pFetch,
															 bool bCheckForwardDirection,
															 ASMLIB_METADATA_INDEX *phSourceMetadataID,
															 bool *pbTargetFirst,
															 ASMLIB_FETCH_DIRECTION *peRequestDirection,
 				 											 ASMLIB_SD_MATCH_ID		*uncompletedMatchId, 
															 xint64_t				*previousTimeOffset,
															 xint64_t				*previousPts)

{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_PLAYLIST_INTERNAL_INFO sourceEntryInfo;
	ASMLIB_PLAYLIST_INTERNAL_INFO targetEntryInfo;
	bool bCheckSecondSide = true;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID nToEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASMLIB_SO_SPOT_ID nSpotID = ASMLIB_SO_SPOT_ID_INVALID;


	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_PrepareRequestData");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(pFetch->m_hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PLAYLIST_INTERNAL_GetInfo(pFetch->m_hSession, pFetch->m_nEntryID, &sourceEntryInfo);
	ASM_ERR_OK_GO(status);

	*pbTargetFirst = false;
	*uncompletedMatchId=ASMLIB_SD_MATCH_ID_INVALID;

	if(bCheckForwardDirection == true)
	{
		*phSourceMetadataID = sourceEntryInfo.m_hEndPointMetadataID;

		if(*phSourceMetadataID == ASMLIB_METADATA_INDEX_INVALID)
		{
			*phSourceMetadataID = sourceEntryInfo.m_hStartPointMetadataID;
			bCheckSecondSide = false;
			*pbTargetFirst = false;
		}
	}
	else
	{
		*phSourceMetadataID = sourceEntryInfo.m_hStartPointMetadataID;

		if(*phSourceMetadataID == ASMLIB_METADATA_INDEX_INVALID)
		{
			*phSourceMetadataID = sourceEntryInfo.m_hEndPointMetadataID;
			bCheckSecondSide = false;
			*pbTargetFirst = false;
		}
	}
	if(*phSourceMetadataID == ASMLIB_METADATA_INDEX_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		/* TODO: In the case the entry was created by Live Viewing there can be case when the Metadata ID does not exist. 
		Then The CallNextRequest function should request FetchByPosition first... */
		ASM_ERR_OK_GO(status);
	}

	ASM_LOG_LOW_REPORT_3("bCheckForwardDirection %d, bCheckSecondSide %d, *phSourceMetadataID %d", bCheckForwardDirection, bCheckSecondSide, *phSourceMetadataID);

	/* decide point and direction*/
	if(bCheckSecondSide == true)
	{
		*pbTargetFirst = true;
		if(bCheckForwardDirection == true)
		{
			status = ASMLIB_PLAYLIST_INTERNAL_GetNextEntryID(pFetch->m_hSession, pFetch->m_nEntryID, &nToEntryID);
		}
		else
		{
			status = ASMLIB_PLAYLIST_INTERNAL_GetPrevEntryID(pFetch->m_hSession, pFetch->m_nEntryID, &nToEntryID);
		}

		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			/* if bCheckForwardDirection == true, then bStartPoint = true in the ASMLIB_SO_FindSpotByMetadataID function as well */
			status = ASMLIB_SO_FindSpotByMetadataID(hSharedSession, *phSourceMetadataID, bCheckForwardDirection, &nSpotID);
			if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
			{
				*peRequestDirection = E_ASMLIB_FETCH_DIRECTION_CURRENT;
			}
			else
			{
				ASM_ERR_OK_GO(status);
				/* we should sure that the region will not be dropped by SO until it is processed by this fetch */
				status = ASMLIB_PLAYLIST_INTERNAL_SetRequestDrivenSpot(hSharedSession, nSpotID, true);

				if(!SYSTEM_STATUS_IS_OK(status))
				{
					/* we suppose it was already dropped */
					*peRequestDirection = E_ASMLIB_FETCH_DIRECTION_CURRENT;
				}
				else
				{
					/* get data of previous request */
					status = ASMLIB_FETCH_SESSION_GetPreviousRequestInfo(pFetch, bCheckForwardDirection,
																		ASMLIB_METADATA_INDEX_INVALID,
																		nSpotID,
																		uncompletedMatchId, 
																		previousTimeOffset,
																		previousPts);
					ASM_ERR_OK_GO(status);
				}
			}
		}
		else
		{

			status = ASMLIB_PLAYLIST_INTERNAL_GetInfo(pFetch->m_hSession, nToEntryID, &targetEntryInfo);
			ASM_ERR_OK_GO(status);

			if(targetEntryInfo.m_hStartPointMetadataID != *phSourceMetadataID)
			{
				/* we should not have two connected playlist items with different mdiID from both sides of transition point */
				status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				ASM_ERR_OK_GO(status);
			}
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_CallNextRequest(ASMLIB_FETCH* pFetch)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_METADATA_INDEX hSourceMetadataID = ASMLIB_METADATA_INDEX_INVALID;
	ASMLIB_SD_FETCH_RETURN_DATA_ORDER eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID;
	ASMLIB_FETCH_DIRECTION eRequestDirection = E_ASMLIB_FETCH_DIRECTION_INVALID;
	bool bTargetRequest = false;
	uint32_t i = 0U;
	ASMLIB_FETCH_REQUEST* pRequest = NULL;
	bool bTargetFirst = false;
	bool bForwardDirection = false;
	ASMLIB_SD_MATCH_ID	uncompletedMatchId = ASMLIB_SD_MATCH_ID_INVALID;
	xint64_t			previousTimeOffset = i64zero;
	xint64_t			previousPts = i64zero;

	
	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_CallNextRequest");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	for(i = 0U; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH ; i++)
	{
		if(pFetch->m_pRequests[i].m_hRequest == ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
		{
			pRequest = &(pFetch->m_pRequests[i]);
			break;
		}
	}

	if(pRequest != NULL)
	{

		if((pFetch->m_pTargetRequest == NULL) && (pFetch->m_bTargetCompleted == false)  && (pFetch->m_bMonitoring == false))
		{
			pFetch->m_pTargetRequest = pRequest;
			bTargetRequest = true;
		}

		if(pFetch->m_hLastMetadataID == ASMLIB_METADATA_INDEX_INVALID)
		{
			if(pFetch->m_eType == E_ASMLIB_FETCH_TYPE_BY_POSITION)
			{
				eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD;
				eRequestDirection = E_ASMLIB_FETCH_DIRECTION_CURRENT;
				bTargetFirst = true;
			}
			else
			{
				switch(pFetch->m_eDirection)
				{
				case E_ASMLIB_FETCH_DIRECTION_FORWARD:

					eRequestDirection = E_ASMLIB_FETCH_DIRECTION_FORWARD;

					status = ASMLIB_FETCH_SESSION_PrepareRequestData(pFetch, true, 
																	&hSourceMetadataID,
																	&bTargetFirst, 
																	&eRequestDirection,
																	&uncompletedMatchId, 
																	&previousTimeOffset,
																	&previousPts);
					ASM_ERR_OK_GO(status);

					if(eRequestDirection == E_ASMLIB_FETCH_DIRECTION_FORWARD)
					{
						eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD;
					}
					else
					{
						/* in th e case the direction is Current, we need guarantee that the unknown entry 
						will be returned first, so set the order backward */
						eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD;
					}
					break;
				case E_ASMLIB_FETCH_DIRECTION_BACKWARD:

					eRequestDirection = E_ASMLIB_FETCH_DIRECTION_BACKWARD;

					status = ASMLIB_FETCH_SESSION_PrepareRequestData(pFetch, false, 
																	&hSourceMetadataID,
																	&bTargetFirst,
																	&eRequestDirection,
																	&uncompletedMatchId,
																	&previousTimeOffset,
																	&previousPts);
					ASM_ERR_OK_GO(status);

					if(eRequestDirection == E_ASMLIB_FETCH_DIRECTION_BACKWARD)
					{
						eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD;
					}
					else
					{
						/* in th e case the direction is Current, we need guarantee that the unknown entry 
						will be returned first, so set the order forward */
						eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD;
					}
					break;
				default:
					status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
					break;
				}

				ASM_ERR_CHECK_RAISE(hSourceMetadataID != ASMLIB_METADATA_INDEX_INVALID, 
					status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);
			}
		}
		else /* pFetch->m_hLastMetadataID != ASMLIB_METADATA_INDEX_INVALID - not first fetch request*/
		{

			hSourceMetadataID = pFetch->m_hLastMetadataID;
			ASM_LOG_LOW_REPORT_1("not first fetch request, hSourceMetadataID = %d", hSourceMetadataID);

			if(pFetch->m_eType == E_ASMLIB_FETCH_TYPE_BY_POSITION)
			{
				eRequestDirection = E_ASMLIB_FETCH_DIRECTION_FORWARD;
			}
			else
			{
				eRequestDirection = pFetch->m_eDirection;
			}

			bForwardDirection = (eRequestDirection == E_ASMLIB_FETCH_DIRECTION_FORWARD) ? true :false;

			status = ASMLIB_FETCH_SESSION_GetPreviousRequestInfo(pFetch, bForwardDirection,
																hSourceMetadataID,
																ASMLIB_SO_SPOT_ID_INVALID,
																&uncompletedMatchId, 
																&previousTimeOffset,
																&previousPts);
			ASM_ERR_OK_GO(status);


			if(eRequestDirection == E_ASMLIB_FETCH_DIRECTION_FORWARD)
			{
				eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD;
			}
			else
			{
				eRequestOrder = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD;
			}			

		}
	
		status = ASMLIB_FETCH_REQUEST_Execute(pFetch, hSourceMetadataID,
											  eRequestDirection, eRequestOrder, 
											  pRequest, bTargetRequest, bTargetFirst, 
											  uncompletedMatchId,
											  previousTimeOffset,
											  previousPts);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		/* we expect always to have an empty Request entry if there is not Monitoring fetch */
		if(pFetch->m_bMonitoring == false)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL;
		}
		ASM_ERR_OK_GO(status);
	}


ASM_EXIT_POINT

	if((!SYSTEM_STATUS_IS_OK(status)) && (pFetch != NULL))
	{
		(void)ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_ERROR_OCCURED, 
			&(pFetch->m_hSession), sizeof(pFetch->m_hSession));
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindEarliestRequest(ASMLIB_FETCH* pFetch,
															  ASMLIB_FETCH_REQUEST** ppEarliestRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	uint32_t nEarliestNumber = ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_FindEarliestRequest");

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppEarliestRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppEarliestRequest = NULL;

	for(i=0U ; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
	{
		if(pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
		{
			if(nEarliestNumber == ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER)
			{
				*ppEarliestRequest = &(pFetch->m_pRequests[i]);
				nEarliestNumber = pFetch->m_pRequests[i].m_nSequentialNumber;
			}
			else
			{
				if(pFetch->m_pRequests[i].m_nSequentialNumber < nEarliestNumber)
				{
					*ppEarliestRequest = &(pFetch->m_pRequests[i]);
					nEarliestNumber = pFetch->m_pRequests[i].m_nSequentialNumber;
				}
			}
		}
	}

	if((*ppEarliestRequest) == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindNextRequest(ASMLIB_FETCH* pFetch,
														  const ASMLIB_FETCH_REQUEST* pPrevRequest, 
														  ASMLIB_FETCH_REQUEST** ppNextRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	uint32_t nEarliestNumber = ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_FindEarliestRequest");

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pPrevRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppNextRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppNextRequest = NULL;

	for(i=0U ; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
	{
		if((pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID) &&
			(pFetch->m_pRequests[i].m_nSequentialNumber > pPrevRequest->m_nSequentialNumber))
		{
			if(nEarliestNumber == ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER)
			{
				*ppNextRequest = &(pFetch->m_pRequests[i]);
				nEarliestNumber = pFetch->m_pRequests[i].m_nSequentialNumber;
			}
			else
			{
				if(pFetch->m_pRequests[i].m_nSequentialNumber < nEarliestNumber)
				{
					*ppNextRequest = &(pFetch->m_pRequests[i]);
					nEarliestNumber = pFetch->m_pRequests[i].m_nSequentialNumber;
				}
			}
		}
	}

	if((*ppNextRequest) == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_SESSION_FindLatestRequest(ASMLIB_FETCH* pFetch,
															ASMLIB_FETCH_REQUEST** ppLatestRequest)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	uint32_t nLatestNumber = ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_SESSION_FindLatestRequest");

	ASM_ERR_CHECK_RAISE(pFetch != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppLatestRequest != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppLatestRequest = NULL;

	for(i=0U ; i<ASMLIB_FETCH_MAX_REQUESTS_PER_FETCH; i++)
	{
		if(pFetch->m_pRequests[i].m_hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID)
		{
			if(nLatestNumber == ASMLIB_FETCH_INVALID_SEQUENTIAL_NUMBER)
			{
				*ppLatestRequest = &(pFetch->m_pRequests[i]);
				nLatestNumber = pFetch->m_pRequests[i].m_nSequentialNumber;
			}
			else
			{
				if(pFetch->m_pRequests[i].m_nSequentialNumber > nLatestNumber)
				{
					*ppLatestRequest = &(pFetch->m_pRequests[i]);
					nLatestNumber = pFetch->m_pRequests[i].m_nSequentialNumber;
				}
			}
		}
	}

	if((*ppLatestRequest) == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static void ASMLIB_FETCH_RequestCompletedCallback(ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest,
												  ASM_COMMON_SESSION_HANDLE hSession,
												  ASMLIB_SD_FETCH_REQUEST_STATUS nRequestStatus,
												  SYSTEM_STATUS nStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_REQUEST_COMPLETION_DATA data;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_RequestCompletedCallback");

	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_4("hRequest=%d, hSession = %d, nRequestStatus = %d, nStatus = 0x%X", 
		hRequest, hSession, nRequestStatus, nStatus);

	data.m_hRequest = hRequest;
	data.m_nStatus = nStatus;
	data.m_nRequestStatus = nRequestStatus;

	status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_REQUEST_COMPLETION, 
		&data, sizeof(data));

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_FN_EXIT(status);
}

/*===========================================================================*/
static void ASMLIB_FETCH_DataCallback(ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest,
									  ASM_COMMON_SESSION_HANDLE hSession, 
									  ASMLIB_METADATA_INDEX hTripletIndex, 
									  ASMLIB_SD_EVENT_EXT *pData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_FETCH_RAW_DATA data;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_DataCallback");

	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_4("hRequest=%d, hSession = %d, hTripletIndex = %d, pData = %p", 
		hRequest, hSession, hTripletIndex, pData);

	ASM_ERR_CHECK_RAISE(hRequest != ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hTripletIndex != ASMLIB_METADATA_INDEX_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	data.m_hRequest = hRequest;
	data.m_hMetadataID = hTripletIndex;
	data.m_pPlaybackEventData = pData;

    ASM_LOG_LOW_REPORT_3("SD_EVENT: hSharedSessionHandle = %d, status = 0x%X, buffer_handle = %p", 
                            pData->hSharedSessionHandle,
                            pData->status,
                            pData->asmlib_sd_event_buffer_handle);

    ASM_LOG_LOW_REPORT_5("SD_EVENT: match_id = %u, region_type = %d, event_type_mask = 0x%X, isNearGC = %d, match_counter = %u",
                            pData->signaling_data_ext.match_id,
                            pData->signaling_data_ext.region_type,
                            pData->signaling_data_ext.event_type_mask,
                            pData->signaling_data_ext.isNearGC,
                            pData->signaling_data_ext.match_counter);

    if(pData->signaling_data_ext.event_type_mask & ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
    {
        ASM_LOG_LOW_REPORT_3("SPLICE: point_type = 0x%X, splice_point_pts = %p, duration = %p",
                            pData->signaling_data_ext.p_splice_event.point_type,
                            pData->signaling_data_ext.p_splice_event.splice_point_pts,
                            pData->signaling_data_ext.p_splice_event.duration);

        if(NULL != pData->signaling_data_ext.p_splice_event.splice_point_pts)
        {
            ASM_LOG_LOW_REPORT_2("splice_point_pts = (%d, %u)",
                xint64_t_high(pData->signaling_data_ext.p_splice_event.splice_point_pts),
                xint64_t_low(pData->signaling_data_ext.p_splice_event.splice_point_pts));
        }

        if(NULL != pData->signaling_data_ext.p_splice_event.duration)
        {
            ASM_LOG_LOW_REPORT_2("duration = (%d, %u)",
                xint64_t_high(pData->signaling_data_ext.p_splice_event.duration),
                xint64_t_low(pData->signaling_data_ext.p_splice_event.duration));
        }
    }

    if(pData->signaling_data_ext.event_type_mask & ASM_SESSION_EVENT_TYPE_INDEX_EVENT)
    {
        ASM_LOG_LOW_REPORT_7("INDEX: point_type = 0x%X, rap.pts = (%d,%u), "
            "rap.packet_number = (%d,%u), rap.time_offset = (%d,%u)",
            pData->signaling_data_ext.p_index_event.point_type,
            xint64_t_high(&(pData->signaling_data_ext.p_index_event.rap_before_splice->pts)),
            xint64_t_low(&(pData->signaling_data_ext.p_index_event.rap_before_splice->pts)),
            xint64_t_high(&(pData->signaling_data_ext.p_index_event.rap_before_splice->packet_number)),
            xint64_t_low(&(pData->signaling_data_ext.p_index_event.rap_before_splice->packet_number)),
            xint64_t_high(&(pData->signaling_data_ext.p_index_event.rap_before_splice->time_offset)),
            xint64_t_low(&(pData->signaling_data_ext.p_index_event.rap_before_splice->time_offset)));
    }

	status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_DATA_RECEIVED, 
		&data, sizeof(data));

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_FN_EXIT(status);
	return;
}

/*===========================================================================*/
static bool ASMLIB_FETCH_UTIL_IsEqualType(ASMLIB_SD_REGION_TYPE eRegionType, 
										  ASM_COMMON_PLAYLIST_ENTRY_TYPE ePlaylistEntryType,
                                          bool isGap)
{
	if((eRegionType == E_ASMLIB_SD_REGION_TYPE_MAIN) && (ePlaylistEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET))
	{
		return true;
	}
	if((eRegionType == E_ASMLIB_SD_REGION_TYPE_SPOT) && (ePlaylistEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION))
	{
		return true;
	}
	if((eRegionType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) && (ePlaylistEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION))
	{
		return true;
	}
    if((eRegionType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) && (ePlaylistEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) && (isGap))
    {
        return true;
    }
	if((eRegionType == E_ASMLIB_SD_REGION_TYPE_BOF) && (ePlaylistEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF))
	{
		return true;
	}

	return false;
}

/*===========================================================================*/
static void ASMLIB_FETCH_LOOK_AHEAD_Init(ASMLIB_FETCH_LOOK_AHEAD *pLookAheadFetch)
{
	pLookAheadFetch->m_hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	pLookAheadFetch->m_nCurrentEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	pLookAheadFetch->m_eCurrentDirection = E_ASMLIB_FETCH_DIRECTION_INVALID;
	pLookAheadFetch->m_nRequestedEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	pLookAheadFetch->m_eRequestedDirection = E_ASMLIB_FETCH_DIRECTION_INVALID;
	pLookAheadFetch->m_bCancelRequested = false;
	pLookAheadFetch->m_pfnStopCallback = NULL;
	pLookAheadFetch->m_pStopClbkUserData = NULL;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_LOOK_AHEAD_FindBySession(ASM_COMMON_SESSION_HANDLE hSession, 
														   ASMLIB_FETCH_LOOK_AHEAD** ppLookAhead)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_LOOK_AHEAD_FindBySession");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppLookAhead != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppLookAhead = NULL;

	for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
	{
		if(AsmlibLookAheadFetches[i].m_hSession == hSession)
		{
			*ppLookAhead = &(AsmlibLookAheadFetches[i]);
			break;
		}
	}

	if((*ppLookAhead) == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
static void ASMLIB_FETCH_WRAPPER_DATA_Init(ASMLIB_FETCH_WRAPPER_DATA *pData)
{
	pData->m_hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	pData->m_eType = E_ASMLIB_FETCH_TYPE_NONE;
	pData->m_nPosition = i64zero;
	pData->m_nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	pData->m_eDirection = E_ASMLIB_FETCH_DIRECTION_INVALID;
	pData->m_pfnFetchCallback = NULL;
	pData->m_pFetchUserData = NULL;
	pData->m_pfnCancelCallback = NULL;
	pData->m_pCancelClbkUserData = NULL;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_WRAPPER_DATA_FindBySession(ASM_COMMON_SESSION_HANDLE hSession, 
															 ASMLIB_FETCH_WRAPPER_DATA** ppData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_WRAPPER_DATA_FindBySession");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppData = NULL;

	for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
	{
		if(AsmlibFetchWrappers[i].m_hSession == hSession)
		{
			*ppData = &(AsmlibFetchWrappers[i]);
			break;
		}
	}

	if((*ppData) == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_WRAPPER_DATA_AllocateEntry(ASM_COMMON_SESSION_HANDLE hSession, 
														   ASMLIB_FETCH_WRAPPER_DATA** ppData)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_WRAPPER_DATA_AllocateEntry");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*ppData = NULL;

	for(i=0U; i<AsmlibFetchMaxPlaylists; i++)
	{
		if(AsmlibFetchWrappers[i].m_hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			*ppData = &(AsmlibFetchWrappers[i]);
			(*ppData)->m_hSession = hSession;
			break;
		}
	}

	if((*ppData) == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_FETCH_UTIL_ConvertDirection(ASM_COMMON_PLAYLIST_FETCH_DIRECTION eDirection, 
														ASMLIB_FETCH_DIRECTION* peConvertedDirection)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_FETCH_WRAPPER_DATA_AllocateEntry");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(peConvertedDirection != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	*peConvertedDirection = E_ASMLIB_FETCH_DIRECTION_INVALID;

	switch(eDirection)
	{
	case E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD:
		*peConvertedDirection = E_ASMLIB_FETCH_DIRECTION_FORWARD;
		break;
	case E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_BACKWARD:
		*peConvertedDirection = E_ASMLIB_FETCH_DIRECTION_BACKWARD;
		break;
	default:
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
		break;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

