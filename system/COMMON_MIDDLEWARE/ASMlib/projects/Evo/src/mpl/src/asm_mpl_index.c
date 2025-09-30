/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "systemutil_thread.h"
#include "systemobject_esi.h"

/* project include files */
#include "asm_debug.h"
#include "asm_event.h"
#include "asm_mpl_session.h"
#include "asm_mpl_index.h"
#include "asmlib_mpl_api.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_fsm.h"
#ifndef DISABLE_SFM_DEPENDENCY
#include "sfm_api_mpeg.h"
#endif
#include "atm_api.h"
#include "msm_rasp.h"
#include "msm_indexer.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define SD_IDNEX_PORT_PCR_FLAG (0x10)
#define SD_IDNEX_PORT_OPCR_FLAG (0x08)
#define SD_IDNEX_PORT_SPLICE_FLAG (0x04)

/*lint -e960 order of evaluation is not important */
#define ASM_MPL_DEBUG_PRINT_BUFFER(buff, size, max_size, debug_level) {\
	uint8_t *head = (uint8_t*)(buff);	\
	uint8_t * tail = (uint8_t*)(buff) + (((size) > (max_size)) ? (max_size) : (size)) ;	\
	while ((head + 10) <= tail) { \
	ASM_LOG_##debug_level##_10("%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x", \
			head[0],head[1],head[2],head[3],head[4],head[5],head[6],head[7],head[8],head[9]); \
		head += 10;\
	} \
	switch (tail - head) { \
		case 1:\
			ASM_LOG_##debug_level##_1("%02x",\
				head[0]);\
			break;\
		case 2:\
			ASM_LOG_##debug_level##_2("%02x %02x",\
				head[0], head[1]);\
			break;\
		case 3:\
			ASM_LOG_##debug_level##_3("%02x %02x %02x",\
				head[0], head[1], head[2]);\
			break;\
		case 4:\
			ASM_LOG_##debug_level##_4("%02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3]);\
			break;\
		case 5:\
			ASM_LOG_##debug_level##_5("%02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4]);\
			break;\
		case 6:\
			ASM_LOG_##debug_level##_6("%02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5]);\
			break;\
		case 7:\
			ASM_LOG_##debug_level##_7("%02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6]);\
			break;\
		case 8:\
			ASM_LOG_##debug_level##_8("%02x %02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6], head[7]);\
			break;\
		case 9:\
			ASM_LOG_##debug_level##_9("%02x %02x %02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6], head[7], head[8]);\
			break;\
		default:\
			break;\
	} \
	ASM_LOG_##debug_level##_0("[End Of Buff]");\
} 
typedef struct _ASM_MPL_INDEX_RECORD_ENTRY_DATA
{
	MCM_MEDIACONN_HANDLE	MCM_handle;
	ASM_COMMON_SESSION_HANDLE hSession;
	MSM_RASP_HANDLE pRasp_handle;
	ASM_INDEX_EVENT_CALLBACK pIndexEventCallback;
	bool is_callback_registered;

}ASM_MPL_INDEX_RECORD_ENTRY_DATA;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static ASM_MPL_INDEX_RECORD_ENTRY_DATA *asm_mpl_record_entries=NULL;
static uint32_t sd_max_records = 0U;
static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static MEMMAN_API_Allocator* DsdIndexRecordListAllocator = NULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void AsmMplIndex_RaspEventListener(MSM_RASP_HANDLE			rasp_handle,
										MSM_RASP_EVENT_TYPE		rasp_event_type,
										MSM_RASP_EVENT_INFO		rasp_event_info,
										MSM_RASP_USER_COOKIE	cookie);
static void AsmMplIndex_RaspFreeListener(MSM_RASP_HANDLE		raspHandle,
									   MSM_RASP_USER_COOKIE	cookie);

static void AsmMplIndex_ClearRecordEntry(ASM_MPL_INDEX_RECORD_ENTRY_DATA *record_entry);
static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_AllocateRecordEntry(ASM_COMMON_SESSION_HANDLE hSession);
static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_FindRecordEntryBySession(ASM_COMMON_SESSION_HANDLE hSession);
static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_FindRecordEntryByMCM(MCM_MEDIACONN_HANDLE MCM_handle);
static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_FindRecordEntryByRaspHandle(MSM_RASP_HANDLE pRasp_handle);

