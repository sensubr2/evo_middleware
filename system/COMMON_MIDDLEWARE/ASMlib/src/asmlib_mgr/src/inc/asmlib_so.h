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

#ifndef _ASMLIB_SO_H_
#define _ASMLIB_SO_H_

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
#include "asmlib_sd_signaling_info.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef uint32_t ASMLIB_SO_SPOT_ID;
typedef uint16_t ASMLIB_SO_PLAYLIST_ENTRY_ID;

#define ASMLIB_SO_SPOT_ID_INVALID (0xFFFFFFFFU)
#define ASMLIB_SO_ILLEGAL_ATM_ID  (0xFFFFFFFFU)


typedef enum _ASMLIB_SO_SKIP_REASON
{
	E_ASMLIB_SO_SKIP_REASON_NONE,
	E_ASMLIB_SO_SKIP_REASON_MISSED_OR_TOOLATE,
	E_ASMLIB_SO_SKIP_REASON_AD_NOT_FOUND,
	E_ASMLIB_SO_SKIP_REASON_ATM_ERROR,	
	E_ASMLIB_SO_SKIP_REASON_APPEND,	
	E_ASMLIB_SO_SKIP_REASON_LIVE_CAMPAIGN,
	E_ASMLIB_SO_SKIP_REASON_EXCEPTION,
	E_ASMLIB_SO_SKIP_REASON_STREAM_EXCEPTION,
    E_ASMLIB_SO_SKIP_REASON_GAP,
	E_ASMLIB_SO_SKIP_REASON_LAST
}ASMLIB_SO_SKIP_REASON;


typedef struct _ASMLIB_SO_PLAYLIST_ENTRY
{
	struct _ASMLIB_SO_PLAYLIST_ENTRY* m_pPrevEntry;
	struct _ASMLIB_SO_PLAYLIST_ENTRY* m_pNextEntry;

	ASMLIB_SD_MATCH_ID m_nMatchID;
	ASM_COMMON_PLAYLIST_ENTRY_TYPE m_eType;

	uint32_t  	m_nCampaignID; 	
	uint32_t	m_nAdID; 		
	uint32_t	m_nAdInstanceID; 	
	uint32_t	m_nDuration;
	bool		m_isViewed;
	bool		m_isSkipped;
    bool		m_isGAP;
	ASMLIB_SO_SKIP_REASON	m_skipReason;

	ASM_COMMON_PLAYLIST_POINT_INFO m_InPointInfo;
	ASM_COMMON_PLAYLIST_POINT_INFO m_OutPointInfo;
	ASM_COMMON_PLAYLIST_POINT_INFO m_StreamPointInfo;
	SYSTEMLOCATOR_Handle m_hLocator;
	uint8_t m_nLockedRefCounter;
	uint8_t m_nNotLockedRefCounter;
	ASMLIB_SO_PLAYLIST_ENTRY_ID m_nSOEntryID;	  /* unique ID of entry within shared object */
	ASMLIB_METADATA_INDEX m_hInPointMetadataID;
	ASMLIB_METADATA_INDEX m_hOutPointMetadataID;
	xint64_t	m_nLatestKnownStreamPosition; /* shrec offset in milliseconds */

}ASMLIB_SO_PLAYLIST_ENTRY;

typedef enum _ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE
{
	E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NONE,

	E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_LOCKED,
	E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NOT_LOCKED,
	
	E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_LAST
}ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE;

typedef struct _ASMLIB_ADS_ARRAY_DATA
{
	ATM_COMMON_HANDLE m_hPlaylist;
	ATM_COMMON_AD_ENTRY_DATA* m_pAdArray;
	uint16_t m_nArraySize;
	ATM_COMMON_REQUEST_STATE m_eRequestState;
}ASMLIB_ADS_ARRAY_DATA;

typedef struct __ASMLIB_SO_REGION_POINT_INFO
{
	bool					m_bSpliceIsSet;
	bool					m_bIndexIsSet;
	xint64_t				m_nIndexOffset;
	xint64_t				m_nPts;
	ASMLIB_METADATA_INDEX	m_hMetadataID;
}ASMLIB_SO_REGION_POINT_INFO;

typedef struct __ASMLIB_SO_SPOT_INFO 
{
	ASMLIB_SD_MATCH_ID m_nMatchID;
	ASMLIB_SD_REGION_TYPE m_eType;
	ASMLIB_SO_REGION_POINT_INFO m_StartPoint;
	ASMLIB_SO_REGION_POINT_INFO m_EndPoint;
	bool m_bContentIsReady;
	bool m_bBoundaryIsNeeded;
	bool m_bIsRequestDriven;
	bool m_bHasStreamData;
	bool m_bHasStorageData;
}ASMLIB_SO_SPOT_INFO ;

