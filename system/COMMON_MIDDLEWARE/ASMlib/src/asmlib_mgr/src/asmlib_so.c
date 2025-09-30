/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "nds/xstd.h"
#include "memman_api.h"
#include "systemutil_thread.h"

/* project include files */
/* project include files */
#include "asm_debug.h" 
#include "asmlib_common.h"
#include "asmlib_internal.h"
#include "asmlib_mpl_api.h"
#include "asmlib_so.h"
#include "asmlib_playlist_internal.h" 
#include "asmlib_session_internal.h" 
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASMLIB_SO_ILLEGAL_SPOT_INDEX (0xFFFFFFFFU)

typedef enum __ASMLIB_SO_COMPARASION_TYPE
{
	E_ASMLIB_SO_COMPARASION_TYPE_NONE,

	E_ASMLIB_SO_COMPARASION_TYPE_OFFSET,
	E_ASMLIB_SO_COMPARASION_TYPE_PTS,

	E_ASMLIB_SO_COMPARASION_TYPE_LAST
}ASMLIB_SO_COMPARASION_TYPE;


typedef struct __ASMLIB_SO_REGION_POINT 
{
	ASMLIB_SD_EVENT_EXT* m_pSpliceInfo;
	ASMLIB_SD_EVENT_EXT* m_pIndexInfo;
	ASMLIB_METADATA_INDEX m_hMetadataID;
}ASMLIB_SO_REGION_POINT ;


typedef struct _ASMLIB_SO_SPOT_BUFFER
{
	ASMLIB_SO_SPOT_ID m_nSpotID;
	ASMLIB_SD_REGION_TYPE m_eType;
	ASMLIB_SD_MATCH_ID m_nMatchID;
	ASMLIB_SD_MATCH_COUNTER m_nMatchCounter;
	ASMLIB_SD_EVENT_EXT* m_pRulesInfo;
	ASMLIB_SO_REGION_POINT m_OutPoint;
	ASMLIB_SO_REGION_POINT m_InPoint;
	ATM_COMMON_HANDLE m_hAtmHandle;
	MEMMAN_API_Allocator* m_pAdsAllocator;
	ATM_COMMON_AD_ENTRY_DATA* m_pAdsArray;
	uint16_t m_nAdsArraySize;
	ASMLIB_SO_SKIP_REASON	adsFailReason; /* reason why ads not available */
	bool m_bRulesAreEvaluated;
	bool m_bRulesEvaluationAborted;
	bool m_bIsRequestDriven;
	bool m_bHasStreamData;
	bool m_bHasStorageData;
	bool m_bIsNearGcHole;
	xint64_t m_nLatestKnownStreamPosition;
}ASMLIB_SO_SPOT_BUFFER;


typedef struct _ASMLIB_SUBSTITUTION_OBJECT
{
	ASMLIB_SHARED_SESSION_HANDLE m_hSharedSession;
	ASMLIB_SO_PLAYLIST_ENTRY* m_pHead;
	ASMLIB_SO_PLAYLIST_ENTRY* m_pTail;
	uint32_t m_nListSize;
	MEMMAN_API_Allocator* m_pSpotsAllocator;
	ASMLIB_SO_SPOT_BUFFER* m_pSpots;
	bool m_bDestroyRequested;
	bool m_bClearRequested;
	bool m_bProcessingIsAllowed;
	uint16_t m_nLastAddedEntryID;				/* last ID of entry that was added (1 based) */
	uint16_t m_nLastViewedEntry;				/* last viewed entry. value of 0 is undefined */
	xint64_t m_nLastViewedOffset;				/* last viewed offset within the last viewed entry */
	xint64_t m_nLastSpliceInPts;

}ASMLIB_SUBSTITUTION_OBJECT;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

static MEMMAN_API_MemoryPoolHandle* AsmMemoryPool = NULL;

static MEMMAN_API_Allocator* AsmSoObjectsAllocator = NULL;

static MEMMAN_API_Allocator* AsmSoEntriesAllocator = NULL;

static ASMLIB_SUBSTITUTION_OBJECT* Asmlib_SubstitutionObjects = NULL;

static uint32_t Asmlib_Max_SO_Objects = 0U;

static uint32_t AsmlibMaxEntriesInSO = 0U;

static uint32_t AsmlibMaxSpotsInSO = 0U;

static uint32_t AsmlibMaxAdsInSpot = 0U;

static SYSTEMUTIL_THR_Mutex_t ASMLIB_SO_Mutex;

static xint64_t AsmlibMaxPtsValue;

static xint64_t AsmlibHalfMaxPtsValue;

static xint64_t AsmlibPtsInMilliSecond;

static uint32_t AsmMaxSpotDurationDifference = 0U;

static bool AsmlibSoSignalExceptionEnabled = false;

static uint32_t AsmlibSoLastSpotID = 0U;

static uint32_t	configSpliceIndexGap = 0U;
static uint32_t measuredSpliceIndexGap = 0U;

static uint32_t	configMinimumMainDurationPts;	/* Minimum length of MAIN between 2 substitutions in PTS tick units */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASMLIB_SO_InitSubstitutionObject(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject);

static SYSTEM_STATUS ASMLIB_SO_CreateSubstitutionObject(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
	uint32_t nMaxEntries, ASMLIB_SUBSTITUTION_OBJECT** ppSubstitutionObject);

static SYSTEM_STATUS ASMLIB_SO_FindSubstitutionObject(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
	ASMLIB_SUBSTITUTION_OBJECT** ppSubstitutionObject);

static SYSTEM_STATUS ASMLIB_SO_DestroySubstitutionObject(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject);