/*****************************************************************************\
  \State machine 
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
/**  @brief Inits MSM INDEX module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
/*lint -e818 SYSTEMUTIL_CTX_Context is a typedef defined in other component and cannot be changed here */
SYSTEM_STATUS ASM_MPL_INDEX_Init(const SYSTEMUTIL_CTX_Context hContext,MEMMAN_API_MemoryPoolHandle* phMemoryPool)
{
	SYSTEM_STATUS status=ASM_COMMON_STATUS_OK;
	uint32_t i=0u;
	SYSTEMCONFIG_HANDLE	cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t nMaxAsmlibSharedSessions=0u;
	uint32_t nMaxRecordSessionsInSharedSession=0u;

	DIAG_DECLARE_FUNCTION("ASM_MPL_INDEX_Init");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE((phMemoryPool!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	status = SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE,&cfg_handle);

	if ((!SYSTEM_STATUS_IS_OK(status)) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
	{
		ASM_LOG_FATAL_1 ("ASMLIB Open Config File failed return status 0x%x",status);
		status = ASM_COMMON_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
		ASMLIB_SESSION_MAX_SHARED_SESSIONS, &nMaxAsmlibSharedSessions);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SHARED_SESSIONS, status);

		/* In non debug version we still want to load default values */
		nMaxAsmlibSharedSessions = ASMLIB_SESSION_MAX_SHARED_SESSIONS_DEFAULT;
	}
	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
		ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED, &nMaxRecordSessionsInSharedSession);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED, status);

		/* In non debug version we still want to load default values */
		nMaxRecordSessionsInSharedSession = ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED_DEFAULT;
	}

	sd_max_records=nMaxAsmlibSharedSessions*nMaxRecordSessionsInSharedSession;
	ASM_LOG_LOW_REPORT_3("sd_max_records=%d SD_GetMaxAsmlibRecordSessionsInSharedSession=%d,MaxAsmlibSharedSessions=%d",
		sd_max_records,
		nMaxRecordSessionsInSharedSession,
		nMaxAsmlibSharedSessions);
	DsdMemoryPool = phMemoryPool;


	status=MSM_RASP_Init();
	ASM_ERR_OK_GO(status);



	DsdIndexRecordListAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(ASM_MPL_INDEX_RECORD_ENTRY_DATA)))/* elemSize */,
		  (sd_max_records)/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdIndexRecordListAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	asm_mpl_record_entries = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdIndexRecordListAllocator);
	if(asm_mpl_record_entries == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}

	for(i=0u; i<sd_max_records; i++)
	{
		AsmMplIndex_ClearRecordEntry(&(asm_mpl_record_entries[i]));
	}

	ASM_EXIT_POINT

	if(cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		status=SYSTEMCONFIG_CloseFile(cfg_handle);
		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	}

	ASM_LOG_FN_EXIT(status);

	return status;
}
/*lint +e818 SYSTEMUTIL_CTX_Context is a typedef defined in other component and cannot be changed here */


/*===========================================================================*/
/**  @brief Terms MSM INDEX module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_Term(void)
{
	SYSTEM_STATUS stat=ASM_COMMON_STATUS_OK;
	uint32_t i=0u;

	DIAG_DECLARE_FUNCTION("ASM_MPL_INDEX_Term");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_0("Start.");

	stat=MSM_RASP_Terminate();
	ASM_ERR_OK_GO(stat);

	/* validity check */
	if((DsdMemoryPool == NULL) || (asm_mpl_record_entries == NULL) || (DsdIndexRecordListAllocator == NULL))
	{
		stat = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
		ASM_ERR_OK_GO(stat);
	}

	for (i = 0u; i < sd_max_records; i++)
	{
		AsmMplIndex_ClearRecordEntry(&(asm_mpl_record_entries[i]));
	}
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool,DsdIndexRecordListAllocator,asm_mpl_record_entries);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	asm_mpl_record_entries=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool,DsdIndexRecordListAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdIndexRecordListAllocator = NULL;

	sd_max_records = 0U;

	DsdMemoryPool = NULL;

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(stat);

	return stat;


}