SYSTEM_STATUS ASMLIB_SO_Init(MEMMAN_API_MemoryPoolHandle* phMemoryPool,
							 SYSTEMCONFIG_HANDLE hConfigFile);

SYSTEM_STATUS ASMLIB_SO_Term(void);

SYSTEM_STATUS ASMLIB_SO_Create(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

SYSTEM_STATUS ASMLIB_SO_Destroy(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

SYSTEM_STATUS ASMLIB_SO_StoreRules(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
								   ASMLIB_SD_EVENT_EXT* pRulesEvent);

SYSTEM_STATUS ASMLIB_SO_GetEntriesCount(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										uint32_t* pnEntries);

SYSTEM_STATUS ASMLIB_SO_CreateEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									ASM_COMMON_PLAYLIST_ENTRY_TYPE eType,
									SYSTEMLOCATOR_Handle hLocator,
									ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_InsertEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry,
									ASM_COMMON_PLAYLIST_ENTRY_TYPE eType,
									SYSTEMLOCATOR_Handle hLocator,
									ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_AttachEntry(ASMLIB_SO_PLAYLIST_ENTRY* pEntry, 
									ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE eUseType);

SYSTEM_STATUS ASMLIB_SO_DetachEntry(ASMLIB_SO_PLAYLIST_ENTRY* pEntry, 
									ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE eUseType);

SYSTEM_STATUS ASMLIB_SO_DestroyEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									 ASMLIB_SO_PLAYLIST_ENTRY* pEntry);

SYSTEM_STATUS ASMLIB_SO_RulesEvaluated(const ASMLIB_ADS_ARRAY_DATA* pData);

SYSTEM_STATUS ASMLIB_SO_StoreSpliceInfo(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										ASMLIB_SD_EVENT_EXT* pSpliceEvent,
										bool *pMeasurePosition);

SYSTEM_STATUS ASMLIB_SO_IsReadyToProcess(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										 ASMLIB_SO_SPOT_ID nSpotID, 
										 bool* pbIsReady);

SYSTEM_STATUS ASMLIB_SO_GetAdsList(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
								   ASMLIB_SO_SPOT_ID nSpotID,
								   ATM_COMMON_AD_ENTRY_DATA** ppAdsArray,
								   uint16_t* pnAdsArraySize);


SYSTEM_STATUS ASMLIB_SO_CreateTransition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										 ASMLIB_SO_SPOT_ID nSpotID,
										 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
										 bool bPrecedingEntryIsLast,
										 const ATM_COMMON_AD_ENTRY_DATA* pAdData, 
										 xint64_t* pnNextStreamPtsPoint, 
										 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_UpdateTransition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
										 ASMLIB_SO_PLAYLIST_ENTRY* pNextEntry,
										 const xint64_t* pnNextStreamPtsPoint);

SYSTEM_STATUS ASMLIB_SO_ReleaseSpotData(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										ASMLIB_SO_SPOT_ID nSpotID,
										bool bReleaseInstance);

SYSTEM_STATUS ASMLIB_SO_GetPrecedingEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
										  ASMLIB_SO_SPOT_ID nSpotID,
										  ASMLIB_SO_PLAYLIST_ENTRY** ppPrecedingEntry,
										  bool* pbPrecedingEntryIsLast,
										  xint64_t* pnNextStreamPtsPoint,
										  xint64_t* pnNextStreamOffsetPoint);

SYSTEM_STATUS ASMLIB_SO_AllowProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

SYSTEM_STATUS ASMLIB_SO_ForbidProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

SYSTEM_STATUS ASMLIB_SO_IsProcessingAllowed(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											bool *pbIsProcessingAllowed);

SYSTEM_STATUS ASMLIB_SO_Clear(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

SYSTEM_STATUS ASMLIB_SO_CreateSpot(ASM_COMMON_SESSION_HANDLE hSession,
								   ASMLIB_METADATA_INDEX hMetadataID, 
								   ASMLIB_SD_EVENT_EXT* pEvent, 
								   xint64_t nLatestKnownStreamPosition,
								   ASMLIB_SO_SPOT_ID* pnSpotID);

SYSTEM_STATUS ASMLIB_SO_PrepareProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										  const ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
										  ASMLIB_SO_SPOT_ID nSpotID, 
										  ASMLIB_METADATA_INDEX hMetadataID,
										  bool bStreaming,
										  bool* pbUnkEntryIsRequired,
										  bool* pbUpdatePreceding);

SYSTEM_STATUS ASMLIB_SO_PostProcessing(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									   const ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
									   bool* pbUnkEntryIsRequired,
									   ASMLIB_SO_PLAYLIST_ENTRY** ppRemoveEntry);

