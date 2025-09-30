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
#include "asm_mpl_data_storage.h"
#include "asmlib_mpl_api.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_fsm.h"
#ifndef DISABLE_SFM_DEPENDENCY
#include "sfm_api_mpeg.h"
#endif
#include "atm_api.h"
#include "asmlib_common.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_record_info.h"
#include "asm_mpl_data_storage.h"
#include "msm_indexer.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define ASM_MPL_DATA_STORAGE_INDEX_NAME "ASM_SIGNAL_STORAGE"
#define ASMLIB_CONFIG_FILE "asmlib.cfg"

typedef enum _ASM_MPL_DATA_STORAGE_ENTRY_TYPE {
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE_UNDEF = 0,
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE_ASSIGNMENT_DATA,
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE_EOF,
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE_BOF,
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE,
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE,
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE_LAST
} ASM_MPL_DATA_STORAGE_ENTRY_TYPE;

typedef enum _ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE {
    ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_UNDEF = 0,
    ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_PREV_HANDLE,
    ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_CURRENT_HANDLE,
    ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_NEXT_HANDLE,
    ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_POSITION,
    ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_LAST
} ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE;

typedef struct _ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY
{
    ASMLIB_METADATA_INDEX id; /* unique id of this entry */
    bool is_valid_assign_handle; /* true if managed to get valid assign_handle from MSM on fetch request */
    MSM_INDEXER_ASSIGN_HANDLE currentAssignHandle; /* assign handle of the assignment at position_by_packet */
    xint64_t position_by_packet; /* The position (in packets) from the beginning of the shrec. */
    bool is_requested_position_by_milli_sec_set;
    xint64_t requested_position_by_milli_sec; /* Requested position by milli, used in FetchByPos() request. Defined only in case of FetchByPos(). */
    xint64_t edge_time_offset;
    xint64_t edge_packet_number;
    uint32_t match_id;

    struct _ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *prev_entry;
    struct _ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *next_entry;
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE entry_type;

}ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY;

typedef struct _ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA
{
    MCM_MEDIACONN_HANDLE	MCM_handle;
    ASM_COMMON_SESSION_HANDLE hSession;
    bool is_index_opened;
    MSM_INDEXER_HANDLE   index_handle;
    /* bi-directional linked list */
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *metadata_handles_list;
    uint32_t num_of_metadata_entries;
    ASMLIB_MPL_API_BufferUpdatedNfy clbk_func;
    void *clbk_cookie;
    bool is_clbk_registered;
    uint32_t gap_match_id; /* unique counter (per playback session) to generate match_id per GC-hole in order to match between BOS and EOS which belong to the same GC-hole */
    
}ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA; 

typedef struct _ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA
{
    MCM_MEDIACONN_HANDLE	MCM_handle;
    ASM_COMMON_SESSION_HANDLE hSession;
    MSM_INDEXER_HANDLE   index_handle;
    bool is_save_error_occured;
}ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA; 

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
\Variables
\*****************************************************************************/
static uint32_t sd_max_playbacks = 0U;
static uint32_t sd_max_records = 0U;
static uint32_t sd_max_metadata_entries = 0u;

static SYSTEMUTIL_THR_Mutex_t 		ASM_MPL_DATA_STORAGE_Mutex;
    
static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *asm_mpl_playback_entries;
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *asm_mpl_record_entries;
static MEMMAN_API_MemoryPoolHandle* AsmMemoryPool = NULL;
static MEMMAN_API_Allocator *p_playback_entries_allocator = NULL;
static MEMMAN_API_Allocator *p_record_entries_allocator = NULL;
static MEMMAN_API_Allocator *p_metadata_handles_list_allocator = NULL;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
static void ASM_MPL_DATA_STORAGE_IndexerAssignBufListener(MSM_INDEXER_HANDLE		index_handle,
                                                          MSM_INDEXER_USER_COOKIE						cookie);

static void ASM_MPL_DATA_STORAGE_IndexerAssignmentListener(MSM_INDEXER_HANDLE			index_handle,
                                                           MSM_INDEXER_ASSIGNMENT		assignment,
                                                           MSM_INDEXER_USER_COOKIE	cookie);

static void ASM_MPL_DATA_STORAGE_IndexerCloseListener(MSM_INDEXER_HANDLE		index_handle,
                                                      MSM_INDEXER_USER_COOKIE	cookie);

static void ASM_MPL_DATA_STORAGE_ClearPlaybackEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *playback_entry);
static void ASM_MPL_DATA_STORAGE_ClearRecordEntry(ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *record_entry);

static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_AllocatePlaybackEntry(ASM_COMMON_SESSION_HANDLE hSession);
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_AllocateRecordEntry(ASM_COMMON_SESSION_HANDLE hSession);

static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(ASM_COMMON_SESSION_HANDLE hSession);
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindRecordEntryBySession(ASM_COMMON_SESSION_HANDLE hSession);

static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindPlaybackEntryByMCM(MCM_MEDIACONN_HANDLE MCM_handle);
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindRecordEntryByMCM(MCM_MEDIACONN_HANDLE MCM_handle);

static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindPlaybackEntryByIndex(MSM_INDEXER_HANDLE index_handle);
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindRecordEntryByIndex(MSM_INDEXER_HANDLE index_handle);

static ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *ASM_MPL_DATA_STORAGE_FindMetadataEntryByAssignHandle(const ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA* pEntry, const MSM_INDEXER_ASSIGN_HANDLE *currentAssignHandle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE entry_type);
static ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *ASM_MPL_DATA_STORAGE_FindBOFEntry(const ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA* pEntry);

static ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *ASM_MPL_DATA_STORAGE_NewMetadataEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA* pEntry);

static SYSTEM_STATUS ASM_MPL_DATA_STORAGE_LinkMetadataEntry(ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pCurMetadataHandleEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pPrevMetadataHandleEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pNextMetadataHandleEntry);
static SYSTEM_STATUS ASM_MPL_DATA_STORAGE_FindOrCreateBOFEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY **pMetadataHandleEntry);
static SYSTEM_STATUS ASM_MPL_DATA_STORAGE_FindOrCreateSegmentBoundaryEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY **pMetadataHandleEntry,const MSM_INDEXER_ASSIGN_HANDLE *currentAssignHandle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE entry_type);

SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Lock(bool *pbLocked);
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus);