/*===========================================================================*/
/**  @brief Registers for INDEX events. Precondition -  MCM_handle and video pid are available.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_RegisterForEvents(ASM_COMMON_SESSION_HANDLE hSession,
											  MCM_MEDIACONN_HANDLE MCM_handle,
											  uint32_t m_nVideoPID,
											  ASM_INDEX_EVENT_CALLBACK m_pIndexEventListener)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_INVALID_PARAMS;
	MSM_RASP_HANDLE pRasp_handle=MSM_RASP_INVALID_RASP_HANDLE;
	ASM_MPL_INDEX_RECORD_ENTRY_DATA *pEntry=NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_INDEX_RegisterForEvents");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_GO(hSession!=ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_ERR_GO(MCM_handle!=MCM_MEDIACONN_HANDLE_INVALID);
	ASM_ERR_GO(m_nVideoPID!=MSM_RASP_INVALID_PID);
	ASM_ERR_GO(m_pIndexEventListener!=NULL);

	pEntry=AsmMplIndex_FindRecordEntryBySession(hSession);
	if (pEntry==NULL)
	{
		pEntry=AsmMplIndex_AllocateRecordEntry(hSession);
		ASM_ERR_CHECK_RAISE((pEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);
		pEntry->hSession=hSession;
		pEntry->MCM_handle=MCM_handle;
		pEntry->pIndexEventCallback=m_pIndexEventListener;
		pEntry->is_callback_registered=true;
		pEntry->pRasp_handle=MSM_RASP_INVALID_RASP_HANDLE;
	}
	else
	{
		ASM_LOG_LOW_REPORT_1("Entry already exists for hSession=%d",hSession);
	}
	ASM_ERR_CHECK_RAISE((pEntry->pRasp_handle==MSM_RASP_INVALID_RASP_HANDLE),status,ASM_COMMON_STATUS_FAILURE);

	status = MSM_RASP_RegisterRaspFilterListeners(MCM_handle,
											AsmMplIndex_RaspEventListener,
											AsmMplIndex_RaspFreeListener,
											(MSM_RASP_USER_COOKIE)hSession,
											MSM_RASP_FILTER_SPLICE_COUNTDOWN_ZERO,
											&pRasp_handle);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE((pRasp_handle!=MSM_RASP_INVALID_RASP_HANDLE),status,ASM_COMMON_STATUS_FAILURE);

	pEntry->pRasp_handle=pRasp_handle;

	status=MSM_RASP_AddRaspEvent(pRasp_handle,
								(MSM_RASP_PID)m_nVideoPID,
								MSM_RASP_EVENT_TYPE_RASP,
								MSM_RASP_SPLICING_POINT_FLAG,
								MSM_RASP_SPLICING_POINT_FLAG);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT

	if (!SYSTEM_STATUS_IS_OK(status) && (pEntry!=NULL))
	{
		AsmMplIndex_ClearRecordEntry(pEntry);
	}

	ASM_LOG_FN_EXIT(status);

	return status;


}

/*===========================================================================*/
/**  @brief Unregisters for INDEX events. Precondition -  registered.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_Unregister(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_MPL_INDEX_RECORD_ENTRY_DATA *pEntry=NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_INDEX_Unregister");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_STATUS_INVALID_PARAMS);

	pEntry=AsmMplIndex_FindRecordEntryBySession(hSession);
	ASM_ERR_GO(pEntry!=NULL);

	if (pEntry->pRasp_handle!=MSM_RASP_INVALID_RASP_HANDLE)
	{
		status=MSM_RASP_UnRegisterRaspListeners(pEntry->pRasp_handle);
		ASM_LOG_LOW_REPORT_2("MSM_RASP_UnRegisterRaspListeners for pRasp_handle=%d returned stat=0x%x",
			pEntry->pRasp_handle, status);
		pEntry->pRasp_handle=MSM_RASP_INVALID_RASP_HANDLE;
	}

	AsmMplIndex_ClearRecordEntry(pEntry);

	status=ASM_COMMON_STATUS_OK;

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);

	return status;


}

/*===========================================================================*/
/**  @brief Get the last start position of the recording from MSM index.
*
*  @param[in] MCM_handle media connection handle
*  @param[out] pLastStartPosition position of Vfile start relative to shrec
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available
*  other status value if an error occurred.
*/	
SYSTEM_STATUS ASM_MPL_INDEX_GetLastStartPosition(MCM_MEDIACONN_HANDLE MCM_handle, xint64_t *positionTime, xint64_t *positionPacket)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	MSM_INDEXER_ASSIGNMENT_POSITION pLastStartPosition;

	DIAG_DECLARE_FUNCTION("ASM_MPL_INDEX_GetLastStartPosition");
	ASM_LOG_FN_ENTRY();

	pLastStartPosition.position_by_time=i64zero;
	pLastStartPosition.position_by_packet=i64zero;
	
	status = MSM_INDEXER_GetLastStartPosition(MCM_handle,&pLastStartPosition);
	ASM_LOG_LOW_REPORT_5("MSM_INDEXER_GetLastStartPosition returned status=0x%x position_by_time=[%ld, %lu] position_by_packet=[%ld, %lu]",
		status, 
		xint64_t_high(&pLastStartPosition.position_by_time),
		xint64_t_low(&pLastStartPosition.position_by_time),
		xint64_t_high(&pLastStartPosition.position_by_packet),
		xint64_t_low(&pLastStartPosition.position_by_packet));
	ASM_ERR_OK_GO(status);
	
	*positionTime = pLastStartPosition.position_by_time;
	*positionPacket = pLastStartPosition.position_by_packet;
	
	ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);	
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_INDEX_UpdateLastStartPosition(MCM_MEDIACONN_HANDLE MCM_handle)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_MPL_INDEX_RECORD_ENTRY_DATA *pEntry=NULL;
	xint64_t positionTime = i64zero;
	xint64_t positionPacket = i64zero;

	DIAG_DECLARE_FUNCTION("ASM_MPL_INDEX_UpdateLastStartPosition");

	pEntry=AsmMplIndex_FindRecordEntryByMCM(MCM_handle);
	ASM_ERR_CHECK_RAISE((pEntry!=NULL),status,ASM_COMMON_STATUS_INVALID_PARAMS);
	
	status = ASM_MPL_INDEX_GetLastStartPosition(MCM_handle, &positionTime, &positionPacket);
	ASM_ERR_OK_GO(status);

	ASM_ERR_CHECK_RAISE((pEntry->is_callback_registered && (pEntry->pIndexEventCallback!=NULL)),status,ASM_COMMON_STATUS_FAILURE);
	pEntry->pIndexEventCallback(pEntry->hSession,ASM_INDEX_EVENT_TYPE_APPEND_EVENT, positionTime, positionPacket);

	ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*===========================================================================*/