static SYSTEM_STATUS ASMLIB_SO_CreateSOPlaylistEntry(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
	ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

static SYSTEM_STATUS ASMLIB_SO_InsertSOPlaylistEntry(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
	ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

static SYSTEM_STATUS ASMLIB_SO_InitSOPlaylistEntry(ASMLIB_SO_PLAYLIST_ENTRY* pEntry,ASMLIB_SO_PLAYLIST_ENTRY_ID nEntryID);

static SYSTEM_STATUS ASMLIB_SO_DestroySOPlaylistEntry(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
	ASMLIB_SO_PLAYLIST_ENTRY* pEntry);

static SYSTEM_STATUS ASMLIB_SO_InitSpotBuffer(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_AllocateSpotBuffer(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject, 
	ASMLIB_SD_MATCH_ID nMatchID, ASMLIB_SD_MATCH_COUNTER nMatchCounter, ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_FindSpotBuffer(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
	ASMLIB_SD_MATCH_ID nMatchID, ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_CleanupSpotBuffer(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject, 
	ASMLIB_SD_MATCH_COUNTER nMatchCounter, ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_ReleaseSpotBuffer(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_AllocateAdsArray(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_ReleaseAdsArray(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer, bool bReleaseInstance);

static void ASMLIB_SO_EvaluateCompletionCallback(ATM_COMMON_HANDLE hPlaylist,
	ATM_COMMON_AD_ENTRY_DATA* pAdArray, uint16_t nArraySize, ATM_COMMON_REQUEST_STATE eRequestState);

static SYSTEM_STATUS ASMLIB_SO_Lock(bool *pbLocked);

static SYSTEM_STATUS ASMLIB_SO_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus);

static SYSTEM_STATUS ASMLIB_SO_FindByAtmHandle(ATM_COMMON_HANDLE hAtm, 
	ASMLIB_SUBSTITUTION_OBJECT** ppSubstitutionObject, ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_FindEntryByMatchID(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
	ASMLIB_SD_MATCH_ID nMatchID, ASMLIB_SO_PLAYLIST_ENTRY** ppEntry,bool bIsSkipped,bool bIsGap);

static SYSTEM_STATUS ASMLIB_SO_AbortRulesEvaluation(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_RulesEvaluationAborted(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject, 
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_ClearInternal(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
	bool* pbIsAsyncDestroy);

static SYSTEM_STATUS ASMLIB_SO_ProcessRules(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_GetSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
	const ASMLIB_SD_EVENT_EXT* pEvent, ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer);

static SYSTEM_STATUS ASMLIB_SO_StoreEvent(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer, 
	ASMLIB_SD_EVENT_EXT* pEvent, ASMLIB_SO_REGION_POINT** ppRegionPoint);

static bool ASMLIB_SO_IsGapBetweenSubstsLegal(const xint64_t* pnPts1, const xint64_t* pnPts2);

static bool ASMLIB_SO_IsCloseOffsetPoint(const xint64_t* pnOffset1, const xint64_t* pnOffset2);

static SYSTEM_STATUS ASMLIB_SO_FindSpotByID(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject, 
	ASMLIB_SO_SPOT_ID nSpotID, ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer);

static uint32_t ASMLIB_SO_GetSDEventUsageCounter(const ASMLIB_SO_SPOT_BUFFER* pSpotBuffer, 
	const ASMLIB_SD_EVENT_EXT* pSDEvent);

static SYSTEM_STATUS ASMLIB_SO_UpdateDurationInternal(ASMLIB_SO_PLAYLIST_ENTRY* pEntry);

static xint64_t ASMLIB_SO_AddPts(const xint64_t* pVar, const xint64_t* pAddPts);

static xint64_t ASMLIB_SO_SubPts(const xint64_t* pVar, const xint64_t* pSubPts);

static xint64_t ASMLIB_SO_GetEntryEndPoint(const ASMLIB_SO_PLAYLIST_ENTRY* pEntry);

static xint64_t ASMLIB_SO_GetEntryEndPointOffset(const ASMLIB_SO_PLAYLIST_ENTRY* pEntry);

static int ASMLIB_SO_CompareStreamPoint(const ASMLIB_SO_SPOT_BUFFER* pSpotBuffer,
										const ASMLIB_SO_PLAYLIST_ENTRY* pEntry, 
										xint64_t nCheckOffset, bool bOffsetValid, xint64_t nCheckPTS, 
										bool bPtsValid, ASMLIB_SO_COMPARASION_TYPE* peType);

static bool ASMLIB_SO_IsSameMainAsset(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
	const ASMLIB_SO_PLAYLIST_ENTRY* pEntry, const ASMLIB_SO_SPOT_BUFFER* pSpotBuffer,
	ASMLIB_METADATA_INDEX hMetadataID);

static void ASMLIB_SO_SetOffset(ASMLIB_SO_PLAYLIST_ENTRY *pEntry,
			   	   	   	   	    bool startPoint,
							    xint64_t offset,
							    xint64_t packet,
							    bool setPacket);

static SYSTEM_STATUS ASMLIB_SO_ComputeAndSetStartOFfsetByPTS(ASMLIB_SO_PLAYLIST_ENTRY * pEntry,xint64_t nOffset);

static xint64_t ASMLIB_SO_CalcPtsDuration(const xint64_t* pStartPts, const xint64_t* pEndPts);

/*****************************************************************************\
  \Functions
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_Init(MEMMAN_API_MemoryPoolHandle* phMemoryPool,
							 SYSTEMCONFIG_HANDLE hConfigFile)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	uint32_t nMaxSOObjects = 0U;
	SYSTEMUTIL_CTX_Context hContext;
	bool bLocked = false;
	xint64_t nDivider = i64zero;
	uint32_t intVal = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_Init");

	AsmMemoryPool = phMemoryPool;

	AsmlibSoLastSpotID = 0U;

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
		ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECTS, &nMaxSOObjects);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_4("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default: %u",
			ASMLIB_SECTION_PLAYLIST,
			ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECTS,
			status,
			ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECTS_DEFAULT);

		/* In non debug version we still want to load default values */
		nMaxSOObjects = ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECTS_DEFAULT;
	}
	else
	{
		ASM_LOG_LOW_REPORT_1("Maximum number of substitution objects: %u", nMaxSOObjects);
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
		ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECT_ENTRIES, &AsmlibMaxEntriesInSO);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECT_ENTRIES, status);

		/* In non debug version we still want to load default values */
		AsmlibMaxEntriesInSO = ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECT_ENTRIES_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
		ASMLIB_PLAYLIST_MAX_SPOTS_IN_SUBSTITUTION_OBJECT, &AsmlibMaxSpotsInSO);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_SPOTS_IN_SUBSTITUTION_OBJECT, status);

		/* In non debug version we still want to load default values */
		AsmlibMaxSpotsInSO = ASMLIB_PLAYLIST_MAX_SPOTS_IN_SUBSTITUTION_OBJECT_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
		ASMLIB_PLAYLIST_MAX_ADS_IN_SPOT, &AsmlibMaxAdsInSpot);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_ADS_IN_SPOT, status);

		/* In non debug version we still want to load default values */
		AsmlibMaxAdsInSpot = ASMLIB_PLAYLIST_MAX_ADS_IN_SPOT_DEFAULT;
	}

	status = SYSTEMCONFIG_GetInt64Value(hConfigFile, ASMLIB_SECTION_PLAYLIST,
		ASMLIB_PLAYLIST_MAX_PTS_VALUE, (xuint64_t*)&AsmlibMaxPtsValue);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_PTS_VALUE, status);

		/* In non debug version we still want to load default values */
		AsmlibMaxPtsValue = i32_to_xint64_t(ASMLIB_PLAYLIST_MAX_PTS_VALUE_DEFAULT_HIGH, 
			ASMLIB_PLAYLIST_MAX_PTS_VALUE_DEFAULT_LOW);
	}

	nDivider = i32_to_xint64_t(0, 2U);
	AsmlibHalfMaxPtsValue = xint64_t_div(&AsmlibMaxPtsValue, &nDivider);

	status = SYSTEMCONFIG_GetInt64Value(hConfigFile, ASMLIB_SECTION_PLAYLIST,
		ASMLIB_PLAYLIST_PTS_IN_MILLISECOND, (xuint64_t*)&AsmlibPtsInMilliSecond);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_PTS_IN_MILLISECOND, status);

		/* In non debug version we still want to load default values */
		AsmlibPtsInMilliSecond = i32_to_xint64_t(ASMLIB_PLAYLIST_PTS_IN_MILLISECOND_DEFAULT_HIGH, 
			ASMLIB_PLAYLIST_PTS_IN_MILLISECOND_DEFAULT_LOW);
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST,
		ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED, &intVal);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED, status);

		/* In non debug version we still want to load default values */
		AsmlibSoSignalExceptionEnabled = ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED_DEFAULT;
	}
	else
	{
		AsmlibSoSignalExceptionEnabled=(intVal==1U) ? true : false;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
		ASMLIB_PLAYLIST_MAX_SPOT_DURATION_DIFF, &AsmMaxSpotDurationDifference);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_SPOT_DURATION_DIFF, status);

		/* In non debug version we still want to load default values */
		AsmMaxSpotDurationDifference = ASMLIB_PLAYLIST_MAX_SPOT_DURATION_DIFF_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST,
		ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED, &intVal);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED, status);

		/* In non debug version we still want to load default values */
		AsmlibSoSignalExceptionEnabled = ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED_DEFAULT;
	}
	else
	{
		AsmlibSoSignalExceptionEnabled=(intVal==1U) ? true : false;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST, 
								ASMLIB_PLAYLIST_SPLICE_COUNTDOWN_GAP, &configSpliceIndexGap);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_SPLICE_COUNTDOWN_GAP, status);

		/* In non debug version we still want to load default values */
		configSpliceIndexGap = ASMLIB_PLAYLIST_SPLICE_COUNTDOWN_GAP_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(hConfigFile, ASMLIB_SECTION_PLAYLIST,
								ASMLIB_PLAYLIST_MINIMUM_MAIN_DURATION_PTS, &configMinimumMainDurationPts);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MINIMUM_MAIN_DURATION_PTS, status);

		/* In non debug version we still want to load default values */
		configMinimumMainDurationPts = ASMLIB_PLAYLIST_MINIMUM_MAIN_DURATION_PTS_DEFAULT;
	}


	status = ASMLIB_GetContext(&hContext);
	ASM_ERR_OK_GO(status);

	status = SYSTEMUTIL_THR_MutexInit (&ASMLIB_SO_Mutex, NULL, hContext);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	AsmSoObjectsAllocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,((uint32_t)sizeof(ASMLIB_SUBSTITUTION_OBJECT))*nMaxSOObjects/* elemSize */,
		  1U/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

	if(AsmSoObjectsAllocator == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}


	AsmSoEntriesAllocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,
													  (uint32_t)sizeof(ASMLIB_SO_PLAYLIST_ENTRY),
													  AsmlibMaxEntriesInSO, 
													  0U  /* no increment */);
	ASM_ERR_CHECK_RAISE(AsmSoEntriesAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL);


	Asmlib_SubstitutionObjects = MEMMAN_API_AllocElementP(AsmMemoryPool,AsmSoObjectsAllocator);
	if(Asmlib_SubstitutionObjects == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

	Asmlib_Max_SO_Objects = nMaxSOObjects;

	for(i=0U; i<nMaxSOObjects; i++)
	{
		status = ASMLIB_SO_InitSubstitutionObject(&(Asmlib_SubstitutionObjects[i]));
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	if( !SYSTEM_STATUS_IS_OK(status))
	{
		if (Asmlib_SubstitutionObjects != NULL)
		{
			temp_status = MEMMAN_API_FreeElementP(AsmMemoryPool, AsmSoObjectsAllocator, Asmlib_SubstitutionObjects);
			Asmlib_SubstitutionObjects = NULL;
		}
		if (AsmSoObjectsAllocator != NULL)
		{
			temp_status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmSoObjectsAllocator);
			AsmSoObjectsAllocator = NULL;
		}
		if (AsmSoEntriesAllocator != NULL)
		{
			temp_status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmSoEntriesAllocator);
			AsmSoEntriesAllocator = NULL;
		}
	}

	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	if (SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
	{
		status = temp_status;
	}
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_Term(void)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_Term");

	if((AsmMemoryPool == NULL) || (Asmlib_SubstitutionObjects == NULL) || (AsmSoObjectsAllocator == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	for(i=0U; i<Asmlib_Max_SO_Objects; i++)
	{
		if(Asmlib_SubstitutionObjects[i].m_hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID)
		{
			/* we do not expect any active SO at the termination time */
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			}
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
	}

	temp_status = MEMMAN_API_FreeElementP(AsmMemoryPool, AsmSoObjectsAllocator, Asmlib_SubstitutionObjects);
	if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
	{
		status = temp_status;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	temp_status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmSoEntriesAllocator);
	if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
	{
		status = temp_status;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	temp_status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, AsmSoObjectsAllocator);
	if(SYSTEM_STATUS_IS_OK(status) && (!SYSTEM_STATUS_IS_OK(temp_status)))
	{
		status = temp_status;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	Asmlib_SubstitutionObjects = NULL;
	AsmSoObjectsAllocator = NULL;
	AsmMemoryPool = NULL;
	Asmlib_Max_SO_Objects = 0U;
	AsmlibMaxEntriesInSO = 0U;
	AsmlibMaxSpotsInSO = 0U;
	AsmlibMaxAdsInSpot = 0U;
	AsmlibSoLastSpotID = 0U;

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	(void)SYSTEMUTIL_THR_MutexDestroy(&ASMLIB_SO_Mutex);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_Create(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_Create");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSharedSession=%d", hSharedSession);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		/* If the SO was not found, then really create one */
		status = ASMLIB_SO_CreateSubstitutionObject(hSharedSession, AsmlibMaxEntriesInSO,&pSubstitutionObject);
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_3("hSharedSession =%d, pSubstitutionObject= %p, status = 0x%x", hSharedSession, pSubstitutionObject, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_Destroy(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;
	bool bIsAsyncDestroy = false;
	ASM_SHARED_SESSION_COMPLETION_DATA data;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_Destroy");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_MIL_1("hSharedSession=%d", hSharedSession);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	/* exit silently in case SO not found, probably alreay destroyed */
	ASM_ERR_CHECK_RAISE_S(!(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND), status, ASM_COMMON_PLAYLIST_STATUS_OK);
	ASM_ERR_OK_GO(status);

	ASM_LOG_MIL_2("hSharedSession =%d, pSubstitutionObject= %p", hSharedSession, pSubstitutionObject);

	/* Mark the substitution object as being destroyed - it is used for async deletion of spot entries */
	pSubstitutionObject->m_bDestroyRequested = true;

	status = ASMLIB_SO_ClearInternal(pSubstitutionObject, &bIsAsyncDestroy);
	ASM_ERR_OK_GO(status);

	if(bIsAsyncDestroy == false)
	{
		/* if there are not any ongoing asynchronous processing, then we can delete the object right now */
		temp_status = ASMLIB_SO_DestroySubstitutionObject(pSubstitutionObject);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		data.m_hSharedSession = hSharedSession;
		data.m_nStatus = status;

		/* Send notification that the substitution object was destroyed 
		(and all corresponding sessions can continue destroying themselves as well )*/
		temp_status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_SESSION_SO_DESTROYED, &data, sizeof(data));
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_4("hSharedSession =%d, pSubstitutionObject= %p, bIsAsyncDestroy = %d, status = 0x%x", hSharedSession, pSubstitutionObject, bIsAsyncDestroy, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_Clear(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;
	bool bIsAsyncDestroy = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_Clear");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_MIL_1("hSharedSession=%d", hSharedSession);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);
	
	pSubstitutionObject->m_bClearRequested = true;
	
	status = ASMLIB_SO_ClearInternal(pSubstitutionObject, &bIsAsyncDestroy);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_4("hSharedSession =%d, pSubstitutionObject= %p, bIsAsyncDestroy = %d, status = 0x%x", hSharedSession, pSubstitutionObject, bIsAsyncDestroy, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateSpot(ASM_COMMON_SESSION_HANDLE hSession,
								   ASMLIB_METADATA_INDEX hMetadataID, 
								   ASMLIB_SD_EVENT_EXT* pEvent, 
								   xint64_t nLatestKnownStreamPosition,
								   ASMLIB_SO_SPOT_ID* pnSpotID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer=NULL;
	bool bEventDataUsed = false;
	ASMLIB_SO_REGION_POINT* pRegionPoint = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateSpot");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSession=%d, hMetadataID=%d, pEvent =%p", hSession, hMetadataID, pEvent);

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (hMetadataID == ASMLIB_METADATA_INDEX_INVALID) || 
		(pEvent == NULL) || (pnSpotID == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pnSpotID = ASMLIB_SO_SPOT_ID_INVALID;

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession,&hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_GetSpot(hSharedSession, pEvent, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	if(pSpotBuffer != NULL)
	{
		*pnSpotID = pSpotBuffer->m_nSpotID;

		ASM_LOG_LOW_REPORT_2("SpotID = %d pSpotBuffer->m_eType 0x%x", *pnSpotID, pSpotBuffer->m_eType);

		status = ASMLIB_SO_StoreEvent(pSpotBuffer, pEvent, &pRegionPoint);
		ASM_ERR_OK_GO(status);

		if((!IS_ZERO((&nLatestKnownStreamPosition))) &&
			(pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_MAIN))
		{
			pSpotBuffer->m_nLatestKnownStreamPosition = nLatestKnownStreamPosition;
		}

		if((pSpotBuffer->m_pRulesInfo == pEvent) || ((pRegionPoint != NULL) && 
			((pRegionPoint->m_pSpliceInfo == pEvent) || (pRegionPoint->m_pIndexInfo == pEvent))))
		{
			bEventDataUsed = true;
		}

		pSpotBuffer->m_bIsRequestDriven = true;
		pSpotBuffer->m_bHasStorageData = true;

		pRegionPoint->m_hMetadataID = hMetadataID;

		if((pSpotBuffer->m_pRulesInfo == pEvent) && (pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT))
		{
			status = ASMLIB_SO_ProcessRules(hSession, pSpotBuffer);
			ASM_ERR_OK_GO(status);
		}
	}

	if(bEventDataUsed == false)
	{
		status = ASMLIB_SD_FreeEvent(pEvent);
		pEvent = NULL;
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		if(pEvent != NULL)
		{
			if(pSpotBuffer != NULL)
			{
				if(pSpotBuffer->m_pRulesInfo == pEvent)
				{
					pSpotBuffer->m_pRulesInfo = NULL;
				}

				if(pRegionPoint != NULL)
				{
					if(pRegionPoint->m_pSpliceInfo == pEvent)
					{
						pRegionPoint->m_pSpliceInfo = NULL;
					}

					if(pRegionPoint->m_pIndexInfo == pEvent)
					{
						pRegionPoint->m_pIndexInfo = NULL;
					}

					if((pRegionPoint->m_pIndexInfo == NULL) && (pRegionPoint->m_pSpliceInfo == NULL))
					{
						pRegionPoint->m_hMetadataID = ASMLIB_METADATA_INDEX_INVALID;
					}
				}
			}

			(void)ASMLIB_SD_FreeEvent(pEvent);
		}

		if(pnSpotID != NULL)
		{
			*pnSpotID = ASMLIB_SO_SPOT_ID_INVALID;
		}
	}

	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(pnSpotID != NULL)
	{
		ASM_LOG_MIL_4("hSession =%d, hMetadataID= %d, nSpotID = %d, status = 0x%x", 
			hSession, hMetadataID, *pnSpotID, status);
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_StoreRules(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
								   ASMLIB_SD_EVENT_EXT* pRulesEvent)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer=NULL;
	ASMLIB_SO_REGION_POINT* pRegionPoint = NULL;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i = 0U;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_StoreRules");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession=%d,pRulesEvent=%p", hSharedSession, pRulesEvent);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (pRulesEvent == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_GetSpot(hSharedSession, pRulesEvent, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	if(pSpotBuffer != NULL)
	{
		if((AsmlibSoSignalExceptionEnabled == true) && (pSpotBuffer->m_pRulesInfo == NULL) &&
			((pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL) || (pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL)))
		{
			/*When signal exception is enabled we do not expect to receive the splice 
			information before rules. If it is received in such sequence then all the 
			spot information is discarded, without errors */
			pSpotBuffer->m_pRulesInfo = pRulesEvent;
			status = ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
		}
		else
		{
			status = ASMLIB_SO_StoreEvent(pSpotBuffer, pRulesEvent, &pRegionPoint);
			ASM_ERR_OK_GO(status);

			if(pSpotBuffer->m_pRulesInfo == pRulesEvent)
			{
				pSpotBuffer->m_bHasStreamData = true;

				status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber);
				ASM_ERR_OK_GO(status);
				ASM_ERR_CHECK_RAISE(nSessionsNumber > 0U, status, ASM_COMMON_SESSION_STATUS_FAILURE);

				/* currently we expect that the StoreRules function is called only 
				for streaming data. So search for a streamin session type (Live or record) */
				for(i=0U; i<nSessionsNumber; i++)
				{
					status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
					ASM_ERR_OK_GO(status);

					if((eSessionType == E_ASMLIB_SESSION_TYPE_LIVE) || 
						(eSessionType == E_ASMLIB_SESSION_TYPE_RECORD))
					{
						hSession = phSessions[i];
						break;
					}
				}
				ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, 
					status, ASM_COMMON_SESSION_STATUS_FAILURE);

				status = ASMLIB_SO_ProcessRules(hSession, pSpotBuffer);
				ASM_ERR_OK_GO(status);
			}
		}
	}
	else
	{
		status = ASMLIB_SD_FreeEvent(pRulesEvent);
		pRulesEvent = NULL;
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		if(pRulesEvent != NULL) 
		{
			if((pSpotBuffer != NULL) && (pSpotBuffer->m_pRulesInfo == pRulesEvent))
			{
				pSpotBuffer->m_pRulesInfo = NULL;
			}

			(void)ASMLIB_SD_FreeEvent(pRulesEvent);
		}
	}

	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSharedSession =%d, status = 0x%x", hSharedSession, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_StoreSpliceInfo(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										ASMLIB_SD_EVENT_EXT* pSpliceEvent, 
										bool *pMeasurePosition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer=NULL;
	ASMLIB_DATA_STORED_MSG msgData;
	bool bEntriesExist = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_StoreSpliceInfo");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, pSpliceEvent = %p", hSharedSession, pSpliceEvent);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (pSpliceEvent == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_GetSpot(hSharedSession, pSpliceEvent, &pSpotBuffer);
	if(status == ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS)
	{
		bEntriesExist = true;
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}
	ASM_ERR_OK_GO(status);

	if(bEntriesExist == true)
	{
		switch (pSpliceEvent->signaling_data_ext.p_splice_event.point_type)
		{
		case E_ASMLIB_SD_POINT_OUT_POINT:
			/* We do not expect to receive Splice Out information, when entries already exist for this MatchID, because the entries' creation 
			requires Splice Out and list of Ads, which means that the Splice Out information was already received to create them.*/
			status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
			break;
		case E_ASMLIB_SD_POINT_IN_POINT:
			/* in future may be we should check here that the next entry after the last entry 
			with the same match id has stream point pts equal to the splice in pts */
			status = ASMLIB_SD_FreeEvent(pSpliceEvent);
			pSpliceEvent = NULL;
			break;
		default:
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
			break;
		}
	}
	else
	{
		if(pSpotBuffer != NULL)
		{
			msgData.m_hSharedSession = hSharedSession;
			msgData.m_nSpotID = pSpotBuffer->m_nSpotID;

			if((pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_INVALID) && 
				(pSpliceEvent->signaling_data_ext.region_type != pSpotBuffer->m_eType))
			{
				status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				ASM_ERR_OK_GO(status);
			}

			pSpotBuffer->m_eType = pSpliceEvent->signaling_data_ext.region_type;

			switch (pSpliceEvent->signaling_data_ext.p_splice_event.point_type)
			{
			case E_ASMLIB_SD_POINT_OUT_POINT:
				ASM_LOG_LOW_REPORT_3("Splice out for this spot: out PTS:%x%08x duration:%d",
						xint64_t_high(pSpliceEvent->signaling_data_ext.p_splice_event.splice_point_pts),
						xint64_t_low(pSpliceEvent->signaling_data_ext.p_splice_event.splice_point_pts),
						xint64_t_low(pSpliceEvent->signaling_data_ext.p_splice_event.duration));

				status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
				ASM_ERR_OK_GO(status);

				ASM_LOG_LOW_REPORT_2("last splice in for this SO PTS:%x%08x",
						xint64_t_high(&pSubstitutionObject->m_nLastSpliceInPts),
						xint64_t_low(&pSubstitutionObject->m_nLastSpliceInPts));

				/*** Compare start time (splice out point) of new splice def with end time (splice in point) of previous splice    ***/
				/*** def. If they are back to back or more than minimum allowed separation apart process new splice def, otherwise ***/
				/*** this spot is illegal so discard splice def, abort any ongoing rules evaluation for the spot, drop the rules   ***/
				/*** and free the spot.                                                                                            ***/

				/* B2B or duration of MAIN is legal */
				if ((xint64_t_cmp(&pSubstitutionObject->m_nLastSpliceInPts, &i64minus_one) == 0) ||
					ASMLIB_SO_IsGapBetweenSubstsLegal(pSpliceEvent->signaling_data_ext.p_splice_event.splice_point_pts, &pSubstitutionObject->m_nLastSpliceInPts))
				{
					ASM_LOG_LOW_REPORT_0("Splice is LEGAL");

					pSubstitutionObject->m_nLastSpliceInPts = xint64_t_add(pSpliceEvent->signaling_data_ext.p_splice_event.splice_point_pts,
							                                               pSpliceEvent->signaling_data_ext.p_splice_event.duration);

					pSpotBuffer->m_OutPoint.m_pSpliceInfo = pSpliceEvent;/*lint !e613 pointer is legal if staus is OK */
					pSpotBuffer->m_bHasStreamData = true;

					ASM_LOG_LOW_REPORT_0("should measure splice position (to be used for estimated offset calculation)");
					*pMeasurePosition = true;

					if(pSpotBuffer->m_bIsRequestDriven == false)
					{
						status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_CHECK_SPOT , &msgData, sizeof(msgData));
					}
				}
				/* Subst too close to previous */
				else
				{
					ASM_LOG_WARNING_4("Discarding splice def since it is not B2B with previous spot but it is too close. Prev in pts=[%u,%u], this out pts=[%u,%u]",
							xint64_t_high(&pSubstitutionObject->m_nLastSpliceInPts),
							xint64_t_low(&pSubstitutionObject->m_nLastSpliceInPts),
							xint64_t_high(pSpliceEvent->signaling_data_ext.p_splice_event.splice_point_pts),
							xint64_t_low(pSpliceEvent->signaling_data_ext.p_splice_event.splice_point_pts));

					/* Abort rules eval and release spot buffer. Ignore return vals as we should continue regardless. */
					(void)ASMLIB_SO_AbortRulesEvaluation(pSpotBuffer);

					(void)ASMLIB_SD_FreeEvent(pSpliceEvent);
				}

				break;
			case E_ASMLIB_SD_POINT_IN_POINT:
				if((pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL) || (pSpotBuffer->m_pRulesInfo != NULL))
				{
					pSpotBuffer->m_InPoint.m_pSpliceInfo = pSpliceEvent;/*lint !e613 pointer is legal if staus is OK */
					pSpotBuffer->m_bHasStreamData = true;

					if(pSpotBuffer->m_bIsRequestDriven == false)
					{
						status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_CHECK_SPOT , &msgData, sizeof(msgData));
					}
				}
				else
				{
					status = ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
					ASM_ERR_OK_GO(status);

					status = ASMLIB_SD_FreeEvent(pSpliceEvent);
					pSpliceEvent = NULL;
					ASM_ERR_OK_GO(status);
				}
				break;
			default:
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
				break;
			}
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
		}
		else
		{
			status = ASMLIB_SD_FreeEvent(pSpliceEvent);
			pSpliceEvent = NULL;
			ASM_ERR_OK_GO(status);
		}
	}
ASM_EXIT_POINT
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		if(pSpliceEvent != NULL) 
		{
			if(pSpotBuffer != NULL) 
			{
				if(pSpotBuffer->m_OutPoint.m_pSpliceInfo == pSpliceEvent)
				{
					pSpotBuffer->m_OutPoint.m_pSpliceInfo = NULL;
				}

				if(pSpotBuffer->m_InPoint.m_pSpliceInfo == pSpliceEvent)
				{
					pSpotBuffer->m_InPoint.m_pSpliceInfo = NULL;
				}

				if((pSpotBuffer->m_OutPoint.m_pSpliceInfo == NULL) &&
					(pSpotBuffer->m_InPoint.m_pSpliceInfo == NULL) &&
					(pSpotBuffer->m_pRulesInfo == NULL) &&
					(pSpotBuffer->m_OutPoint.m_pIndexInfo == NULL) &&
					(pSpotBuffer->m_InPoint.m_pIndexInfo == NULL))
				{
					(void)ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
				}
			}

			if(pSpliceEvent != NULL)
			{
				(void)ASMLIB_SD_FreeEvent(pSpliceEvent);
			}
		}
	}

	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSharedSession =%d, status = 0x%x", hSharedSession, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static void ASMLIB_SO_SetOffset(ASMLIB_SO_PLAYLIST_ENTRY *pEntry,
			   	   	   	 bool startPoint,
			   	   	   	 xint64_t offset,
			   	   	   	 xint64_t packet,
			   	   	   	 bool setPacket) 
{
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_SetOffset");

	/* assumption: pEntry is always of type substitution */
	ASM_ASSERT(pEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	if (startPoint) {

		pEntry->m_StreamPointInfo.m_nOffset = offset;
		pEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		
		/* reset estimated offset which might have been set upon splice event */
		if ((pEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0U)
		{
			pEntry->m_StreamPointInfo.m_nValidFlags &= ~(ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET);
			ASM_LOG_MIL_1("reset estimated stream point offset m_nValidFlags = 0x%x", pEntry->m_StreamPointInfo.m_nValidFlags);		
		}

		if (setPacket) {
			pEntry->m_StreamPointInfo.m_nPacket = packet;
			pEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
		}

		if(pEntry->m_pPrevEntry != NULL) {
			if((pEntry->m_pPrevEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) ||
				(pEntry->m_pPrevEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF)) {

				pEntry->m_pPrevEntry->m_OutPointInfo.m_nOffset = offset;
				pEntry->m_pPrevEntry->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

				/* reset estimated offset which might have been set upon splice event */
				if ((pEntry->m_pPrevEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0U)
				{
					pEntry->m_pPrevEntry->m_OutPointInfo.m_nValidFlags &= ~(ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET);
					ASM_LOG_MIL_1("reset prev entry estimated out point offset m_nValidFlags = 0x%x", pEntry->m_pPrevEntry->m_OutPointInfo.m_nValidFlags);		
				}

				if (setPacket) {
					pEntry->m_pPrevEntry->m_OutPointInfo.m_nPacket = packet;
					pEntry->m_pPrevEntry->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
				}
			}
		}
	}
	else {

		if(pEntry->m_pNextEntry != NULL) {

			pEntry->m_pNextEntry->m_StreamPointInfo.m_nOffset = offset;
			pEntry->m_pNextEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

			if (setPacket) {

				pEntry->m_pNextEntry->m_StreamPointInfo.m_nPacket = packet;
				pEntry->m_pNextEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
			}

			if ((pEntry->m_pNextEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) ||
				(pEntry->m_pNextEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_EOF)) {

				pEntry->m_pNextEntry->m_InPointInfo.m_nOffset = offset;
				pEntry->m_pNextEntry->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

				if (setPacket) {
					pEntry->m_pNextEntry->m_InPointInfo.m_nPacket = packet;
					pEntry->m_pNextEntry->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
				}
			}
		}
	}
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_ComputeAndSetStartOFfsetByPTS(ASMLIB_SO_PLAYLIST_ENTRY * pEntry,xint64_t nOffset) 
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	xint64_t duration_in_ms = i64zero;
	xint64_t duration_in_pts = i64zero;
	xint64_t nOutPts = i64zero;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_ComputeAndSetStartOFfsetByPTS");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pEntry != NULL,status, ASM_COMMON_SESSION_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE(((pEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0U), status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(((pEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0U), status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	/* take care of PTS wrap around for this entry */
	if(xint64_t_cmp(&(pEntry->m_InPointInfo.m_nPTS),&(pEntry->m_OutPointInfo.m_nPTS)) > 0)
	{
		nOutPts = xint64_t_add(&(pEntry->m_OutPointInfo.m_nPTS), &AsmlibMaxPtsValue);
	}
	else
	{
		nOutPts = pEntry->m_OutPointInfo.m_nPTS;
	}

	/* compute the duration in pts */
	duration_in_pts = xint64_t_sub(&nOutPts,&(pEntry->m_InPointInfo.m_nPTS));

	/* convert duration in pts to duration in ms */
	duration_in_ms = xint64_t_div(&duration_in_pts,&AsmlibPtsInMilliSecond);

	/* compute the offset for the start transition of the current entry */
	nOffset = xint64_t_sub(&nOffset,&duration_in_ms);

	ASMLIB_SO_SetOffset(pEntry,
						true/*start point*/,
						nOffset,
						i64zero,
						false/*don't set packet*/);

ASM_EXIT_POINT
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_StoreIndex(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
								   ASMLIB_SD_EVENT_EXT* pIndexEvent,
								   bool 				calcSpliceIndexGap,
								   const xint64_t	 			*pSplicePosition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_PLAYLIST_ENTRY* pEntry = NULL;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	bool bIndexStored = false;
	ASMLIB_PLAYLIST_INDEX_AVAILABLE_MSG msg;
	xint64_t gap = i64zero;


	DIAG_DECLARE_FUNCTION("ASMLIB_SO_StoreIndex");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, pIndexEvent = %p", hSharedSession, pIndexEvent);

	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pIndexEvent != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_ERR_GO_S(pIndexEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SPOT);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	/* We should check if there is any SO entry in the found SO with the same Match ID.
	If such entries already exist, then the index should be stored in that entry
	NOTE: This API  and following implementation do not support multiple Ads per spot!!!*/
    status = ASMLIB_SO_FindEntryByMatchID(pSubstitutionObject, pIndexEvent->signaling_data_ext.match_id, &pEntry,
        (pIndexEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT),
        (pIndexEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT));

	if(SYSTEM_STATUS_IS_OK(status))
	{
		switch(pIndexEvent->signaling_data_ext.p_index_event.point_type)
		{
		case E_ASMLIB_SD_POINT_OUT_POINT:
		
			ASM_LOG_LOW_REPORT_1("got RASP OUT POINT INDEX for SO entry %d", pEntry->m_nSOEntryID );

			ASMLIB_SO_SetOffset(pEntry,
					  	  	  	true/*start point */,
								pIndexEvent->signaling_data_ext.p_index_event.rap_before_splice->time_offset,
								pIndexEvent->signaling_data_ext.p_index_event.rap_before_splice->packet_number,
								true/*set packet*/);
						
			if (calcSpliceIndexGap)
			{
				/* measure gap between latest splice offset to the countdown offset */
				ASM_LOG_LOW_REPORT_4("entry stream point offset [high:%d low:%d], previous spliceInfo position [high:%d low:%d]",
						 xint64_t_high(&pEntry->m_StreamPointInfo.m_nOffset), 
						 xint64_t_low(&pEntry->m_StreamPointInfo.m_nOffset),
 						 xint64_t_high(pSplicePosition), 
						 xint64_t_low(pSplicePosition));

				gap = xint64_t_sub(&pEntry->m_StreamPointInfo.m_nOffset, pSplicePosition);
				measuredSpliceIndexGap = xint64_t_low(&gap);
				ASM_LOG_LOW_REPORT_1("measured gap %d ",measuredSpliceIndexGap);
				
				/* if gap is very big, latest splice position is probably an old irrelevant one */
				if ( measuredSpliceIndexGap > 60000)
				{
					ASM_LOG_WARNING_1("measured Splice-Index Gap seems to be wrong %d, reset value", measuredSpliceIndexGap);
					measuredSpliceIndexGap = 0U;
				}
			}

			msg.m_hSharedSession = hSharedSession;
			msg.m_pEntryAfterTransition = pEntry;

			msg.m_pEntryBeforeTransition =  ((pEntry->m_pPrevEntry != NULL) &&
											 (pEntry->m_pPrevEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)) ?
											pEntry->m_pPrevEntry : NULL;

			status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_INDEX_AVAILABLE ,&msg, sizeof(msg));
			ASM_ERR_OK_GO(status);
			break;
			
		case E_ASMLIB_SD_POINT_IN_POINT:
		
			ASM_LOG_LOW_REPORT_1("got RASP IN POINT INDEX for SO entry %d", pEntry->m_nSOEntryID );

			ASMLIB_SO_SetOffset(pEntry,
								false/*end point */,
								pIndexEvent->signaling_data_ext.p_index_event.rap_before_splice->time_offset,
								pIndexEvent->signaling_data_ext.p_index_event.rap_before_splice->packet_number,
								true/*set packet*/);

			msg.m_hSharedSession = hSharedSession;
			msg.m_pEntryBeforeTransition = pEntry;
			msg.m_pEntryAfterTransition =  ((pEntry->m_pNextEntry != NULL) &&
										    (pEntry->m_pNextEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)) ?
											 pEntry->m_pNextEntry : NULL;

			/* if the offset of the stream point of this entry is not set then compute it using PTS */
			if (((pEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U) &&
				(pEntry->m_isSkipped == false))
			{
				status = ASMLIB_SO_ComputeAndSetStartOFfsetByPTS(pEntry,
				 	 	 	  	  	  	         pIndexEvent->signaling_data_ext.p_index_event.rap_before_splice->time_offset);
				ASM_ERR_OK_GO(status);
			}

			status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_INDEX_AVAILABLE,&msg, sizeof(msg));
			ASM_ERR_OK_GO(status);				
			break;
			
		default:
			status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
			break;
		}
	}
	else
	{
		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASMLIB_SO_FindSpotBuffer(pSubstitutionObject,
						pIndexEvent->signaling_data_ext.match_id, &pSpotBuffer);

			if(SYSTEM_STATUS_IS_OK(status))
			{
				switch (pIndexEvent->signaling_data_ext.p_index_event.point_type)
				{
				case E_ASMLIB_SD_POINT_OUT_POINT:
					pSpotBuffer->m_OutPoint.m_pIndexInfo = pIndexEvent;
					bIndexStored = true;
					break;
				
				case E_ASMLIB_SD_POINT_IN_POINT:
					pSpotBuffer->m_InPoint.m_pIndexInfo = pIndexEvent;
					bIndexStored = true;
					break;
				default:
					status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
					break;
				
				}
			}
		}
	}
		

ASM_EXIT_POINT
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		(void)ASMLIB_SD_FreeEvent(pIndexEvent);
		if (status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
		}
	}
	else
	{
		if(bIndexStored == false)
		{
			status = ASMLIB_SD_FreeEvent(pIndexEvent);
		}
	}

	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSharedSession =%d, status = 0x%x", hSharedSession, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_StoreCalculatedIndexInExisitngItem(ASMLIB_SO_PLAYLIST_ENTRY* pEntry,
											 	 	  	   xint64_t offset) {

		SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
		bool bLocked = false;
	  	xint64_t packetNumber = i64zero;

		DIAG_DECLARE_FUNCTION("ASMLIB_SO_StoreCalculatedIndexInExisitngItem");
		ASM_LOG_FN_ENTRY();

		ASM_ERR_CHECK_RAISE(pEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		/* abort if the entry is not of type substitution */
		ASM_ERR_CHECK_RAISE(pEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_LOG_LOW_REPORT_4("entryID=%d, matchID = 0x%x, offset = stream point: [high:%d low:%d]",
							 pEntry->m_nSOEntryID,pEntry->m_nMatchID,xint64_t_high(&offset),xint64_t_low(&offset));

		ASMLIB_SO_SetOffset(pEntry,
							true/*start point */,
							offset,
							packetNumber,
							false/*set packet*/);

ASM_EXIT_POINT
		(void)ASMLIB_SO_Unlock(&bLocked, &status);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_LOG_FN_EXIT(status);
		return status;
}

SYSTEM_STATUS ASMLIB_SO_SetLastViewedOffset(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
											const ASMLIB_SO_PLAYLIST_ENTRY *pSOEntry,
											xint64_t nOffset)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_SetLastViewedOffset");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE( pSOEntry != NULL ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE( hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, pSOEntry = 0x%x",hSharedSession, pSOEntry);

	ASM_LOG_LOW_REPORT_3("pSOEntry->m_nSOEntryID = %d, nOffset = [high:%d low:%d]",
						 pSOEntry->m_nSOEntryID, xint64_t_high(&nOffset),xint64_t_low(&nOffset));

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	/* save last viewed entry ID and offset */
	pSubstitutionObject->m_nLastViewedEntry = pSOEntry->m_nSOEntryID;
	pSubstitutionObject->m_nLastViewedOffset = nOffset;


ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}


SYSTEM_STATUS ASMLIB_SO_GetLastViewedOffset(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
											const ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry,
											xint64_t *nOffset,
											bool *bOffsetSet)
{
	    SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
		bool bLocked = false;
		ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;

		DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetLastViewedOffset");

		ASM_LOG_FN_ENTRY();

		ASM_ERR_CHECK_RAISE( pSOEntry != NULL ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE( hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE( nOffset != NULL ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE( bOffsetSet != NULL ,status,ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_LOG_LOW_REPORT_2("hSharedSession = %d, pSOEntry = 0x%x",hSharedSession, pSOEntry);

		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		ASM_LOG_LOW_REPORT_2("pSOEntry->m_nSOEntryID = %d, pSubstitutionObject->m_nLastViewedEntry = %d",
							 pSOEntry->m_nSOEntryID, pSubstitutionObject->m_nLastViewedEntry);

		/* get last viewed entry ID and offset */
		if (pSOEntry->m_nSOEntryID == pSubstitutionObject->m_nLastViewedEntry) {
			*nOffset = pSubstitutionObject->m_nLastViewedOffset;
			*bOffsetSet = true;

			ASM_LOG_LOW_REPORT_2("offset retrieved. *nOffset = [high:%d low:%d]",xint64_t_high(nOffset),xint64_t_low(nOffset));
		}
		else {
			*bOffsetSet = false;
		}

	ASM_EXIT_POINT
		(void)ASMLIB_SO_Unlock(&bLocked, &status);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_LOG_FN_EXIT(status);
		return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_GetEntriesCount(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										uint32_t* pnEntries)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetEntriesCount");

	if((pnEntries == NULL) || (hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	*pnEntries = pSubstitutionObject->m_nListSize;/*lint !e613 pointer is checked at the beginning of the function */
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, num entries = %d", hSharedSession, *pnEntries);

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									ASM_COMMON_PLAYLIST_ENTRY_TYPE eType,
									SYSTEMLOCATOR_Handle hLocator,
									ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, eType = %d", hSharedSession, eType);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) && (ppNewEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);


		status = ASMLIB_SO_CreateSOPlaylistEntry(pSubstitutionObject, ppNewEntry);
		ASM_ERR_OK_GO(status);

		if((*ppNewEntry) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
		}
		ASM_ERR_OK_GO(status);

		(*ppNewEntry)->m_eType = eType;
		(*ppNewEntry)->m_hLocator = hLocator;
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	if(ppNewEntry != NULL)
	{
		ASM_LOG_MIL_5("hSharedSession =%d, pSubstitutionObject= %p, eType = %d, ppNewEntry = %p, status = 0x%x", 
					   hSharedSession, pSubstitutionObject, eType, *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_2(" Prev entry = %p, Next Entry = %p, ", 
							(*ppNewEntry)->m_pPrevEntry, (*ppNewEntry)->m_pNextEntry);
		}
	}
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_InsertEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry,
									ASM_COMMON_PLAYLIST_ENTRY_TYPE eType,
									SYSTEMLOCATOR_Handle hLocator,
									ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_InsertEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, eType = %d", hSharedSession, eType);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) && (ppNewEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, pPrecedingEntry, ppNewEntry);
		ASM_ERR_OK_GO(status);

		if((*ppNewEntry) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
		}
		ASM_ERR_OK_GO(status);

		(*ppNewEntry)->m_eType = eType;
		(*ppNewEntry)->m_hLocator = hLocator;
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	if((ppNewEntry != NULL) && (pPrecedingEntry!=NULL))
	{
		ASM_LOG_MIL_5("hSharedSession =%d, pSubstitutionObject= %p, pPrecedingEntry = %p, eType = %d, status = 0x%x", 
						hSharedSession, pSubstitutionObject, pPrecedingEntry, eType, status);
		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_3("pNewEntry = %p, Prev entry = %p, Next Entry = %p", *ppNewEntry, (*ppNewEntry)->m_pPrevEntry, (*ppNewEntry)->m_pNextEntry);
		}
	}
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_AttachEntry(ASMLIB_SO_PLAYLIST_ENTRY* pEntry, 
									ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE eUseType)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_AttachEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("pEntry = %p, eUseType = %d", pEntry, eUseType);

	if((pEntry == NULL) || (eUseType==E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NONE) 
		|| (eUseType>=E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_LAST))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		switch (eUseType)
		{
		case E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_LOCKED:
			pEntry->m_nLockedRefCounter++;
			break;
		case E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NOT_LOCKED:
			pEntry->m_nNotLockedRefCounter++;
			break;
		default:
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
			break;
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_DetachEntry(ASMLIB_SO_PLAYLIST_ENTRY* pEntry, 
									ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE eUseType)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_DetachEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("pEntry = %p, eUseType = %d", pEntry, eUseType);

	if((pEntry == NULL) || (eUseType==E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NONE) 
		|| (eUseType>=E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_LAST))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		switch (eUseType)
		{
		case E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_LOCKED:
			if(pEntry->m_nLockedRefCounter>0U)
			{
				pEntry->m_nLockedRefCounter--;
			}
			else
			{
				status = ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION;
			}
			break;
		case E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NOT_LOCKED:
			if(pEntry->m_nNotLockedRefCounter>0U)
			{
				pEntry->m_nNotLockedRefCounter--;
			}
			else
			{
				status = ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION;
			}
			break;
		default:
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
			break;
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_DestroyEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									 ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_DestroyEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, pEntry = %p", hSharedSession, pEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) && (pEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		ASM_LOG_LOW_REPORT_1("MatchID = %d", pEntry->m_nMatchID);

		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		/*Destroy the entry only if there are not any other references */
		if((pEntry->m_nLockedRefCounter == 0U) && (pEntry->m_nNotLockedRefCounter == 0U))
		{
			status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_SO_DestroySOPlaylistEntry(pSubstitutionObject, pEntry);
			ASM_ERR_OK_GO(status);
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_4("hSharedSession =%d, pSubstitutionObject= %p, pEntry = %p, status = 0x%x", hSharedSession, pSubstitutionObject, pEntry, status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_RulesEvaluated(const ASMLIB_ADS_ARRAY_DATA* pData)
{
    SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
    ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
    ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
    ASMLIB_DATA_STORED_MSG msgData;
    bool					bLocked = false;

    DIAG_DECLARE_FUNCTION("ASMLIB_SO_RulesEvaluated");

    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE(pData != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

    ASM_LOG_LOW_REPORT_2("pData->m_eRequestState = %d, pData->m_hPlaylist = %d",
        pData->m_eRequestState, pData->m_hPlaylist);

    status = ASMLIB_SO_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    status = ASMLIB_SO_FindByAtmHandle(pData->m_hPlaylist, &pSubstitutionObject, &pSpotBuffer);
    ASM_ERR_OK_GO(status);

    if (pSpotBuffer->m_bRulesEvaluationAborted)
    {
        /* we requested abort but couldn't delete the spot data until now, as ownership was with ATM ! */
        ASM_LOG_LOW_REPORT_0("Rules evaluation aborted and ATM is done, we must now delete the spot data");

        status = ASMLIB_SO_RulesEvaluationAborted(pSubstitutionObject, pSpotBuffer);
        ASM_ERR_OK_GO(status);
    }
    else
    {
        switch (pData->m_eRequestState)
        {
            case E_ATM_COMMON_REQUEST_STATE_SUCCESS:
                if(AsmlibMaxAdsInSpot < pData->m_nArraySize)
                {
                    status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
                    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
                    status = ASMLIB_SO_RulesEvaluationAborted(pSubstitutionObject, pSpotBuffer);
                    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
                }
                else
                {
                    ASM_LOG_LOW_REPORT_3("Rules evaluated succesfully - pData->m_pAdArray=0x%x pData->m_nArraySize=%d pSpotBuffer->m_nSpotID=%d", pData->m_pAdArray, pData->m_nArraySize, pSpotBuffer->m_nSpotID);
                    pSpotBuffer->m_hAtmHandle = ATM_COMMON_HANDLE_INVALID;
                    pSpotBuffer->m_nAdsArraySize = pData->m_nArraySize;
                    pSpotBuffer->m_bRulesAreEvaluated = true;
                    ASM_ASSERT(pSpotBuffer->m_pAdsArray == pData->m_pAdArray);
       
                if (pSpotBuffer->m_nAdsArraySize == 0U)
                {
                    ASM_LOG_LOW_REPORT_0("ads array size 0");
                    pSpotBuffer->adsFailReason = E_ASMLIB_SO_SKIP_REASON_AD_NOT_FOUND;
                }

                msgData.m_hSharedSession = pSubstitutionObject->m_hSharedSession;
                msgData.m_nSpotID = pSpotBuffer->m_nSpotID;

                if(pSpotBuffer->m_bIsRequestDriven == false)
                {
                    ASM_LOG_LOW_REPORT_0("check for live spot processing "); 
                    status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_CHECK_SPOT , &msgData, sizeof(msgData));
                }
                else
                {
                    ASM_LOG_LOW_REPORT_0("check for fetch spot processing "); 
                    status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_CONTENT_PREPARED , &msgData, sizeof(msgData));
                }
            }
            break;

        case E_ATM_COMMON_REQUEST_STATE_ERROR:

            ASM_LOG_ERROR_0("Error occurred during rules evaluation, recovering by skipped event");

            if(pSpotBuffer->m_bIsRequestDriven == false)
            {
                /* assert in debug, release spot in release version */
                status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
                ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

                /* in any case abort evaluation, because we do not expect any further notifications from ATMLIB */
                status = ASMLIB_SO_RulesEvaluationAborted(pSubstitutionObject, pSpotBuffer);
                ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
            }
            else
            {
                /* Rules evaluated for playback session type  */
                pSpotBuffer->m_hAtmHandle = ATM_COMMON_HANDLE_INVALID;
                pSpotBuffer->m_nAdsArraySize = 0U;
                pSpotBuffer->m_bRulesAreEvaluated = true;
                pSpotBuffer->adsFailReason = E_ASMLIB_SO_SKIP_REASON_ATM_ERROR;

                msgData.m_hSharedSession = pSubstitutionObject->m_hSharedSession;
                msgData.m_nSpotID = pSpotBuffer->m_nSpotID;
                status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_FETCH_CONTENT_PREPARED , &msgData, sizeof(msgData));
            }
            break;
        case E_ATM_COMMON_REQUEST_STATE_ABORTED:
            if(pSpotBuffer->m_bRulesEvaluationAborted == false)
            {
                ASM_LOG_ERROR_0("Abort was NOT requested for the spot!!!");
                status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
                ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
            }

                /* in any case abort evaluation, because we do not expect any further notifications from ATMLIB */
                status = ASMLIB_SO_RulesEvaluationAborted(pSubstitutionObject, pSpotBuffer);
                ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
                break;
            default:
                ASM_LOG_WARNING_0("pData->m_eRequestState NOT SUPPORTED");
                status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
                break;
        }
    }
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    (void)ASMLIB_SO_Unlock(&bLocked, &status);
    ASM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_IsReadyToProcess(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										 ASMLIB_SO_SPOT_ID nSpotID, 
										 bool* pbIsReady)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	xint64_t nDurationInMs = i64zero;
	uint32_t nExpectedDuration = 0U;
	bool bIgnoreLiveCampaigns = false;
	uint32_t i = 0U;
	uint32_t nOverallDuration= 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_IsReadyToProcess");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, nSpotID=%d", 
		hSharedSession, nSpotID);

	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nSpotID != ASMLIB_SO_SPOT_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbIsReady != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pbIsReady = false;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject,nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	/* We cannot process the spot until we have splice out info received and already processed ads list */
	if((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SPOT) && (pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL) && 
		(pSpotBuffer->m_pAdsArray != NULL) && (pSpotBuffer->m_bRulesAreEvaluated == true) && 
		(pSpotBuffer->m_bRulesEvaluationAborted == false))
	{
		/* In case of playback session with no ads allow processing so skipped event will be inserted */
		if ((pSpotBuffer->m_bIsRequestDriven == true) &&  (pSpotBuffer->m_nAdsArraySize == 0U))
		{
			*pbIsReady = true;
			ASM_LOG_LOW_REPORT_0("Ads overall duration is 0");
		}
		else
		{
			ASM_LOG_LOW_REPORT_0("Splice and Rules received");

			/* Calculate the overall duration of ads in the list */
			for(i=0U; i<pSpotBuffer->m_nAdsArraySize; i++)
			{
				nOverallDuration += pSpotBuffer->m_pAdsArray[i].duration;
				
				if(pSpotBuffer->m_pAdsArray[i].ad_type == (uint32_t)E_ATM_COMMON_AD_TYPE_LIVE)
				{
					/* there are no in-pts and out-pts for live campaigns, use the stream duration received from ATM */
					if (pSpotBuffer->m_bIsRequestDriven == true)
					{
						/* for playback session live campaign will ne inserted as skipped spot */
						pSpotBuffer->adsFailReason = E_ASMLIB_SO_SKIP_REASON_LIVE_CAMPAIGN;
						ASM_LOG_LOW_REPORT_0("Live campaign will be set as skipped spot");
					}
					else
					{
						/* for live session Live campaigns should be thrown away */
						bIgnoreLiveCampaigns = true;
						ASM_LOG_LOW_REPORT_0("spot found to be Live campaign and will be ignored");						
					}
				}
				else
				{
					/* if there was PTS wrap around, then add 2^33 to out pts for calculations only */
					nDurationInMs = ASMLIB_SO_CalcPtsDuration(&(pSpotBuffer->m_pAdsArray[i].in_pts), 
														  &(pSpotBuffer->m_pAdsArray[i].out_pts));

					nDurationInMs = xint64_t_div(&nDurationInMs, &AsmlibPtsInMilliSecond);
					pSpotBuffer->m_pAdsArray[i].duration = xint64_t_low(&nDurationInMs); 
				}
			}

			nDurationInMs = xint64_t_div(pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.duration, &AsmlibPtsInMilliSecond);
			ASM_ERR_CHECK_RAISE(xint64_t_high(&nDurationInMs) == 0, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);
			nExpectedDuration = xint64_t_low(&nDurationInMs);

			/* Expected duration of spot should be not zero and it should be equal to overall ads duration. 
			Moreover, we do not expect to receive any Live campaigns at the moment */
			if((nExpectedDuration != 0U) && (nOverallDuration <= (nExpectedDuration + AsmMaxSpotDurationDifference)) && 
				(nOverallDuration >= (nExpectedDuration - AsmMaxSpotDurationDifference)) && (bIgnoreLiveCampaigns == false))
			{
				*pbIsReady = true;

				if(nOverallDuration != nExpectedDuration)
				{
					ASM_LOG_WARNING_2("Ads overall duration = %d is not equal to the expected one = %d", 
						nOverallDuration, nExpectedDuration);

					if (pSpotBuffer->m_nAdsArraySize == 1U)
					{
						/* MSM needs exact PTS back to live, so override ATM duration with duration from SCTE35 */
						pSpotBuffer->m_pAdsArray[0].duration = nExpectedDuration;
					}
				}
			}
			else
			{
				if( (nOverallDuration != 0U) && (!bIgnoreLiveCampaigns) )
				{
					/* print an error and assert only if the list is not empty. */
					ASM_LOG_ERROR_3("Problems in the spot: Overall duration of ads = %d , splice duration = %d, AsmMaxSpotDurationDifference = %d", 
									nOverallDuration, nExpectedDuration, AsmMaxSpotDurationDifference);
					status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
					ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				}

				/* in any case release the array */
				status = ASMLIB_SO_ReleaseAdsArray(pSpotBuffer, true);
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

				/* in release version we would like to ignore the spot*/
				status = ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
				ASM_ERR_OK_GO(status);
			}
		}
	}
	else
	{
		if ( ((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) || (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT)) && (pSpotBuffer->m_bIsRequestDriven == true))
		{
			/* skipped spot should will be processed as skipped event */
			ASM_LOG_LOW_REPORT_0("skipped spot should be processed ");
			*pbIsReady = true;

			/* Do NOT release Adds array here - it will be done later. If ATM is still using the array freeing here causes chaos, and in any
            case in all code paths the code ensures the array is freed when no longer needed. */
 		}
		else
		{
			ASM_LOG_LOW_REPORT_0("Splice or rules missing");
		}
	}

	ASM_LOG_LOW_REPORT_1(" IsReady = %d",*pbIsReady);

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_GetAdsList(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
								   ASMLIB_SO_SPOT_ID nSpotID,
								   ATM_COMMON_AD_ENTRY_DATA** ppAdsArray,
								   uint16_t* pnAdsArraySize)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetAdsList");

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)  || (nSpotID == ASMLIB_SO_SPOT_ID_INVALID) || 
		(ppAdsArray == NULL) || (pnAdsArraySize == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppAdsArray = NULL;
		*pnAdsArraySize = 0U;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSpotByID(pSubstitutionObject,nSpotID, &pSpotBuffer);
		ASM_ERR_OK_GO(status);

		/* spot type may be skippedSpot in case of append inside substitution and in this case ignore ATM ad result */
		if((pSpotBuffer->m_bRulesAreEvaluated == true) && (pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT))
		{
			*ppAdsArray = pSpotBuffer->m_pAdsArray;
			*pnAdsArraySize = pSpotBuffer->m_nAdsArraySize;
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_GetPrecedingEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										  ASMLIB_SO_SPOT_ID nSpotID,
										  ASMLIB_SO_PLAYLIST_ENTRY** ppPrecedingEntry,
										  bool* pbPrecedingEntryIsLast,
										  xint64_t* pnNextStreamPtsPoint, /* returned valid only for substitution spots */
										  xint64_t* pnNextStreamOffsetPoint /* returned valid only for substitution spots */)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_PLAYLIST_ENTRY* pCurrentEntry = NULL;
	bool bReleaseSpot = false;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	xint64_t nCheckOffset = i64zero;
	xint64_t nCheckPTS = i64zero;
	bool bOffsetStartPoint = true;
	bool bPtsStartPoint = true;
	bool bOffsetValid = true;
	bool bPtsValid = true;
	ASMLIB_SO_COMPARASION_TYPE eType = E_ASMLIB_SO_COMPARASION_TYPE_NONE;
	int nComparasionResult = 0;
	bool attachToHead = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetPrecedingEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_4("hSharedSession = %d, nSpotID = %d, ppPrecedingEntry = %p, pbPrecedingEntryIsLast = %p", 
		hSharedSession, nSpotID, ppPrecedingEntry, pbPrecedingEntryIsLast);

	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nSpotID != ASMLIB_SO_SPOT_ID_INVALID,				    status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(ppPrecedingEntry != NULL,								status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbPrecedingEntryIsLast != NULL,							status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*ppPrecedingEntry = NULL;
	*pbPrecedingEntryIsLast = false;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject,nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);		

	ASM_ERR_CHECK_RAISE_S((pSubstitutionObject->m_pTail != NULL) && (pSubstitutionObject->m_pHead != NULL), status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

	ASM_ERR_CHECK_RAISE(((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN) || 
				 		 (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SPOT) ||
						 (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) ||
                         (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) ||
						 (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_BOF)), status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	if(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_BOF)
	{
		*ppPrecedingEntry = NULL;
	}
	else
	{
		if((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN)&& 
			(pSpotBuffer->m_InPoint.m_pIndexInfo != NULL)) 
		{
			nCheckOffset = pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			bOffsetStartPoint = false;
		}
		else
		{
			if(pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
			{
				nCheckOffset = pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			}
			else
			{
				bOffsetValid = false;
			}

			if(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN)
			{
				bOffsetStartPoint = false;
			}
		}

		/* find out related PTS and which point (start or end) of playlist entry must be compared */
		if((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN)&& 
			(pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL)) 
		{
			nCheckPTS = *(pSpotBuffer->m_InPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
		}
		else
		{
			/* GC-hole GAP spot doesn't have PTS points */
			if( (pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL) &&
			     (pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) )
			{
				nCheckPTS = *(pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
			}
			else
			{
				bPtsValid = false;
			}

			if(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN)
			{
				bPtsStartPoint = false;
			}
		}

		ASM_ERR_CHECK_RAISE((bOffsetValid == true) || (bPtsValid == true), status, ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);

		/* search for match id in the list, if exists already - assert*/
		pCurrentEntry = pSubstitutionObject->m_pTail;
		while(pCurrentEntry != NULL)
		{
			if((pSpotBuffer->m_nMatchID != ASMLIB_SD_MATCH_ID_INVALID) && (pCurrentEntry->m_nMatchID == pSpotBuffer->m_nMatchID))
			{
                ASM_LOG_WARNING_2("Entry with this match_id already exists! pSpotBuffer->m_nMatchID = %d pCurrentEntry->m_nMatchID=%d", pSpotBuffer->m_nMatchID,pCurrentEntry->m_nMatchID );
                /* only warning since it became legal scenario for GC hole starts and ends in the middle of S1: --|S1out|GC-hole|S1in|--
                bReleaseSpot = true;
                break; */
			}

			/*search in the shared list entry with defined out point less than splice out pts. */
			if((*ppPrecedingEntry) == NULL)
			{
				if( ((pCurrentEntry->m_StreamPointInfo.m_nValidFlags & (uint32_t)ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0U) ||
					((pCurrentEntry->m_StreamPointInfo.m_nValidFlags & (uint32_t)ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U))
				{
					nComparasionResult = ASMLIB_SO_CompareStreamPoint(pSpotBuffer, pCurrentEntry, nCheckOffset, bOffsetValid, nCheckPTS, bPtsValid, &eType);

					if((eType != E_ASMLIB_SO_COMPARASION_TYPE_OFFSET) && (eType != E_ASMLIB_SO_COMPARASION_TYPE_PTS))
					{
						pCurrentEntry=pCurrentEntry->m_pPrevEntry;
						continue;
						/*bReleaseSpot = true;
						break;*/
					}

					if(nComparasionResult == 0)
					{
					   /* GC hole or main near GC hole should be added after the overlapping entry, not before */
						if ( (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) ||
						
							 ( (pCurrentEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)	&&					
							   ( ((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN) && (pSpotBuffer->m_bIsNearGcHole)) ||
							     ((pCurrentEntry->m_pPrevEntry != NULL) && 
							      (pCurrentEntry->m_pPrevEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) &&
								  (pCurrentEntry->m_pPrevEntry->m_isGAP == true)))))
						{
							ASM_LOG_LOW_REPORT_1("New spot buffer found to be GC hole or main near GC %d", pCurrentEntry->m_eType);
							*ppPrecedingEntry = pCurrentEntry;
							break;
						}
						/* if it is not region start point and the point is equal, 
						then the preceding entry is the previous one */
						if(((eType == E_ASMLIB_SO_COMPARASION_TYPE_OFFSET)&&(bOffsetStartPoint == false)) || 
							((eType == E_ASMLIB_SO_COMPARASION_TYPE_PTS)&&(bPtsStartPoint == false)))
						{	
							pCurrentEntry = pCurrentEntry->m_pPrevEntry;
							*ppPrecedingEntry = pCurrentEntry;
							
							if(pCurrentEntry != NULL)
							{
								if(pCurrentEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
								{
									*ppPrecedingEntry = pCurrentEntry->m_pPrevEntry;
								}
							}
							if(pSpotBuffer->m_nMatchID == ASMLIB_SD_MATCH_ID_INVALID)
							{
								if (*ppPrecedingEntry == NULL)
								{
									/* reached head of list */
									ASM_LOG_LOW_REPORT_0("reached head of list");
									attachToHead = true;
								}
								break;
							}
						}
						else /* if bStartPoint is false, then we always take a previous entry which can be substitution 
							 in some cases (after unk entry), so check if it is substitution only for bStartPoint == true*/
						{
							if(pCurrentEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
							{
								*ppPrecedingEntry = pCurrentEntry->m_pPrevEntry;

								/* do not exit from the loop if the MatchID is valid, 
								to check that there are not entry with the same MatchID */
								if(pSpotBuffer->m_nMatchID == ASMLIB_SD_MATCH_ID_INVALID)
								{
									break;
								}
							}
							else
							{
								/* In case of error release the spot*/
								ASM_LOG_ERROR_0("there is another spot already exists at the same PTS position!!!");
								bReleaseSpot = true;
								break;
							}
						}
					}
					else
					{
						if(nComparasionResult < 0)
						{
							*ppPrecedingEntry = pCurrentEntry;

							if((pCurrentEntry == NULL) || (pSpotBuffer->m_nMatchID == ASMLIB_SD_MATCH_ID_INVALID))
							{
								break;
							}
							/* do not add break here because we want to go through the whole list to search for the same match_id in any case */
						}
                        else
						{
							ASM_LOG_LOW_REPORT_0("nComparasionResult > 0 ");

							if (pCurrentEntry->m_pPrevEntry == NULL)
							{
								ASM_LOG_LOW_REPORT_0("attach as head of list");
								/* reached head of list */
								*ppPrecedingEntry = NULL;
								attachToHead = true;
							}
						}
					}
				}
			}

			pCurrentEntry=pCurrentEntry->m_pPrevEntry;
		}
	}

	if(bReleaseSpot == true)
	{
		if(pSpotBuffer->m_pAdsArray != NULL)
		{
			status = ASMLIB_SO_ReleaseAdsArray(pSpotBuffer, true);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		status = ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
		ASM_ERR_OK_GO(status);		

		/* in any case we should exit the function with an error */
		ASM_ERR_RAISE(status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);
	}

	if(((*ppPrecedingEntry) == NULL) && (pSubstitutionObject->m_pTail != NULL)  && (attachToHead == false))
	{
		ASM_LOG_LOW_REPORT_0("setting ppPrecedingEntry to tail");
		if((pSubstitutionObject->m_pTail == pSubstitutionObject->m_pHead) &&
			(pSubstitutionObject->m_pTail->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET))
		{
			(*ppPrecedingEntry)=pSubstitutionObject->m_pTail;
		}
	}

	if((*ppPrecedingEntry) == pSubstitutionObject->m_pTail)
	{
			ASM_LOG_LOW_REPORT_0("ppPrecedingEntry is last");
		*pbPrecedingEntryIsLast = true;
	}

ASM_EXIT_POINT
	if(pSpotBuffer != NULL)
	{
		if((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SPOT) ||
		   (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT)
           || (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
		{
			if(pnNextStreamPtsPoint != NULL)
			{
				if(pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL)
				{
					(*pnNextStreamPtsPoint) = *(pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.
						p_splice_event.splice_point_pts);
				}
				else
				{
					*pnNextStreamPtsPoint = i64zero;
				}
			}
					
			if(pnNextStreamOffsetPoint != NULL)
			{
				if(pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
				{
					(*pnNextStreamOffsetPoint) = pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.
						p_index_event.rap_before_splice->time_offset;
				}
				else
				{
					*pnNextStreamOffsetPoint = i64zero;
				}
			}
		}
	}
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if((ppPrecedingEntry != NULL) && (pbPrecedingEntryIsLast != NULL))
	{
		ASM_LOG_MIL_3("pPrecedingEntry = %p, bPrecedingEntryIsLast = %d, status = 0x%x", 
			*ppPrecedingEntry, *pbPrecedingEntryIsLast, status);

		if(*ppPrecedingEntry != NULL)
		{
			ASM_LOG_MIL_2("Preceding entry: Match ID = %d, Type = %d", 
				(*ppPrecedingEntry)->m_nMatchID, (*ppPrecedingEntry)->m_eType);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_PrepareProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										  const ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
										  ASMLIB_SO_SPOT_ID nSpotID, 
										  ASMLIB_METADATA_INDEX hMetadataID,
										  bool bStreaming,
										  bool* pbUnkEntryIsRequired,
										  bool* pbUpdatePreceding)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	xint64_t nCheckPTS = i64zero;
	xint64_t nEntryEndOffset = i64zero;
	xint64_t nSpotStartOffset = i64zero;
	bool 	 compareByOffset = false;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_PrepareProcessing");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_4("hSharedSession = %d, nSpotID = %d, hMetadataID = %d, bStreaming = %d", 
		hSharedSession, nSpotID, hMetadataID, bStreaming);

	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pPrecedingEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nSpotID != ASMLIB_SO_SPOT_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbUnkEntryIsRequired != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pbUpdatePreceding != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_LOG_LOW_REPORT_4("PrecedingEntry = %p, PrecedingEntry type = %d, prev entry = %p, next entry = %p", 
			pPrecedingEntry, pPrecedingEntry->m_eType, pPrecedingEntry->m_pPrevEntry, pPrecedingEntry->m_pNextEntry);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pbUnkEntryIsRequired = false;
	*pbUpdatePreceding = false;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject, nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	if ((pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) ||
		(pPrecedingEntry->m_isGAP == true))
	{
		compareByOffset = true;
	}
	else{	
	if((pPrecedingEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) && 
		(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN))
	{
		if(ASMLIB_SO_IsSameMainAsset(pSubstitutionObject, pPrecedingEntry, 
			pSpotBuffer, hMetadataID) == true)
		{
			*pbUpdatePreceding = true;
		}

		if(*pbUpdatePreceding == false) 
		{
			*pbUnkEntryIsRequired = true;
            ASM_LOG_LOW_REPORT_0("Unknown entry required since two mains don't match");
		}
	}
	else
	{
		if((pPrecedingEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) == 0U)
		{
			/* also if there is not end point it can be still the main asset live streaming entry, 
			which must be updated by Create Transition in such case */
			if(!((pPrecedingEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) &&
				(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SPOT) &&
				(bStreaming == true)))
			{
				compareByOffset = true;
				/**pbUnkEntryIsRequired = true;*/
                ASM_LOG_LOW_REPORT_0("Here 1");
			}
		}
		else
		{
			nCheckPTS = ASMLIB_SO_GetEntryEndPoint(pPrecedingEntry);

			if(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN)
			{

				if(pSpotBuffer->m_InPoint.m_pSpliceInfo == NULL) 
				{
					*pbUnkEntryIsRequired = true;
                    ASM_LOG_LOW_REPORT_0("Unknown entry required since no in point splice info");
				}
				else
				{
					if(ASMLIB_SD_IsClosePTSPoint(&(nCheckPTS), pSpotBuffer->m_InPoint.
						m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts) == false)
					{
						*pbUnkEntryIsRequired = true;
                        ASM_LOG_LOW_REPORT_0("Unknown entry required since in point splice pts not close to entry end point");
					}
				}
			}
			else
			{
                    if (pSpotBuffer->m_OutPoint.m_pSpliceInfo == NULL)
                    {
                        *pbUnkEntryIsRequired = true;
                        ASM_LOG_LOW_REPORT_0("Unknown entry required since no out point splice info");
                    }
                    else
                    {
                        if (ASMLIB_SD_IsClosePTSPoint(&(nCheckPTS), pSpotBuffer->
                            m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.
                            splice_point_pts) == false)
                        {
				*pbUnkEntryIsRequired = true;
				ASM_LOG_LOW_REPORT_0("Unknown entry required since out point splice pts not close to entry end point");
                        }
                    }
                }
            }
	}}

	if (compareByOffset)
	{
		/* no PTS for GC holes, compare by offset */
		ASM_LOG_LOW_REPORT_0("compare by offset");
		
		nEntryEndOffset = ASMLIB_SO_GetEntryEndPointOffset(pPrecedingEntry);
		
		if (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN)
		{
			if (pSpotBuffer->m_InPoint.m_pIndexInfo != NULL)
			{
				nSpotStartOffset = pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			}
		}
		else
		{
			if(pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
			{
				nSpotStartOffset = pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			}
		}
		
		ASM_LOG_LOW_REPORT_4("nEntryEndOffset = [%u,%u], nSpotStartOffset = [%u,%u]",
						xint64_t_high(&nEntryEndOffset), xint64_t_low(&nEntryEndOffset),
						xint64_t_high(&nSpotStartOffset), xint64_t_low(&nSpotStartOffset)); 

		if((ASMLIB_SO_IsCloseOffsetPoint(&nEntryEndOffset, &nSpotStartOffset)==false) || IS_ZERO(&nEntryEndOffset))
		{
			ASM_LOG_LOW_REPORT_0("start point offset not close to entry end point offset");
			*pbUnkEntryIsRequired = true;
		}
	}
	
	ASM_LOG_LOW_REPORT_2("pbUnkEntryIsRequired = %d, pbUpdatePreceding = %d", *pbUnkEntryIsRequired, *pbUpdatePreceding);


ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateRequestedAdTransition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
												  ASMLIB_SO_SPOT_ID nSpotID,
												  ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
												  const ATM_COMMON_AD_ENTRY_DATA* pAdData, 
												  xint64_t* pnNextStreamPtsPoint, 
												  xint64_t* pnNextStreamOffsetPoint,
												  ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	xint64_t nAdDuration = i64zero;
	SYSTEMLOCATOR_Handle hCloneLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateRequestedAdTransition");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_7("hSharedSession = %d, nSpotID = %d, pPrecedingEntry = %p, pAdData = %p, pnNextStreamPtsPoint = %p, pnNextStreamOffsetPoint = %p, ppNewEntry = %p", 
		hSharedSession, nSpotID, pPrecedingEntry, pAdData, pnNextStreamPtsPoint, pnNextStreamOffsetPoint, ppNewEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)  || (nSpotID == ASMLIB_SO_SPOT_ID_INVALID) || 
		(pAdData == NULL) || (pnNextStreamPtsPoint == NULL) || (pnNextStreamOffsetPoint == NULL) || (ppNewEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		/* we don't except to reach here live campaign since it must be inserted as skipped spot */
		ASM_ERR_CHECK_RAISE(pAdData->ad_type != (uint32_t)E_ATM_COMMON_AD_TYPE_LIVE, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSpotByID(pSubstitutionObject, nSpotID, &pSpotBuffer);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;
		/* otherwise the entry should be inserted after the preceding entry 
		if pPrecedingEntry is NULL, then the entry will be inserted at the beginning of the playlist*/
		status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, pPrecedingEntry, ppNewEntry);
		ASM_ERR_OK_GO(status);

		if((*ppNewEntry) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
		}
		ASM_ERR_OK_GO(status);

		(*ppNewEntry)->m_nMatchID = pSpotBuffer->m_nMatchID;
		(*ppNewEntry)->m_nCampaignID = pAdData->campaign_id;
		(*ppNewEntry)->m_nAdID = pAdData->ad_id;
		(*ppNewEntry)->m_nAdInstanceID = pAdData->ad_instance_id;
		(*ppNewEntry)->m_nDuration = pAdData->duration;
		(*ppNewEntry)->m_StreamPointInfo.m_nPTS = (*pnNextStreamPtsPoint);
		(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		(*ppNewEntry)->m_StreamPointInfo.m_nOffset = (*pnNextStreamOffsetPoint);
		(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		/* if there is a first Ad in the spot is added, then we should save Packet number if it is supplied by 
		Index info. Out point in the case of substitution corresponds to the Stream point of the new entry*/
		if((pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL) && (pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL))
		{
			if(xint64_t_cmp(pnNextStreamPtsPoint, pSpotBuffer->m_OutPoint.m_pSpliceInfo->
				signaling_data_ext.p_splice_event.splice_point_pts)==0)
			{
				(*ppNewEntry)->m_StreamPointInfo.m_nPacket = pSpotBuffer->m_OutPoint.m_pIndexInfo->
					signaling_data_ext.p_index_event.rap_before_splice->packet_number;
				(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
			}
		}
		(*ppNewEntry)->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
		(*ppNewEntry)->m_InPointInfo.m_nPTS = pAdData->in_pts;
		(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		(*ppNewEntry)->m_OutPointInfo.m_nPTS = pAdData->out_pts;
		(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;

		(*ppNewEntry)->m_hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
		status = SYSTEMLOCATOR_Clone(pAdData->syslocator_handle, &hCloneLocator);
		ASM_ERR_OK_GO(status);
		(*ppNewEntry)->m_hLocator = hCloneLocator;

		/* In the case of Non-main asset in the spot buffer the Out point it is the start point, 
		and in Point it is the end point. In the entries In point is ALWAYS start point and 
		Out point it is ALWAYS end point of any entry */
		(*ppNewEntry)->m_hInPointMetadataID = pSpotBuffer->m_OutPoint.m_hMetadataID;
		(*ppNewEntry)->m_hOutPointMetadataID = pSpotBuffer->m_InPoint.m_hMetadataID;


		/* add the Ad duration to the last expected pts to calculate the next one */  
		nAdDuration = i32_to_xint64_t(0, pAdData->duration);

		/* ToDo: Currently, we suppose that the start offset in the ad is always at 0 point and end point is the duration 
		Later it can change and then the ATM MUST bring all the required data in the ATM_COMMON_AD_ENTRY_DATA structure*/
		(*ppNewEntry)->m_InPointInfo.m_nOffset = i64zero;
		(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		(*ppNewEntry)->m_OutPointInfo.m_nOffset = nAdDuration;
		(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

		(*pnNextStreamOffsetPoint) = xint64_t_add(pnNextStreamOffsetPoint, &nAdDuration);

		nAdDuration = xint64_t_mult(&nAdDuration, &AsmlibPtsInMilliSecond);

		(*pnNextStreamPtsPoint) = ASMLIB_SO_AddPts(pnNextStreamPtsPoint, &nAdDuration);
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(ppNewEntry != NULL) 
	{
		ASM_LOG_MIL_2("ppNewEntry = %p, status = 0x%x", *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_6("New entry: Match ID = %d, Type = %d, CmpID = %d, AdID = %d, InstanceID = %d, Duration = %d", 
				(*ppNewEntry)->m_nMatchID, (*ppNewEntry)->m_eType, (*ppNewEntry)->m_nCampaignID,
				(*ppNewEntry)->m_nAdID, (*ppNewEntry)->m_nAdInstanceID, (*ppNewEntry)->m_nDuration);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateRequestedSkippedSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
												  ASMLIB_SO_SPOT_ID nSpotID,
												  ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
												  xint64_t* pnNextStreamPtsPoint, 
												  xint64_t* pnNextStreamOffsetPoint,
												  ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS				status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool						bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT*	pSubstitutionObject = NULL;
	ASMLIB_SO_SPOT_BUFFER*		pSpotBuffer = NULL;
	xint64_t					nSpliceDuration = i64zero;
	xint64_t					nPtsDuration = i64zero;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateRequestedSkippedSpot");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSharedSession = %d, nSpotID = %d, pPrecedingEntry = %p", 
						 hSharedSession, nSpotID, pPrecedingEntry);
	ASM_LOG_LOW_REPORT_3("pnNextStreamPtsPoint = %p, pnNextStreamOffsetPoint = %p, ppNewEntry = %p", 
						  pnNextStreamPtsPoint, pnNextStreamOffsetPoint, ppNewEntry);

	/* check for valid parameters */
	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nSpotID != ASMLIB_SO_SPOT_ID_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnNextStreamPtsPoint != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnNextStreamOffsetPoint != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*ppNewEntry = NULL;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject, nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	/* skipped entry is expected only by a known reason */
	ASM_ERR_CHECK_RAISE(pSpotBuffer->adsFailReason != E_ASMLIB_SO_SKIP_REASON_NONE, status, 
														ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	/* insert new entry */
	status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, pPrecedingEntry, ppNewEntry);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(*ppNewEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

	if (pSpotBuffer->adsFailReason == E_ASMLIB_SO_SKIP_REASON_GAP)
	{
        if (pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
        { 
            nSpliceDuration=xint64_t_sub(&pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset,
                &pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset);
            ASM_LOG_LOW_REPORT_2("In point time_offset=[%u,%u]", 
                xint64_t_high(&pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset), 
                xint64_t_low(&pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset));
            ASM_LOG_LOW_REPORT_2("Out point time_offset=[%u,%u]", 
                xint64_t_high(&pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset), 
                xint64_t_low(&pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset));
            ASM_LOG_LOW_REPORT_2("Here 1 nSpliceDuration =[%u,%u]", xint64_t_high(&nSpliceDuration), xint64_t_low(&nSpliceDuration));
        }
	} 
	else
	{
		if (pSpotBuffer->adsFailReason == E_ASMLIB_SO_SKIP_REASON_APPEND)
		{
			/* get in and out PTS from SD info */
			if (pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL)
			{
				*pnNextStreamPtsPoint = *(pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
			}
			if (pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
			{
				*pnNextStreamOffsetPoint = pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			}

			if ((pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL) && (!IS_ZERO(pnNextStreamPtsPoint)))
			{
				ASM_LOG_LOW_REPORT_0("calc duration by PTS"); 

				/* calc duration (with wrap around handling) */
				nPtsDuration = ASMLIB_SO_CalcPtsDuration(pnNextStreamPtsPoint, 
														pSpotBuffer->m_InPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
				nSpliceDuration = xint64_t_div(&nPtsDuration, &AsmlibPtsInMilliSecond);
                ASM_LOG_LOW_REPORT_2("Out point pts=[%u,%u]", 
                    xint64_t_high(pnNextStreamPtsPoint), 
                    xint64_t_low(pnNextStreamPtsPoint));
                ASM_LOG_LOW_REPORT_2("In point pts=[%u,%u]", 
                    xint64_t_high(pSpotBuffer->m_InPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts), 
                    xint64_t_low(pSpotBuffer->m_InPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts));
                ASM_LOG_LOW_REPORT_2("Here 2 nSpliceDuration =[%u,%u]", xint64_t_high(&nSpliceDuration), xint64_t_low(&nSpliceDuration));
			}
			else if (pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
			{
				ASM_LOG_LOW_REPORT_0("calc duration by offset"); 

				nSpliceDuration=xint64_t_sub(&pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset,
							&pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset);
                ASM_LOG_LOW_REPORT_2("Here 3 nSpliceDuration =[%u,%u]", xint64_t_high(&nSpliceDuration), xint64_t_low(&nSpliceDuration));
			}
            else
            {
                ASM_LOG_ERROR_0("No pts or timeoffset available!");
            }
		}
		else
		{
            /* probably ATM error, calculate duration from the out point offset info, since ad duration not available */
            nPtsDuration = *(pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.duration);
            ASM_LOG_LOW_REPORT_2("nPtsDuration =[%u,%u]", xint64_t_high(&nPtsDuration), xint64_t_low(&nPtsDuration));
            nSpliceDuration = xint64_t_div(&nPtsDuration, &AsmlibPtsInMilliSecond);
            ASM_LOG_LOW_REPORT_2("Here 4 nSpliceDuration =[%u,%u]", xint64_t_high(&nSpliceDuration), xint64_t_low(&nSpliceDuration));
        }
    }
	ASM_LOG_LOW_REPORT_2("nSpliceDuration =[%u,%u]", xint64_t_high(&nSpliceDuration), xint64_t_low(&nSpliceDuration));
	
	ASM_LOG_LOW_REPORT_4("start pnNextStreamPtsPoint = [%u,%u], pnNextStreamOffsetPoint = [%u,%u]",
					xint64_t_high(pnNextStreamPtsPoint), xint64_t_low(pnNextStreamPtsPoint),
					xint64_t_high(pnNextStreamOffsetPoint), xint64_t_low(pnNextStreamOffsetPoint)); 

    (*ppNewEntry)->m_isSkipped = true;
    if(pSpotBuffer->adsFailReason == E_ASMLIB_SO_SKIP_REASON_GAP)
    {
        (*ppNewEntry)->m_isGAP = true;
    }
    (*ppNewEntry)->m_skipReason = pSpotBuffer->adsFailReason;
	(*ppNewEntry)->m_nMatchID = pSpotBuffer->m_nMatchID;
	(*ppNewEntry)->m_nCampaignID = ASMLIB_SO_ILLEGAL_ATM_ID;
	(*ppNewEntry)->m_nAdID = ASMLIB_SO_ILLEGAL_ATM_ID;
	(*ppNewEntry)->m_nAdInstanceID = ASMLIB_SO_ILLEGAL_ATM_ID;
	(*ppNewEntry)->m_nDuration = xint64_t_low(&nSpliceDuration);
	/* pts is not available for GC-hole gap skipped spot */
	if ( pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL )
    {
        (*ppNewEntry)->m_StreamPointInfo.m_nPTS = (*pnNextStreamPtsPoint);
        (*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
	}
	(*ppNewEntry)->m_StreamPointInfo.m_nOffset = (*pnNextStreamOffsetPoint);
	(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

	/* If Packet number was supplied by RASP Index info, we should keep it */
	if((pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL) && (pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL))
	{
		/* Packet number is saved only to the first Ad in the spot */
		if(xint64_t_cmp(pnNextStreamPtsPoint, pSpotBuffer->m_OutPoint.m_pSpliceInfo->
			signaling_data_ext.p_splice_event.splice_point_pts)==0)
		{
			(*ppNewEntry)->m_StreamPointInfo.m_nPacket = pSpotBuffer->m_OutPoint.m_pIndexInfo->
				signaling_data_ext.p_index_event.rap_before_splice->packet_number;
			(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
		}
	}
	(*ppNewEntry)->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
	(*ppNewEntry)->m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;

	/* In SA spot buffer: Out-point is the start point and In-Point is the end point. 
	   In the entry: InPoint is ALWAYS start point and OutPoint is ALWAYS the end point of the entry */
	(*ppNewEntry)->m_hInPointMetadataID = pSpotBuffer->m_OutPoint.m_hMetadataID;
	(*ppNewEntry)->m_hOutPointMetadataID = pSpotBuffer->m_InPoint.m_hMetadataID;

    /* pts is not available for GC-hole gap skipped spot */	
	if ( pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL  )
    {
        (*ppNewEntry)->m_InPointInfo.m_nPTS = *pnNextStreamPtsPoint;
        (*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;

        (*pnNextStreamPtsPoint) = ASMLIB_SO_AddPts(pnNextStreamPtsPoint, &nPtsDuration);

        (*ppNewEntry)->m_OutPointInfo.m_nPTS = *pnNextStreamPtsPoint;
        (*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
    }
	
	(*ppNewEntry)->m_InPointInfo.m_nOffset = *pnNextStreamOffsetPoint;
	(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		
	(*pnNextStreamOffsetPoint) = xint64_t_add(pnNextStreamOffsetPoint, &nSpliceDuration);
	(*ppNewEntry)->m_OutPointInfo.m_nOffset = *pnNextStreamOffsetPoint;
	(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

	ASM_LOG_LOW_REPORT_4("end pnNextStreamPtsPoint = [%u,%u], pnNextStreamOffsetPoint = [%u,%u]",
					xint64_t_high(pnNextStreamPtsPoint), xint64_t_low(pnNextStreamPtsPoint),
					xint64_t_high(pnNextStreamOffsetPoint), xint64_t_low(pnNextStreamOffsetPoint)); 

	ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(ppNewEntry != NULL) 
	{
		ASM_LOG_MIL_2("ppNewEntry = %p, status = 0x%x", *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_3("New skipped entry: Match ID = %d, Type = %d, Duration = %d", 
				(*ppNewEntry)->m_nMatchID, (*ppNewEntry)->m_eType, (*ppNewEntry)->m_nDuration);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_PostProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									   const ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
									   bool* pbUnkEntryIsRequired,
									   ASMLIB_SO_PLAYLIST_ENTRY** ppRemoveEntry)
{
    SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
    bool bLocked = false;
    xint64_t nEndPTS = i64zero;
    xint64_t nEndOffset = i64zero;

    DIAG_DECLARE_FUNCTION("ASMLIB_SO_PostProcessing");

    ASM_LOG_FN_ENTRY();

    if(pPrecedingEntry != NULL)
    {
        ASM_LOG_LOW_REPORT_4("PrecedingEntry = %p, type = %d, prev entry = %p, next entry = %p", 
            pPrecedingEntry, pPrecedingEntry->m_eType, pPrecedingEntry->m_pPrevEntry, pPrecedingEntry->m_pNextEntry);
    }

    ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE(pPrecedingEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE(ppRemoveEntry != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

    status = ASMLIB_SO_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    *ppRemoveEntry = NULL;
    *pbUnkEntryIsRequired = false;

    if((pPrecedingEntry->m_pNextEntry != NULL) && 
        (((pPrecedingEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)==0U) ||
        ((pPrecedingEntry->m_pNextEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)==0U)))
    {
        if(pPrecedingEntry->m_pNextEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF)
        {
            /* compare by offset */
            if ((pPrecedingEntry->m_pNextEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
            {	
                nEndOffset = ASMLIB_SO_GetEntryEndPointOffset(pPrecedingEntry);

                if(!IS_ZERO(&nEndOffset))
                {
                    if(ASMLIB_SO_IsCloseOffsetPoint(&(pPrecedingEntry->m_pNextEntry->m_StreamPointInfo.m_nOffset), &(nEndOffset)) == false)
                    {
                        *pbUnkEntryIsRequired = true;
                        ASM_LOG_LOW_REPORT_0("need unknown because offset values don't match");
                    }
                }
                else
                {
                    /* tbd-need unknown because end point is unknown */
                    *pbUnkEntryIsRequired = true;
                    ASM_LOG_LOW_REPORT_0("need unknown because end point is unknown");
                }
            }
            else
            {
                /* tbd-need unknown because next entry stream point is unknown */
                *pbUnkEntryIsRequired = true;
                ASM_LOG_LOW_REPORT_0("need unknown because next entry stream point is unknown");

            }
        }
    }
    else
    {
        if((pPrecedingEntry->m_pNextEntry != NULL) && (pPrecedingEntry->m_pNextEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF))
        {
            nEndPTS = ASMLIB_SO_GetEntryEndPoint(pPrecedingEntry);

            if((pPrecedingEntry->m_pNextEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)!=0U)
            {
                if(ASMLIB_SD_IsClosePTSPoint(&(pPrecedingEntry->m_pNextEntry->m_StreamPointInfo.m_nPTS), &(nEndPTS)) == false)
                {
                    *pbUnkEntryIsRequired = true;
                     ASM_LOG_LOW_REPORT_0("need unknown because PTS values don't match");
                }
            }
            else
            {
                *pbUnkEntryIsRequired = true;
                 ASM_LOG_LOW_REPORT_0("need unknown because next entry PTS value is unknown");
            }
        }
    }

    /* if an entry after the new one is Unknown entry, then check if the following entry 
    has in point equal or close to the out point of the new entry. IF it is close, 
    then delete the unknown entry */
    if((*pbUnkEntryIsRequired == false) && (pPrecedingEntry->m_pNextEntry != NULL) && 
        (pPrecedingEntry->m_pNextEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF) &&
        (pPrecedingEntry->m_pNextEntry->m_pNextEntry != NULL))
    {
        if (((pPrecedingEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)!=0U) &&
            ((pPrecedingEntry->m_pNextEntry->m_pNextEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS)!=0U))
        {
            nEndPTS = ASMLIB_SO_GetEntryEndPoint(pPrecedingEntry);

            if(ASMLIB_SD_IsClosePTSPoint(&(pPrecedingEntry->m_pNextEntry->m_pNextEntry->m_StreamPointInfo.m_nPTS), &(nEndPTS)) == true)
            {
                *ppRemoveEntry = pPrecedingEntry->m_pNextEntry;
            }
        }
        else
        {
            /* compare by offset */
            if ((pPrecedingEntry->m_pNextEntry->m_pNextEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
            {	
                nEndOffset = ASMLIB_SO_GetEntryEndPointOffset(pPrecedingEntry);

                if(!IS_ZERO(&nEndOffset) && (ASMLIB_SO_IsCloseOffsetPoint(&(pPrecedingEntry->m_pNextEntry->m_pNextEntry->m_StreamPointInfo.m_nOffset), &(nEndOffset))==true))
                {
                    *ppRemoveEntry = pPrecedingEntry->m_pNextEntry;
                }
            }
        }
    }

    ASM_EXIT_POINT
        (void)ASMLIB_SO_Unlock(&bLocked, &status);

    ASM_LOG_LOW_REPORT_1("pbUnkEntryIsRequired = %d", *pbUnkEntryIsRequired);

    if(ppRemoveEntry != NULL) 
    {
        ASM_LOG_MIL_2("ppRemoveEntry = %p, status = 0x%x", *ppRemoveEntry, status);

        if(*ppRemoveEntry != NULL)
        {
            ASM_LOG_MIL_6("New entry: Match ID = %d, Type = %d, CmpID = %d, AdID = %d, InstanceID = %d, Duration = %d", 
                (*ppRemoveEntry)->m_nMatchID, (*ppRemoveEntry)->m_eType, (*ppRemoveEntry)->m_nCampaignID,
                (*ppRemoveEntry)->m_nAdID, (*ppRemoveEntry)->m_nAdInstanceID, (*ppRemoveEntry)->m_nDuration);
        }
    }
    ASM_LOG_FN_EXIT(status);
    return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_UpdateDuration(ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_UpdateDuration");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_UpdateDurationInternal(pEntry);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateRequestedMainAsset(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
												 ASMLIB_SO_SPOT_ID nSpotID,
												 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
												 bool bUpdatePreceding,
												 ASMLIB_METADATA_INDEX hSourceMetadataID,
												 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	ASMLIB_SO_PLAYLIST_ENTRY* pCheckEntry = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateRequestedMainAsset");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_5("hSharedSession = %d, nSpotID = %d, pPrecedingEntry = %p, bUpdatePreceding = %d, ppNewEntry = %p", 
		hSharedSession, nSpotID, pPrecedingEntry, bUpdatePreceding, ppNewEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)  || (nSpotID == ASMLIB_SO_SPOT_ID_INVALID) || 
		(ppNewEntry == NULL) || ((bUpdatePreceding == true) && (pPrecedingEntry == NULL)))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSpotByID(pSubstitutionObject, nSpotID, &pSpotBuffer);
		ASM_ERR_OK_GO(status);

		if(bUpdatePreceding == false)
		{
			*ppNewEntry = NULL;

			if((pPrecedingEntry == NULL) || (pPrecedingEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET))
			{
				if(pPrecedingEntry == NULL)
				{
					pCheckEntry = pSubstitutionObject->m_pHead;
				}
				else
				{
					pCheckEntry = pPrecedingEntry->m_pNextEntry;
					if((pCheckEntry != NULL) && (pCheckEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF))
					{
						pCheckEntry = pCheckEntry->m_pNextEntry;
					}
				}

				if(pCheckEntry != NULL)
				{
					if(ASMLIB_SO_IsSameMainAsset(pSubstitutionObject, pCheckEntry, pSpotBuffer, hSourceMetadataID) == true)
					{
						*ppNewEntry = pCheckEntry;
					}
					/* do not remove preceding unknown entry if exists. Currently, it can exists only after substitution, 
					which must have at least one more substitution after itself. In the case when there is Main--Unk--Main
					scenarion the main should be found as preceding entry at marked as bUpdatePreceding in the 
					PrepareProcessing stage*/
				}
			}

			if(*ppNewEntry == NULL)
			{
				/* otherwise the entry should be inserted after the preceding entry */
				status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, pPrecedingEntry, ppNewEntry);
				ASM_ERR_OK_GO(status);
			}
		}
		else
		{
			*ppNewEntry = pPrecedingEntry;
		}

		if((*ppNewEntry) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
		}
		ASM_ERR_OK_GO(status);

		(*ppNewEntry)->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;

		if(pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL)
		{
			(*ppNewEntry)->m_StreamPointInfo.m_nPTS = *(pSpotBuffer->m_InPoint.
				m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
			(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
			(*ppNewEntry)->m_InPointInfo.m_nPTS = *(pSpotBuffer->m_InPoint.
				m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
			(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		}

		if(pSpotBuffer->m_InPoint.m_pIndexInfo != NULL)
		{
			(*ppNewEntry)->m_StreamPointInfo.m_nOffset = pSpotBuffer->m_InPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
			(*ppNewEntry)->m_InPointInfo.m_nOffset = pSpotBuffer->m_InPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

			(*ppNewEntry)->m_StreamPointInfo.m_nPacket = pSpotBuffer->m_InPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->packet_number;
			(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
			(*ppNewEntry)->m_InPointInfo.m_nPacket = pSpotBuffer->m_InPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->packet_number;
			(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
		}

		if(pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL)
		{
			(*ppNewEntry)->m_OutPointInfo.m_nPTS = *(pSpotBuffer->m_OutPoint.
				m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
			(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		}

		if(pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
		{
			(*ppNewEntry)->m_OutPointInfo.m_nOffset = pSpotBuffer->m_OutPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

			(*ppNewEntry)->m_OutPointInfo.m_nPacket = pSpotBuffer->m_OutPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->packet_number;
			(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
		}

		(*ppNewEntry)->m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;

		if((*ppNewEntry)->m_hInPointMetadataID == ASMLIB_METADATA_INDEX_INVALID)
		{
			(*ppNewEntry)->m_hInPointMetadataID = pSpotBuffer->m_InPoint.m_hMetadataID;
		}

		if((*ppNewEntry)->m_hOutPointMetadataID == ASMLIB_METADATA_INDEX_INVALID)
		{
			(*ppNewEntry)->m_hOutPointMetadataID = pSpotBuffer->m_OutPoint.m_hMetadataID;
		}

		if( (!IS_ZERO(&(pSpotBuffer->m_nLatestKnownStreamPosition))) &&
			(((*ppNewEntry)->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U))
		{
			(*ppNewEntry)->m_nLatestKnownStreamPosition = pSpotBuffer->m_nLatestKnownStreamPosition;
		}

		status = ASMLIB_SO_UpdateDurationInternal(*ppNewEntry);
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(ppNewEntry != NULL) 
	{
		ASM_LOG_MIL_2("ppNewEntry = %p, status = 0x%x", *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_6("New entry: Match ID = %d, Type = %d, CmpID = %d, AdID = %d, InstanceID = %d, Duration = %d", 
				(*ppNewEntry)->m_nMatchID, (*ppNewEntry)->m_eType, (*ppNewEntry)->m_nCampaignID,
				(*ppNewEntry)->m_nAdID, (*ppNewEntry)->m_nAdInstanceID, (*ppNewEntry)->m_nDuration);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateRequestedBOF(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										   ASMLIB_SO_SPOT_ID nSpotID,
										   ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateRequestedBOF");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSharedSession = %d, nSpotID = %d, ppNewEntry = %p", hSharedSession, nSpotID, ppNewEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)  || (nSpotID == ASMLIB_SO_SPOT_ID_INVALID) || 
		(ppNewEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSpotByID(pSubstitutionObject, nSpotID, &pSpotBuffer);
		ASM_ERR_OK_GO(status);

		if((pSubstitutionObject->m_pHead != NULL) && (pSubstitutionObject->m_pHead->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF))
		{
			*ppNewEntry = pSubstitutionObject->m_pHead;
		}
		else
		{
			status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, NULL, ppNewEntry);
			ASM_ERR_OK_GO(status);
		}

		(*ppNewEntry)->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;

		if(pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL)
		{
			(*ppNewEntry)->m_OutPointInfo.m_nPTS = *(pSpotBuffer->m_InPoint.
				m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
			(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		}

		if(pSpotBuffer->m_InPoint.m_pIndexInfo != NULL)
		{
			(*ppNewEntry)->m_OutPointInfo.m_nOffset = pSpotBuffer->m_InPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

			(*ppNewEntry)->m_OutPointInfo.m_nPacket = pSpotBuffer->m_InPoint.
				m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->packet_number;
			(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET;
		}

		(*ppNewEntry)->m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;

		/* In the case of Non-main asset in the spot buffer the Out point it is the start point, 
		and in Point it is the end point. In the entries In point is ALWAYS start point and 
		Out point it is ALWAYS end point of any entry */
		(*ppNewEntry)->m_hOutPointMetadataID = pSpotBuffer->m_InPoint.m_hMetadataID;
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(ppNewEntry != NULL) 
	{
		ASM_LOG_MIL_2("ppNewEntry = %p, status = 0x%x", *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_6("New entry: Match ID = %d, Type = %d, CmpID = %d, AdID = %d, InstanceID = %d, Duration = %d", 
				(*ppNewEntry)->m_nMatchID, (*ppNewEntry)->m_eType, (*ppNewEntry)->m_nCampaignID,
				(*ppNewEntry)->m_nAdID, (*ppNewEntry)->m_nAdInstanceID, (*ppNewEntry)->m_nDuration);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateDefaultBOF(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										 const xint64_t *bofOffset,
										 const xint64_t *nextPTS,
										 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateDefaultBOF");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d,ppNewEntry = %p", hSharedSession, ppNewEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (ppNewEntry == NULL) || (bofOffset==NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);
		
		if((pSubstitutionObject->m_pHead != NULL) && (pSubstitutionObject->m_pHead->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF))
		{
			*ppNewEntry = pSubstitutionObject->m_pHead;
		}
		else
		{
			status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, NULL, ppNewEntry);
			ASM_ERR_OK_GO(status);
		}

		(*ppNewEntry)->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF;
		(*ppNewEntry)->m_OutPointInfo.m_nOffset = *bofOffset;
		(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		(*ppNewEntry)->m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;
		(*ppNewEntry)->m_hOutPointMetadataID = ASMLIB_METADATA_INDEX_INVALID;

		if (nextPTS != NULL)
		{
			(*ppNewEntry)->m_OutPointInfo.m_nPTS = *nextPTS;
			(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		}
		
	}

	ASM_EXIT_POINT
		(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(ppNewEntry != NULL) 
	{
		ASM_LOG_MIL_2("ppNewEntry = %p, status = 0x%x", *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_6("New entry: Match ID = %d, Type = %d, CmpID = %d, AdID = %d, InstanceID = %d, Duration = %d", 
				(*ppNewEntry)->m_nMatchID, (*ppNewEntry)->m_eType, (*ppNewEntry)->m_nCampaignID,
				(*ppNewEntry)->m_nAdID, (*ppNewEntry)->m_nAdInstanceID, (*ppNewEntry)->m_nDuration);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateDefaultEOF(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										 const xint64_t *eofOffset,
										 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateDefaultEOF");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d,ppNewEntry = %p", hSharedSession, ppNewEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (ppNewEntry == NULL) || (eofOffset==NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		if((pSubstitutionObject->m_pTail != NULL) && (pSubstitutionObject->m_pTail->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_EOF))
		{
			*ppNewEntry = pSubstitutionObject->m_pTail;
		}
		else
		{
			status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, pSubstitutionObject->m_pTail, ppNewEntry);
			ASM_ERR_OK_GO(status);
		}

		(*ppNewEntry)->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_EOF;
		(*ppNewEntry)->m_InPointInfo.m_nOffset = *eofOffset;
		(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		(*ppNewEntry)->m_StreamPointInfo.m_nOffset = *eofOffset;
		(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		(*ppNewEntry)->m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;
		(*ppNewEntry)->m_hInPointMetadataID = ASMLIB_METADATA_INDEX_INVALID;

	}

	ASM_EXIT_POINT
		(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(ppNewEntry != NULL) 
	{
		ASM_LOG_MIL_2("ppNewEntry = %p, status = 0x%x", *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_6("New entry: Match ID = %d, Type = %d, CmpID = %d, AdID = %d, InstanceID = %d, Duration = %d", 
				(*ppNewEntry)->m_nMatchID, (*ppNewEntry)->m_eType, (*ppNewEntry)->m_nCampaignID,
				(*ppNewEntry)->m_nAdID, (*ppNewEntry)->m_nAdInstanceID, (*ppNewEntry)->m_nDuration);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}



/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_CreateTransition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										 ASMLIB_SO_SPOT_ID nSpotID,
										 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
										 bool bPrecedingEntryIsLast,
										 const ATM_COMMON_AD_ENTRY_DATA* pAdData, 
										 xint64_t* pnNextStreamPtsPoint, 
										 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	xint64_t nAdDuration = i64zero;
	SYSTEMLOCATOR_Handle hCloneLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateTransition");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_7("hSharedSession = %d, nSpotID = %d, pPrecedingEntry = %p, bPrecedingEntryIsLast = %d, pAdData = %p, pnNextStreamPtsPoint = %p, ppNewEntry = %p", 
		hSharedSession, nSpotID, pPrecedingEntry, bPrecedingEntryIsLast, pAdData, pnNextStreamPtsPoint, ppNewEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)  || (pPrecedingEntry == NULL) || 
		(nSpotID == ASMLIB_SO_SPOT_ID_INVALID) || (pAdData == NULL) || 
		(pnNextStreamPtsPoint == NULL) || (ppNewEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*ppNewEntry = NULL;

		/* we don't expect to reach here with live campaign */
		ASM_ERR_CHECK_RAISE(pAdData->ad_type != (uint32_t)E_ATM_COMMON_AD_TYPE_LIVE, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSpotByID(pSubstitutionObject, nSpotID, &pSpotBuffer);
		ASM_ERR_OK_GO(status);

		/* Update out point of preceding main asset */
		if(pPrecedingEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
		{
			pPrecedingEntry->m_OutPointInfo.m_nPTS = (*pnNextStreamPtsPoint);
			pPrecedingEntry->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		} 

		if(bPrecedingEntryIsLast)  
		{
			/* if the preceding entry was last,m then a new entry should be created at the end of the list */
			status = ASMLIB_SO_CreateSOPlaylistEntry(pSubstitutionObject, ppNewEntry);
			ASM_ERR_OK_GO(status);

		}
		else
		{
			/* otherwise the entry should be inserted after the preceding entry */
			status = ASMLIB_SO_InsertSOPlaylistEntry(pSubstitutionObject, pPrecedingEntry, ppNewEntry);
			ASM_ERR_OK_GO(status);
		}
		if((*ppNewEntry) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
		}
		ASM_ERR_OK_GO(status);

		(*ppNewEntry)->m_nMatchID = pSpotBuffer->m_nMatchID;
		(*ppNewEntry)->m_nCampaignID = pAdData->campaign_id;
		(*ppNewEntry)->m_nAdID = pAdData->ad_id;
		(*ppNewEntry)->m_nAdInstanceID = pAdData->ad_instance_id;
		(*ppNewEntry)->m_nDuration = pAdData->duration;
		(*ppNewEntry)->m_StreamPointInfo.m_nPTS = (*pnNextStreamPtsPoint);
		(*ppNewEntry)->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;

		(*ppNewEntry)->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION;
		(*ppNewEntry)->m_InPointInfo.m_nPTS = pAdData->in_pts;
		(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		(*ppNewEntry)->m_OutPointInfo.m_nPTS = pAdData->out_pts;
		(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;

		/* update also offsets, since it will be needed if the entry will be inherited by RB playback */
		/* In case of multiple ads BDL, offsets must be taken from ATM data */
		(*ppNewEntry)->m_InPointInfo.m_nOffset = i64zero;
		(*ppNewEntry)->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		(*ppNewEntry)->m_OutPointInfo.m_nOffset = i32_to_xint64_t(0, pAdData->duration);
		(*ppNewEntry)->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;

		(*ppNewEntry)->m_hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
		status = SYSTEMLOCATOR_Clone(pAdData->syslocator_handle, &hCloneLocator);
		ASM_ERR_OK_GO(status);
		(*ppNewEntry)->m_hLocator = hCloneLocator;

		/* add the Ad duration to the last expected pts to calculate the next one */  
		nAdDuration = i32_to_xint64_t(0, pAdData->duration);

		nAdDuration = xint64_t_mult(&nAdDuration, &AsmlibPtsInMilliSecond);

		(*pnNextStreamPtsPoint) = ASMLIB_SO_AddPts(pnNextStreamPtsPoint, &nAdDuration);
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	if(ppNewEntry != NULL) 
	{
		ASM_LOG_MIL_2("ppNewEntry = %p, status = 0x%x", *ppNewEntry, status);

		if(*ppNewEntry != NULL)
		{
			ASM_LOG_MIL_6("New entry: Match ID = %d, Type = %d, CmpID = %d, AdID = %d, InstanceID = %d, Duration = %d", 
				(*ppNewEntry)->m_nMatchID, (*ppNewEntry)->m_eType, (*ppNewEntry)->m_nCampaignID,
				(*ppNewEntry)->m_nAdID, (*ppNewEntry)->m_nAdInstanceID, (*ppNewEntry)->m_nDuration);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_UpdateTransition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
										 ASMLIB_SO_PLAYLIST_ENTRY* pNextEntry,
										 const xint64_t* pnNextStreamPtsPoint)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_UpdateTransition");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_4("hSharedSession = %d, pPrecedingEntry = %p, pnNextStreamPtsPoint = %p, pNextEntry = %p", 
		hSharedSession, pPrecedingEntry, pnNextStreamPtsPoint, pNextEntry);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)  || (pPrecedingEntry == NULL) || 
		(pnNextStreamPtsPoint == NULL) || (pNextEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		/* Out PTS of Main asset can be updated only when the next entry is added with its 
		corresponding PTS */
		if(pPrecedingEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
		{
			pPrecedingEntry->m_OutPointInfo.m_nPTS = (*pnNextStreamPtsPoint);
			pPrecedingEntry->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		}

		pNextEntry->m_StreamPointInfo.m_nPTS = (*pnNextStreamPtsPoint);
		pNextEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		pNextEntry->m_InPointInfo.m_nPTS = (*pnNextStreamPtsPoint);
		pNextEntry->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_MIL_4("hSharedSession = %d, pPrecedingEntry = %p, pNextEntry = %p, status = 0x%x", 
		hSharedSession, pPrecedingEntry, pNextEntry, status);
	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_SetEntryPoints(ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry, 
									   const xint64_t* pStartOffset,
   									   const xint64_t* pDuration,
									   const xint64_t* pNextStreamPointPts,
									   const xint64_t* pPrevStreamPointPts,
									   const xint64_t* pNextStreamPointOffset)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool		  bLocked = false;
	xint64_t	  ptsDuration = i64zero;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_SetEntryPoints");

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if (pStartOffset != NULL)
	{
		pSOEntry->m_StreamPointInfo.m_nOffset = *pStartOffset;
		pSOEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
		pSOEntry->m_InPointInfo.m_nOffset = *pStartOffset;
		pSOEntry->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
	}

	if ((pDuration != NULL) )
	{
		ptsDuration = xint64_t_mult(pDuration, &AsmlibPtsInMilliSecond);

		if (pNextStreamPointPts != NULL)
		{
			pSOEntry->m_StreamPointInfo.m_nPTS = ASMLIB_SO_SubPts(pNextStreamPointPts, &ptsDuration);
			pSOEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
			pSOEntry->m_InPointInfo.m_nPTS = pSOEntry->m_StreamPointInfo.m_nPTS;
			pSOEntry->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		}

		if (pPrevStreamPointPts != NULL)
		{
			pSOEntry->m_StreamPointInfo.m_nPTS = ASMLIB_SO_AddPts(pPrevStreamPointPts, &ptsDuration);
			pSOEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
			pSOEntry->m_InPointInfo.m_nPTS = pSOEntry->m_StreamPointInfo.m_nPTS;
			pSOEntry->m_InPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
		}

	}

	if (pNextStreamPointOffset != NULL)
	{
		pSOEntry->m_OutPointInfo.m_nOffset = *pNextStreamPointOffset;
		pSOEntry->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET;
	}
	if (pNextStreamPointPts != NULL)
	{
		pSOEntry->m_OutPointInfo.m_nPTS = *pNextStreamPointPts;
		pSOEntry->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_PTS;
	}

	ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_SetEstimatedOffset(ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry,
										   const xint64_t* pCurrentPosition)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool		  bLocked = false;
	xint64_t 	  nPositionGap = i64zero;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_SetEstimatedOffset");

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);
	
	if ( measuredSpliceIndexGap == 0U)
	{
		/* if gap not measured yet, take config value */
		nPositionGap = i32_to_xint64_t(0, configSpliceIndexGap);		
	}	
	else
	{
		nPositionGap = i32_to_xint64_t(0, measuredSpliceIndexGap);
	}

	ASM_LOG_LOW_REPORT_3("estimated gap from splice to countdown: [high:%d low:%d] measured %d",
						 xint64_t_high(&nPositionGap), xint64_t_low(&nPositionGap), measuredSpliceIndexGap);
	
	pSOEntry->m_StreamPointInfo.m_nOffset = xint64_t_add(pCurrentPosition, &nPositionGap);
	pSOEntry->m_StreamPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET;

	ASM_LOG_LOW_REPORT_2("storing estimated offset: [high:%d low:%d]",
						xint64_t_high(&pSOEntry->m_StreamPointInfo.m_nOffset),
						xint64_t_low(&pSOEntry->m_StreamPointInfo.m_nOffset));

	/* set estimated offset also in prev entry out point, if it is main or BOF */					
	if(pSOEntry->m_pPrevEntry != NULL) 
	{	
		if((pSOEntry->m_pPrevEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) ||
		   (pSOEntry->m_pPrevEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF)) 
		{
			pSOEntry->m_pPrevEntry->m_OutPointInfo.m_nOffset = pSOEntry->m_StreamPointInfo.m_nOffset;
			pSOEntry->m_pPrevEntry->m_OutPointInfo.m_nValidFlags |= ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET;
			
			ASM_LOG_LOW_REPORT_2("storing prev entry out point estimated offset: [high:%d low:%d]",
						xint64_t_high(&pSOEntry->m_pPrevEntry->m_OutPointInfo.m_nOffset),
						xint64_t_low(&pSOEntry->m_pPrevEntry->m_OutPointInfo.m_nOffset));

		}
	}


	ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	return status;
}

/*===========================================================================*/
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_ReleaseSpotData(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										ASMLIB_SO_SPOT_ID nSpotID,
										bool bReleaseInstance)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_ReleaseSpotData");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, nSpotID = %d", hSharedSession, nSpotID);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)  || 
		(nSpotID == ASMLIB_SO_SPOT_ID_INVALID))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSpotByID(pSubstitutionObject, nSpotID, &pSpotBuffer);
		ASM_ERR_OK_GO(status);

		if(pSpotBuffer->m_hAtmHandle != ATM_COMMON_HANDLE_INVALID)
		{
			if (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT)
			{
				/* abort rules evaluation */
				status = ASMLIB_SO_AbortRulesEvaluation(pSpotBuffer);
				/* ignore status as there is nothing to do in error cases of abort */
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
			}
			else
			{
				/* The spot rules are being processed by ATM at the moment - abort first!!! */
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			}
		}
		ASM_ERR_OK_GO(status);

		if (pSpotBuffer->m_bRulesEvaluationAborted)
		{
			if(pSpotBuffer->m_pAdsArray != NULL)
			{
				ASM_LOG_LOW_REPORT_1("m_bRulesEvaluationAborted is true but m_pAdsArray 0x%x - meaning we can't free until rules evaluation ended", pSpotBuffer->m_pAdsArray);
			}
		}
		else
		{
			if(pSpotBuffer->m_pAdsArray != NULL)
			{
				/* we do not need to clean locator handles, because 
				them should stay for further use by playlist */
				status = ASMLIB_SO_ReleaseAdsArray(pSpotBuffer, bReleaseInstance);
				ASM_ERR_OK_GO(status);
			}

			status = ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
			ASM_ERR_OK_GO(status);
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_AllowProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_AllowProcessing");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSharedSession = %d", hSharedSession);

	if(hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		pSubstitutionObject->m_bProcessingIsAllowed = true;
		/* we do not want to clear everything we start to process again */
		pSubstitutionObject->m_bClearRequested = false;
	}
ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_ForbidProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_ForbidProcessing");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSharedSession = %d", hSharedSession);

	if(hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		pSubstitutionObject->m_bProcessingIsAllowed = false;
	}
ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_IsProcessingAllowed(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											bool *pbIsProcessingAllowed)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_IsProcessingAllowed");

	ASM_LOG_FN_ENTRY();

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (pbIsProcessingAllowed == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_SO_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*pbIsProcessingAllowed = false;

		status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
		ASM_ERR_OK_GO(status);

		*pbIsProcessingAllowed = pSubstitutionObject->m_bProcessingIsAllowed;
	}

	ASM_LOG_LOW_REPORT_2("hSharedSession = %d, pbIsProcessingAllowed = %d", 
						hSharedSession, *pbIsProcessingAllowed);

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_FindSpotByMetadataID(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											 ASMLIB_METADATA_INDEX hMetadataID, 
											 bool bStartPoint, 
											 ASMLIB_SO_SPOT_ID *pnSpotID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_FindSpotByMetadataID");

	ASM_LOG_FN_ENTRY();

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) ||(hMetadataID == ASMLIB_METADATA_INDEX_INVALID) ||
		(pnSpotID == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pnSpotID = ASMLIB_SO_SPOT_ID_INVALID;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	for(i=0U; i<AsmlibMaxSpotsInSO; i++)
	{
		if(pSubstitutionObject->m_pSpots[i].m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
		{
			if(bStartPoint == true)
			{
				if(((pSubstitutionObject->m_pSpots[i].m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN) && 
					(pSubstitutionObject->m_pSpots[i].m_InPoint.m_hMetadataID == hMetadataID)) ||
					((pSubstitutionObject->m_pSpots[i].m_eType != E_ASMLIB_SD_REGION_TYPE_MAIN) && 
					(pSubstitutionObject->m_pSpots[i].m_OutPoint.m_hMetadataID == hMetadataID)))
				{
					*pnSpotID = pSubstitutionObject->m_pSpots[i].m_nSpotID;
					break;
				}
			}
			else 
			{
				if(((pSubstitutionObject->m_pSpots[i].m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN) && 
					(pSubstitutionObject->m_pSpots[i].m_OutPoint.m_hMetadataID == hMetadataID)) ||
					((pSubstitutionObject->m_pSpots[i].m_eType != E_ASMLIB_SD_REGION_TYPE_MAIN) && 
					(pSubstitutionObject->m_pSpots[i].m_InPoint.m_hMetadataID == hMetadataID)))
				{
					*pnSpotID = pSubstitutionObject->m_pSpots[i].m_nSpotID;
					break;
				}
			}
		}
		ASM_ERR_OK_GO(status);
	}

	if(*pnSpotID == ASMLIB_SO_SPOT_ID_INVALID)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_GetSpotInfo(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									ASMLIB_SO_SPOT_ID nSpotID, 
									ASMLIB_SO_SPOT_INFO* pInfo)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetSpotInfo");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(nSpotID != ASMLIB_SO_SPOT_ID_INVALID,					status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pInfo != NULL,											status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	memset(pInfo, 0, sizeof(ASMLIB_SO_SPOT_INFO));

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject,  nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	pInfo->m_nMatchID = pSpotBuffer->m_nMatchID;
	pInfo->m_eType = pSpotBuffer->m_eType;
	pInfo->m_bHasStreamData = pSpotBuffer->m_bHasStreamData;
	pInfo->m_bHasStorageData = pSpotBuffer->m_bHasStorageData;
	pInfo->m_bIsRequestDriven = pSpotBuffer->m_bIsRequestDriven;

	if(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN)
	{
		pInfo->m_bContentIsReady = true;
		pInfo->m_bBoundaryIsNeeded = false;
		
		pInfo->m_StartPoint.m_hMetadataID = pSpotBuffer->m_InPoint.m_hMetadataID;
		pInfo->m_EndPoint.m_hMetadataID = pSpotBuffer->m_OutPoint.m_hMetadataID;

		pInfo->m_StartPoint.m_bSpliceIsSet = (pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL) ? true : false;
		pInfo->m_EndPoint.m_bSpliceIsSet = (pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL) ? true : false;

		if (pInfo->m_StartPoint.m_bSpliceIsSet)
		{
			pInfo->m_StartPoint.m_nPts = *(pSpotBuffer->m_InPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
		}

		if (pInfo->m_EndPoint.m_bSpliceIsSet)
		{
			pInfo->m_EndPoint.m_nPts = *(pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
		}

		pInfo->m_StartPoint.m_bIndexIsSet = (pSpotBuffer->m_InPoint.m_pIndexInfo != NULL) ? true : false;
		pInfo->m_EndPoint.m_bIndexIsSet = (pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL) ? true : false;

		if (pInfo->m_StartPoint.m_bIndexIsSet)
		{
			pInfo->m_StartPoint.m_nIndexOffset = pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
		}

		if (pInfo->m_EndPoint.m_bIndexIsSet)
		{
			pInfo->m_EndPoint.m_nIndexOffset = pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
		}
	}
	else
	{
		pInfo->m_StartPoint.m_hMetadataID = pSpotBuffer->m_OutPoint.m_hMetadataID;
		pInfo->m_EndPoint.m_hMetadataID = pSpotBuffer->m_InPoint.m_hMetadataID;

		/* no PTS available for GC-hole regions */
		if( (pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_UNKNOWN) &&
			(pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
		{
			pInfo->m_StartPoint.m_bSpliceIsSet = (pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL) ? true : false;
			pInfo->m_EndPoint.m_bSpliceIsSet = (pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL) ? true : false;
		}

		if (pInfo->m_StartPoint.m_bSpliceIsSet)
		{
			pInfo->m_StartPoint.m_nPts = *(pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
		}

		if (pInfo->m_EndPoint.m_bSpliceIsSet)
		{
			pInfo->m_EndPoint.m_nPts = *(pSpotBuffer->m_InPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts);
		}

		pInfo->m_StartPoint.m_bIndexIsSet = (pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL) ? true : false;
		pInfo->m_EndPoint.m_bIndexIsSet = (pSpotBuffer->m_InPoint.m_pIndexInfo != NULL) ? true : false;

		if (pInfo->m_StartPoint.m_bIndexIsSet)
		{
			pInfo->m_StartPoint.m_nIndexOffset = pSpotBuffer->m_OutPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
		}

		if (pInfo->m_EndPoint.m_bIndexIsSet)
		{
			pInfo->m_EndPoint.m_nIndexOffset = pSpotBuffer->m_InPoint.m_pIndexInfo->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
		}

		switch (pSpotBuffer->m_eType)
		{
		case E_ASMLIB_SD_REGION_TYPE_BOF:
			pInfo->m_bContentIsReady = true;
			pInfo->m_bBoundaryIsNeeded = false;
			break;
		case E_ASMLIB_SD_REGION_TYPE_SPOT:
			pInfo->m_bBoundaryIsNeeded = true;
			if((pSpotBuffer->m_pAdsArray != NULL) && (pSpotBuffer->m_bRulesAreEvaluated == true) && 
				(pSpotBuffer->m_bRulesEvaluationAborted == false))
			{
				pInfo->m_bContentIsReady = true;
			}
			else
			{
				pInfo->m_bContentIsReady = false;
			}
			break;
		case E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT:
			ASM_LOG_LOW_REPORT_0("SD skipped spot");
			pInfo->m_bContentIsReady = true;
			pInfo->m_bBoundaryIsNeeded = true;
			break;

        case E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT:
            ASM_LOG_LOW_REPORT_0("SD GAP_SKIPPED spot");
            pInfo->m_bContentIsReady = true;
            pInfo->m_bBoundaryIsNeeded = true;
            break;

		case E_ASMLIB_SD_REGION_TYPE_UNKNOWN:
            ASM_LOG_LOW_REPORT_0("SD UNKNOWN spot");
            pInfo->m_bContentIsReady = true;
            pInfo->m_bBoundaryIsNeeded = false;
			break;
			
		default:
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
			break;
		}
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_SetRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											 ASMLIB_SO_SPOT_ID nSpotID, 
											 bool bRequestDriven)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	ASMLIB_DATA_STORED_MSG msgData;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_SetRequestDrivenSpot");

	ASM_LOG_FN_ENTRY();

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (nSpotID == ASMLIB_SO_SPOT_ID_INVALID))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject,  nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	if(pSpotBuffer->m_bIsRequestDriven != bRequestDriven)
	{
		pSpotBuffer->m_bIsRequestDriven = bRequestDriven;

		if(pSpotBuffer->m_bIsRequestDriven == false)
		{
			msgData.m_hSharedSession = hSharedSession;
			msgData.m_nSpotID = pSpotBuffer->m_nSpotID;
			status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_CHECK_SPOT , &msgData, sizeof(msgData));
			ASM_ERR_OK_GO(status);
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_GetIsRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											 ASMLIB_SO_SPOT_ID nSpotID, 
											 bool* pbRequestDriven)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetIsRequestDrivenSpot");

	ASM_LOG_FN_ENTRY();

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (nSpotID == ASMLIB_SO_SPOT_ID_INVALID)
		|| (pbRequestDriven == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*pbRequestDriven = false;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject,  nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	*pbRequestDriven = pSpotBuffer->m_bIsRequestDriven;

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_SetSkipReason(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
  									  ASMLIB_SO_SPOT_ID					nSpotID, 
									  ASMLIB_SO_SKIP_REASON				reason)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SO_SPOT_BUFFER* pSpotBuffer = NULL;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_SetSkipReason");

	ASM_LOG_FN_ENTRY();

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_FindSpotByID(pSubstitutionObject,nSpotID, &pSpotBuffer);
	ASM_ERR_OK_GO(status);

	pSpotBuffer->adsFailReason = reason;


ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_MergeEntries(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									 ASMLIB_SO_PLAYLIST_ENTRY* pMainSOEntry, 
									 ASMLIB_SO_PLAYLIST_ENTRY* pSecondarySOEnrty, 
									 bool bForwardDirection)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_MergeEntries");

	ASM_LOG_FN_ENTRY();

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || 
		(pMainSOEntry == NULL) || (pSecondarySOEnrty == NULL) ||
		(pMainSOEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) ||
		(pSecondarySOEnrty->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if(((bForwardDirection == true) && (pMainSOEntry->m_pNextEntry != pSecondarySOEnrty)) ||
		((bForwardDirection == false) && (pMainSOEntry->m_pPrevEntry != pSecondarySOEnrty)))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	if(bForwardDirection == true)
	{
		/* is it good enough? Can it be possible that MainSOEntry contains more updated info in this point? */
		pMainSOEntry->m_OutPointInfo = pSecondarySOEnrty->m_OutPointInfo;
		pMainSOEntry->m_hOutPointMetadataID = pSecondarySOEnrty->m_hOutPointMetadataID;
	}
	else
	{
		/* is it good enough? Can it be possible that MainSOEntry contains more updated info in this point? */
		pMainSOEntry->m_InPointInfo = pSecondarySOEnrty->m_InPointInfo;
		pMainSOEntry->m_StreamPointInfo = pSecondarySOEnrty->m_StreamPointInfo;
		pMainSOEntry->m_hInPointMetadataID = pSecondarySOEnrty->m_hInPointMetadataID;
	}

	status = ASMLIB_SO_DestroySOPlaylistEntry(pSubstitutionObject, pSecondarySOEnrty);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_GetLastEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									 ASMLIB_SO_PLAYLIST_ENTRY** ppLastEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetLastEntry");

	ASM_LOG_FN_ENTRY();

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (ppLastEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*ppLastEntry = NULL;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

	*ppLastEntry = pSubstitutionObject->m_pTail;

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SO_GetPrevEntry(const ASMLIB_SO_PLAYLIST_ENTRY* pEntry,
									 ASMLIB_SO_PLAYLIST_ENTRY** ppPrevEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetPrevEntry");

	ASM_LOG_FN_ENTRY();

	if((pEntry == NULL) || (ppPrevEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SO_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*ppPrevEntry = pEntry->m_pPrevEntry;

ASM_EXIT_POINT
	(void)ASMLIB_SO_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_InitSubstitutionObject(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_InitSubstitutionObject");

	if(pSubstitutionObject == NULL) 
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		pSubstitutionObject->m_hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
		pSubstitutionObject->m_pHead = NULL;
		pSubstitutionObject->m_pTail = NULL;
		pSubstitutionObject->m_nListSize = 0U;
		pSubstitutionObject->m_pSpotsAllocator = NULL;
		pSubstitutionObject->m_pSpots = NULL;
		pSubstitutionObject->m_bDestroyRequested = false;
		pSubstitutionObject->m_bClearRequested = false;
		pSubstitutionObject->m_bProcessingIsAllowed = false;
		pSubstitutionObject->m_nLastAddedEntryID = 0U;
		pSubstitutionObject->m_nLastViewedEntry = 0U;
		pSubstitutionObject->m_nLastViewedOffset = i64zero;
		pSubstitutionObject->m_nLastSpliceInPts = i64minus_one;
	}

ASM_EXIT_POINT
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_CreateSubstitutionObject(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
													   uint32_t nMaxEntries,
													   ASMLIB_SUBSTITUTION_OBJECT** ppSubstitutionObject)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateSubstitutionObject");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession=0x%x, ppSubstitutionObject = %p", 
		hSharedSession, ppSubstitutionObject);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (ppSubstitutionObject == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppSubstitutionObject = NULL;

		for(i=0U; i<Asmlib_Max_SO_Objects; i++)
		{
			if(Asmlib_SubstitutionObjects[i].m_hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID)
			{
				*ppSubstitutionObject = (&(Asmlib_SubstitutionObjects[i]));
				break;
			}
		}

		if(*ppSubstitutionObject == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL;
			ASM_ERR_OK_GO(status);
		}

		status = ASMLIB_SO_InitSubstitutionObject(*ppSubstitutionObject);
		ASM_ERR_OK_GO(status);

		(*ppSubstitutionObject)->m_hSharedSession = hSharedSession;

		(*ppSubstitutionObject)->m_pSpotsAllocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,(uint32_t)sizeof(ASMLIB_SO_SPOT_BUFFER) * AsmlibMaxSpotsInSO, 1U , 0U);
		
		if((*ppSubstitutionObject)->m_pSpotsAllocator == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ERR_OK_GO(status);
		}

		(*ppSubstitutionObject)->m_pSpots = MEMMAN_API_AllocElementP(AsmMemoryPool,(*ppSubstitutionObject)->m_pSpotsAllocator);
		if((*ppSubstitutionObject)->m_pSpots == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ERR_OK_GO(status);
		}

		for(i=0U; i<AsmlibMaxSpotsInSO; i++)
		{
			status = ASMLIB_SO_InitSpotBuffer(&((*ppSubstitutionObject)->m_pSpots[i]));
			ASM_ERR_OK_GO(status);
		}
	}
ASM_EXIT_POINT

	if(ppSubstitutionObject != NULL)
	{
		ASM_LOG_MIL_2("status=0x%x, *ppSubstitutionObject = %p", status, *ppSubstitutionObject);
		if(((*ppSubstitutionObject) != NULL) && (!SYSTEM_STATUS_IS_OK(status)))
		{
			if((*ppSubstitutionObject)->m_pSpots != NULL)
			{
				(void)MEMMAN_API_FreeElementP(AsmMemoryPool, (*ppSubstitutionObject)->
					m_pSpotsAllocator, (*ppSubstitutionObject)->m_pSpots);
				(*ppSubstitutionObject)->m_pSpots = NULL;
			}

			if ((*ppSubstitutionObject)->m_pSpotsAllocator != NULL)
			{
				(void)MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, (*ppSubstitutionObject)->m_pSpotsAllocator);
				(*ppSubstitutionObject)->m_pSpotsAllocator = NULL;
			}

			(void)ASMLIB_SO_InitSubstitutionObject(*ppSubstitutionObject);
			*ppSubstitutionObject = NULL;
		}
	}
	else
	{
		ASM_LOG_MIL_1("status=0x%x", status);
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_FindSubstitutionObject(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
													  ASMLIB_SUBSTITUTION_OBJECT** ppSubstitutionObject)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_FindSubstitutionObject");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession=0x%x, ppSubstitutionObject = %p", hSharedSession, ppSubstitutionObject);

	if((hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID) || (ppSubstitutionObject == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppSubstitutionObject = NULL;

		for(i=0U; i<Asmlib_Max_SO_Objects; i++)
		{
			if(Asmlib_SubstitutionObjects[i].m_hSharedSession == hSharedSession)
			{
				*ppSubstitutionObject = (&(Asmlib_SubstitutionObjects[i]));
				break;
			}
		}

		if(*ppSubstitutionObject == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_DestroySubstitutionObject(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_DestroySubstitutionObject");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("pSubstitutionObject = %p", pSubstitutionObject);

	if(pSubstitutionObject == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		ASM_LOG_MIL_1("Destroy requested ppSubstitutionObject = %d", pSubstitutionObject->m_hSharedSession);

		if((pSubstitutionObject->m_nListSize > 0U) || (pSubstitutionObject->m_pHead != NULL) || (pSubstitutionObject->m_pTail != NULL))
		{
			ASM_LOG_ERROR_3("All entries in the substitution object should be destroyed before object destroy! m_nListSize = %d, m_pHead = %p, m_pTail = %p",
				pSubstitutionObject->m_nListSize, pSubstitutionObject->m_pHead, pSubstitutionObject->m_pTail);
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
			ASM_ERR_OK_GO(status);
		}

		for(i = 0U; i<AsmlibMaxSpotsInSO; i++)
		{
			if(pSubstitutionObject->m_pSpots[i].m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
			{
				ASM_LOG_ERROR_1("All spots in the substitution object should be destroyed before object destroy! Spot number in use = %d", i);
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
				ASM_ERR_OK_GO(status);
			}
		}

		status = MEMMAN_API_FreeElementP(AsmMemoryPool, pSubstitutionObject->m_pSpotsAllocator, pSubstitutionObject->m_pSpots);
		ASM_ERR_OK_GO(status);	
		pSubstitutionObject->m_pSpots = NULL;

		status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, pSubstitutionObject->m_pSpotsAllocator);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_InitSubstitutionObject(pSubstitutionObject);
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	ASM_LOG_MIL_1("status=0x%x", status);

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_CreateSOPlaylistEntry(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
													ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CreateSOPlaylistEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("pSubstitutionObject =%p, ppNewEntry= %p", pSubstitutionObject, ppNewEntry);

	if((ppNewEntry == NULL) || (pSubstitutionObject == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppNewEntry = NULL;

		ASM_ERR_CHECK_RAISE(AsmSoEntriesAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);


		*ppNewEntry = MEMMAN_API_AllocElementP(AsmMemoryPool, AsmSoEntriesAllocator);
		if((*ppNewEntry) == NULL)
		{
			/*TODO
			status = ASMLIB_SO_FreeNotLockedEntries(pSubstitutionObject, ppNewEntry);
			ASM_ERR_OK_GO(status);
			until this is done there should be an error is returned*/
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		}
		ASM_ERR_OK_GO(status);

		if((*ppNewEntry) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		}
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_InitSOPlaylistEntry(*ppNewEntry,++pSubstitutionObject->m_nLastAddedEntryID);
		ASM_ERR_OK_GO(status);

		if(pSubstitutionObject->m_pHead == NULL)
		{
			pSubstitutionObject->m_pHead=(*ppNewEntry);
			(*ppNewEntry)->m_pNextEntry = NULL;
			(*ppNewEntry)->m_pPrevEntry = NULL;
		}
		else
		{
			pSubstitutionObject->m_pTail->m_pNextEntry = (*ppNewEntry);
			(*ppNewEntry)->m_pPrevEntry = pSubstitutionObject->m_pTail;
		}
		pSubstitutionObject->m_pTail=(*ppNewEntry);
		pSubstitutionObject->m_nListSize++;
	}

ASM_EXIT_POINT
	if((!SYSTEM_STATUS_IS_OK(status)) && (ppNewEntry != NULL) && (pSubstitutionObject != NULL))
	{
		/* if some logic will be added after ASMLIB_SO_InitSOPlaylistEntry, which can change status, then should remove from linked list before destruction */
		if(*ppNewEntry != NULL)
		{
			(void)MEMMAN_API_FreeElementP(AsmMemoryPool, AsmSoEntriesAllocator, (*ppNewEntry));
			*ppNewEntry = NULL;
		}
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_InsertSOPlaylistEntry(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
													 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry,
													 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry)
/* if pPrecedingEntry == NULL, then the entry will be inserted into the beginning of the list */
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_InsertSOPlaylistEntry");

	ASM_LOG_FN_ENTRY();

	if((ppNewEntry == NULL) || (pSubstitutionObject == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppNewEntry = NULL;

		ASM_ERR_CHECK_RAISE(AsmSoEntriesAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);


		*ppNewEntry = MEMMAN_API_AllocElementP(AsmMemoryPool, AsmSoEntriesAllocator);
		if((*ppNewEntry) == NULL)
		{
			/*TODO
			status = ASMLIB_SO_FreeNotLockedEntries(pSubstitutionObject, ppNewEntry);
			ASM_ERR_OK_GO(status);
			until this is done there should be an error is returned*/
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		}
		ASM_ERR_OK_GO(status);

		if((*ppNewEntry) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
		}
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SO_InitSOPlaylistEntry(*ppNewEntry,++pSubstitutionObject->m_nLastAddedEntryID);
		ASM_ERR_OK_GO(status);

		if(pPrecedingEntry == NULL)
		{
			if(pSubstitutionObject->m_pHead == NULL)
			{
				pSubstitutionObject->m_pHead=(*ppNewEntry);
				pSubstitutionObject->m_pTail=(*ppNewEntry);
				(*ppNewEntry)->m_pNextEntry = NULL;
				(*ppNewEntry)->m_pPrevEntry = NULL;
			}
			else
			{
				(*ppNewEntry)->m_pNextEntry = pSubstitutionObject->m_pHead;
				(*ppNewEntry)->m_pNextEntry->m_pPrevEntry = (*ppNewEntry);
				pSubstitutionObject->m_pHead = (*ppNewEntry);
			}
		}
		else
		{
			if(pSubstitutionObject->m_pTail == pPrecedingEntry)
			{
				pSubstitutionObject->m_pTail->m_pNextEntry = (*ppNewEntry);
				(*ppNewEntry)->m_pPrevEntry = pSubstitutionObject->m_pTail;
				pSubstitutionObject->m_pTail=(*ppNewEntry);
			}
			else
			{
				(*ppNewEntry)->m_pNextEntry = pPrecedingEntry->m_pNextEntry;
				(*ppNewEntry)->m_pPrevEntry = pPrecedingEntry;
				pPrecedingEntry->m_pNextEntry = (*ppNewEntry);
				(*ppNewEntry)->m_pNextEntry->m_pPrevEntry = (*ppNewEntry);
			}
		}
		pSubstitutionObject->m_nListSize++;

		ASM_LOG_LOW_REPORT_3("pSubstitutionObject =%p, added new entry =%p after pPrecedingEntry = %p", 
					 		pSubstitutionObject, *ppNewEntry, pPrecedingEntry);
		ASM_LOG_LOW_REPORT_2("prev entry =%p, next entry =%p ", 
					 		(*ppNewEntry)->m_pPrevEntry, (*ppNewEntry)->m_pNextEntry);


	}

ASM_EXIT_POINT
	if((!SYSTEM_STATUS_IS_OK(status)) && (ppNewEntry != NULL) && (pSubstitutionObject != NULL))
	{
		/* if some logic will be added after ASMLIB_SO_InitSOPlaylistEntry, which can change status, then should remove from linked list before destruction */
		if(*ppNewEntry != NULL)
		{
			(void)MEMMAN_API_FreeElementP(AsmMemoryPool, AsmSoEntriesAllocator, (*ppNewEntry));
			*ppNewEntry = NULL;
		}
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_InitSOPlaylistEntry(ASMLIB_SO_PLAYLIST_ENTRY* pEntry, ASMLIB_SO_PLAYLIST_ENTRY_ID nEntryID)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_InitSOPlaylistEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("pEntry= %p", pEntry);

	if(pEntry == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		pEntry->m_pPrevEntry = NULL;
		pEntry->m_pNextEntry = NULL;
		pEntry->m_nMatchID = ASMLIB_SD_MATCH_ID_INVALID;
		pEntry->m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF;
		pEntry->m_nCampaignID = ASMLIB_SO_ILLEGAL_ATM_ID; 	
		pEntry->m_nAdID = ASMLIB_SO_ILLEGAL_ATM_ID; 	
		pEntry->m_nAdInstanceID = ASMLIB_SO_ILLEGAL_ATM_ID; 	
		pEntry->m_nDuration = 0U; 	
		pEntry->m_isViewed = false; 	
		pEntry->m_isSkipped = false; 	
		pEntry->m_isGAP = false;
		pEntry->m_skipReason = E_ASMLIB_SO_SKIP_REASON_NONE; 	
		pEntry->m_InPointInfo.m_nValidFlags = 0U;
		pEntry->m_OutPointInfo.m_nValidFlags = 0U;
		pEntry->m_StreamPointInfo.m_nValidFlags = 0U;
		pEntry->m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;
		pEntry->m_nLockedRefCounter = 0U;
		pEntry->m_nNotLockedRefCounter = 0U;
		pEntry->m_nSOEntryID = nEntryID;
		pEntry->m_hInPointMetadataID = ASMLIB_METADATA_INDEX_INVALID;
		pEntry->m_hOutPointMetadataID = ASMLIB_METADATA_INDEX_INVALID;
		pEntry->m_nLatestKnownStreamPosition = i64zero;
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_DestroySOPlaylistEntry(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
													 ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_DestroySOPlaylistEntry");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("pSubstitutionObject =%p, pEntry= %p", pSubstitutionObject, pEntry);

	if((pEntry == NULL) || (pSubstitutionObject == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		ASM_ERR_CHECK_RAISE(AsmSoEntriesAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		if(pSubstitutionObject->m_pHead == pSubstitutionObject->m_pTail)
		{
			pSubstitutionObject->m_pHead = NULL;
			pSubstitutionObject->m_pTail = NULL;
		}
		else if (pSubstitutionObject->m_pHead == pEntry)
		{
			pSubstitutionObject->m_pHead = pEntry->m_pNextEntry;
			pSubstitutionObject->m_pHead->m_pPrevEntry = NULL;
		}
		else if (pSubstitutionObject->m_pTail == pEntry)
		{
			pSubstitutionObject->m_pTail = pEntry->m_pPrevEntry;
			pSubstitutionObject->m_pTail->m_pNextEntry = NULL;
		}
		else
		{
			pEntry->m_pPrevEntry->m_pNextEntry = pEntry->m_pNextEntry;
			pEntry->m_pNextEntry->m_pPrevEntry = pEntry->m_pPrevEntry;
		}
		pSubstitutionObject->m_nListSize--;

		if(pEntry->m_hLocator != SYSTEMLOCATOR_NULL_HANDLE)
		{
			status = SYSTEMLOCATOR_Delete(pEntry->m_hLocator);
			/* set NULL handle in any case */
			pEntry->m_hLocator = SYSTEMLOCATOR_NULL_HANDLE;
		}
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		/* free instance in ATM, instance id can be illegal for skipped entry */
		if( (pEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION) && 
			(pEntry->m_nAdInstanceID != ASMLIB_SO_ILLEGAL_ATM_ID))
		{
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = ASMLIB_MPL_API_ReleaseInstance(pEntry->m_nAdInstanceID);
			}
			else
			{
				(void)ASMLIB_MPL_API_ReleaseInstance(pEntry->m_nAdInstanceID);
			}
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		/* free memory also if there was an error */
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = MEMMAN_API_FreeElementP(AsmMemoryPool, AsmSoEntriesAllocator, pEntry);
		}
		else
		{
			(void)MEMMAN_API_FreeElementP(AsmMemoryPool, AsmSoEntriesAllocator, pEntry);
		}
		ASM_ERR_OK_GO(status);	
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_InitSpotBuffer(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer)
{
    SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ASMLIB_SO_InitSpotBuffer");

    ASM_LOG_FN_ENTRY();

    if(pSpotBuffer == NULL)
    {
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
        pSpotBuffer->m_nSpotID = ASMLIB_SO_SPOT_ID_INVALID;
		pSpotBuffer->m_eType = E_ASMLIB_SD_REGION_TYPE_INVALID;
		pSpotBuffer->m_nMatchID = ASMLIB_SD_MATCH_ID_INVALID;
		pSpotBuffer->m_nMatchCounter = ASMLIB_SD_MATCH_COUNTER_INVALID;
		pSpotBuffer->m_pRulesInfo = NULL;
		pSpotBuffer->m_OutPoint.m_pSpliceInfo = NULL;
		pSpotBuffer->m_InPoint.m_pSpliceInfo = NULL;
		pSpotBuffer->m_OutPoint.m_pIndexInfo = NULL;
		pSpotBuffer->m_InPoint.m_pIndexInfo = NULL;
		pSpotBuffer->m_OutPoint.m_hMetadataID = ASMLIB_METADATA_INDEX_INVALID;
		pSpotBuffer->m_InPoint.m_hMetadataID = ASMLIB_METADATA_INDEX_INVALID;
		pSpotBuffer->m_hAtmHandle = ATM_COMMON_HANDLE_INVALID;
		pSpotBuffer->m_pAdsAllocator=NULL;
		pSpotBuffer->m_pAdsArray = NULL;
		pSpotBuffer->m_nAdsArraySize = 0U;
		pSpotBuffer->m_bRulesAreEvaluated = false;
		pSpotBuffer->m_bRulesEvaluationAborted = false;
		pSpotBuffer->m_bIsRequestDriven = false;
		pSpotBuffer->m_bHasStreamData = false;
		pSpotBuffer->m_bHasStorageData = false;
		pSpotBuffer->m_bIsNearGcHole = false;
		pSpotBuffer->m_nLatestKnownStreamPosition = i64zero;
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_AllocateSpotBuffer(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject, 
												  ASMLIB_SD_MATCH_ID nMatchID, 
												  ASMLIB_SD_MATCH_COUNTER nMatchCounter,
												  ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_AllocateSpotBuffer");

	if((pSubstitutionObject == NULL) || (nMatchCounter == ASMLIB_SD_MATCH_COUNTER_INVALID) || (ppSpotBuffer==NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		(*ppSpotBuffer) = NULL;

		if(nMatchID != ASMLIB_SD_MATCH_ID_INVALID)
		{
			status = ASMLIB_SO_FindSpotBuffer(pSubstitutionObject,nMatchID, ppSpotBuffer);
		}
		else
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}

		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_OK;
			for(i=0U; i<AsmlibMaxSpotsInSO; i++)
			{
				if(pSubstitutionObject->m_pSpots[i].m_nSpotID == ASMLIB_SO_SPOT_ID_INVALID)
				{
					(*ppSpotBuffer) = &(pSubstitutionObject->m_pSpots[i]);
					status = ASMLIB_SO_InitSpotBuffer((*ppSpotBuffer));
					(*ppSpotBuffer)->m_nSpotID = AsmlibSoLastSpotID++;
					ASM_ERR_OK_GO(status);
					break;
				}
			}
		}
		ASM_ERR_OK_GO(status);

		if((*ppSpotBuffer) == NULL)
		{
			status = ASMLIB_SO_CleanupSpotBuffer(pSubstitutionObject, nMatchCounter, ppSpotBuffer);
			ASM_ERR_OK_GO(status);

			if((*ppSpotBuffer) != NULL)
			{
				status = ASMLIB_SO_InitSpotBuffer((*ppSpotBuffer));
				(*ppSpotBuffer)->m_nSpotID = AsmlibSoLastSpotID++;
				ASM_ERR_OK_GO(status);
			}
		}

		if((*ppSpotBuffer) == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL;
			ASM_ERR_OK_GO(status);
		}

		(*ppSpotBuffer)->m_nMatchID = nMatchID;
		(*ppSpotBuffer)->m_nMatchCounter = nMatchCounter;
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_FindSpotBuffer(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
											  ASMLIB_SD_MATCH_ID nMatchID, 
											  ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_FindSpotBuffer");

	if((pSubstitutionObject == NULL)|| (nMatchID == ASMLIB_SD_MATCH_ID_INVALID) || (ppSpotBuffer==NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		(*ppSpotBuffer) = NULL;

		for(i=0U; i<AsmlibMaxSpotsInSO; i++)
		{
			if(pSubstitutionObject->m_pSpots[i].m_nMatchID == nMatchID)
			{
				(*ppSpotBuffer) = &(pSubstitutionObject->m_pSpots[i]);
				break;
			}
		}

		if((*ppSpotBuffer)  == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
	}

ASM_EXIT_POINT
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_CleanupSpotBuffer(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject, 
												 ASMLIB_SD_MATCH_COUNTER nMatchCounter,
												 ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	uint32_t nFoundSpot = ASMLIB_SO_ILLEGAL_SPOT_INDEX;
	ASMLIB_SD_MATCH_COUNTER nLeastCounter = nMatchCounter;
	uint32_t nEarliestSpot = ASMLIB_SO_ILLEGAL_SPOT_INDEX;
	ASMLIB_SD_MATCH_COUNTER nEarliestCounter = nMatchCounter;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CleanupSpotBuffer");

	if((pSubstitutionObject == NULL)|| (nMatchCounter == ASMLIB_SD_MATCH_COUNTER_INVALID) || (ppSpotBuffer==NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		for(i=0U; i<AsmlibMaxSpotsInSO; i++)
		{
			if(pSubstitutionObject->m_pSpots[i].m_nSpotID == ASMLIB_SO_SPOT_ID_INVALID)
			{
				/* there is aleady a free spot */
				nFoundSpot = i;
				break;
			}
			/* we cannot stop ATM processing synchronously, so choose the entries with the least Match counter, which is not being processed by ATM at the moment */
			else
			{
				/* we should not throw away requested spots in any case */
				if(pSubstitutionObject->m_pSpots[i].m_bIsRequestDriven == false)
				{
					if((pSubstitutionObject->m_pSpots[i].m_nMatchCounter < nLeastCounter) && (pSubstitutionObject->m_pSpots[i].m_hAtmHandle == ATM_COMMON_HANDLE_INVALID))
					{
						nFoundSpot = i;
						nLeastCounter = pSubstitutionObject->m_pSpots[i].m_nMatchCounter;
					}

					if(pSubstitutionObject->m_pSpots[i].m_nMatchCounter < nEarliestCounter)
					{
						nEarliestSpot = i;
						nEarliestCounter = pSubstitutionObject->m_pSpots[i].m_nMatchCounter;
					}
				}
			}
		}

		if(nFoundSpot == ASMLIB_SO_ILLEGAL_SPOT_INDEX)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_FAILURE;
		}
		ASM_ERR_OK_GO(status);

		if((nFoundSpot != ASMLIB_SO_ILLEGAL_SPOT_INDEX) && (pSubstitutionObject->m_pSpots[nFoundSpot].m_nMatchID != ASMLIB_SD_MATCH_ID_INVALID))
		{
			if(pSubstitutionObject->m_pSpots[nFoundSpot].m_pAdsArray != NULL)
			{
				status = ASMLIB_SO_ReleaseAdsArray(&(pSubstitutionObject->m_pSpots[nFoundSpot]), true);
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			}

			status = ASMLIB_SO_ReleaseSpotBuffer(&(pSubstitutionObject->m_pSpots[nFoundSpot]));
		}
		ASM_ERR_OK_GO(status);

		(*ppSpotBuffer) = &(pSubstitutionObject->m_pSpots[nFoundSpot]);

		status = ASMLIB_SO_InitSpotBuffer((*ppSpotBuffer));
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	if((!SYSTEM_STATUS_IS_OK(status)) && (pSubstitutionObject != NULL))
	{
		/* also if there not free spots due an error in the release version 
		we will request to abort processing of the earliest one (if exists) */
		if(nEarliestSpot != ASMLIB_SO_ILLEGAL_SPOT_INDEX)
		{
			(void)ASMLIB_SO_AbortRulesEvaluation(&(pSubstitutionObject->m_pSpots[nEarliestSpot]));
		}
	}
	return status;
}

/*===========================================================================*/
static uint32_t ASMLIB_SO_GetSDEventUsageCounter(const ASMLIB_SO_SPOT_BUFFER* pSpotBuffer, 
												 const ASMLIB_SD_EVENT_EXT* pSDEvent)
{
	uint32_t nCounter = 0U;
	if((pSpotBuffer == NULL) || (pSDEvent == NULL))
	{
		return 0U;
	}
	else
	{
		if(pSDEvent == pSpotBuffer->m_pRulesInfo)
		{
			nCounter++;
		}

		if(pSpotBuffer->m_OutPoint.m_pSpliceInfo == pSDEvent)
		{
			nCounter++;
		}

		if(pSpotBuffer->m_InPoint.m_pSpliceInfo == pSDEvent)
		{
			nCounter++;
		}

		if(pSpotBuffer->m_OutPoint.m_pIndexInfo == pSDEvent)
		{
			nCounter++;
		}

		if(pSpotBuffer->m_InPoint.m_pIndexInfo == pSDEvent)
		{
			nCounter++;
		}

		return nCounter;
	}
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_ReleaseSpotBuffer(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SO_ReleaseSpotBuffer");

    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE(pSpotBuffer != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

    /* ad array should be destroyed before ASMLIB_SO_ReleaseSpotBuffer function call */
    ASM_ERR_CHECK_RAISE(pSpotBuffer->m_pAdsAllocator == NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);
    ASM_ERR_CHECK_RAISE(pSpotBuffer->m_pAdsArray == NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

    ASM_LOG_LOW_REPORT_2("m_nSpotID=%d m_nMatchID=%d",pSpotBuffer->m_nSpotID,pSpotBuffer->m_nMatchID);

	/* we want to release the SPOT also if there are errors, so do not exit in the middle */
	if(pSpotBuffer->m_pRulesInfo != NULL)
		{
		if(ASMLIB_SO_GetSDEventUsageCounter(pSpotBuffer, pSpotBuffer->m_pRulesInfo) <= 1U)
		{
			status = ASMLIB_SD_FreeEvent(pSpotBuffer->m_pRulesInfo);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
		pSpotBuffer->m_pRulesInfo = NULL;
	}

	if(pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL)
	{
		if(ASMLIB_SO_GetSDEventUsageCounter(pSpotBuffer, pSpotBuffer->m_OutPoint.m_pSpliceInfo) <= 1U)
		{
			temp_status  = ASMLIB_SD_FreeEvent(pSpotBuffer->m_OutPoint.m_pSpliceInfo);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}
		pSpotBuffer->m_OutPoint.m_pSpliceInfo = NULL;
	}

	if(pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL)
	{
		if(ASMLIB_SO_GetSDEventUsageCounter(pSpotBuffer, pSpotBuffer->m_InPoint.m_pSpliceInfo) <= 1U)
		{
			temp_status = ASMLIB_SD_FreeEvent(pSpotBuffer->m_InPoint.m_pSpliceInfo);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}
		pSpotBuffer->m_InPoint.m_pSpliceInfo = NULL;
	}

	if(pSpotBuffer->m_OutPoint.m_pIndexInfo != NULL)
	{
		if(ASMLIB_SO_GetSDEventUsageCounter(pSpotBuffer, pSpotBuffer->m_OutPoint.m_pIndexInfo) <= 1U)
		{
			temp_status = ASMLIB_SD_FreeEvent(pSpotBuffer->m_OutPoint.m_pIndexInfo);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}
		pSpotBuffer->m_OutPoint.m_pIndexInfo = NULL;
	}

	if(pSpotBuffer->m_InPoint.m_pIndexInfo != NULL)
	{
		if(ASMLIB_SO_GetSDEventUsageCounter(pSpotBuffer, pSpotBuffer->m_InPoint.m_pIndexInfo) <= 1U)
		{
			temp_status = ASMLIB_SD_FreeEvent(pSpotBuffer->m_InPoint.m_pIndexInfo);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}
		pSpotBuffer->m_InPoint.m_pIndexInfo = NULL;
	}

	temp_status = ASMLIB_SO_InitSpotBuffer(pSpotBuffer);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_AllocateAdsArray(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_AllocateAdsArray");

	if(pSpotBuffer==NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		if((pSpotBuffer->m_pAdsAllocator != NULL) || (pSpotBuffer->m_pAdsArray != NULL))
		{
			status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
			ASM_ERR_OK_GO(status);
		}

		pSpotBuffer->m_pAdsAllocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,(uint32_t)sizeof(ATM_COMMON_AD_ENTRY_DATA) * AsmlibMaxAdsInSpot, 1U , 0U);
		
		if(pSpotBuffer->m_pAdsAllocator == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ERR_OK_GO(status);
		}

		pSpotBuffer->m_pAdsArray = MEMMAN_API_AllocElementP(AsmMemoryPool,pSpotBuffer->m_pAdsAllocator);
		if(pSpotBuffer->m_pAdsArray == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ERR_OK_GO(status);
		}

		pSpotBuffer->m_nAdsArraySize = 0U;
		pSpotBuffer->m_bRulesAreEvaluated = false;
		pSpotBuffer->m_bRulesEvaluationAborted = false;
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_ReleaseAdsArray(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer, 
											   bool bReleaseInstance)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint16_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_ReleaseAdsArray");

	ASM_ERR_CHECK_RAISE(pSpotBuffer != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pSpotBuffer->m_pAdsAllocator != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(pSpotBuffer->m_pAdsArray != NULL, status, ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

	for(i = 0U; i<pSpotBuffer->m_nAdsArraySize; i++)
	{
		if((bReleaseInstance == true) && (pSpotBuffer->m_pAdsArray[i].ad_type == E_ATM_COMMON_AD_TYPE_SUBSTITUTION))
		{
			temp_status = ASMLIB_MPL_API_ReleaseInstance(pSpotBuffer->m_pAdsArray[i].ad_instance_id);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}

		if(pSpotBuffer->m_pAdsArray[i].syslocator_handle != SYSTEMLOCATOR_NULL_HANDLE)
		{
			temp_status = SYSTEMLOCATOR_Delete(pSpotBuffer->m_pAdsArray[i].syslocator_handle);
			pSpotBuffer->m_pAdsArray[i].syslocator_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}
	}

	/* we want to release the Ads data in any case, also if there are errors in the middle */
	temp_status = MEMMAN_API_FreeElementP(AsmMemoryPool, pSpotBuffer->m_pAdsAllocator, pSpotBuffer->m_pAdsArray);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}

	temp_status = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool, pSpotBuffer->m_pAdsAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}

	pSpotBuffer->m_pAdsArray = NULL;
	pSpotBuffer->m_pAdsAllocator = NULL;
	pSpotBuffer->m_nAdsArraySize = 0U;
	pSpotBuffer->m_bRulesAreEvaluated = false;
	pSpotBuffer->m_bRulesEvaluationAborted = false;

ASM_EXIT_POINT
	return status;
}

/*===========================================================================*/
static void ASMLIB_SO_EvaluateCompletionCallback(ATM_COMMON_HANDLE hPlaylist,
												 ATM_COMMON_AD_ENTRY_DATA* pAdArray,
												 uint16_t nArraySize,
												 ATM_COMMON_REQUEST_STATE eRequestState)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_ADS_ARRAY_DATA data;
	DIAG_DECLARE_FUNCTION("ASMLIB_SO_EvaluateCompletionCallback");
	
	data.m_hPlaylist = hPlaylist;
	data.m_pAdArray = pAdArray;
	data.m_nArraySize = nArraySize;
	data.m_eRequestState = eRequestState;

	status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_RULES_EVALUATED , &data, sizeof(data));

	if(!SYSTEM_STATUS_IS_OK(status)) 
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_Lock(bool *pbLocked)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_Lock");

	if(pbLocked == NULL)
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	else
	{
		*pbLocked = false;

		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = SYSTEMUTIL_THR_MutexLock(&ASMLIB_SO_Mutex);
		}

		if(SYSTEM_STATUS_IS_OK(status))
		{
			*pbLocked = true;
		}
	}
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_Unlock");

	if((pbLocked == NULL) || (pStatus == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}
	else
	{
		if((SYSTEM_STATUS_IS_OK(status))&&(true == *pbLocked))
		{
			status = SYSTEMUTIL_THR_MutexUnlock(&ASMLIB_SO_Mutex);
		}

		if(SYSTEM_STATUS_IS_OK(status))
		{
			*pbLocked = false;
		}

		if((!SYSTEM_STATUS_IS_OK(status)) && SYSTEM_STATUS_IS_OK(*pStatus))
		{
			*pStatus = status;
		}
	}
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_FindByAtmHandle(ATM_COMMON_HANDLE hAtm, 
											   ASMLIB_SUBSTITUTION_OBJECT** ppSubstitutionObject, 
											   ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	uint32_t i = 0U;
	uint32_t j = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_FindByAtmHandle");

	if((ppSubstitutionObject==NULL) || (ppSpotBuffer == NULL) || (hAtm == ATM_COMMON_HANDLE_INVALID))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppSubstitutionObject = NULL;
		*ppSpotBuffer = NULL;

		for(i=0U; ((*ppSubstitutionObject)==NULL) && (i<Asmlib_Max_SO_Objects); i++)
		{
			if(Asmlib_SubstitutionObjects[i].m_hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID)
			{
				for(j=0U; (j<AsmlibMaxSpotsInSO) && ((*ppSpotBuffer)==NULL); j++)
				{
					if(Asmlib_SubstitutionObjects[i].m_pSpots[j].m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
					{
						if(Asmlib_SubstitutionObjects[i].m_pSpots[j].m_hAtmHandle == hAtm)
						{
							*ppSubstitutionObject = &(Asmlib_SubstitutionObjects[i]);
							*ppSpotBuffer = &(Asmlib_SubstitutionObjects[i].m_pSpots[j]);

						}
					}
				}
			}
		}

		if((*ppSubstitutionObject == NULL) || (*ppSpotBuffer == NULL))
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
	}

ASM_EXIT_POINT
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_AbortRulesEvaluation(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bIsAborted = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_AbortRulesEvaluation");

	ASM_ERR_CHECK_RAISE(pSpotBuffer != NULL, status, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	if((pSpotBuffer->m_hAtmHandle != ATM_COMMON_HANDLE_INVALID) && (pSpotBuffer->m_bRulesEvaluationAborted == false))
	{
		status = ASMLIB_MPL_API_AbortRulesDataEvaluation(pSpotBuffer->m_hAtmHandle, &bIsAborted);
		if(SYSTEM_STATUS_IS_OK(status))
		{
			pSpotBuffer->m_bRulesEvaluationAborted = true;
			if(bIsAborted == true)
			{
				pSpotBuffer->m_hAtmHandle = ATM_COMMON_HANDLE_INVALID;
				if(pSpotBuffer->m_pAdsArray != NULL)
				{
					status = ASMLIB_SO_ReleaseAdsArray(pSpotBuffer, true);
					ASM_ERR_OK_GO(status);
				}

				status = ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
				ASM_ERR_OK_GO(status);
			}
		}
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_RulesEvaluationAborted(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
                                                      ASMLIB_SO_SPOT_BUFFER* pSpotBuffer)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS temp_status = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SO_RulesEvaluationAborted");

    if((pSubstitutionObject == NULL) || (pSpotBuffer==NULL))
    {
        status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
        ASM_LOG_ERROR_2("Invalid parameters pSubstitutionObject[%p] pSpotBuffer[%p]",
                        pSubstitutionObject,
                        pSpotBuffer);
    }
    else
    {
        pSpotBuffer->m_hAtmHandle = ATM_COMMON_HANDLE_INVALID;

        if(pSpotBuffer->m_pAdsArray != NULL)
        {
            status = ASMLIB_SO_ReleaseAdsArray(pSpotBuffer, true);
            ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        }

        temp_status = ASMLIB_SO_ReleaseSpotBuffer(pSpotBuffer);
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = temp_status;
        }

        if(pSubstitutionObject->m_bDestroyRequested == true)
        {
            ASM_LOG_LOW_REPORT_1("Posting message to destroy the Substitution Object [%p]",
                                 pSubstitutionObject);

            temp_status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_DESTROY,
                                             &(pSubstitutionObject->m_hSharedSession),
                                             sizeof(pSubstitutionObject->m_hSharedSession));

            ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));

        }
        else if(pSubstitutionObject->m_bClearRequested == true)
        {
            ASM_LOG_LOW_REPORT_1("Posting message to clear the Substitution Object [%p]",
                                 pSubstitutionObject);

            temp_status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_CLEAR,
                                             &(pSubstitutionObject->m_hSharedSession),
                                             sizeof(pSubstitutionObject->m_hSharedSession));

            ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
        }
        else
        {
            ASM_LOG_LOW_REPORT_1("Object not cleared or destroyed [%p]", pSubstitutionObject);
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = temp_status;
        }
    }
    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_FindEntryByMatchID(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
                                                  ASMLIB_SD_MATCH_ID nMatchID, 
                                                  ASMLIB_SO_PLAYLIST_ENTRY** ppEntry,
                                                  bool bIsSkipped,
                                                  bool bIsGap)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASMLIB_SO_PLAYLIST_ENTRY* pCurrentEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_FindEntryByMatchID");

	if((pSubstitutionObject == NULL) || (nMatchID == ASMLIB_SD_MATCH_ID_INVALID) || (ppEntry == NULL))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*ppEntry = NULL;

		pCurrentEntry = pSubstitutionObject->m_pHead;

		while(pCurrentEntry != NULL)
		{							
			ASM_LOG_LOW_REPORT_5("nMatchID=%d, entry match id=%d, bIsSkipped=%d, bIsGap=%d, entryIsGap=%d",
								nMatchID, pCurrentEntry->m_nMatchID, bIsSkipped, bIsGap,
								pCurrentEntry->m_isGAP);

            if((pCurrentEntry->m_nMatchID == nMatchID) && 
                (pCurrentEntry->m_isGAP==bIsGap))
            {
                *ppEntry = pCurrentEntry;
                break;
            }

			pCurrentEntry = pCurrentEntry->m_pNextEntry;
		}

		if(*ppEntry == NULL)
		{
			status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
		}
	}
ASM_EXIT_POINT
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_ClearInternal(ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
                                             bool* pbIsAsyncDestroy)
{
    SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
    SYSTEM_STATUS temp_status = ASM_COMMON_PLAYLIST_STATUS_OK;
    ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry = NULL;
    ASMLIB_SO_PLAYLIST_ENTRY* pSONextEntry = NULL;
    uint32_t i = 0U;
    bool isAborted = false;

    DIAG_DECLARE_FUNCTION("ASMLIB_SO_ClearInternal");

    ASM_LOG_FN_ENTRY();

    if((pSubstitutionObject != NULL) && (pbIsAsyncDestroy != NULL))
    {
        (*pbIsAsyncDestroy) = false;

        /* First delete all SO entries (if exist) from the substitution object */
        pSOEntry = pSubstitutionObject->m_pHead;
        while (pSOEntry != NULL)
        {
            if((pSOEntry->m_nLockedRefCounter>0U) || (pSOEntry->m_nNotLockedRefCounter > 0U))
            {
                temp_status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
            }
            ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));

            pSONextEntry = pSOEntry->m_pNextEntry;

            /* We suppose it is an error in the counters and delete the entry in any case */
            status = ASMLIB_SO_DestroySOPlaylistEntry(pSubstitutionObject, pSOEntry);
            ASM_ERR_OK_GO(status);

            pSOEntry = pSONextEntry;
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = temp_status;
        }

        /* Delete all the spots information from the substitution object */
        for(i=0U; i< AsmlibMaxSpotsInSO; i++)
        {
            if(pSubstitutionObject->m_pSpots[i].m_nSpotID != ASMLIB_SO_SPOT_ID_INVALID)
            {
                /* We cannot delete an entry, which is being processesed by ATM at the moment */
                if(pSubstitutionObject->m_pSpots[i].m_hAtmHandle != ATM_COMMON_HANDLE_INVALID)
                {
                    /* If abort still was not requested for the spot, then request it now */
                    if(pSubstitutionObject->m_pSpots[i].m_bRulesEvaluationAborted == false)
                    {
                        temp_status = ASMLIB_MPL_API_AbortRulesDataEvaluation(pSubstitutionObject->m_pSpots[i].m_hAtmHandle, &isAborted);
                        ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
                        if(SYSTEM_STATUS_IS_OK(status))
                        {
                            status = temp_status;
                        }

                        /* Also if there is an error we suppose that the ads array can be deleted - we do not expect
                        receive any further notifications about the abort process from ATM */
                        pSubstitutionObject->m_pSpots[i].m_bRulesEvaluationAborted = true;

                        if(isAborted == true)
                        {
                            pSubstitutionObject->m_pSpots[i].m_hAtmHandle = ATM_COMMON_HANDLE_INVALID;
                        }
                        else
                        {
                            ASM_LOG_LOW_REPORT_2("Asynchronous destroy, pSubstitutionObject[%p] i[%u]", pSubstitutionObject, i);

                            /* mark the deletion as asynchronous to avoid deletion of
                            substitution object itself before all its spots are deleted */
                            (*pbIsAsyncDestroy) = true;
                        }
                    }
                    else
                    {
                        ASM_LOG_LOW_REPORT_2("Asynchronous destroy, pSubstitutionObject[%p] i[%u]", pSubstitutionObject, i);

                        /* otherwise just mark the deletion as asynchronous to avoid deletion of
                        substitution object itself before all its spots are deleted */
                        (*pbIsAsyncDestroy) = true;
                    }
                }

                /* only if there is not rules evaluation, or it was aborted synchronously we can release the spot */
                if(pSubstitutionObject->m_pSpots[i].m_hAtmHandle == ATM_COMMON_HANDLE_INVALID)
                {
                    if(pSubstitutionObject->m_pSpots[i].m_pAdsArray != NULL)
                    {
                        temp_status = ASMLIB_SO_ReleaseAdsArray(&(pSubstitutionObject->m_pSpots[i]), true);
                        ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
                        if(SYSTEM_STATUS_IS_OK(status))
                        {
                            status = temp_status;
                        }
                    }

                    temp_status = ASMLIB_SO_ReleaseSpotBuffer(&(pSubstitutionObject->m_pSpots[i]));
                    ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
                    if(SYSTEM_STATUS_IS_OK(status))
                    {
                        status = temp_status;
                    }
                }
            }
        }
    }
    else
    {
        status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
    }

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}


/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_FindSpotByID(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject, 
											ASMLIB_SO_SPOT_ID nSpotID, 
											ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_FindSpotByID");

	ASM_LOG_FN_ENTRY();

	if((pSubstitutionObject != NULL) && (ppSpotBuffer != NULL) && (nSpotID != ASMLIB_SO_SPOT_ID_INVALID))
	{
		*ppSpotBuffer = NULL;

		for(i=0U; i<AsmlibMaxSpotsInSO; i++)
		{
			if(pSubstitutionObject->m_pSpots[i].m_nSpotID == nSpotID)
			{
				*ppSpotBuffer = &(pSubstitutionObject->m_pSpots[i]);
				status = ASM_COMMON_PLAYLIST_STATUS_OK;
				break;
			}
		}
	}
	else
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_ProcessRules(ASM_COMMON_SESSION_HANDLE hSession,
											ASMLIB_SO_SPOT_BUFFER* pSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	bool bMemoryAllocated = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_ProcessRules");

	ASM_LOG_FN_ENTRY();

	if((pSpotBuffer->m_bRulesAreEvaluated == false) && (pSpotBuffer->m_pAdsArray == NULL))
	{
		/* allocate ads array for processing */
		status = ASMLIB_SO_AllocateAdsArray(pSpotBuffer);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
		bMemoryAllocated = true;

		status = ASMLIB_MPL_API_EvaluateRulesData(hSession, pSpotBuffer->m_pRulesInfo->
			signaling_data_ext.p_rules_event.rules_payload, *(pSpotBuffer->m_pRulesInfo->
			signaling_data_ext.p_rules_event.payload_length), pSpotBuffer->m_pAdsArray, 
			(uint16_t)AsmlibMaxAdsInSpot, ASMLIB_SO_EvaluateCompletionCallback, 
			&(pSpotBuffer->m_hAtmHandle));

		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		if((bMemoryAllocated == true) && (pSpotBuffer->m_hAtmHandle != ATM_COMMON_HANDLE_INVALID))
		{
			(void)ASMLIB_SO_ReleaseAdsArray(pSpotBuffer, true);
		}
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_GetSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									   const ASMLIB_SD_EVENT_EXT* pEvent, 
									   ASMLIB_SO_SPOT_BUFFER** ppSpotBuffer)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject = NULL;
	ASMLIB_SO_PLAYLIST_ENTRY* pEntry = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_GetSpot");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSharedSession=%d, ppSpotBuffer =%p", hSharedSession, ppSpotBuffer);

	*ppSpotBuffer = NULL;

	status = ASMLIB_SO_FindSubstitutionObject(hSharedSession, &pSubstitutionObject);
	ASM_ERR_OK_GO(status);

    if(pSubstitutionObject->m_bProcessingIsAllowed == true)
    {
        if((pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SPOT) ||
            (pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) ||
            (pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
        {
            /* We should check if there is any SO entry in the found SO with the same Match ID. If such entries already exist, 
            then the Rules info is not relevant anymore and should be discarded */ 
            status = ASMLIB_SO_FindEntryByMatchID(pSubstitutionObject, pEvent->signaling_data_ext.match_id, &pEntry,
                ((pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) || (pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT)),
                (pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT));
            /* if found, but entry type is E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT, should create another spot (for regular skip only one side should be found, if both found,it must be case |S1out|GC|S1in|) */
            if ((status==ASM_COMMON_STATUS_OK) && (pEntry!=NULL))
            {
                if ((pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) || (pEntry->m_isSkipped && pEntry->m_skipReason==E_ASMLIB_SO_SKIP_REASON_APPEND))
                {
                    ASM_LOG_LOW_REPORT_0("Found existing skipped spot with same match_id! Ignoring it.");
                    status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
                }
            }
        }
        else
        {
            status = ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND;
        }

		if(status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
		{
			/* allocate buffer to store the rules. If buffer for such MatchID already exists, 
			then the function below will just return it instead of allocating a new one */
			status = ASMLIB_SO_AllocateSpotBuffer(pSubstitutionObject, pEvent->signaling_data_ext.match_id, 
				pEvent->signaling_data_ext.match_counter, ppSpotBuffer);

			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			ASM_ERR_OK_GO(status);
			
			(*ppSpotBuffer)->m_bIsNearGcHole = pEvent->signaling_data_ext.isNearGC;
			ASM_LOG_LOW_REPORT_1("new spot buffer, (is near GC Hole? %d)", (*ppSpotBuffer)->m_bIsNearGcHole);
		}
		else
		{
			status = ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS;
			ASM_LOG_LOW_REPORT_0("Playlist already exists");
		}
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_StoreEvent(ASMLIB_SO_SPOT_BUFFER* pSpotBuffer, 
										  ASMLIB_SD_EVENT_EXT* pEvent, 
										  ASMLIB_SO_REGION_POINT** ppRegionPoint)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_StoreEvent");

	ASM_LOG_FN_ENTRY();

	*ppRegionPoint = NULL;

	if(pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_INVALID)
	{
		if (((pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SPOT) && 
			   (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT)) ||
		    ((pEvent->signaling_data_ext.region_type == E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT) && 
		       (pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_SPOT)))
		{
			/* one side of spot is skipped, keep skipped type  */
			ASM_LOG_LOW_REPORT_1("storing event of skipped event, event region type %d", pEvent->signaling_data_ext.region_type);
			pSpotBuffer->m_eType = E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
		}
		else
		{
			ASM_ERR_CHECK_RAISE(pEvent->signaling_data_ext.region_type == pSpotBuffer->m_eType, status, ASM_COMMON_PLAYLIST_STATUS_FAILURE);
		}
	}

	if (pSpotBuffer->m_eType != E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT)
	{
		pSpotBuffer->m_eType = pEvent->signaling_data_ext.region_type;
	}

	if((pSpotBuffer->m_pRulesInfo == NULL) && 
		((((uint32_t)(pEvent->signaling_data_ext.event_type_mask)) & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT) != 0U))
	{
		pSpotBuffer->m_pRulesInfo = pEvent;
	}

	if((((uint32_t)(pEvent->signaling_data_ext.event_type_mask)) & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)!=0U)
	{
		if(pEvent->signaling_data_ext.p_index_event.point_type == E_ASMLIB_SD_POINT_OUT_POINT)
		{
			*ppRegionPoint =  &(pSpotBuffer->m_OutPoint);
		}
		else
		{
			*ppRegionPoint =  &(pSpotBuffer->m_InPoint);
		}
	}
	else
	{
		if((((uint32_t)(pEvent->signaling_data_ext.event_type_mask)) & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)!=0U)
		{
			if(pEvent->signaling_data_ext.p_splice_event.point_type == E_ASMLIB_SD_POINT_OUT_POINT)
			{
				*ppRegionPoint =  &(pSpotBuffer->m_OutPoint);
			}
			else
			{
				*ppRegionPoint =  &(pSpotBuffer->m_InPoint);
			}
		}
	}

	if(((((uint32_t)(pEvent->signaling_data_ext.event_type_mask)) & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)!=0U) && 
		((*ppRegionPoint) != NULL) && ((*ppRegionPoint)->m_pSpliceInfo == NULL))
	{
		(*ppRegionPoint)->m_pSpliceInfo = pEvent;
	}

	if(((((uint32_t)(pEvent->signaling_data_ext.event_type_mask)) & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)!=0U) && 
		((*ppRegionPoint) != NULL) && ((*ppRegionPoint)->m_pIndexInfo == NULL))
	{
		(*ppRegionPoint)->m_pIndexInfo = pEvent;
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static bool ASMLIB_SO_IsGapBetweenSubstsLegal(const xint64_t* pnPts1,
									          const xint64_t* pnPts2)
{
	xint64_t nDiff64 = i64zero;
	uint32_t nAllowedDiffForB2B = 0U;
	uint32_t nLow32bDiff = 0U;

	/* Both PTSes are equal */
	if(xint64_t_cmp(pnPts1, pnPts2)==0)
	{
		return true;
	}
	else
	{
		/* Calculate difference between PTSes */
		if(xint64_t_cmp(pnPts1, pnPts2) > 0)
		{
			nDiff64 = xint64_t_sub(pnPts1, pnPts2);
		}
		else
		{
			nDiff64 = xint64_t_sub(pnPts2, pnPts1);
		}

		/* Calculate max difference allowed for B2B */
		nAllowedDiffForB2B = xint64_t_low(&AsmlibPtsInMilliSecond);
		nAllowedDiffForB2B *= AsmMaxSpotDurationDifference;
		nLow32bDiff = xint64_t_low(&nDiff64);

		/* If difference is too big for B2B */
		if((xint64_t_high(&nDiff64) != 0) || (nLow32bDiff > nAllowedDiffForB2B))
		{
			/* If difference is less than minimum permissible MAIN duration. NOTE: this check doesn't account */
			/* for positive/negative differences, this sort of illegality is taken care of elsewhere          */
			if((xint64_t_high(&nDiff64) == 0) && (nLow32bDiff < configMinimumMainDurationPts))
			{
				return false;
			}
			else
			{
				return true;
			}
		}
		else
		{
			return true;
		}
	}
}

/*===========================================================================*/
static bool ASMLIB_SO_IsCloseOffsetPoint(const xint64_t* pnOffset1, 
										 const xint64_t* pnOffset2)
{
	xint64_t nDiff64 = i64zero;
	uint32_t nLow32bDiff = 0U;

	if(xint64_t_cmp(pnOffset1, pnOffset2)==0)
	{
		return true;
	}
	else
	{
		if(xint64_t_cmp(pnOffset1, pnOffset2) > 0)
		{
			nDiff64 = xint64_t_sub(pnOffset1, pnOffset2);
		}
		else
		{
			nDiff64 = xint64_t_sub(pnOffset2, pnOffset1);
		}

		nLow32bDiff = xint64_t_low(&nDiff64);

		if((xint64_t_high(&nDiff64) != 0) || (nLow32bDiff > AsmMaxSpotDurationDifference))
		{
			return false;
		}
		else
		{
			return true;
		}
	}
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SO_UpdateDurationInternal(ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	xint64_t nDuration_64 = i64zero;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_UpdateDurationInternal");

	ASM_LOG_FN_ENTRY();

	if((pEntry == NULL) || (pEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET))
	{
		status = ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	/* calculate duration of main asset if possible */
	if ((pEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
	{
		if((pEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U)
		{
			nDuration_64 = xint64_t_sub(&(pEntry->m_OutPointInfo.m_nOffset), &(pEntry->m_InPointInfo.m_nOffset));
		}
		else
		{
			if(!IS_ZERO(&(pEntry->m_nLatestKnownStreamPosition)))
			{
                 /* to avoid negative result */
                 if (xint64_t_cmp(&(pEntry->m_nLatestKnownStreamPosition),&(pEntry->m_InPointInfo.m_nOffset))>0)
                 {
                    nDuration_64 = xint64_t_sub(&(pEntry->m_nLatestKnownStreamPosition), &(pEntry->m_InPointInfo.m_nOffset));
                }
			}
		}

		if(!IS_ZERO(&nDuration_64))
		{
			if(xint64_t_high(&nDuration_64) != 0)
			{
				/* too big duration !!! */
				status = ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION;
				ASM_ERR_OK_GO(status);
			}
			else
			{
				pEntry->m_nDuration = xint64_t_low(&nDuration_64);
			}
		}
		else
		{
			pEntry->m_nDuration = 0U;
		}
	}
	else
	{
		pEntry->m_nDuration = 0U;
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static xint64_t ASMLIB_SO_AddPts(const xint64_t* pVar, const xint64_t* pAddPts)
{
	xint64_t nVar = *pVar;

	nVar = xint64_t_add(&nVar, pAddPts);

	if(xint64_t_cmp(&nVar, &AsmlibMaxPtsValue) >= 0)
	{
		nVar = xint64_t_sub(&nVar, &AsmlibMaxPtsValue);
	}

	return nVar;
}

/*===========================================================================*/
static xint64_t ASMLIB_SO_SubPts(const xint64_t* pVar, const xint64_t* pSubPts)
{
	xint64_t nVar = *pVar;
	xint64_t zeroPTS = i64zero;

	nVar = xint64_t_sub(&nVar, pSubPts);

	if(xint64_t_cmp(&zeroPTS, &nVar) > 0)
	{
		nVar = xint64_t_add(&AsmlibMaxPtsValue, &nVar);
	}

	return nVar;
}

/*===========================================================================*/
static xint64_t ASMLIB_SO_CalcPtsDuration(const xint64_t* pStartPts, const xint64_t* pEndPts)
{
	xint64_t wrapEndPts = i64zero;

	if(xint64_t_cmp(pStartPts, pEndPts) > 0)
	{
		wrapEndPts = xint64_t_add(pEndPts, &AsmlibMaxPtsValue);
	}
	else
	{
		wrapEndPts = *pEndPts;
	}

	return xint64_t_sub(&wrapEndPts, pStartPts);
}

/*===========================================================================*/
static xint64_t ASMLIB_SO_GetEntryEndPoint(const ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{
	xint64_t nEndPTS = i64zero;
	xint64_t nSpotDuration = i64zero;

	if(pEntry == NULL)
	{
		return i64zero;
	}

	if((pEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) == 0U)
	{
		return i64zero;
	}

	if(pEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		nEndPTS = pEntry->m_OutPointInfo.m_nPTS;
	}
	else
	{
		if((pEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) == 0U)
		{
			return i64zero;
		}

		nSpotDuration = i32_to_xint64_t(0, pEntry->m_nDuration);

		nSpotDuration = xint64_t_mult(&nSpotDuration, &AsmlibPtsInMilliSecond);

		nEndPTS = ASMLIB_SO_AddPts(&(pEntry->m_StreamPointInfo.m_nPTS), &nSpotDuration);
	}

	return nEndPTS;
}

/*===========================================================================*/
static xint64_t ASMLIB_SO_GetEntryEndPointOffset(const ASMLIB_SO_PLAYLIST_ENTRY* pEntry)
{
	xint64_t nEndOffset = i64zero;
	xint64_t nSpotDuration = i64zero;

	if(pEntry == NULL)
	{
		return i64zero;
	}

	if((pEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U)
	{
		return i64zero;
	}

	if(pEntry->m_eType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		nEndOffset = pEntry->m_OutPointInfo.m_nOffset;
	}
	else
	{
		if((pEntry->m_StreamPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U)
		{
			return i64zero;
		}

		nSpotDuration = i32_to_xint64_t(0, pEntry->m_nDuration);
		nEndOffset = xint64_t_add(&(pEntry->m_StreamPointInfo.m_nOffset), &nSpotDuration);
	}

	return nEndOffset;
}

/*===========================================================================*/
static int ASMLIB_SO_CompareStreamPoint(const ASMLIB_SO_SPOT_BUFFER* pSpotBuffer,
										const ASMLIB_SO_PLAYLIST_ENTRY* pEntry, 
										xint64_t nCheckOffset, 
										bool bOffsetValid, 
										xint64_t nCheckPTS, 
										bool bPtsValid, 
										ASMLIB_SO_COMPARASION_TYPE* peType)
{
	xint64_t nOverflowCheckValue = i64zero;
	int nComparasionResult = 0;

	DIAG_DECLARE_FUNCTION("ASMLIB_SO_CompareStreamPoint");

	*peType = E_ASMLIB_SO_COMPARASION_TYPE_NONE;

	if((bOffsetValid == true) && ((pEntry->m_StreamPointInfo.m_nValidFlags & 
		ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U))
	{
		*peType = E_ASMLIB_SO_COMPARASION_TYPE_OFFSET;

		if(ASMLIB_SO_IsCloseOffsetPoint(&(pEntry->m_StreamPointInfo.m_nOffset), &nCheckOffset) == true)
		{
			return 0;
		}
		else
		{
			return xint64_t_cmp(&(pEntry->m_StreamPointInfo.m_nOffset), &nCheckOffset);
		}
	}
	else
	{
		if((bPtsValid == true) && ((pEntry->m_StreamPointInfo.m_nValidFlags & 
			ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0U))
		{
			*peType = E_ASMLIB_SO_COMPARASION_TYPE_PTS;

			ASM_LOG_LOW_REPORT_5("entry pts [high:%u low:%u],, new pts [high:%u low:%u], m_bIsRequestDriven %d", 
								xint64_t_high(&(pEntry->m_StreamPointInfo.m_nPTS)), 
								xint64_t_low(&(pEntry->m_StreamPointInfo.m_nPTS)), 
								xint64_t_high(&nCheckPTS), xint64_t_low(&nCheckPTS), pSpotBuffer->m_bIsRequestDriven );
			
			if(ASMLIB_SD_IsClosePTSPoint(&(pEntry->m_StreamPointInfo.m_nPTS), &nCheckPTS) == true)
			{
				return 0;
			}
			else
			{
				if (pSpotBuffer->m_bIsRequestDriven == false)
				{
					return -1;
				}
				else
				{
					/*take into the account the overflow of splice points - if the current entry PTS is bigger than Out Point PTS + half of max 
					possible PTS value, then there was an overflow and the current entry is the preceding one */
					nOverflowCheckValue = xint64_t_add(&nCheckPTS, &AsmlibHalfMaxPtsValue);

					/* Due to a MISRA warning the comparasion is taken out from IF statement */
					nComparasionResult = xint64_t_cmp(&(pEntry->m_StreamPointInfo.m_nPTS), &nOverflowCheckValue);
					ASM_LOG_LOW_REPORT_1("nComparasionResult %d", nComparasionResult);
					
					/* If PTS of the entry is less than the Splice OUT pts or if there was overflow then it is the preceding entry */
					if((xint64_t_cmp(&(pEntry->m_StreamPointInfo.m_nPTS), &nCheckPTS)<0) || (nComparasionResult>0))
					{
						return -1;
					}
					else
					{
						return 1;
					}
				}
			}
		}
	}

	return 0;
}

/*===========================================================================*/
static bool ASMLIB_SO_IsSameMainAsset(const ASMLIB_SUBSTITUTION_OBJECT* pSubstitutionObject,
									  const ASMLIB_SO_PLAYLIST_ENTRY* pEntry,
									  const ASMLIB_SO_SPOT_BUFFER* pSpotBuffer,
									  ASMLIB_METADATA_INDEX hMetadataID)
{
	if((pEntry->m_eType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) && 
		(pSpotBuffer->m_eType == E_ASMLIB_SD_REGION_TYPE_MAIN))
	{
		if(((pEntry->m_InPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0U) &&
			(pSpotBuffer->m_InPoint.m_pSpliceInfo != NULL))
		{
			if(ASMLIB_SD_IsClosePTSPoint(&(pEntry->m_InPointInfo.m_nPTS), 
				pSpotBuffer->m_InPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts) == true)
			{
				return true;
			}
		}
		else
		{
			if(((pEntry->m_OutPointInfo.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0U) &&
				(pSpotBuffer->m_OutPoint.m_pSpliceInfo != NULL))
			{
				if(ASMLIB_SD_IsClosePTSPoint(&(pEntry->m_OutPointInfo.m_nPTS), 
					pSpotBuffer->m_OutPoint.m_pSpliceInfo->signaling_data_ext.p_splice_event.splice_point_pts) == true)
				{
					return true;
				}
			}
			else
			{
				if(((pSpotBuffer->m_InPoint.m_pSpliceInfo == NULL) && 
					(hMetadataID != ASMLIB_METADATA_INDEX_INVALID) &&
					(pEntry->m_hInPointMetadataID == hMetadataID)) ||
					((pSpotBuffer->m_OutPoint.m_pSpliceInfo == NULL) && 
					(hMetadataID != ASMLIB_METADATA_INDEX_INVALID) &&
					(pEntry->m_hOutPointMetadataID == hMetadataID)))
				{
					return true;
				}
			}
		}
	}

	return false;

}