static void dummy_callback_func(void* temp_arg);/*lint !e818 should be compatible with callback type defined in MDI */

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
/**  @brief Inits MSM DATA_STORAGE module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Init(SYSTEMUTIL_CTX_Context hContext,MEMMAN_API_MemoryPoolHandle* phMemoryPool)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS lock_status;
    SYSTEMCONFIG_HANDLE	cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t i=0u;
    uint32_t nMaxAsmlibSharedSessions=0u;
    uint32_t nMaxRecordSessionsInSharedSession=0u;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_Init");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((phMemoryPool!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status = SYSTEMUTIL_THR_MutexInit (&ASM_MPL_DATA_STORAGE_Mutex, NULL, hContext);
    ASM_ERR_OK_GO(status);

    status = SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE,&cfg_handle);

    if ((!SYSTEM_STATUS_IS_OK(status)) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
    {
        ASM_LOG_FATAL_1 ("ASMLIB Open Config File failed return status 0x%x",status);
        status = ASM_COMMON_STATUS_FAILURE;
    }
    ASM_ERR_OK_GO(status);

    status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
        ASMLIB_SESSION_MAX_PLAYBACK_SESSIONS, &sd_max_playbacks);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
            ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_PLAYBACK_SESSIONS, status);

        /* In non debug version we still want to load default values */
        sd_max_playbacks = ASMLIB_SESSION_MAX_PLAYBACK_SESSIONS_DEFAULT;
    }

    status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASM_CONFIG_SECTION_MSM_DATA_STORAGE, 
        ASM_MPL_DATA_STORAGE_MAX_METADATA_ENTRIES, &sd_max_metadata_entries);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
            ASMLIB_SECTION_SESSION, ASM_MPL_DATA_STORAGE_MAX_METADATA_ENTRIES, status);

        /* In non debug version we still want to load default values */
        sd_max_metadata_entries = ASM_MPL_DATA_STORAGE_MAX_METADATA_ENTRIES_DEFAULT;
    }

    status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
        ASMLIB_SESSION_MAX_SHARED_SESSIONS, &nMaxAsmlibSharedSessions);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
            ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SHARED_SESSIONS, status);

        /* In non debug version we still want to load default values */
        nMaxAsmlibSharedSessions = ASMLIB_SESSION_MAX_SHARED_SESSIONS_DEFAULT;
    }
    status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
        ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED, &nMaxRecordSessionsInSharedSession);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
            ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED, status);

        /* In non debug version we still want to load default values */
        nMaxRecordSessionsInSharedSession = ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED_DEFAULT;
    }

    sd_max_records=nMaxAsmlibSharedSessions*nMaxRecordSessionsInSharedSession;
    AsmMemoryPool = phMemoryPool;

    /* allocate memory for definitions */
    p_playback_entries_allocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,(uint32_t)sizeof(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA)/* elemSize */,
        sd_max_playbacks  /* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
    if (NULL == p_playback_entries_allocator) 
    { 	 
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    } 
    asm_mpl_playback_entries = MEMMAN_API_AllocElementP(AsmMemoryPool,p_playback_entries_allocator);
    if(asm_mpl_playback_entries == NULL)
    {
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }
    p_metadata_handles_list_allocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,(uint32_t)sizeof(ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY) * sd_max_metadata_entries/* elemSize */,
    		sd_max_playbacks/* elemNumber */, 0  /* numberIncrement - we do not allow any further memory use*/);
    if (NULL == p_metadata_handles_list_allocator)
    {
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }
    for(i=0u; i<sd_max_playbacks; i++)
    {
        asm_mpl_playback_entries[i].metadata_handles_list = MEMMAN_API_AllocElementP(AsmMemoryPool,p_metadata_handles_list_allocator);
        if(asm_mpl_playback_entries[i].metadata_handles_list == NULL)
        {
            status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
            ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
            ASM_ERR_OK_GO(status);
        }
    }
    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);
    for(i=0u; i<sd_max_playbacks; i++)
    {
        ASM_MPL_DATA_STORAGE_ClearPlaybackEntry(&(asm_mpl_playback_entries[i]));
    }

    p_record_entries_allocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,(uint32_t)sizeof(ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA)/* elemSize */,
        sd_max_records  /* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
    if (NULL == p_record_entries_allocator) 
    { 	 
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    } 
    asm_mpl_record_entries = MEMMAN_API_AllocElementP(AsmMemoryPool,p_record_entries_allocator);
    if(asm_mpl_record_entries == NULL)
    {
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }
    for(i=0u; i<sd_max_records; i++)
    {
        ASM_MPL_DATA_STORAGE_ClearRecordEntry(&(asm_mpl_record_entries[i]));
    }


    status=MSM_INDEXER_Init();
    ASM_ERR_OK_GO(status);

    ASM_EXIT_POINT

        if(cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
        {
            status=SYSTEMCONFIG_CloseFile(cfg_handle);
            cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
        }

        ASM_LOG_FN_EXIT(status);

        (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

        return status;
}

/*===========================================================================*/
/**  @brief Terms MSM DATA_STORAGE module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Term()
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t i=0u;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_Term");
    ASM_LOG_FN_ENTRY();

    /* validity check */
    if((AsmMemoryPool == NULL) || (asm_mpl_playback_entries == NULL) || (p_playback_entries_allocator == NULL) || (p_metadata_handles_list_allocator==NULL)
        || (asm_mpl_record_entries == NULL) || (p_record_entries_allocator == NULL))
    {
        status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }
    /* deallocate p_metadata_handles_list */
    for(i=0u; i<sd_max_playbacks; i++)
    {
        ASM_LOG_LOW_REPORT_1("i=%d",i);
        status = MEMMAN_API_FreeElementP(AsmMemoryPool,p_metadata_handles_list_allocator,asm_mpl_playback_entries[i].metadata_handles_list);
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        asm_mpl_playback_entries[i].metadata_handles_list=NULL;

    }
    /* destroy metadata_handles_list allocator */
    status=MEMMAN_API_DestroyAllocatorP(AsmMemoryPool,p_metadata_handles_list_allocator);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    p_metadata_handles_list_allocator = NULL;
    sd_max_metadata_entries = 0u;

    /* deallocate asm_mpl_playback_entries */
    status = MEMMAN_API_FreeElementP(AsmMemoryPool, p_playback_entries_allocator, asm_mpl_playback_entries);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    asm_mpl_playback_entries=NULL;
    /* destroy memman instances allocator */
    status=MEMMAN_API_DestroyAllocatorP(AsmMemoryPool,p_playback_entries_allocator);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    p_playback_entries_allocator = NULL;

    /* deallocate asm_mpl_record_entries */
    status = MEMMAN_API_FreeElementP(AsmMemoryPool, p_record_entries_allocator, asm_mpl_record_entries);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    asm_mpl_record_entries=NULL;
    /* destroy memman instances allocator */
    status=MEMMAN_API_DestroyAllocatorP(AsmMemoryPool,p_record_entries_allocator);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    p_record_entries_allocator = NULL;

    AsmMemoryPool = NULL;
    sd_max_playbacks=0u;
    sd_max_records=0u;

    status=MSM_INDEXER_Terminate();
    ASM_ERR_OK_GO(status);

    status = SYSTEMUTIL_THR_MutexDestroy(&ASM_MPL_DATA_STORAGE_Mutex);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_1("SYSTEMUTIL_THR_MutexDestroy finished with status = 0x%x", status);
    }

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(status);

    return status;
}

/**  @brief Creates new index to MSM to save recorded signal data. 
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_CreateIndex(ASM_COMMON_SESSION_HANDLE hSession,MCM_MEDIACONN_HANDLE MCM_handle)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    MSM_INDEXER_HANDLE   index_handle = MSM_INDEXER_ILLEGAL_HANDLE;
    ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *pEntry=NULL;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_CreateIndex");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((MCM_handle!=MCM_MEDIACONN_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pEntry=ASM_MPL_DATA_STORAGE_FindRecordEntryByMCM(MCM_handle);

    if (pEntry==NULL)
    {
        pEntry=ASM_MPL_DATA_STORAGE_AllocateRecordEntry(hSession);
        ASM_ERR_CHECK_RAISE((pEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);
        pEntry->MCM_handle=MCM_handle;
    }
    else
    {
        ASM_LOG_LOW_REPORT_1("Record entry already exists for MCM_handle=%d",MCM_handle);
    }

    ASM_ERR_GO(strlen(ASM_MPL_DATA_STORAGE_INDEX_NAME)<=(uint32_t)MSM_INDEXER_MAX_NAME_SIZE);

    if (pEntry->index_handle==MSM_INDEXER_ILLEGAL_HANDLE)
    {
        status = MSM_INDEXER_CreateIndexByMCMHandle(MCM_handle,
            (uint8_t *)ASM_MPL_DATA_STORAGE_INDEX_NAME,
            MSM_INDEXER_INDEX_TYPE_GENERAL,
            &index_handle);
        ASM_ERR_OK_GO(status);
        pEntry->index_handle=index_handle;
    }
    ASM_ERR_CHECK_RAISE((pEntry->index_handle!=MSM_INDEXER_ILLEGAL_HANDLE),status,ASM_COMMON_STATUS_FAILURE);

    /* register for signal loss notifications */
    status = MSM_INDEXER_RegisterAssignCloseListener(
        index_handle,
        ASM_MPL_DATA_STORAGE_IndexerCloseListener,
        (MSM_INDEXER_USER_COOKIE)hSession);

    ASM_ERR_OK_GO(status);

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(status);

    if ((index_handle!=MSM_INDEXER_ILLEGAL_HANDLE) && (!pEntry)) 
    {
        (void)MSM_INDEXER_CloseIndex(index_handle);

    }

    (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

    return status;

}