static void AsmMplIndex_RaspFreeListener(MSM_RASP_HANDLE		raspHandle,
									   MSM_RASP_USER_COOKIE	cookie)
{
	ASM_MPL_INDEX_RECORD_ENTRY_DATA *pEntry=NULL;

	DIAG_DECLARE_FUNCTION("AsmMplIndex_RaspFreeListener");

	ASM_LOG_LOW_REPORT_2("rasp free cb. raspHandle=%d hSession:%u", raspHandle,(ASM_COMMON_SESSION_HANDLE)cookie);

	/* tbd - what we are doing here? who will try to re-register? */
	pEntry=AsmMplIndex_FindRecordEntryByRaspHandle(raspHandle);
	if (pEntry)
	{
		ASM_ERR_GO(pEntry->hSession==(ASM_COMMON_SESSION_HANDLE)cookie);
		pEntry->pRasp_handle=MSM_RASP_INVALID_RASP_HANDLE;
	}


	ASM_EXIT_POINT;

	return;


}


/*===========================================================================*/
static void AsmMplIndex_RaspEventListener(MSM_RASP_HANDLE			rasp_handle,
										MSM_RASP_EVENT_TYPE		rasp_event_type,
										MSM_RASP_EVENT_INFO		rasp_event_info,
										MSM_RASP_USER_COOKIE	cookie)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
	char spliceCountdown = (-1);
	int spliceCountdownPosition = 0;
	ASM_MPL_INDEX_RECORD_ENTRY_DATA *pEntry=NULL;
	ASM_COMMON_SESSION_HANDLE hSession=(ASM_COMMON_SESSION_HANDLE)cookie;

	DIAG_DECLARE_FUNCTION("AsmMplIndex_RaspEventListener");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_3("New Rasp event. rasp_handle:%u, rasp_event_type:%u rasp_event_info.rasp_event_descriptor=0x%x",
		rasp_handle, rasp_event_type,rasp_event_info.rasp_event_descriptor);
	ASM_LOG_LOW_REPORT_4("rasp_event_info.time[%d,%u] rasp_event_info.packet_number[%d,%u]",
		xint64_t_high(&rasp_event_info.time),
		xint64_t_low(&rasp_event_info.time),
		xint64_t_high(&rasp_event_info.packet_number),
		xint64_t_low(&rasp_event_info.packet_number));

	ASM_ERR_GO(rasp_event_info.rasp_event_descriptor & MSM_RASP_SPLICING_POINT_FLAG);

	ASM_LOG_LOW_REPORT_3("New Rasp event. hSession:%u, time:(%d,%u)",
		hSession, xint64_t_high(&rasp_event_info.time),xint64_t_low(&rasp_event_info.time));

	/* parse MPEG packet and adaptation_field() for splice countdown */
	/* See ISO/IEC 13818-1 : 2000 (E) Table 2-6 - Transport Stream adptation field 
									  Table 2-2 - Transport packet of this Recommendation | International Standard */

    ASM_MPL_DEBUG_PRINT_BUFFER(rasp_event_info.pPacket_payload, rasp_event_info.payload_length, 1024u, HIGH_REPORT);/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */

	spliceCountdownPosition = MSM_RASP_HEADER_SIZE+MSM_RASP_ADAPTATION_FIELD_SIZE;

	ASM_ERR_GO(rasp_event_info.payload_length > (uint32_t)(((uint32_t)MSM_RASP_HEADER_SIZE+(uint32_t)MSM_RASP_ADAPTATION_FIELD_SIZE)-1u));

	ASM_ERR_GO((rasp_event_info.pPacket_payload[(MSM_RASP_HEADER_SIZE+MSM_RASP_ADAPTATION_FIELD_SIZE)-1] & SD_IDNEX_PORT_SPLICE_FLAG /*MSM_RASP_PARSE_SPLICING_POINT*/)>0);

	if ((rasp_event_info.pPacket_payload[(MSM_RASP_HEADER_SIZE+MSM_RASP_ADAPTATION_FIELD_SIZE)-1] & SD_IDNEX_PORT_PCR_FLAG /*MSM_RASP_PARSE_PCR*/)>0) {
		spliceCountdownPosition += MSM_RASP_PCR_DATA_SIZE;
	}

	if ((rasp_event_info.pPacket_payload[(MSM_RASP_HEADER_SIZE+MSM_RASP_ADAPTATION_FIELD_SIZE)-1] & SD_IDNEX_PORT_OPCR_FLAG /*MSM_RASP_PARSE_OPCR*/)>0) {
		spliceCountdownPosition += MSM_RASP_OPCR_DATA_SIZE;
	}

	ASM_ERR_GO(rasp_event_info.payload_length > spliceCountdownPosition);

	spliceCountdown = rasp_event_info.pPacket_payload[spliceCountdownPosition];

	ASM_LOG_LOW_REPORT_1("splice countdown:%d", spliceCountdown);

	if (spliceCountdown == MSM_RASP_SPLICE_COUNTDOWN_ZERO)
	{
		ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_STATUS_FAILURE);
		/* it's OK not to lock, because this MSM callback is unregistered before pEntry is cleared,
		so it can't be called when pEntry already not exists */
		pEntry=AsmMplIndex_FindRecordEntryBySession(hSession);
		ASM_ERR_CHECK_RAISE((pEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);
		ASM_ERR_CHECK_RAISE((pEntry->is_callback_registered && (pEntry->pIndexEventCallback!=NULL)),status,ASM_COMMON_STATUS_FAILURE);
		pEntry->pIndexEventCallback(hSession,ASM_INDEX_EVENT_TYPE_RASP_EVENT,rasp_event_info.time,rasp_event_info.packet_number);

	}
	else
	{
		ASM_LOG_ERROR_1("Got non-zero splice_countdown=%d! \n", spliceCountdown);
	}

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);

	return;

}