SYSTEM_STATUS ASMLIB_SO_CreateRequestedAdTransition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
												  ASMLIB_SO_SPOT_ID nSpotID,
												  ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
												  const ATM_COMMON_AD_ENTRY_DATA* pAdData, 
												  xint64_t* pnNextStreamPtsPoint, 
												  xint64_t* pnNextStreamOffsetPoint,
												  ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_CreateRequestedSkippedSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
												  ASMLIB_SO_SPOT_ID nSpotID,
												  ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
												  xint64_t* pnNextStreamPtsPoint, 
												  xint64_t* pnNextStreamOffsetPoint,
												  ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_CreateRequestedMainAsset(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
												 ASMLIB_SO_SPOT_ID nSpotID,
												 ASMLIB_SO_PLAYLIST_ENTRY* pPrecedingEntry, 
												 bool bUpdatePreceding,
												 ASMLIB_METADATA_INDEX hSourceMetadataID,
												 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_CreateRequestedBOF(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										   ASMLIB_SO_SPOT_ID nSpotID,
										   ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_CreateDefaultBOF(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										 const xint64_t *bofOffset,
										 const xint64_t *nextPTS,
										 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_CreateRequestedEOF(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										   ASMLIB_SO_SPOT_ID nSpotID,
										   ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_CreateDefaultEOF(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										 const xint64_t *eofOffset,
										 ASMLIB_SO_PLAYLIST_ENTRY** ppNewEntry);

SYSTEM_STATUS ASMLIB_SO_FindSpotByMetadataID(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											 ASMLIB_METADATA_INDEX hMetadataID, 
											 bool bStartPoint, 
											 ASMLIB_SO_SPOT_ID *pnSpotID);

SYSTEM_STATUS ASMLIB_SO_GetSpotInfo(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									ASMLIB_SO_SPOT_ID nSpotID, 
									ASMLIB_SO_SPOT_INFO* pInfo);

SYSTEM_STATUS ASMLIB_SO_SetRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											 ASMLIB_SO_SPOT_ID nSpotID, 
											 bool bRequestDriven);

SYSTEM_STATUS ASMLIB_SO_GetIsRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
											 ASMLIB_SO_SPOT_ID nSpotID, 
											 bool* pbRequestDriven);

SYSTEM_STATUS ASMLIB_SO_MergeEntries(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									 ASMLIB_SO_PLAYLIST_ENTRY* pMainSOEntry, 
									 ASMLIB_SO_PLAYLIST_ENTRY* pSecondarySOEnrty, 
									 bool bForwardDirection);

SYSTEM_STATUS ASMLIB_SO_UpdateDuration(ASMLIB_SO_PLAYLIST_ENTRY* pEntry);

SYSTEM_STATUS ASMLIB_SO_GetLastEntry(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									 ASMLIB_SO_PLAYLIST_ENTRY** ppLastEntry);

SYSTEM_STATUS ASMLIB_SO_GetPrevEntry(const ASMLIB_SO_PLAYLIST_ENTRY* pEntry,
									 ASMLIB_SO_PLAYLIST_ENTRY** ppPrevEntry);

SYSTEM_STATUS ASMLIB_SO_StoreIndex(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
								   ASMLIB_SD_EVENT_EXT* pIndexEvent,
								   bool 	 calcSpliceIndexGap,
								   const xint64_t	 *pSplicePosition);


SYSTEM_STATUS ASMLIB_SO_SetEntryPoints(ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry, 
									   const xint64_t* pStartOffset,
   									   const xint64_t* pDuration,
									   const xint64_t* pNextStreamPointPts,
									   const xint64_t* pPrevStreamPointPts,
									   const xint64_t* pNextStreamPointOffset);

SYSTEM_STATUS ASMLIB_SO_SetSkipReason(ASMLIB_SHARED_SESSION_HANDLE hSharedSession, 
									  ASMLIB_SO_SPOT_ID			   nSpotID, 
									  ASMLIB_SO_SKIP_REASON		   reason);



SYSTEM_STATUS ASMLIB_SO_StoreCalculatedIndexInExisitngItem(ASMLIB_SO_PLAYLIST_ENTRY* pEntry,
											 	 	  	   xint64_t offset);

SYSTEM_STATUS ASMLIB_SO_SetLastViewedOffset(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
											const ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry,
											xint64_t nOffset);

SYSTEM_STATUS ASMLIB_SO_GetLastViewedOffset(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
											const ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry,
											xint64_t *nOffset,
											bool *bOffsetSet);
											
SYSTEM_STATUS ASMLIB_SO_SetEstimatedOffset(ASMLIB_SO_PLAYLIST_ENTRY* pSOEntry,
										   const xint64_t* pCurrentPosition);											

#endif      /* _ASMLIB_SO_H_ */