/**  @brief Open MSM index for reading recorded data.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_OpenIndex(ASM_COMMON_SESSION_HANDLE hSession,MCM_MEDIACONN_HANDLE MCM_handle)
{

    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    MSM_INDEXER_HANDLE index_handle=MSM_INDEXER_ILLEGAL_HANDLE;
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry=NULL;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_OpenIndex");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((MCM_handle!=MCM_MEDIACONN_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryByMCM(MCM_handle);
    ASM_ERR_CHECK_RAISE((pEntry==NULL),status,ASM_COMMON_STATUS_FAILURE);

    status = MSM_INDEXER_OpenIndexByMCMHandle(MCM_handle,
        (uint8_t *)ASM_MPL_DATA_STORAGE_INDEX_NAME,
        &index_handle);
    /* if this index doesn't exist, don't raise an error */
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status) || (status==MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST));

    if (status==MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST) 
    {
        ASM_LOG_LOW_REPORT_2("index_name=%s doesn't exist! index_handle=%d",
            ASM_MPL_DATA_STORAGE_INDEX_NAME,index_handle);
        index_handle =MSM_INDEXER_ILLEGAL_HANDLE;
        status = ASM_COMMON_STATUS_OK;
    }

    pEntry=ASM_MPL_DATA_STORAGE_AllocatePlaybackEntry(hSession);
    ASM_ERR_CHECK_RAISE((pEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);
    if (pEntry) 
    {
        pEntry->index_handle=index_handle;
        pEntry->MCM_handle=MCM_handle;
        pEntry->is_index_opened=true;
        if (index_handle!=MSM_INDEXER_ILLEGAL_HANDLE) 
        {
            status=MSM_INDEXER_RegisterCacheWindowListener(index_handle,
                ASM_MPL_DATA_STORAGE_IndexerAssignBufListener,
                (MSM_INDEXER_USER_COOKIE)hSession);
            ASM_ERR_OK_GO(status);

            status=MSM_INDEXER_RegisterNewAssignmentStoredListener(index_handle,
                ASM_MPL_DATA_STORAGE_IndexerAssignmentListener,
                (MSM_INDEXER_USER_COOKIE)hSession);
            ASM_ERR_OK_GO(status);

        }
    }

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(status);

    if ((index_handle!=MSM_INDEXER_ILLEGAL_HANDLE) && (!pEntry)) 
    {
        (void)MSM_INDEXER_CloseIndex(index_handle);
    }

    (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

    return status;


}

/**  @brief Closes MSM index.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_CloseIndex(ASM_COMMON_SESSION_HANDLE hSession)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pPlaybackEntry=NULL;
    ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *pRecordEntry=NULL;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_CloseIndex");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pRecordEntry=ASM_MPL_DATA_STORAGE_FindRecordEntryBySession(hSession);
    pPlaybackEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(hSession);

    ASM_ERR_CHECK_RAISE(((pRecordEntry!=NULL) || (pPlaybackEntry!=NULL)),status,ASM_COMMON_STATUS_FAILURE);

    if (pPlaybackEntry) 
    {
        ASM_ERR_GO(pPlaybackEntry->is_index_opened);
        if (pPlaybackEntry->index_handle!=MSM_INDEXER_ILLEGAL_HANDLE) 
        {
            status=MSM_INDEXER_UnRegisterNewAssignmentStoredListener(pPlaybackEntry->index_handle);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_ERROR_1("MSM_INDEXER_UnRegisterNewAssignmentStoredListener failed! status=0x%x",status);
            }
            status=MSM_INDEXER_UnRegisterCacheWindowListener(pPlaybackEntry->index_handle);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_ERROR_1("MSM_INDEXER_UnRegisterCacheWindowListener failed! status=0x%x",status);
            }
            status = MSM_INDEXER_CloseIndex(pPlaybackEntry->index_handle);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_ERROR_1("MSM_INDEXER_CloseIndex failed! status=0x%x",status);
            }
        }
        ASM_MPL_DATA_STORAGE_ClearPlaybackEntry(pPlaybackEntry);
        pPlaybackEntry->is_index_opened=false;
        ASM_ERR_OK_GO(status);
    }
    if (pRecordEntry) 
    {
        if(pRecordEntry->index_handle!=MSM_INDEXER_ILLEGAL_HANDLE)
        {
            status = MSM_INDEXER_UnRegisterAssignCloseListener(pRecordEntry->index_handle);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_ERROR_1("MSM_INDEXER_UnRegisterAssignCloseListener failed! status=0x%x",status);
            }
            status = MSM_INDEXER_CloseIndex(pRecordEntry->index_handle);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ASM_LOG_ERROR_1("MSM_INDEXER_CloseIndex failed! status=0x%x",status);
            }
        }
        else
        {
            ASM_LOG_LOW_REPORT_1("Index is already closed for hSession=%d.",hSession);
        }
        ASM_MPL_DATA_STORAGE_ClearRecordEntry(pRecordEntry);
        ASM_ERR_OK_GO(status);
    }

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(status);

    (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

    return status;

}

SYSTEM_STATUS ASMLIB_MPL_API_RegisterIndexMonitorCallback(ASM_COMMON_SESSION_HANDLE hSession,
                                                          ASMLIB_MPL_API_BufferUpdatedNfy clbk_func,
                                                          void *cookie)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry;
    bool bLocked = false;

    DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_RegisterIndexMonitorCallback");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);
    /* find pEntry by hSession, error if not found */
    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(hSession);
    ASM_ERR_CHECK_RAISE((pEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);

    /* update with clbk_func and cookie */
    pEntry->clbk_func = clbk_func;
    pEntry->clbk_cookie = cookie;
    pEntry->is_clbk_registered=true;

    ASM_EXIT_POINT

        (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &status);
    ASM_LOG_FN_EXIT(status);

    return status;

}

SYSTEM_STATUS ASMLIB_MPL_API_UnRegisterIndexMonitorCallback(ASM_COMMON_SESSION_HANDLE hSession)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry;
    bool bLocked = false;

    DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_UnRegisterIndexMonitorCallback");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);
    /* find pEntry by hSession, not error if not found */
    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(hSession);
    ASM_JMP_GO(pEntry);

    /* update with clbk_func and cookie */
    /* no need to protect clbk_func from been called as NULL from MSM context because not likely to happen */
    pEntry->is_clbk_registered=false;

    ASM_EXIT_POINT

        (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &status);
    ASM_LOG_FN_EXIT(status);

    return status;

}

/**  @brief Saves data to MSM index to specified packet position.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_SaveData(ASM_COMMON_SESSION_HANDLE hSession,
                                      const uint32_t				data_length,
                                      const uint8_t	   			*pData,
                                      const xint64_t				position_by_packet)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *pRecordEntry=NULL;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_SaveData");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_GO((data_length>0u) && (data_length<=ASMLIB_SD_MAX_RECORD_EVENT_SIZE));
    ASM_ERR_CHECK_RAISE((pData!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pRecordEntry=ASM_MPL_DATA_STORAGE_FindRecordEntryBySession(hSession);
    ASM_ERR_CHECK_RAISE((pRecordEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((pRecordEntry->index_handle!=MSM_INDEXER_ILLEGAL_HANDLE),status,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((pRecordEntry->is_save_error_occured==false),status,ASM_COMMON_STATUS_FAILURE);

    status=MSM_INDEXER_SetNewAssignmentByPacket(pRecordEntry->index_handle,
        data_length,
        pData,
        position_by_packet);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        pRecordEntry->is_save_error_occured=true;
    }
    ASM_ERR_OK_GO(status);

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(status);

    (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

    return status;

}



/**  @brief Read data from MSM index by specified time position.
*
*  @param[in] hSession Session handle
*  @param[in] requested_position_by_milli_sec position to read data from
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, 
*  #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available at this position,
*  other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_FetchDataAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
                                                 const xint64_t				requested_position_by_milli_sec,
                                                 bool isReadFromDisk,
                                                 ASMLIB_MPL_API_READ_STATUS *nReadStatus,
                                                 ASMLIB_METADATA_INDEX *hNewMetadataIndex,
                                                 uint8_t *pSectionData, 
                                                 uint32_t *nSectionLength,
                                                 xint64_t *nBoundaryPacketNumber,
                                                 xint64_t *nBoundaryTimeOffset,
                                                 uint32_t *nGapMatchId,
                                                 bool isDynamicSubscriptionEnabled)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    MSM_INDEXER_LINKED_ASSIGNMENT	   assignment_data;
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry=NULL;
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pMetadataHandleEntry=NULL;
    bool bLocked=false;
    bool isReadFromMSM=false;
    
    DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_FetchDataAtPosition");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nReadStatus!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((hNewMetadataIndex!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((pSectionData!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nSectionLength!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nBoundaryPacketNumber!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nBoundaryTimeOffset!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    *hNewMetadataIndex=ASMLIB_METADATA_INDEX_INVALID;
    *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_ERROR;

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(hSession);
    ASM_ERR_CHECK_RAISE((pEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((pEntry->is_index_opened),status,ASM_COMMON_STATUS_FAILURE);

    /* if dynamic is enabled and index exists and open for reading, read from MSM, otherwise create BOF-[Main-[EOF]] dummy entries */
    isReadFromMSM = (isDynamicSubscriptionEnabled && (pEntry->index_handle!=MSM_INDEXER_ILLEGAL_HANDLE)) ? true : false;
    ASM_LOG_LOW_REPORT_4("hSession=%d isDynamicSubscriptionEnabled=%d index_handle=%d isReadFromMSM=%d",
        hSession, isDynamicSubscriptionEnabled, pEntry->index_handle, isReadFromMSM);
    if (!isReadFromMSM) 
    {
        status=ASM_MPL_DATA_STORAGE_FindOrCreateBOFEntry(pEntry,&pMetadataHandleEntry);
        ASM_ERR_OK_GO(status);
        pMetadataHandleEntry->is_requested_position_by_milli_sec_set=true;
        pMetadataHandleEntry->requested_position_by_milli_sec=requested_position_by_milli_sec;
        *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE;
        *hNewMetadataIndex = pMetadataHandleEntry->id;
    }
    /* read from MSM */
    else
    {
        assignment_data.data_length = ASMLIB_SD_MAX_RECORD_EVENT_SIZE; /* maximal possible size of RSI data */
        /* we assume that client preallocated the buffer */
        assignment_data.pData = pSectionData;
        status=MSM_INDEXER_CACHE_GetAssignDataAtTime(
            pEntry->index_handle,
            isReadFromDisk,
            requested_position_by_milli_sec,
            &assignment_data);

        ASM_LOG_LOW_REPORT_1("MSM_INDEXER_CACHE_GetAssignDataAtTime return_status=0x%x",status);
        ASM_LOG_LOW_REPORT_1("MSM_INDEXER_CACHE_GetAssignDataAtTime assignment_data.data_length=%d",assignment_data.data_length);
        ASM_LOG_LOW_REPORT_1("MSM_INDEXER_STATUS_OK=0x%x",MSM_INDEXER_STATUS_OK);
        ASM_LOG_LOW_REPORT_1("MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT=0x%x",MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT);
        ASM_LOG_LOW_REPORT_1("MSM_INDEXER_STATUS_BEGINNING_OF_FILE=0x%x",MSM_INDEXER_STATUS_BEGINNING_OF_FILE);
        ASM_LOG_LOW_REPORT_1("MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT=0x%x",MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT);
        ASM_LOG_LOW_REPORT_1("MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS=0x%x",MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS);
        ASM_ERR_GO((status==MSM_INDEXER_STATUS_OK) || 
            (status==MSM_INDEXER_STATUS_BEGINNING_OF_FILE) || (status==MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT) ||
            (status==MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS));
        ASM_LOG_LOW_REPORT_3("assign_handle.bIs_dummy_handle=%d assign_handle.position_by_packet=(%d,%d)",
            assignment_data.assign_handle.bIs_dummy_handle,
            xint64_t_low(&assignment_data.assign_handle.position_by_packet),
            xint64_t_high(&assignment_data.assign_handle.position_by_packet));

        /* if there is data returned, find existing entry or insert a new one */
        switch(status)
        {
        case MSM_INDEXER_STATUS_OK:
            /* try to find metadata_entry by currentAssignHandle */
            pMetadataHandleEntry=ASM_MPL_DATA_STORAGE_FindMetadataEntryByAssignHandle(pEntry, &assignment_data.assign_handle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE_ASSIGNMENT_DATA);
            if (pMetadataHandleEntry) 
            {
                /* if found existing entry, check that it is the same as returned by MSM */
                ASM_ERR_CHECK_RAISE((pMetadataHandleEntry->position_by_packet==assignment_data.position_by_packet),status,ASM_COMMON_STATUS_FAILURE);
            }
            else
            {
                /* insert new entry to the list */
                pMetadataHandleEntry=ASM_MPL_DATA_STORAGE_NewMetadataEntry(pEntry);
                ASM_ERR_CHECK_RAISE((pMetadataHandleEntry!=NULL),status,ASM_COMMON_STATUS_FAILURE);
                /* update values */
                pMetadataHandleEntry->currentAssignHandle=assignment_data.assign_handle;
                pMetadataHandleEntry->is_valid_assign_handle=true;
                pMetadataHandleEntry->position_by_packet=assignment_data.position_by_packet;
                pMetadataHandleEntry->entry_type=ASM_MPL_DATA_STORAGE_ENTRY_TYPE_ASSIGNMENT_DATA;
                /* link the entry with its neighbours */
                ASM_ERR_OK_GO(ASM_MPL_DATA_STORAGE_LinkMetadataEntry(pMetadataHandleEntry,NULL,NULL));
            }
            *nReadStatus = E_ASMLIB_MPL_API_READ_STATUS_OK;
            *hNewMetadataIndex = pMetadataHandleEntry->id;
            *nSectionLength = assignment_data.data_length;	
            break;
        case MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT:
            /* create ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE entry and return it to the client*/
            ASM_ERR_CHECK_RAISE((assignment_data.assign_handle.bIs_dummy_handle==true),status,ASM_COMMON_STATUS_FAILURE);
            status=ASM_MPL_DATA_STORAGE_FindOrCreateSegmentBoundaryEntry(pEntry,&pMetadataHandleEntry,&assignment_data.assign_handle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE);
            ASM_ERR_OK_GO(status);
            *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT;
            *hNewMetadataIndex = pMetadataHandleEntry->id;
            *nBoundaryPacketNumber = pMetadataHandleEntry->edge_packet_number;
            *nBoundaryTimeOffset = pMetadataHandleEntry->edge_time_offset;
            *nGapMatchId = pMetadataHandleEntry->match_id;
            break;
        case MSM_INDEXER_STATUS_BEGINNING_OF_FILE:
            ASM_ERR_CHECK_RAISE((assignment_data.assign_handle.bIs_dummy_handle==true),status,ASM_COMMON_STATUS_FAILURE);
            /* if no data returned, create BOF entry */
            status=ASM_MPL_DATA_STORAGE_FindOrCreateBOFEntry(pEntry,&pMetadataHandleEntry);
            ASM_ERR_OK_GO(status);
            pMetadataHandleEntry->is_valid_assign_handle=true;
            pMetadataHandleEntry->currentAssignHandle=assignment_data.assign_handle;
            pMetadataHandleEntry->is_requested_position_by_milli_sec_set=true;
            pMetadataHandleEntry->requested_position_by_milli_sec=requested_position_by_milli_sec;
            *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE;
            *hNewMetadataIndex = pMetadataHandleEntry->id;
            break;
        case MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS:
            ASM_LOG_WARNING_0("Got MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS!");
            *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_POSITION_OUT_OF_BOUNDS;
            break;
        default:
            break;
        }
    }

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(status);

    (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

    return status;

}