static void AsmMplIndex_ClearRecordEntry(ASM_MPL_INDEX_RECORD_ENTRY_DATA *record_entry)
{
	record_entry->is_callback_registered=false;
	record_entry->hSession=ASM_COMMON_SESSION_HANDLE_INVALID;
	record_entry->MCM_handle=MCM_MEDIACONN_HANDLE_INVALID;
	record_entry->pRasp_handle=MSM_RASP_INVALID_RASP_HANDLE;
	record_entry->pIndexEventCallback=NULL;
}

static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_AllocateRecordEntry(ASM_COMMON_SESSION_HANDLE hSession)
{
	uint32_t i=0u;
	for(i=0u; i<sd_max_records; i++)
	{
		if(asm_mpl_record_entries[i].hSession==ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			asm_mpl_record_entries[i].hSession=hSession;
			return &(asm_mpl_record_entries[i]);
		}
	}
	return NULL;

}

static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_FindRecordEntryBySession(ASM_COMMON_SESSION_HANDLE hSession)
{
	uint32_t i=0u;
	for(i=0u; i<sd_max_records; i++)
	{
		if(asm_mpl_record_entries[i].hSession==hSession)
		{
			return &(asm_mpl_record_entries[i]);
		}
	}
	return NULL;

}

static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_FindRecordEntryByMCM(MCM_MEDIACONN_HANDLE MCM_handle)
{
	uint32_t i=0u;
	for(i=0u; i<sd_max_records; i++)
	{
		if(asm_mpl_record_entries[i].MCM_handle==MCM_handle)
		{
			return &(asm_mpl_record_entries[i]);
		}
	}
	return NULL;

}

static ASM_MPL_INDEX_RECORD_ENTRY_DATA *AsmMplIndex_FindRecordEntryByRaspHandle(MSM_RASP_HANDLE pRasp_handle)
{
	uint32_t i=0u;
	for(i=0u; i<sd_max_records; i++)
	{
		if(asm_mpl_record_entries[i].pRasp_handle==pRasp_handle)
		{
			return &(asm_mpl_record_entries[i]);
		}
	}
	return NULL;

}



/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_INDEX_GetCurrentRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														xint64_t *offset) {

	SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
	xint64_t packetNumber = i64zero;
	ASM_MPL_SESSION asmMPLData;

	DIAG_DECLARE_FUNCTION("ASM_MPL_INDEX_GetCurrentRecordingPosition");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE((offset != NULL),status,ASM_COMMON_STATUS_FAILURE);

	status = ASM_MPL_Session_GetData(hSession,&asmMPLData);
	ASM_ERR_OK_GO(status);

	/* ensure the session is of record type */
	ASM_ERR_CHECK_RAISE((asmMPLData.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD),status,ASM_COMMON_STATUS_FAILURE);

	/* expect mcm handle to be valid */
	ASM_ERR_CHECK_RAISE((asmMPLData.m_eFlags & ASM_MPL_SESSION_DATA_FLAG_MCM_HANDLE_ON) != 0,status, ASM_COMMON_STATUS_FAILURE);

	ASM_ERR_CHECK_RAISE(asmMPLData.m_hMediaConnection != MCM_MEDIACONN_HANDLE_INVALID, status, ASM_COMMON_STATUS_FAILURE);

	status = MSM_RASP_GetCurrentRecordPosition(asmMPLData.m_hMediaConnection,offset,&packetNumber);

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}