/**  @brief Read next (relatively to current position) data from MSM index.
*
*  @param[in] hSession Session handle
*  @param[in] direction direction for headway
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available
*  other status value if an error occurred.
*/	
SYSTEM_STATUS ASMLIB_MPL_API_FetchDataByHandle(ASM_COMMON_SESSION_HANDLE hSession,
                                               ASMLIB_METADATA_INDEX hMetadataIndex,
                                               ASMLIB_FETCH_DIRECTION direction,
                                               bool isReadFromDisk,
                                               ASMLIB_MPL_API_READ_STATUS *nReadStatus,
                                               ASMLIB_METADATA_INDEX *hNewMetadataIndex,
                                               uint8_t *pSectionData, 
                                               uint32_t *nSectionLength,
                                               xint64_t *nBoundaryPacketNumber,
                                               xint64_t *nBoundaryTimeOffset,
                                               uint32_t *nGapMatchId,
                                               bool isDynamicSubscriptionEnabled)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry=NULL;
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pCurMetadataHandleEntry=NULL;
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pNewMetadataHandleEntry=NULL;
    MSM_INDEXER_LINKED_ASSIGNMENT	   assignment_data;
    bool bLocked=false;
    bool isReadFromMSM=false;
    ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE fetch_request_type=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_UNDEF;
    MSM_INDEXER_ASSIGN_HANDLE assignHandleToRead;
    xint64_t position_to_read=i64zero;
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pPrevMetadataHandleEntry=NULL;
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pNextMetadataHandleEntry=NULL;

    DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_FetchDataByHandle");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((hMetadataIndex!=ASMLIB_METADATA_INDEX_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE(((direction==E_ASMLIB_FETCH_DIRECTION_CURRENT) || 
        (direction==E_ASMLIB_FETCH_DIRECTION_FORWARD) || 
        (direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD)),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nReadStatus!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((hNewMetadataIndex!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((pSectionData!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nSectionLength!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nBoundaryPacketNumber!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((nBoundaryTimeOffset!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    *hNewMetadataIndex=ASMLIB_METADATA_INDEX_INVALID;
    *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_ERROR;
    memset(&assignHandleToRead,0,sizeof(assignHandleToRead));

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(hSession);
    ASM_ERR_GO(pEntry!=NULL);
    ASM_ERR_GO(hMetadataIndex < pEntry->num_of_metadata_entries);

    /* if dynamic is enabled and index exists and open for reading, read from MSM, otherwise create BOF-[Main-[EOF]] dummy entries */
    isReadFromMSM = (isDynamicSubscriptionEnabled && (pEntry->index_handle!=MSM_INDEXER_ILLEGAL_HANDLE)) ? true : false;
    ASM_LOG_LOW_REPORT_4("hSession=%d isDynamicSubscriptionEnabled=%d index_handle=%d isReadFromMSM=%d",
        hSession, isDynamicSubscriptionEnabled, pEntry->index_handle, isReadFromMSM);

    pCurMetadataHandleEntry = &pEntry->metadata_handles_list[(uint32_t)hMetadataIndex];
    ASM_ERR_AB(pCurMetadataHandleEntry->id == hMetadataIndex);

    /* if isReadFromMSM==false, return "no data"/BOF */
    /* tbd - clarify requirements */
    if (!isReadFromMSM)
    {
        /* check that the only allowed type of current entry is BOF */
        ASM_ERR_CHECK_RAISE((pCurMetadataHandleEntry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_BOF),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
        /* decide BOF/EOF by direction, for E_ASMLIB_FETCH_DIRECTION_CURRENT it's error - return "no_data" */
        switch(direction) 
        {
        case E_ASMLIB_FETCH_DIRECTION_BACKWARD:
            *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE;
            break;
        case E_ASMLIB_FETCH_DIRECTION_FORWARD:
            *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE/*E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_IN_BUFFER*/;
            break;
        case E_ASMLIB_FETCH_DIRECTION_CURRENT:
            *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE;
            break;
        default:
            break;
        }
        MSM_INDEXER_GetInvalid64(&(pCurMetadataHandleEntry->position_by_packet));
        *hNewMetadataIndex = pCurMetadataHandleEntry->id;
        *nSectionLength = 0u;	
    }
    else /*isReadFromMSM==true*/
    {
        /* if current entry is boundary entry, check if requested entry is second boundary, and so it must exist */
        if ((pCurMetadataHandleEntry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE && direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD) ||
            (pCurMetadataHandleEntry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE && direction==E_ASMLIB_FETCH_DIRECTION_FORWARD))
        {
            ASM_LOG_LOW_REPORT_2("Next boundary side is requested. Current entry_type=%d direction=%d",pCurMetadataHandleEntry->entry_type,direction);
            if (pCurMetadataHandleEntry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE)
            {
                ASM_ERR_GO(pCurMetadataHandleEntry->prev_entry!=NULL);
                ASM_ERR_GO(pCurMetadataHandleEntry->prev_entry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE);
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT;
                *hNewMetadataIndex = pCurMetadataHandleEntry->prev_entry->id;
                *nBoundaryPacketNumber = pCurMetadataHandleEntry->prev_entry->edge_packet_number;
                *nBoundaryTimeOffset = pCurMetadataHandleEntry->prev_entry->edge_time_offset;
                *nGapMatchId=pCurMetadataHandleEntry->prev_entry->match_id;
                ASM_LOG_LOW_REPORT_2("nBoundaryTimeOffset=(%d,%d)",xint64_t_high(nBoundaryTimeOffset),xint64_t_low(nBoundaryTimeOffset));
            }
            else /* ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE */
            {
                ASM_ERR_GO(pCurMetadataHandleEntry->next_entry!=NULL);
                ASM_ERR_GO(pCurMetadataHandleEntry->next_entry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE);
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT;
                *hNewMetadataIndex = pCurMetadataHandleEntry->next_entry->id;
                *nBoundaryPacketNumber = pCurMetadataHandleEntry->next_entry->edge_packet_number;
                *nBoundaryTimeOffset = pCurMetadataHandleEntry->next_entry->edge_time_offset;
                *nGapMatchId=pCurMetadataHandleEntry->next_entry->match_id;
                ASM_LOG_LOW_REPORT_2("nBoundaryTimeOffset=(%d,%d)",xint64_t_high(nBoundaryTimeOffset),xint64_t_low(nBoundaryTimeOffset));
            }
        }
        /* decide on type of the fetch API and input parameter to use */
        else if (pCurMetadataHandleEntry->is_valid_assign_handle==false)
        {
            ASM_LOG_ERROR_0("Assign handle must be valid!!!");
            /* assign handle is not valid only for BOF entry, and so must be queried by position (or next entry already exists) */
            ASM_ERR_CHECK_RAISE((pCurMetadataHandleEntry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_BOF),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
            ASM_ERR_CHECK_RAISE(((pCurMetadataHandleEntry->next_entry!=NULL) || (pCurMetadataHandleEntry->is_requested_position_by_milli_sec_set==true)),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
            /* check direction:
            backward: return data_not_available 
            current: read by position 
            forward: use next entry handle with current if exist, otherwise FetchByPosition(kept_position, disk=isForceReadFromDisk)
            */
            switch(direction) 
            {
            case E_ASMLIB_FETCH_DIRECTION_BACKWARD:
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE;
                break;
            case E_ASMLIB_FETCH_DIRECTION_FORWARD:
                if(pCurMetadataHandleEntry->next_entry!=NULL)
                {
                    fetch_request_type=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_CURRENT_HANDLE;
                    ASM_ASSERT(pCurMetadataHandleEntry->next_entry->is_valid_assign_handle==true);
                    assignHandleToRead=pCurMetadataHandleEntry->next_entry->currentAssignHandle;
                    pPrevMetadataHandleEntry=pCurMetadataHandleEntry->next_entry;
                }
                else
                {
                    fetch_request_type=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_POSITION;
                    ASM_ERR_CHECK_RAISE((pCurMetadataHandleEntry->is_requested_position_by_milli_sec_set==true),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
                    position_to_read=pCurMetadataHandleEntry->requested_position_by_milli_sec;
                    isReadFromDisk=true;
                }
                break;
            case E_ASMLIB_FETCH_DIRECTION_CURRENT:
                fetch_request_type=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_POSITION;
                isReadFromDisk=true;
                break;
            default:
                break;
            }
        }
        else
        {
            /* if has valid assign handle, use appropriate FetchNext/Prev API */
            memcpy((void *)&assignHandleToRead,(void *)&pCurMetadataHandleEntry->currentAssignHandle,sizeof(MSM_INDEXER_ASSIGN_HANDLE));
            switch(direction) 
            {
            case E_ASMLIB_FETCH_DIRECTION_BACKWARD:
                fetch_request_type=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_PREV_HANDLE;
                pNextMetadataHandleEntry=pCurMetadataHandleEntry;
                break;
            case E_ASMLIB_FETCH_DIRECTION_FORWARD:
                fetch_request_type=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_NEXT_HANDLE;
                pPrevMetadataHandleEntry=pCurMetadataHandleEntry;
                break;
            case E_ASMLIB_FETCH_DIRECTION_CURRENT:
                fetch_request_type=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_CURRENT_HANDLE;
                pPrevMetadataHandleEntry=pCurMetadataHandleEntry->prev_entry;
                pNextMetadataHandleEntry=pCurMetadataHandleEntry->next_entry;
                break;
            default:
                break;
            }
        }

        if (fetch_request_type!=ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_UNDEF)
        {
            /* read the data from MSM */
            assignment_data.data_length = ASMLIB_SD_MAX_RECORD_EVENT_SIZE; /* maximal possible size of RSI data */
            /* we assume buffer allocation by client */
            assignment_data.pData = pSectionData;
            switch(fetch_request_type)
            {
            case ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_PREV_HANDLE:
                status=MSM_INDEXER_CACHE_GetPrevAssignDataByHandle(
                    pEntry->index_handle,
                    isReadFromDisk,
                    &assignHandleToRead,
                    &assignment_data);
                ASM_LOG_LOW_REPORT_1("MSM_INDEXER_CACHE_GetPrevAssignDataByHandle return_status=0x%x",status);
                break;
            case ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_CURRENT_HANDLE:
                status=MSM_INDEXER_CACHE_GetAssignDataByHandle (
                    pEntry->index_handle,
                    isReadFromDisk,
                    &assignHandleToRead,
                    &assignment_data);
                ASM_LOG_LOW_REPORT_1("MSM_INDEXER_CACHE_GetAssignDataByHandle return_status=0x%x",status);
                break;
            case ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_NEXT_HANDLE:
                status=MSM_INDEXER_CACHE_GetNextAssignDataByHandle (
                    pEntry->index_handle,
                    isReadFromDisk,
                    &assignHandleToRead,
                    &assignment_data);
                ASM_LOG_LOW_REPORT_1("MSM_INDEXER_CACHE_GetNextAssignDataByHandle return_status=0x%x",status);
                break;
            case ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_POSITION:
                status=MSM_INDEXER_CACHE_GetAssignDataAtTime (
                    pEntry->index_handle,
                    isReadFromDisk,
                    position_to_read,
                    &assignment_data);
                ASM_LOG_LOW_REPORT_1("MSM_INDEXER_CACHE_GetAssignDataAtTime return_status=0x%x",status);
                ASM_LOG_LOW_REPORT_1("MSM_INDEXER_CACHE_GetAssignDataAtTime assignment_data.data_length=%d",assignment_data.data_length);
                break;
            default:
                break;
            }

            ASM_ERR_GO((status==MSM_INDEXER_STATUS_OK) || 
                (status==MSM_INDEXER_STATUS_END_OF_SEGMENT) ||
                (status==MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT) ||
                (status==MSM_INDEXER_STATUS_BEGINNING_OF_FILE) ||
                (status==MSM_INDEXER_STATUS_END_OF_FILE) ||
                (status==MSM_INDEXER_STATUS_DATA_NOT_CACHED));

            switch(status) 
            {
            case MSM_INDEXER_STATUS_OK:
                /* try to find metadata_entry by currentAssignHandle */
                pNewMetadataHandleEntry=ASM_MPL_DATA_STORAGE_FindMetadataEntryByAssignHandle(pEntry, &assignment_data.assign_handle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE_ASSIGNMENT_DATA);
                if (pNewMetadataHandleEntry) 
                {
                    ASM_ERR_CHECK_RAISE((pNewMetadataHandleEntry->position_by_packet==assignment_data.position_by_packet),status,ASM_COMMON_STATUS_FAILURE);
                }
                else
                {
                    /* insert new entry to the list */
                    pNewMetadataHandleEntry=ASM_MPL_DATA_STORAGE_NewMetadataEntry(pEntry);
                    if (pNewMetadataHandleEntry==NULL)
                    {
                    	/* If data can't be stored in list treat it the same as EOF */
                        *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_IN_BUFFER;
						ASM_ERR_GO(false);
                    }
                    /* update values */
                    pNewMetadataHandleEntry->currentAssignHandle=assignment_data.assign_handle;
                    pNewMetadataHandleEntry->is_valid_assign_handle=true;
                    pNewMetadataHandleEntry->position_by_packet=assignment_data.position_by_packet;
                    pNewMetadataHandleEntry->entry_type=ASM_MPL_DATA_STORAGE_ENTRY_TYPE_ASSIGNMENT_DATA;
                    /* link the entry with its neighbours */
                    status=ASM_MPL_DATA_STORAGE_LinkMetadataEntry(pNewMetadataHandleEntry,pPrevMetadataHandleEntry,pNextMetadataHandleEntry);
                    ASM_ERR_OK_GO(status);
                }
                *nReadStatus = E_ASMLIB_MPL_API_READ_STATUS_OK;
                *hNewMetadataIndex = pNewMetadataHandleEntry->id;
                *nSectionLength = assignment_data.data_length;	
                break;
            case MSM_INDEXER_STATUS_BEGINNING_OF_FILE:
                ASM_ERR_CHECK_RAISE((assignment_data.assign_handle.bIs_dummy_handle==true),status,ASM_COMMON_STATUS_FAILURE);
                /* possible only in FetchPrev or FetchByPosition */
                ASM_ERR_CHECK_RAISE(((direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD) || (fetch_request_type==ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_POSITION)),status,ASM_COMMON_STATUS_FAILURE);
                /* create BOF entry and link it with current */
                status=ASM_MPL_DATA_STORAGE_FindOrCreateBOFEntry(pEntry,&pNewMetadataHandleEntry);
                ASM_ERR_OK_GO(status);
                pNewMetadataHandleEntry->is_valid_assign_handle=true;
                pNewMetadataHandleEntry->currentAssignHandle=assignment_data.assign_handle;
                if (fetch_request_type==ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_POSITION)
                {
                    pNextMetadataHandleEntry=pCurMetadataHandleEntry->next_entry;
                }
                else
                {
                    pNextMetadataHandleEntry=pCurMetadataHandleEntry;
                }
                pPrevMetadataHandleEntry=NULL;
                status=ASM_MPL_DATA_STORAGE_LinkMetadataEntry(pNewMetadataHandleEntry,pPrevMetadataHandleEntry,pNextMetadataHandleEntry);	
                ASM_ERR_OK_GO(status);
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE;
                *hNewMetadataIndex = pNewMetadataHandleEntry->id;
                break;
            case MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT:
                /* may receive this status on FetchByPosition or in Backward direction */
                ASM_ERR_CHECK_RAISE(((direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD) || (fetch_request_type==ASM_MPL_DATA_STORAGE_FETCH_REQUEST_TYPE_POSITION)),status,ASM_COMMON_STATUS_FAILURE);
                /* create ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE entry and return it to the client*/
                ASM_ERR_CHECK_RAISE((assignment_data.assign_handle.bIs_dummy_handle==true),status,ASM_COMMON_STATUS_FAILURE);
                status=ASM_MPL_DATA_STORAGE_FindOrCreateSegmentBoundaryEntry(pEntry,&pNewMetadataHandleEntry,&assignment_data.assign_handle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE);
                ASM_ERR_OK_GO(status);
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT;
                *hNewMetadataIndex = pNewMetadataHandleEntry->id;
                *nBoundaryPacketNumber = pNewMetadataHandleEntry->edge_packet_number;
                *nBoundaryTimeOffset = pNewMetadataHandleEntry->edge_time_offset;
                *nGapMatchId=pNewMetadataHandleEntry->match_id;
                break;
            case MSM_INDEXER_STATUS_END_OF_SEGMENT:
                /* may receive this status only on Forward direction */
                ASM_ERR_CHECK_RAISE((direction==E_ASMLIB_FETCH_DIRECTION_FORWARD),status,ASM_COMMON_STATUS_FAILURE);
                /* create ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE entry and return it to the client*/
                ASM_ERR_CHECK_RAISE((assignment_data.assign_handle.bIs_dummy_handle==true),status,ASM_COMMON_STATUS_FAILURE);
                status=ASM_MPL_DATA_STORAGE_FindOrCreateSegmentBoundaryEntry(pEntry,&pNewMetadataHandleEntry,&assignment_data.assign_handle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE);
                ASM_ERR_OK_GO(status);
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT;
                *hNewMetadataIndex = pNewMetadataHandleEntry->id;
                *nBoundaryPacketNumber = pNewMetadataHandleEntry->edge_packet_number;
                *nBoundaryTimeOffset = pNewMetadataHandleEntry->edge_time_offset;
                *nGapMatchId=pNewMetadataHandleEntry->match_id;
                break;
            case MSM_INDEXER_STATUS_END_OF_FILE:
                /* may receive this status only on Forward direction */
                ASM_ERR_CHECK_RAISE((direction==E_ASMLIB_FETCH_DIRECTION_FORWARD),status,ASM_COMMON_STATUS_FAILURE);
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_IN_BUFFER;
                break;
            case MSM_INDEXER_STATUS_DATA_NOT_CACHED:
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_IN_BUFFER;
                if (isReadFromDisk) 
                {
                    /* illegal case */
                    ASM_ERR_CHECK_RAISE((*nReadStatus!=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_IN_BUFFER),status,ASM_COMMON_STATUS_FAILURE);
                }
                break;
            default:
                *nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_ERROR;
                break;
            }
        }
    }

    ASM_EXIT_POINT

        ASM_LOG_LOW_REPORT_1("nReadStatus=%d",*nReadStatus);
    ASM_LOG_FN_EXIT(status);

    (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

    return status;

}

/**  @brief Replace given entry with BOF.
*
*  @param[in] hSession Session handle
*  @param[in] hMetadataIndex index of the entry
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_ERROR otherwise
*/	
SYSTEM_STATUS ASMLIB_MPL_API_ReplaceEntryWithBOF(ASM_COMMON_SESSION_HANDLE hSession,
                                                 ASMLIB_METADATA_INDEX hMetadataIndex)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry=NULL;
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pCurMetadataHandleEntry=NULL;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_ReplaceEntryWithBOF");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE((hMetadataIndex!=ASMLIB_METADATA_INDEX_INVALID),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    ASM_LOG_LOW_REPORT_2("Start. hSession=%d hMetadataIndex=%d",hSession,hMetadataIndex);

    status=ASM_MPL_DATA_STORAGE_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(hSession);
    ASM_ERR_GO(pEntry!=NULL);
    ASM_ERR_GO(hMetadataIndex <= pEntry->num_of_metadata_entries);

    pCurMetadataHandleEntry = &pEntry->metadata_handles_list[(uint32_t)hMetadataIndex];
    ASM_ERR_AB(pCurMetadataHandleEntry->id == hMetadataIndex);

    if(pCurMetadataHandleEntry->entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_ASSIGNMENT_DATA)
    {
        pCurMetadataHandleEntry->entry_type=ASM_MPL_DATA_STORAGE_ENTRY_TYPE_BOF;
    }
    else
    {
        ASM_LOG_LOW_REPORT_1("hMetadataIndex=%d is already BOF type!",pCurMetadataHandleEntry->id);
    }

    ASM_EXIT_POINT

        ASM_LOG_LOW_REPORT_1("status=%d",status);

    ASM_LOG_FN_EXIT(status);

    (void)ASM_MPL_DATA_STORAGE_Unlock(&bLocked, &lock_status);

    return status;

}

/* Listener to MSM notifications when a new assignment of the specified index has become current, or new assignmetn was stored. */
/* called from MSM context */
static void ASM_MPL_DATA_STORAGE_IndexerAssignmentListener(MSM_INDEXER_HANDLE			index_handle,
                                                           MSM_INDEXER_ASSIGNMENT		assignment,
                                                           MSM_INDEXER_USER_COOKIE	cookie)
{
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry=NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_IndexerAssignmentListener");
    ASM_LOG_FN_ENTRY();

    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryByIndex(index_handle);
    ASM_ERR_GO(pEntry);
    if (pEntry->is_clbk_registered) 
    {
        pEntry->clbk_func(pEntry->clbk_cookie);
    }

    ASM_EXIT_POINT

        return;

}

/* Listener to MSM notifications when next assigment of a requested index is available */
/* called from MSM context */
static void ASM_MPL_DATA_STORAGE_IndexerAssignBufListener(MSM_INDEXER_HANDLE	index_handle,
                                                          MSM_INDEXER_USER_COOKIE cookie)
{
    ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry=NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_IndexerAssignBufListener");
    ASM_LOG_FN_ENTRY();

    pEntry=ASM_MPL_DATA_STORAGE_FindPlaybackEntryByIndex(index_handle);
    ASM_ERR_GO(pEntry);
    if (pEntry->is_clbk_registered) 
    {
        pEntry->clbk_func(pEntry->clbk_cookie);
    }

    ASM_EXIT_POINT

        return;

}

static void dummy_callback_func(void* temp_arg)/*lint !e818 should be compatible with callback type defined in MDI */
{
    return;
}

/* Listener to MSM notifications that the index was closed and index_handle is no longer valid */
static void ASM_MPL_DATA_STORAGE_IndexerCloseListener(MSM_INDEXER_HANDLE		index_handle,
                                                      MSM_INDEXER_USER_COOKIE	cookie)
{
    ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *pEntry=NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_IndexerCloseListener");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_2("Start. index_handle=%d hSession=%d",index_handle,(ASM_COMMON_SESSION_HANDLE)cookie);
    pEntry=ASM_MPL_DATA_STORAGE_FindRecordEntryByIndex(index_handle);
    ASM_ERR_GO(pEntry!=NULL);

    pEntry->index_handle=MSM_INDEXER_ILLEGAL_HANDLE;

    ASM_EXIT_POINT

        return;


}

static void ASM_MPL_DATA_STORAGE_ClearPlaybackEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *playback_entry)
{
    uint32_t i=0u;
    playback_entry->hSession=ASM_COMMON_SESSION_HANDLE_INVALID;
    playback_entry->MCM_handle=MCM_MEDIACONN_HANDLE_INVALID;
    playback_entry->index_handle=MSM_INDEXER_ILLEGAL_HANDLE;
    playback_entry->is_index_opened=false;
    playback_entry->is_clbk_registered=false;
    playback_entry->clbk_func=dummy_callback_func; /* in order to avoid calling NULL func from MSM context when calling listener and entry is freed in other context */
    playback_entry->clbk_cookie=NULL;
    playback_entry->gap_match_id=0u;
    for(i=0u; i<sd_max_metadata_entries; i++ )
    {
        playback_entry->metadata_handles_list[i].id=(ASMLIB_METADATA_INDEX)i;
        playback_entry->metadata_handles_list[i].is_valid_assign_handle=false;
        playback_entry->metadata_handles_list[i].match_id=0u;
        MSM_INDEXER_GetInvalid64(&playback_entry->metadata_handles_list[i].position_by_packet);
        playback_entry->metadata_handles_list[i].is_requested_position_by_milli_sec_set=false;
        playback_entry->metadata_handles_list[i].requested_position_by_milli_sec=i64zero;
        playback_entry->metadata_handles_list[i].next_entry=NULL;
        playback_entry->metadata_handles_list[i].prev_entry=NULL;
        playback_entry->metadata_handles_list[i].entry_type=ASM_MPL_DATA_STORAGE_ENTRY_TYPE_UNDEF;
    }
    playback_entry->num_of_metadata_entries=0u;

}

static void ASM_MPL_DATA_STORAGE_ClearRecordEntry(ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *record_entry)
{
    record_entry->hSession=ASM_COMMON_SESSION_HANDLE_INVALID;
    record_entry->index_handle=MSM_INDEXER_ILLEGAL_HANDLE;
    record_entry->MCM_handle=MCM_MEDIACONN_HANDLE_INVALID;
    record_entry->is_save_error_occured=false;
}

static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_AllocatePlaybackEntry(ASM_COMMON_SESSION_HANDLE hSession)
{
    uint32_t i=0u;
    for(i=0u; i<sd_max_playbacks; i++)
    {
        if(asm_mpl_playback_entries[i].hSession==ASM_COMMON_SESSION_HANDLE_INVALID)
        {
            asm_mpl_playback_entries[i].hSession=hSession;
            return &(asm_mpl_playback_entries[i]);
        }
    }
    return NULL;

}
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_AllocateRecordEntry(ASM_COMMON_SESSION_HANDLE hSession)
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


static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindPlaybackEntryBySession(ASM_COMMON_SESSION_HANDLE hSession)
{
    uint32_t i=0u;
    for(i=0u; i<sd_max_playbacks; i++)
    {
        if(asm_mpl_playback_entries[i].hSession==hSession)
        {
            return &(asm_mpl_playback_entries[i]);
        }
    }
    return NULL;

}
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindRecordEntryBySession(ASM_COMMON_SESSION_HANDLE hSession)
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

static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindPlaybackEntryByMCM(MCM_MEDIACONN_HANDLE MCM_handle)
{
    uint32_t i=0u;
    for(i=0u; i<sd_max_playbacks; i++)
    {
        if(asm_mpl_playback_entries[i].MCM_handle==MCM_handle)
        {
            return &(asm_mpl_playback_entries[i]);
        }
    }
    return NULL;

}
static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindRecordEntryByMCM(MCM_MEDIACONN_HANDLE MCM_handle)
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

static ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindPlaybackEntryByIndex(MSM_INDEXER_HANDLE index_handle)
{
    uint32_t i=0u;
    for(i=0u; i<sd_max_playbacks; i++)
    {
        if(asm_mpl_playback_entries[i].index_handle==index_handle)
        {
            return &(asm_mpl_playback_entries[i]);
        }
    }
    return NULL;

}

static ASM_MPL_DATA_STORAGE_RECORD_ENTRY_DATA *ASM_MPL_DATA_STORAGE_FindRecordEntryByIndex(MSM_INDEXER_HANDLE index_handle)
{
    uint32_t i=0u;
    for(i=0u; i<sd_max_records; i++)
    {
        if(asm_mpl_record_entries[i].index_handle==index_handle)
        {
            return &(asm_mpl_record_entries[i]);
        }
    }
    return NULL;

}

static ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *ASM_MPL_DATA_STORAGE_FindMetadataEntryByAssignHandle(const ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA* pEntry, const MSM_INDEXER_ASSIGN_HANDLE *currentAssignHandle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE entry_type)
{
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pRet=NULL;
    uint32_t i=0u;
    bool is_same_handle;

    for(i=0u; i<pEntry->num_of_metadata_entries; i++)
    {
        (void)MSM_INDEXER_CACHE_IsSameHandle(
            &pEntry->metadata_handles_list[i].currentAssignHandle,
            currentAssignHandle,
            &is_same_handle);
        if(is_same_handle && (pEntry->metadata_handles_list[i].entry_type==entry_type))
        {
            pRet=&(pEntry->metadata_handles_list[i]);
            break;
        }
    }
    return pRet;

}
static ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *ASM_MPL_DATA_STORAGE_FindBOFEntry(const ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA* pEntry)
{
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pRet=NULL;
    uint32_t i=0u;
    for(i=0u; i<pEntry->num_of_metadata_entries; i++)
    {
        if(pEntry->metadata_handles_list[i].entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_BOF)
        {
            pRet=&(pEntry->metadata_handles_list[i]);
            break;
        }
    }
    return pRet;

}

static ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *ASM_MPL_DATA_STORAGE_NewMetadataEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA* pEntry)
{
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pRet=NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_NewMetadataEntry");

    ASM_ERR_AB(pEntry->num_of_metadata_entries<sd_max_metadata_entries);
    pRet = &pEntry->metadata_handles_list[pEntry->num_of_metadata_entries];
    pEntry->num_of_metadata_entries++;

    ASM_EXIT_POINT

        return pRet;

}

/* link ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY with neighbour entries in the list */
static SYSTEM_STATUS ASM_MPL_DATA_STORAGE_LinkMetadataEntry(ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pCurMetadataHandleEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pPrevMetadataHandleEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pNextMetadataHandleEntry)
{
    SYSTEM_STATUS stat=ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_LinkMetadataEntry");

    ASM_ERR_CHECK_RAISE((pCurMetadataHandleEntry!=NULL),stat,ASM_COMMON_STATUS_INVALID_PARAMS);

    pCurMetadataHandleEntry->prev_entry=pPrevMetadataHandleEntry;
    pCurMetadataHandleEntry->next_entry=pNextMetadataHandleEntry;

    if (pPrevMetadataHandleEntry!=NULL)
    {
        pPrevMetadataHandleEntry->next_entry=pCurMetadataHandleEntry;
    }
    if (pNextMetadataHandleEntry!=NULL)
    {
        pNextMetadataHandleEntry->prev_entry=pCurMetadataHandleEntry;
    }

    ASM_EXIT_POINT

        return stat;

}

static SYSTEM_STATUS ASM_MPL_DATA_STORAGE_FindOrCreateBOFEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY **pMetadataHandleEntry)
{
    SYSTEM_STATUS stat=ASM_COMMON_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_FindOrCreateBOFEntry");

    ASM_ERR_AB(pMetadataHandleEntry!=NULL);
    ASM_ERR_AB(*pMetadataHandleEntry==NULL);

    /* try to find metadata_entry by BOF entry_type */
    *pMetadataHandleEntry=ASM_MPL_DATA_STORAGE_FindBOFEntry(pEntry);
    /* if not found, create a new entry */
    if (!(*pMetadataHandleEntry)) 
    {
        /* insert new entry to the list */
        *pMetadataHandleEntry=ASM_MPL_DATA_STORAGE_NewMetadataEntry(pEntry);
        ASM_ERR_CHECK_RAISE(((*pMetadataHandleEntry)!=NULL),stat,ASM_COMMON_STATUS_FAILURE);
    }
    /* update entry values */
    (*pMetadataHandleEntry)->entry_type=ASM_MPL_DATA_STORAGE_ENTRY_TYPE_BOF;
    (*pMetadataHandleEntry)->is_valid_assign_handle=false;

    stat=ASM_COMMON_STATUS_OK;

    ASM_EXIT_POINT

        return stat;

}

static SYSTEM_STATUS ASM_MPL_DATA_STORAGE_FindOrCreateSegmentBoundaryEntry(ASM_MPL_DATA_STORAGE_PLAYBACK_ENTRY_DATA *pEntry,ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY **pMetadataHandleEntry,const MSM_INDEXER_ASSIGN_HANDLE *currentAssignHandle,ASM_MPL_DATA_STORAGE_ENTRY_TYPE entry_type)
{
    SYSTEM_STATUS stat=ASM_COMMON_STATUS_FAILURE;
    MSM_INDEXER_BOUNDARY	pEnd_boundary;
    MSM_INDEXER_BOUNDARY	pStart_boundary;
    ASM_MPL_DATA_STORAGE_METADATA_HANDLE_ENTRY *pSecondMetadataHandleEntry=NULL;
    MSM_INDEXER_ASSIGN_HANDLE *secondAssignHandle=NULL;
    ASM_MPL_DATA_STORAGE_ENTRY_TYPE second_entry_type;
    xint64_t secondEntryEdgeTime=i64zero;
    xint64_t secondEntryEdgePacket=i64zero;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_FindOrCreateSegmentBoundaryEntry");

    ASM_LOG_LOW_REPORT_1("entry_type=%d",entry_type);

    ASM_ERR_AB(pMetadataHandleEntry!=NULL);
    ASM_ERR_AB(*pMetadataHandleEntry==NULL);
    ASM_ERR_AB(pEntry!=NULL);
    ASM_ERR_AB(currentAssignHandle!=NULL);
    ASM_ERR_AB((entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE) || (entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE));

    /* try to find metadata_entry by entry_type and dummy handle */
    *pMetadataHandleEntry=ASM_MPL_DATA_STORAGE_FindMetadataEntryByAssignHandle(pEntry,currentAssignHandle,entry_type);
    /* if not found, create a new entry */
    if ((*pMetadataHandleEntry)==NULL) 
    {
        /* get boudaries data from MSM */
        if (entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE)
        {
            stat=MSM_INDEXER_GetBoundariesBeforeHandle(pEntry->index_handle,
                currentAssignHandle,
                &pEnd_boundary,
                &pStart_boundary);
            ASM_ERR_AB(stat==MSM_INDEXER_STATUS_OK);
            ASM_LOG_LOW_REPORT_4("After MSM_INDEXER_GetBoundariesBeforeHandle: pEnd_boundary=(%d,%d) pStart_boundary=(%d,%d)",
                xint64_t_high(&(pEnd_boundary.position_by_time)),xint64_t_low(&(pEnd_boundary.position_by_time)),
                xint64_t_high(&(pStart_boundary.position_by_time)),xint64_t_low(&(pStart_boundary.position_by_time)));
        }
        else
        {
            stat=MSM_INDEXER_GetBoundariesAfterHandle(pEntry->index_handle,
                currentAssignHandle,
                &pStart_boundary,
                &pEnd_boundary);
            ASM_ERR_AB(stat==MSM_INDEXER_STATUS_OK);
            ASM_LOG_LOW_REPORT_4("After MSM_INDEXER_GetBoundariesAfterHandle: pEnd_boundary=(%d,%d) pStart_boundary=(%d,%d)",
                xint64_t_high(&(pEnd_boundary.position_by_time)),xint64_t_low(&(pEnd_boundary.position_by_time)),
                xint64_t_high(&(pStart_boundary.position_by_time)),xint64_t_low(&(pStart_boundary.position_by_time)));
        }

        /* insert new entry to the list */
        *pMetadataHandleEntry=ASM_MPL_DATA_STORAGE_NewMetadataEntry(pEntry);
        ASM_ERR_CHECK_RAISE(((*pMetadataHandleEntry)!=NULL),stat,ASM_COMMON_STATUS_FAILURE);
        /* update entry values */
        (*pMetadataHandleEntry)->entry_type=entry_type;
        (*pMetadataHandleEntry)->is_valid_assign_handle=true;
        (*pMetadataHandleEntry)->currentAssignHandle=*currentAssignHandle;
        (*pMetadataHandleEntry)->is_requested_position_by_milli_sec_set=false;
        (*pMetadataHandleEntry)->prev_entry=NULL;
        (*pMetadataHandleEntry)->next_entry=NULL;
        if (entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE)
        {
            (*pMetadataHandleEntry)->edge_time_offset=pStart_boundary.position_by_time;
            (*pMetadataHandleEntry)->edge_packet_number=pStart_boundary.position_by_packet;
            second_entry_type=ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_END_EDGE;
            secondAssignHandle=&pEnd_boundary.assign_handle;
            secondEntryEdgeTime=pEnd_boundary.position_by_time;
            secondEntryEdgePacket=pEnd_boundary.position_by_packet;
        }
        else
        {
            (*pMetadataHandleEntry)->edge_time_offset=pEnd_boundary.position_by_time;
            (*pMetadataHandleEntry)->edge_packet_number=pEnd_boundary.position_by_packet;
            second_entry_type=ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE;
            secondAssignHandle=&pStart_boundary.assign_handle;
            secondEntryEdgeTime=pStart_boundary.position_by_time;
            secondEntryEdgePacket=pStart_boundary.position_by_packet;
        }

        /* create the second edge */
        pSecondMetadataHandleEntry=ASM_MPL_DATA_STORAGE_FindMetadataEntryByAssignHandle(pEntry,secondAssignHandle,second_entry_type);
        if (pSecondMetadataHandleEntry!=NULL)
        {
            ASM_LOG_WARNING_0("Second edge already exists!");
        }
        else
        {
            pSecondMetadataHandleEntry=ASM_MPL_DATA_STORAGE_NewMetadataEntry(pEntry);
            ASM_ERR_CHECK_RAISE((pSecondMetadataHandleEntry!=NULL),stat,ASM_COMMON_STATUS_FAILURE);
            /* update entry values */
            pSecondMetadataHandleEntry->entry_type=second_entry_type;
            pSecondMetadataHandleEntry->is_valid_assign_handle=true;
            pSecondMetadataHandleEntry->currentAssignHandle=*secondAssignHandle;
            pSecondMetadataHandleEntry->is_requested_position_by_milli_sec_set=false;
            pSecondMetadataHandleEntry->edge_time_offset=secondEntryEdgeTime;
            pSecondMetadataHandleEntry->edge_packet_number=secondEntryEdgePacket;
            pSecondMetadataHandleEntry->prev_entry=NULL;
            pSecondMetadataHandleEntry->next_entry=NULL;
        }
        /* link the two entries */
        if (entry_type==ASM_MPL_DATA_STORAGE_ENTRY_TYPE_SEGMENT_START_EDGE)
        {
            /* link end with prev entry (if was already linked) and start */
            stat=ASM_MPL_DATA_STORAGE_LinkMetadataEntry(pSecondMetadataHandleEntry,pSecondMetadataHandleEntry->prev_entry,*pMetadataHandleEntry);
            ASM_ERR_AB(stat==ASM_COMMON_STATUS_OK);
            /* link start with end and next (if was already linked) */
            stat=ASM_MPL_DATA_STORAGE_LinkMetadataEntry(*pMetadataHandleEntry,pSecondMetadataHandleEntry,(*pMetadataHandleEntry)->next_entry);
            ASM_ERR_AB(stat==ASM_COMMON_STATUS_OK);
        }
        else
        {
            /* link end with prev entry (if was already linked) and start */
            stat=ASM_MPL_DATA_STORAGE_LinkMetadataEntry(*pMetadataHandleEntry,(*pMetadataHandleEntry)->prev_entry,pSecondMetadataHandleEntry);
            ASM_ERR_AB(stat==ASM_COMMON_STATUS_OK);
            /* link start with end and next (if was already linked) */
            stat=ASM_MPL_DATA_STORAGE_LinkMetadataEntry(pSecondMetadataHandleEntry,*pMetadataHandleEntry,(pSecondMetadataHandleEntry)->next_entry);
            ASM_ERR_AB(stat==ASM_COMMON_STATUS_OK);
        }
        
        ASM_LOG_LOW_REPORT_6("pMetadataHandleEntry: entry_type=%d edge_time_offset=(%d,%d) edge_packet_number=(%d,%d) match_id=%d",
            (*pMetadataHandleEntry)->entry_type,xint64_t_high(&((*pMetadataHandleEntry)->edge_time_offset)),xint64_t_low(&((*pMetadataHandleEntry)->edge_time_offset)),
            xint64_t_high(&((*pMetadataHandleEntry)->edge_packet_number)),xint64_t_low(&((*pMetadataHandleEntry)->edge_packet_number)),
            (*pMetadataHandleEntry)->match_id);
        ASM_LOG_LOW_REPORT_6("pSecondMetadataHandleEntry: entry_type=%d edge_time_offset=(%d,%d) edge_packet_number=(%d,%d) match_id=%d",
            (pSecondMetadataHandleEntry)->entry_type,xint64_t_high(&((pSecondMetadataHandleEntry)->edge_time_offset)),xint64_t_low(&((pSecondMetadataHandleEntry)->edge_time_offset)),
            xint64_t_high(&((pSecondMetadataHandleEntry)->edge_packet_number)),xint64_t_low(&((pSecondMetadataHandleEntry)->edge_packet_number)),
            (pSecondMetadataHandleEntry)->match_id);
        ASM_LOG_LOW_REPORT_1("gap_match_id=%d",pEntry->gap_match_id);
        /* update the gap_match_id */
        if (((*pMetadataHandleEntry)->match_id==0u) && (pSecondMetadataHandleEntry->match_id==0u))
        {
            pEntry->gap_match_id++;
            (*pMetadataHandleEntry)->match_id=pEntry->gap_match_id;
            pSecondMetadataHandleEntry->match_id=(*pMetadataHandleEntry)->match_id;
        }
        else
        {
            if (((*pMetadataHandleEntry)->match_id!=0u) && (pSecondMetadataHandleEntry->match_id!=0u))
            {
                ASM_ERR_AB((*pMetadataHandleEntry)->match_id==pSecondMetadataHandleEntry->match_id);
            }
            else if ((*pMetadataHandleEntry)->match_id!=0u)
            {
                pSecondMetadataHandleEntry->match_id=(*pMetadataHandleEntry)->match_id;
            }
            else
            {
                (*pMetadataHandleEntry)->match_id=pSecondMetadataHandleEntry->match_id;
            }
        }

    }

    stat=ASM_COMMON_STATUS_OK;

    ASM_EXIT_POINT

        return stat;

}

/*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Lock(bool *pbLocked)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_Lock");

    *pbLocked = false;

    status = SYSTEMUTIL_THR_MutexLock(&ASM_MPL_DATA_STORAGE_Mutex);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        *pbLocked = true;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_Unlock");

    if(true == *pbLocked)
    {
        status = SYSTEMUTIL_THR_MutexUnlock(&ASM_MPL_DATA_STORAGE_Mutex);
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
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_RetrieveIndexNameHandle(SYSTEMSTRING_Handle *asm_index_name_handle)
{

   SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_DATA_STORAGE_RetrieveIndexNameHandle");

    status = SYSTEMSTRING_Create((uint8_t*)ASM_MPL_DATA_STORAGE_INDEX_NAME,
                                  (uint8_t)(strlen(ASM_MPL_DATA_STORAGE_INDEX_NAME)+1U),
                                  SYSTEMSTRING_ENCODING_ISO_8859_1,
                                  SYSTEMLANG_ISO639_english,
                                  true,
                                  asm_index_name_handle );

    if ( SYSTEM_STATUS_IS_OK(status) )
    {
        status = ASM_COMMON_SESSION_STATUS_OK;
        ASM_LOG_LOW_REPORT_1("Asm Index name handle = %u",asm_index_name_handle);

    }
    else
    {
        status = ASM_COMMON_SESSION_STATUS_FAILURE;
    }

    return status;
}

