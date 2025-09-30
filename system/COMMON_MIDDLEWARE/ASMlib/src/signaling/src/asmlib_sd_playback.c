/*
Copyright (c) NDS Limited 2005
P R O P R I E T A R Y  & C O N F I D E N T I A L
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/**
*
* @file   asmlib_sd_playback.c
*
* @brief Playback thread. Handles fetch data requests to read recorded signaling 
*        data from a data storage.
*
*/
/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <sys/select.h>

/* project include files */
#include "asmlib_sd_playback.h"
#include "asmlib_sd_os_port.h"
#include "asm_debug.h"
#include "asmlib_sd_initerm.h"
#include "asmlib_sd_common.h"
#include "asmlib_fsm.h"
#include "asmlib_sd_record_info.h"
#include "asmlib_mpl_api.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS(expression,stat,new_val) \
    do { \
    if (!(expression)) { \
    ASM_LOG_LOW_REPORT_0("Cancelling fetch!"); \
    stat = (new_val); \
    ASM_JMP_GO_S(expression); \
    } \
    } while(0)


/* fetch request data we get from client (because msg is too small for all the data) */
typedef struct _SD_PLAYBACK_FETCH_REQUEST_DATA
{
    ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest; /* unique handle per one fetch request */
    bool is_set; /* is entry valid */
    bool is_read_by_position; /* is the current fetch request is "by_position" */
    xint64_t requested_position_by_milli_sec; /* in case of "fetch_by_position" request it is set to the requested position */
    ASMLIB_METADATA_INDEX requested_metadata_index; /* in case of "fetch by handle" it is set to the given handle */
    bool is_read_from_disk_on; /* true if forced reading from disk is requested */
    bool is_monitor_on; /* true if we are in a lookahead mode */
    ASMLIB_FETCH_DIRECTION fetch_direction; /* fetch direction: in fetch by handle it can be forward/current/backward, by position - "backward" */
    ASMLIB_SD_FETCH_RETURN_DATA_ORDER fetch_return_data_order; /* in which order to return the data (right(OUT) or left(IN) region first) */
    ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk; /* notification to client on fetch completion */
    ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk; /* listener of client to send him retrieved fetch data (once per OUT and once per IN region) */
    /* the data below is relevant only for fetch_by_handle */
    uint32_t uncompleted_spot_match_id; /* if we are trying to get second side of a spot, it will be set with its match_id,otherwise invalid */
    xint64_t prev_point_time_offset; /* if we are trying to get second side of a spot, it will be set to the first side's time_offset */
    xint64_t prev_point_pts; /* if we are trying to get second side of a spot, it will be set to the first side's pts */
    /* the data below is relevant only for additional fetch request to MPL initiated by sd_playback to determine following region */
    bool is_append_data_found; /* true if we found append point and need to perform additional fetch request to find out next region */
    bool is_bof_data_found; /* true if we found BOF and need to perform additional fetch request to find out next region */
    bool is_bos_data_found; /* true if we found Beginning Of Segment and need to perform additional fetch request to find out next region */
    xint64_t saved_packet_number; /* saved packet_number for one of the above: append, BOF or BOS */
    xint64_t saved_time_offset; /* saved time_offset for one of the above: append, BOF or BOS */
    xint64_t saved_pts; /* saved pts for one of the above: append, BOF or BOS */
    uint32_t saved_gap_match_id; /* saved gap_match_id for one of the above: append, BOF or BOS */
    ASMLIB_METADATA_INDEX saved_metadata_index; /* saved MPL handle for one of the above: append, BOF or BOS */

} SD_PLAYBACK_FETCH_REQUEST_DATA;

typedef struct _SD_PLAYBACK_FETCH_RESULT_DATA
{
    ASMLIB_METADATA_INDEX hNewMetadataIndex; /* MPL handle for the resulted entry */
    uint8_t pSectionData[ASMLIB_SD_MAX_RECORDED_INFO_SIZE]; /* data pre-allocated for MSM to write its data there */
    uint32_t nSectionLength; /* actual data length written to pSectionData by MSM */
    xint64_t nBoundaryPacketNumber; /* packet number of segment boundary, valid only if result status is E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT/E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT */
    xint64_t nBoundaryTimeOffset; /* time offset of segment boundary, valid only if result status is E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT/E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT */
    uint32_t nGapMatchId; /* id that enables to match between two sides of a gap and to differ the gap's "skipped event" from other skipped events */
    uint8_t *p_cursor; /* pointer to pSectionData - used when parsing data */
    uint32_t byteRead; /* number of bytes parsed - used when parsing data */
    ASMLIB_MPL_API_READ_STATUS nReadStatus; /* status sent from MPL indicating how reading from MSM was completed */
    ASMLIB_SD_FETCH_REQUEST_STATUS fetchCompletionStatus; /* final fetch completion status - to be sent to ASM_MAIN */
    SYSTEM_STATUS return_status; /* general return status on fetch completion to ASM_MAIN */
} SD_PLAYBACK_FETCH_RESULT_DATA;

typedef struct _SD_PLAYBACK_ENTRY
{
    /* playback session data */
    ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
    ASM_COMMON_SESSION_HANDLE hSession;
    bool is_session_running;
    bool is_cancelling_fetch;
    bool is_subscription_enabled;
    ASMLIB_FSM_INSTANCE_HANDLE playback_fsm; /* fetch request FSM state */

    /* fetch request details */
    SD_PLAYBACK_FETCH_REQUEST_DATA *fetch_request_details;
    /* fetch resulting data */
    SD_PLAYBACK_FETCH_RESULT_DATA fetch_result_data;

    ASMLIB_SD_MATCH_COUNTER raised_match_counter;

} SD_PLAYBACK_ENTRY;

typedef struct _PLAYBACK_FETCH_CANCEL_DATA
{
    ASM_COMMON_SESSION_HANDLE hSession;
    ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest;

} PLAYBACK_FETCH_CANCEL_DATA;

typedef struct _PLAYBACK_FETCH_REQUEST_DATA
{
    ASM_COMMON_SESSION_HANDLE hSession;
    ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest;
    SD_PLAYBACK_FETCH_REQUEST_DATA *fetch_data;

} PLAYBACK_FETCH_REQUEST_DATA;

typedef struct _PLAYBACK_CHANGE_SESSION_STATE_DATA
{
    ASM_COMMON_SESSION_HANDLE hSession;
    ASMLIB_SD_ASM_SESSION_STATE eSessionState;
} PLAYBACK_CHANGE_SESSION_STATE_DATA;

typedef struct _PLAYBACK_DESTROY_SESSION_DATA
{
    ASM_COMMON_SESSION_HANDLE hSession;

} PLAYBACK_DESTROY_SESSION_DATA;

typedef struct _PLAYBACK_CREATE_SESSION_DATA
{
    ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
    ASM_COMMON_SESSION_HANDLE hSession;
} PLAYBACK_CREATE_SESSION_DATA;

typedef struct _PLAYBACK_FSM_INPUT_DATA
{
    ASM_COMMON_SESSION_HANDLE hSession;
    SD_PLAYBACK_REQUEST_TYPE    eInput;
} PLAYBACK_FSM_INPUT_DATA;

typedef struct _BUFFER_UPDATED_NFY_DATA
{
    ASM_COMMON_SESSION_HANDLE hSession;
} BUFFER_UPDATED_NFY_DATA;

typedef struct _PLAYBACK_CONTROL_MESSAGE
{
    SD_PLAYBACK_CONTROL_MESSAGE_TYPE tag;
    SD_PLAYBACK_NFY_DONE_CB          done_callback;
    union
    {
        PLAYBACK_CREATE_SESSION_DATA    create_session_event;
        PLAYBACK_DESTROY_SESSION_DATA    destroy_session_event;
        PLAYBACK_CHANGE_SESSION_STATE_DATA    change_session_state_event;
        PLAYBACK_FETCH_REQUEST_DATA    fetch_request_event;
        PLAYBACK_FETCH_CANCEL_DATA    fetch_cancel_event;
        PLAYBACK_FSM_INPUT_DATA       fsm_input_data;
        BUFFER_UPDATED_NFY_DATA buffer_updated_event;
    } data;
} PLAYBACK_CONTROL_MESSAGE;

#define SD_PLAYBACK_MAX_FETCH_REQUESTS_PER_SESSION 1u


/*****************************************************************************\
\State machine
\*****************************************************************************/

static ASMLIB_FSM_DEFINITION_HANDLE hAsmFsmDefinition;
static SYSTEM_STATUS SdPlayback_SendInput(const SD_PLAYBACK_ENTRY* pEntry,
                                          SD_PLAYBACK_REQUEST_TYPE fsm_input, bool is_async,bool is_action );

static SYSTEM_STATUS SdPlayback_HandleFSMInput(const PLAYBACK_CONTROL_MESSAGE* msg);

static SYSTEM_STATUS SdPlayback_InitFSM(const SD_PLAYBACK_ENTRY* pEntry);

static SYSTEM_STATUS ASMLIB_SD_Playback_Lock(bool *pbLocked);
static SYSTEM_STATUS ASMLIB_SD_Playback_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus);

static xint64_t SdPlaybackAddPts(const xint64_t* pVar, const xint64_t* pAddPts);
static xint64_t SdPlaybackSubPts(const xint64_t* pVar, const xint64_t* pSubPts);


/* state machine actions */
static void SD_PlaybackFetchRequest(SD_PLAYBACK_ENTRY* pEntry);
static void SD_PlaybackProcessData(SD_PLAYBACK_ENTRY* pEntry);
static void SD_PlaybackFetchComplete(SD_PLAYBACK_ENTRY* pEntry);

/* state machine */
static ASMLIB_FSM_ENTRY ASM_Playback_Fetch[] = {
    ASMLIB_FSM_E(SD_PLAYBACK_ST_IDLE,				/* current state */
    E_SD_PLAYBACK_EV_CANCEL_FETCH,			/* input */
    SD_PLAYBACK_ST_IDLE,			/* new state */
    (ASMLIB_FSM_ACTION)NULL),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_IDLE,				/* current state */
    E_SD_PLAYBACK_EV_NEW_FETCH_REQUEST,	/* input */
    SD_PLAYBACK_ST_WAITING_DATA,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackFetchRequest),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_WAITING_DATA,				/* current state */
    E_SD_PLAYBACK_EV_CANCEL_FETCH,				/* input */
    SD_PLAYBACK_ST_IDLE,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackFetchComplete),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_WAITING_DATA,				/* current state */
    E_SD_PLAYBACK_EV_DATA_BUFFER_UPDATED,				/* input */
    SD_PLAYBACK_ST_WAITING_DATA,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackFetchRequest),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_WAITING_DATA,				/* current state */
    E_SD_PLAYBACK_EV_DATA_RECIEVED,				/* input */
    SD_PLAYBACK_ST_PROCESSING_DATA,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackProcessData),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_WAITING_DATA,				/* current state */
    E_SD_PLAYBACK_EV_NO_DATA_AVAILABLE_COMPLETE,				/* input */
    SD_PLAYBACK_ST_IDLE,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackFetchComplete),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_PROCESSING_DATA,				/* current state */
    E_SD_PLAYBACK_EV_CANCEL_FETCH,				/* input */
    SD_PLAYBACK_ST_IDLE,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackFetchComplete),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_PROCESSING_DATA,				/* current state */
    E_SD_PLAYBACK_EV_FETCH_DONE,				/* input */
    SD_PLAYBACK_ST_IDLE,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackFetchComplete),		/* action */

    ASMLIB_FSM_E(SD_PLAYBACK_ST_PROCESSING_DATA,/* current state */
    E_SD_PLAYBACK_EV_NEW_FETCH_REQUEST,	/* input */
    SD_PLAYBACK_ST_WAITING_DATA,				/* new state */
    (ASMLIB_FSM_ACTION)SD_PlaybackFetchRequest),		/* action */

};

/*****************************************************************************\
\Constants
\*****************************************************************************/

sem_t      SdPlaybackQSem;
sem_t     SdPlaybackThreadSem;
static SD_QUEUE_HANDLE           SdPlaybackQHandle;
static SYSTEMUTIL_CTX_Context		SdPlaybackContextHandle;
static SYSTEMUTIL_THR_Thread_t		SdPlaybackThread;
static SYSTEMUTIL_THR_Mutex_t 		ASMLIB_SD_Playback_Mutex;

static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static MEMMAN_API_Allocator* DsdPlaybackListAllocator = NULL;
static MEMMAN_API_Allocator* DsdFetchDataListAllocator = NULL;
static uint32_t sd_max_playbacks = 0U;

static SD_PLAYBACK_ENTRY *SdPlaybackList; 
static SD_PLAYBACK_FETCH_REQUEST_DATA *fetch_data_pool;

ASMLIB_SD_FETCH_REQUEST_HANDLE fetchRequestCounter; 
ASMLIB_SD_MATCH_COUNTER playbackMatchCounter;

ASM_DEFINE_LOGGING_ID


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static void *SdPlaybackThreadMain(void  *p_user_data);

static SD_PLAYBACK_ENTRY* SdGetFreePlaybackEntry(void);
static void SdCleanPlaybackEntry(SD_PLAYBACK_ENTRY* pEntry);

static SYSTEM_STATUS HandleOpenSession(
                                       ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
                                       ASM_COMMON_SESSION_HANDLE hSession);

static SYSTEM_STATUS HandleCloseSession(
                                        ASM_COMMON_SESSION_HANDLE hSession);

static SYSTEM_STATUS HandleChangeSessionState(
    ASM_COMMON_SESSION_HANDLE hSession,
    ASMLIB_SD_ASM_SESSION_STATE eSessionState);

static void    HandlePlaybackTerm(
                                  bool                    *p_is_running);

static SD_PLAYBACK_FETCH_REQUEST_DATA* SdGetFreeFetchEntry(void);
static SD_PLAYBACK_ENTRY* SdFindPlaybackEntryByFetchRequest(const ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest);
static SD_PLAYBACK_ENTRY* SdFindPlaybackEntryBySession(const ASM_COMMON_SESSION_HANDLE hSession);
static void SdCleanFetchRequestData(SD_PLAYBACK_FETCH_REQUEST_DATA* pFetchRequest);
static void SdCleanFetchResultData(SD_PLAYBACK_FETCH_RESULT_DATA* pFetchResultData);
static SYSTEM_STATUS SdPlaybackParseUchar(
    SD_PLAYBACK_ENTRY *pEntry, 
    uint8_t *p_one_uchar);
static SYSTEM_STATUS SdPlaybackParseUlong(
    SD_PLAYBACK_ENTRY *pEntry, 
    uint32_t *p_one_ulong);
static SYSTEM_STATUS SdPlaybackParseXI64(
    SD_PLAYBACK_ENTRY *pEntry, 
    xint64_t *p_one_xi64);
/*static SYSTEM_STATUS SdPlaybackParseUshort(
SD_PLAYBACK_ENTRY *pEntry, 
uint16_t *p_one_ushort);*/
static SYSTEM_STATUS SdPlaybackMoveCurser(
    SD_PLAYBACK_ENTRY *pEntry, 
    int n);
static SYSTEM_STATUS HandleFetchRequest(ASM_COMMON_SESSION_HANDLE hSession,
                                        SD_PLAYBACK_FETCH_REQUEST_DATA *fetch_data);




/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_PLAYBACK_Init()
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t  i      = 0u;
    ASMLIB_FSM_DEFINITION_INFO fsm_info;


    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_Init");

    ASM_LOG_LOW_REPORT_0("SD_PLAYBACK_Init start.");

    fetchRequestCounter=0u;
    playbackMatchCounter=0u;

    DsdMemoryPool = GetDsdMemoryPoolHandle();
    sd_max_playbacks = SD_GetMaxAsmlibPlaybackSessionsInSharedSession()*SD_GetMaxAsmlibSharedSessions();
    ASM_LOG_LOW_REPORT_3("sd_max_playbacks=%d MaxAsmlibPlaybackSessionsInSharedSession=%d,MaxAsmlibSharedSessions=%d",
        sd_max_playbacks,
        SD_GetMaxAsmlibPlaybackSessionsInSharedSession(),
        SD_GetMaxAsmlibSharedSessions());
    status = ASMLIB_FSM_Init(DsdMemoryPool);
    ASM_ERR_OK_GO(status);

    /* initialize FSM definition info structure */
    fsm_info.entries = ASM_Playback_Fetch;
    fsm_info.num_entries = (uint16_t) NELEMENTS(ASM_Playback_Fetch);
    fsm_info.timeouts = NULL;
    fsm_info.num_timeouts = 0u;

    status = ASMLIB_FSM_CreateDefinition (&fsm_info, &hAsmFsmDefinition);
    ASM_ERR_OK_GO(status); 

    DsdPlaybackListAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_PLAYBACK_ENTRY)))/* elemSize */,
        sd_max_playbacks/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

    DsdFetchDataListAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_PLAYBACK_FETCH_REQUEST_DATA)))/* elemSize */,
        (sd_max_playbacks*SD_PLAYBACK_MAX_FETCH_REQUESTS_PER_SESSION)/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);


    if(DsdFetchDataListAllocator == NULL)
    {
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }
    fetch_data_pool = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdFetchDataListAllocator);
    if(fetch_data_pool == NULL)
    {
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }
    for (i = 0u; i < (sd_max_playbacks*SD_PLAYBACK_MAX_FETCH_REQUESTS_PER_SESSION); i++)
    {
        SdCleanFetchRequestData(&(fetch_data_pool[i]));
    }

    if(DsdPlaybackListAllocator == NULL)
    {
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }
    SdPlaybackList = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdPlaybackListAllocator);
    if(SdPlaybackList == NULL)
    {
        status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        ASM_ERR_OK_GO(status);
    }

    for (i = 0u; i < sd_max_playbacks; i++)
    {
        SdCleanPlaybackEntry(&(SdPlaybackList[i]));
        SdPlaybackList[i].playback_fsm = ASMLIB_FSM_ILLEGAL_INSTANCE_HANDLE;
        status = SdPlayback_InitFSM(&(SdPlaybackList[i]));
        ASM_ERR_OK_GO(status);
    }

    status=SD_OS_PORT_CreateSemaphore(&SdPlaybackQSem, 1u);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* lock the semaphore so that the background thread will block until the
    PlaybackThreadMsgQhandle is valid */
    status=SD_OS_PORT_CreateSemaphore(&SdPlaybackThreadSem, 1u);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    ASM_LOG_LOW_REPORT_0("Aquiring SdPlaybackThreadSem");
    status=SD_OS_PORT_AcquireSemaphore(&SdPlaybackThreadSem);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* Create the SD Reactor's thread */
    status = SD_OS_PORT_CreateThread(
        "DSD_PLAYBACK_THREAD",
        SdPlaybackThreadMain,
        E_SD_OS_PORT_THREAD_TYPE_PLAYBACK,
        sizeof(PLAYBACK_CONTROL_MESSAGE),
        &SdPlaybackQHandle,
        &SdPlaybackContextHandle,
        &SdPlaybackThread);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_LOG_LOW_REPORT_0("Releasing SdPlaybackThreadSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdPlaybackThreadSem);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_MutexInit(&ASMLIB_SD_Playback_Mutex, NULL, SdPlaybackContextHandle);
    ASM_ERR_OK_GO(status);

    /* this call will block until thread is up */
    SD_INITERM_ThreadCreated("sd_playback_thread");

    ASM_EXIT_POINT
        return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PLAYBACK_Term()
{
    SYSTEM_STATUS         status = ASM_COMMON_STATUS_OK;
    PLAYBACK_CONTROL_MESSAGE msg;
    void* playback_thread_return;

    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_Term");

    ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = E_SD_PLAYBACK_TERM_CONTROL_MESSAGE;

    status = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
        (void *)&msg,
        sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_MutexDestroy(&ASMLIB_SD_Playback_Mutex);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_1("SYSTEMUTIL_THR_MutexDestroy finished with status = 0x%x", status);
    }

    /*join thread will callling thread in order to release memory pool*/
    status = SYSTEMUTIL_THR_Join(&SdPlaybackThread, &playback_thread_return);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    /* delete context */
    status = SYSTEMUTIL_CTX_ContextDestroy(SdPlaybackContextHandle);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_EXIT_POINT
        return status;
}


SYSTEM_STATUS SD_PLAYBACK_OpenSession(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
                                      ASM_COMMON_SESSION_HANDLE hSession,
                                      SD_PLAYBACK_NFY_DONE_CB done_callback)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    PLAYBACK_CONTROL_MESSAGE msg;

    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_OpenSession");

    ASM_LOG_LOW_REPORT_2("Start. hSession=%d hSharedSession=%d ",hSession,hSharedSession);

    msg.tag = E_SD_PLAYBACK_CREATE_SESSION_CONTROL_MESSAGE;

    msg.data.create_session_event.hSession = hSession;
    msg.data.create_session_event.hSharedSession = hSharedSession;

    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
        (void *)&msg,
        sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_EXIT_POINT
        return status;
}


SYSTEM_STATUS SD_PLAYBACK_CloseSession(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
                                       ASM_COMMON_SESSION_HANDLE hSession,
                                       SD_PLAYBACK_NFY_DONE_CB done_callback)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    PLAYBACK_CONTROL_MESSAGE msg;

    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_CloseSession");

    ASM_LOG_LOW_REPORT_1("Start. hSession=%d", hSession);

    msg.tag = E_SD_PLAYBACK_DESTROY_SESSION_CONTROL_MESSAGE;

    msg.data.destroy_session_event.hSession = hSession;

    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
        (void *)&msg,
        sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_EXIT_POINT
        return status;
}

SYSTEM_STATUS SD_PLAYBACK_ChangeSessionState(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
                                             ASM_COMMON_SESSION_HANDLE hSession,
                                             ASMLIB_SD_ASM_SESSION_STATE eSessionState,
                                             SD_PLAYBACK_NFY_DONE_CB done_callback)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    PLAYBACK_CONTROL_MESSAGE msg;

    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_ChangeSessionState");

    ASM_LOG_LOW_REPORT_2("Start. hSession=%d eSessionState=%d ",
        hSession,
        eSessionState);

    msg.tag = E_SD_PLAYBACK_CHANGE_SESSION_STATE_CONTROL_MESSAGE;

    msg.data.change_session_state_event.hSession = hSession;
    msg.data.change_session_state_event.eSessionState = eSessionState;

    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
        (void *)&msg,
        sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_EXIT_POINT
        return status;
}

SYSTEM_STATUS SD_PLAYBACK_FetchDataAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
                                              xint64_t				requested_position_by_milli_sec,
                                              bool isForceReadFromDisk,
                                              bool isMonitorOn,
                                              ASMLIB_SD_FETCH_RETURN_DATA_ORDER eReturnedDataOrder,
                                              ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk,
                                              ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk,
                                              SD_PLAYBACK_NFY_DONE_CB done_callback,
                                              ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
    PLAYBACK_CONTROL_MESSAGE msg;
    /* single fetch at a time (because only one simultaneous playback ) */
    SD_PLAYBACK_FETCH_REQUEST_DATA *pFetchData=NULL;

    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_FetchDataAtPosition");

    ASM_LOG_LOW_REPORT_5("Start. hSession=%d requested_position_by_milli_sec=(%ld %lu) isMonitorOn=%d eReturnedDataOrder=%d",hSession,
        SD_XI64Hi(&requested_position_by_milli_sec), SD_XI64Low(&requested_position_by_milli_sec),
        isMonitorOn, 
        eReturnedDataOrder);

    ASM_ERR_CHECK_RAISE((hRequest!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    pFetchData=SdGetFreeFetchEntry();
    ASM_ERR_AB(pFetchData);

    pFetchData->is_set=true;
    pFetchData->completeClbk = completeClbk;
    pFetchData->dataNfyClbk = dataNfyClbk;
    pFetchData->fetch_direction = E_ASMLIB_FETCH_DIRECTION_CURRENT;
    pFetchData->fetch_return_data_order = eReturnedDataOrder;
    pFetchData->is_monitor_on = isMonitorOn;
    pFetchData->is_read_from_disk_on = isForceReadFromDisk;
    pFetchData->requested_position_by_milli_sec = requested_position_by_milli_sec;
    pFetchData->is_read_by_position = true;
    pFetchData->requested_metadata_index = ASMLIB_METADATA_INDEX_INVALID;
    pFetchData->is_append_data_found=false;
    pFetchData->is_bof_data_found=false;
    pFetchData->is_bos_data_found=false;
    pFetchData->uncompleted_spot_match_id = ASMLIB_SD_MATCH_ID_INVALID;

    msg.tag = E_SD_PLAYBACK_FETCH_REQUEST_CONTROL_MESSAGE;
    msg.data.fetch_request_event.fetch_data = pFetchData;
    msg.data.fetch_request_event.hSession = hSession;
    msg.data.fetch_request_event.hRequest = hRequest;
    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
        (void *)&msg,
        sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_EXIT_POINT

        return status;

}

SYSTEM_STATUS SD_PLAYBACK_FetchDataByHandle(ASM_COMMON_SESSION_HANDLE hSession,
                                            ASMLIB_METADATA_INDEX hMetadataIndex,
                                            ASMLIB_FETCH_DIRECTION eFetchDirection,
                                            bool isForceReadFromDisk,
                                            bool isMonitorOn,
                                            uint32_t uncompleted_spot_match_id,
                                            xint64_t prev_point_time_offset,
                                            xint64_t prev_point_pts,
                                            ASMLIB_SD_FETCH_RETURN_DATA_ORDER eReturnedDataOrder,
                                            ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk,
                                            ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk,
                                            SD_PLAYBACK_NFY_DONE_CB done_callback,
                                            ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
    PLAYBACK_CONTROL_MESSAGE msg;
    /* single fetch at a time (because only one simultaneous playback ) */
    SD_PLAYBACK_FETCH_REQUEST_DATA *pFetchData=NULL;

    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_FetchDataByHandle");

    ASM_LOG_LOW_REPORT_6("Start. hSession=%d hMetadataIndex=%u isMonitorOn=%d eFetchDirection=%d eReturnedDataOrder=%d isForceReadFromDisk=%d",
        hSession,
        hMetadataIndex,
        isMonitorOn, 
        eFetchDirection,
        eReturnedDataOrder,
        isForceReadFromDisk);
    ASM_LOG_LOW_REPORT_5("uncompleted_spot_match_id=%u prev_point_time_offset=(%d,%u) prev_pts(%d,%u)",
        uncompleted_spot_match_id,
        xint64_t_high(&prev_point_time_offset),
        xint64_t_low(&prev_point_time_offset),
        xint64_t_high(&prev_point_pts),
        xint64_t_low(&prev_point_pts));

    ASM_ERR_CHECK_RAISE((hRequest!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    pFetchData=SdGetFreeFetchEntry();
    ASM_ERR_AB(pFetchData);

    pFetchData->is_set=true;
    pFetchData->completeClbk = completeClbk;
    pFetchData->dataNfyClbk = dataNfyClbk;
    pFetchData->fetch_direction = eFetchDirection;
    pFetchData->fetch_return_data_order = eReturnedDataOrder;
    pFetchData->is_monitor_on = isMonitorOn;
    pFetchData->is_read_from_disk_on = isForceReadFromDisk;
    pFetchData->requested_position_by_milli_sec = 0;
    pFetchData->is_read_by_position = false;
    pFetchData->requested_metadata_index = hMetadataIndex;
    pFetchData->uncompleted_spot_match_id = uncompleted_spot_match_id;
    pFetchData->prev_point_time_offset = prev_point_time_offset;
    pFetchData->prev_point_pts = prev_point_pts;
    pFetchData->is_append_data_found=false;
    pFetchData->is_bof_data_found=false;
    pFetchData->is_bos_data_found=false;
    pFetchData->saved_pts=i64zero;
    pFetchData->saved_packet_number=i64zero;
    pFetchData->saved_time_offset=i64zero;
    pFetchData->saved_gap_match_id=i64zero;


    msg.tag = E_SD_PLAYBACK_FETCH_REQUEST_CONTROL_MESSAGE;
    msg.data.fetch_request_event.fetch_data = pFetchData;
    msg.data.fetch_request_event.hSession = hSession;
    msg.data.fetch_request_event.hRequest = hRequest;
    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
        (void *)&msg,
        sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_EXIT_POINT

        return status;

}

SYSTEM_STATUS SD_PLAYBACK_FetchCancel(ASM_COMMON_SESSION_HANDLE hSession,
                                      ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    SD_PLAYBACK_ENTRY* pEntry;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("SD_PLAYBACK_FetchCancel");

    ASM_LOG_LOW_REPORT_2("Start. hSession=%d hRequest=%u",
        hSession,
        hRequest);

    status = ASMLIB_SD_Playback_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    pEntry = SdFindPlaybackEntryByFetchRequest(hRequest);
    if(pEntry)
    {
        ASM_ERR_AB(hSession==pEntry->hSession);
        /* tbd - not locking pEntry because no scenarios that two threads approach simul.*/
        if (pEntry->fetch_request_details) 
        {
            pEntry->is_cancelling_fetch = true;
            /* async. */
            status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_CANCEL_FETCH, true,false);
            ASM_ERR_OK_GO(status);
        }
    }
    else
    {
        ASM_LOG_LOW_REPORT_1("Request=%d not exists!",hRequest);
    }


    ASM_EXIT_POINT

        (void)ASMLIB_SD_Playback_Unlock(&bLocked, &lock_status);
    ASM_LOG_FN_EXIT(lock_status);

    return status;


}


/*****************************************************************************/
/** Private Functions                                                        */
/*****************************************************************************/

static void ASMLIB_SD_PLAYBACK_BufferUpdatedNfy(void *cookie)
{
    /* is registered to callbacks when SD Playback session is opened */
    /* is called in MSM thread */
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    PLAYBACK_CONTROL_MESSAGE msg;

    DIAG_DECLARE_FUNCTION("ASMLIB_SD_PLAYBACK_BufferUpdatedNfy");

    /* change context to playback, then handle it in HandleBufferUpdated */
    msg.tag = E_SD_PLAYBACK_DATA_BUFFER_UPDATED_CONTROL_MESSAGE;
    msg.data.buffer_updated_event.hSession = (ASM_COMMON_SESSION_HANDLE)cookie; /*lint !e923 expose general data type to enable generic cookie */

    status = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
        (void *)&msg,
        sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    ASM_EXIT_POINT

        return;

}

static void HandleBufferUpdatedNfy(ASM_COMMON_SESSION_HANDLE hSession)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SD_PLAYBACK_ENTRY* pEntry;

    DIAG_DECLARE_FUNCTION("HandleBufferUpdatedNfy");

    pEntry = SdFindPlaybackEntryBySession(hSession);
    if(pEntry)
    {
        if (pEntry->fetch_request_details) 
        {
            if ((pEntry->is_cancelling_fetch==false) && (pEntry->fetch_request_details->is_monitor_on==true)) 
            {
                ASM_LOG_LOW_REPORT_1("Sending update for hSession=%d",
                    hSession);
                /* sync. */
                status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_DATA_BUFFER_UPDATED, false,false);
                ASM_ERR_OK_GO(status);
            }	
            else
            {
                ASM_LOG_LOW_REPORT_3("No need for update: hSession=%d is_cancel=%d is_monitor=%d",
                    hSession,
                    pEntry->is_cancelling_fetch,
                    pEntry->fetch_request_details->is_monitor_on);
            }
        }
        else
        {
            ASM_LOG_LOW_REPORT_1("hSession=%d doesnt have active fetch",hSession);
        }
    }
    else
    {
        ASM_LOG_LOW_REPORT_1("hSession=%d not exists!",hSession);
    }

    ASM_EXIT_POINT

        return;

}


static void SD_PlaybackFetchRequest(SD_PLAYBACK_ENTRY* pEntry)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SD_PlaybackFetchRequest");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_AB(pEntry!=NULL);
    ASM_ERR_AB(pEntry->fetch_request_details!=NULL);
    ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);

    pEntry->fetch_result_data.fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL;
    pEntry->fetch_result_data.nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_OK;

    if (pEntry->fetch_request_details->is_read_by_position) 
    {
        ASM_LOG_MIL_DYNAMIC_READ_SPLICE_INFO_UPDATE(pEntry->hSession);
        status=ASMLIB_MPL_API_FetchDataAtPosition(pEntry->hSession,
            pEntry->fetch_request_details->requested_position_by_milli_sec,
            pEntry->fetch_request_details->is_read_from_disk_on,
            &pEntry->fetch_result_data.nReadStatus,
            &pEntry->fetch_result_data.hNewMetadataIndex,
            pEntry->fetch_result_data.pSectionData, 
            &pEntry->fetch_result_data.nSectionLength,
            &pEntry->fetch_result_data.nBoundaryPacketNumber,
            &pEntry->fetch_result_data.nBoundaryTimeOffset,
            &pEntry->fetch_result_data.nGapMatchId,
            pEntry->is_subscription_enabled);
    }
    else
    {
        ASM_LOG_MIL_DYNAMIC_READ_SPLICE_INFO_UPDATE(pEntry->hSession);
        status=ASMLIB_MPL_API_FetchDataByHandle(pEntry->hSession,
            pEntry->fetch_request_details->requested_metadata_index,
            pEntry->fetch_request_details->fetch_direction,
            pEntry->fetch_request_details->is_read_from_disk_on,
            &pEntry->fetch_result_data.nReadStatus,
            &pEntry->fetch_result_data.hNewMetadataIndex,
            pEntry->fetch_result_data.pSectionData, 
            &pEntry->fetch_result_data.nSectionLength,
            &pEntry->fetch_result_data.nBoundaryPacketNumber,
            &pEntry->fetch_result_data.nBoundaryTimeOffset,
            &pEntry->fetch_result_data.nGapMatchId,
            pEntry->is_subscription_enabled);
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_1("status is %x",status);
    }

    ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);

    switch(pEntry->fetch_result_data.nReadStatus) 
    {
        case E_ASMLIB_MPL_API_READ_STATUS_POSITION_OUT_OF_BOUNDS:
        case E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_IN_BUFFER:
            if (!pEntry->fetch_request_details->is_monitor_on) 
            {
                /* return "no_data" to client */
                ASM_LOG_LOW_REPORT_1("Got nReadStatus=%d returns E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE.",pEntry->fetch_result_data.nReadStatus);
                pEntry->fetch_result_data.nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE;
                status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_DATA_RECIEVED, true,false);
                ASM_ERR_OK_GO(status);
            }
            else
            {
                ASM_LOG_LOW_REPORT_0("Data not in buffer. Continue to monitor.");
            }
            break;
        case E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE:
            /* return "no_data" to client */
            status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_DATA_RECIEVED, true,false);
            ASM_ERR_OK_GO(status);

            break;
        case E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE:
        case E_ASMLIB_MPL_API_READ_STATUS_END_OF_FILE:
        case E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT:
        case E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT:
            /* generate EOF/BOF and send to client */
            status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_DATA_RECIEVED, true,false);
            ASM_ERR_OK_GO(status);
            break;
        case E_ASMLIB_MPL_API_READ_STATUS_OK:
            /* go to process recieved data */
            status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_DATA_RECIEVED, true,false);
            ASM_ERR_OK_GO(status);
            break;
        default:
            /* other error reading data */
            pEntry->fetch_result_data.fetchCompletionStatus = E_ASMLIB_SD_FETCH_REQUEST_STATUS_ERROR;
            status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_NO_DATA_AVAILABLE_COMPLETE, true,false);
            ASM_ERR_OK_GO(status);
            break;
    }

    ASM_EXIT_POINT

        if ((pEntry!= NULL)&&(pEntry->fetch_result_data.fetchCompletionStatus==E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED)) 
        {
            /* sync. call */
            status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_CANCEL_FETCH, false,true);
            ASM_ERR_OK_GO(status);
        }

        ASM_LOG_FN_EXIT(status);

        return;

}

static SYSTEM_STATUS SdParseDataHeader(SD_PLAYBACK_ENTRY* pEntry,uint32_t *data_format,uint32_t *rsi_mask,uint32_t *data_len,uint32_t *header_len)
{
    SYSTEM_STATUS stat=ASM_COMMON_SESSION_STATUS_OK;
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;
    uint32_t version=0u; 

    DIAG_DECLARE_FUNCTION("SdParseDataHeader");
    ASM_LOG_FN_ENTRY();

    *header_len=12u;/*4version+4data_format_tag+4data_len)*/

    /* Minimal stored size must be at least:
    * header_size=4+4+4 (version+data_fromat_tag+data_len)
    * RSI:
    * data_size=4(rsi_mask)+4(data_tag)+4(data_len)+sizeof(ASMLIB_SD_RECORD_INDEX_EVENT)+4(data_tag)+4(data_len)+4(match_id)
    * APPEND:
    * data_size=8(packet_number)+8(time_offset)=16
    */
    *data_len=0u;
    ASM_LOG_LOW_REPORT_1("nSectionLength=%d",pEntry->fetch_result_data.nSectionLength);
    ASM_ERR_AB(pEntry->fetch_result_data.nSectionLength>=(12u)/* header */);

    pEntry->fetch_result_data.p_cursor = &(pEntry->fetch_result_data.pSectionData[0u]);
    pEntry->fetch_result_data.byteRead = 0u;

    /* read version, check validity */
    stat = SdPlaybackParseUlong(pEntry, &version); 
    ASM_LOG_LOW_REPORT_1("version=%u",version);
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_ERR_AB(version==ASMLIB_SD_RECORD_FORMAT_VERSION);

    /* read data_format_tag, check validity */
    stat = SdPlaybackParseUlong(pEntry, data_format); 
    ASM_LOG_LOW_REPORT_1("data_format_tag=%u",*data_format);
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_ERR_AB((*data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND) || (*data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI));

    /* read length */
    stat = SdPlaybackParseUlong(pEntry, data_len); 
    ASM_LOG_LOW_REPORT_1("data_len=%u",*data_len);
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_ERR_AB(pEntry->fetch_result_data.nSectionLength==(*data_len+*header_len));

    ASM_LOG_LOW_REPORT_1("Got this signal buffer from MSM with bytes=%d:",*data_len);
    ASMLIB_SD_DEBUG_PRINT_BUFFER(pEntry->fetch_result_data.p_cursor, *data_len, 1024u, HIGH_REPORT)/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */

    if (*data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI) 
    {
        /* read mask */
        stat = SdPlaybackParseUlong(pEntry, rsi_mask); 
        ASM_LOG_LOW_REPORT_1("RSI_FROMAT: rsi_mask=%u",*rsi_mask);
        ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

        /* if no data, update status as "no_data_available" */
        ASM_ERR_AB((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX)>0u);
        ASM_ERR_AB(((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u) || ((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u));	
    }

    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

    ASM_LOG_FN_EXIT(return_status);

    return return_status;
}

static SYSTEM_STATUS SdParseData(SD_PLAYBACK_ENTRY* pEntry,uint32_t data_format,uint32_t data_len,uint32_t *data_actually_read_rsi_mask,ASMLIB_SD_INDEX_EVENT *index_event,ASMLIB_SD_SPLICE_EVENT *splice_event,ASMLIB_SD_RULES_EVENT *rules_event,ASMLIB_SD_MATCH_ID *in_match_id,ASMLIB_SD_MATCH_ID *out_match_id)
{
    SYSTEM_STATUS stat=ASM_COMMON_SESSION_STATUS_OK;
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;
    xint64_t duration_in_pts=i64zero;
    xint64_t asmlibPtsInMilliSecond=i64zero;
    xint64_t asmlibMaxPtsValue=i64zero;
    uint32_t data_field_tag=0u;
    uint32_t data_field_len=0u;
    uint8_t splice_point_type=0u;

    DIAG_DECLARE_FUNCTION("SdParseData");
    ASM_LOG_FN_ENTRY();

    asmlibPtsInMilliSecond=SD_GetAsmlibPtsInMilliSecond();
    asmlibMaxPtsValue=SD_GetAsmlibMaxPtsValue();

    /* parse the data */
    ASM_ERR_AB((data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND) || (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI));
    if (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND) 
    {
        ASM_LOG_LOW_REPORT_0("E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND found");
        /* read the append data */
        /* read packet_number and time_offset */
        stat = SdPlaybackParseXI64(pEntry, &(index_event->rap_before_splice.packet_number));
        ASM_LOG_LOW_REPORT_1("packet_number=%s",SD_XI64ToChar(&(index_event->rap_before_splice.packet_number)));
        ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

        stat = SdPlaybackParseXI64(pEntry, &(index_event->rap_before_splice.time_offset));
        ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
        ASM_LOG_LOW_REPORT_1("time_offset=%s",SD_XI64ToChar(&(index_event->rap_before_splice.time_offset)));

        /* calculate PTS value*/
        if (!pEntry->fetch_request_details->is_read_by_position && 
            (pEntry->fetch_request_details->uncompleted_spot_match_id!=ASMLIB_SD_MATCH_ID_INVALID))
        {
            ASM_LOG_LOW_REPORT_10("Calculates PTS for Append.prev_point_time_offset=(%d,%u) prev_pts(%d,%u) time_offset=(%d,%u) asmlibPtsInMilliSecond=(%d,%u) asmlibMaxPtsValue=(%d,%u)",
                xint64_t_high(&(pEntry->fetch_request_details->prev_point_time_offset)),
                xint64_t_low(&(pEntry->fetch_request_details->prev_point_time_offset)),
                xint64_t_high(&(pEntry->fetch_request_details->prev_point_pts)),
                xint64_t_low(&(pEntry->fetch_request_details->prev_point_pts)),
                xint64_t_high(&(index_event->rap_before_splice.time_offset)),
                xint64_t_low(&(index_event->rap_before_splice.time_offset)),
                xint64_t_high(&asmlibPtsInMilliSecond),
                xint64_t_low(&asmlibPtsInMilliSecond),
                xint64_t_high(&asmlibMaxPtsValue),
                xint64_t_low(&asmlibMaxPtsValue));
            if (pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_FORWARD/*is_in_point_expected*/)
            {
                /* current > prev */

                /* difference(duration) in milli */
                duration_in_pts = xint64_t_sub(&index_event->rap_before_splice.time_offset/*Append-IN*/,
                    &pEntry->fetch_request_details->prev_point_time_offset/*prev_time_offset*/);
                /* duration in PTS units */
                duration_in_pts = xint64_t_mult(&duration_in_pts,&asmlibPtsInMilliSecond); /* now in pts */

                /* calculate Append point PTS */
                index_event->rap_before_splice.pts=SdPlaybackAddPts(&pEntry->fetch_request_details->prev_point_pts/*prev_pts*/,&duration_in_pts);

                ASM_LOG_LOW_REPORT_4("Calculated PTS for Append point=(%d,%u) duration_in_pts=(%d,%u)",
                    xint64_t_high(&index_event->rap_before_splice.pts),
                    xint64_t_low(&index_event->rap_before_splice.pts),
                    xint64_t_high(&duration_in_pts),
                    xint64_t_low(&duration_in_pts));

            }
            else if (pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD/*is_out_point_expected*/)
            {
                /* prev > current */

                /* difference(duration) in milli */
                duration_in_pts = xint64_t_sub(&pEntry->fetch_request_details->prev_point_time_offset,&index_event->rap_before_splice.time_offset);
                /* duration in PTS units */
                duration_in_pts = xint64_t_mult(&duration_in_pts,&asmlibPtsInMilliSecond); /* now in pts */

                /* calculate Append point PTS */
                index_event->rap_before_splice.pts=SdPlaybackSubPts(&pEntry->fetch_request_details->prev_point_pts/*prev_pts*/,&duration_in_pts);

                ASM_LOG_LOW_REPORT_4("Calculated PTS for Append point=(%d,%u) duration_in_pts=(%d,%u)",
                    xint64_t_high(&index_event->rap_before_splice.pts),
                    xint64_t_low(&index_event->rap_before_splice.pts),
                    xint64_t_high(&duration_in_pts),
                    xint64_t_low(&duration_in_pts));
            }
            else
            {
                ASM_LOG_LOW_REPORT_0("Current direction! sets PTS=0.");
                index_event->rap_before_splice.pts=i64zero;
            }
        }
        else
        {
            index_event->rap_before_splice.pts=i64zero;
        }

        ASM_LOG_LOW_REPORT_4("Calculated PTS for Append=(%d,%u) packet_num=(%d,%u)",
            xint64_t_high(&index_event->rap_before_splice.pts),
            xint64_t_low(&index_event->rap_before_splice.pts),
            xint64_t_high(&(index_event->rap_before_splice.packet_number)),
            xint64_t_low(&(index_event->rap_before_splice.packet_number)));
        ASM_LOG_LOW_REPORT_7("Got append point. time_offset=(%d,%u) pts=(%d,%u) prev_point_time=(%d,%u) uncompleted_match_id=%u",
            xint64_t_high(&(index_event->rap_before_splice.time_offset)),
            xint64_t_low(&(index_event->rap_before_splice.time_offset)),
            xint64_t_high(&(pEntry->fetch_request_details->prev_point_time_offset)),
            xint64_t_low(&(pEntry->fetch_request_details->prev_point_time_offset)),
            xint64_t_high(&(pEntry->fetch_request_details->prev_point_pts)),
            xint64_t_low(&(pEntry->fetch_request_details->prev_point_pts)),
            pEntry->fetch_request_details->uncompleted_spot_match_id);

        (*data_actually_read_rsi_mask) |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;

    }
    else /* data_format==E_ASMLIB_SD_DATA_FORMAT_TAG_RSI */
    {
        ASM_LOG_LOW_REPORT_0("E_ASMLIB_SD_DATA_FORMAT_TAG_RSI found");
        while (pEntry->fetch_result_data.byteRead<(data_len)) 
        {
            /* read data_field_tag, data_field_len */
            stat = SdPlaybackParseUlong(pEntry, &data_field_tag); 
            ASM_LOG_LOW_REPORT_1("data_field_tag=%u",data_field_tag);
            ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
            stat = SdPlaybackParseUlong(pEntry, &data_field_len); 
            ASM_LOG_LOW_REPORT_1("data_field_len=%u",data_field_len);
            ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
            switch(data_field_tag) 
            {
            case E_ASMLIB_SD_RSI_TAG_INDEX:
                ASM_ERR_AB(data_field_len==24u);
                /* read index - should be present always */
                stat = SdPlaybackParseXI64(pEntry, &(index_event->rap_before_splice.pts));
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
                ASM_LOG_LOW_REPORT_1("Index PTS=%s",SD_XI64ToChar(&index_event->rap_before_splice.pts));

                stat = SdPlaybackParseXI64(pEntry, &(index_event->rap_before_splice.packet_number));
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
                ASM_LOG_LOW_REPORT_1("Index packet_number=%s",SD_XI64ToChar(&index_event->rap_before_splice.packet_number));

                stat = SdPlaybackParseXI64(pEntry, &(index_event->rap_before_splice.time_offset));
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
                ASM_LOG_LOW_REPORT_1("Index time_offset=%s",SD_XI64ToChar(&index_event->rap_before_splice.time_offset));
                (*data_actually_read_rsi_mask) |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;
                break;
            case E_ASMLIB_SD_RSI_TAG_MATCH_ID_IN:
                /* read in_match_id, if there */
                ASM_ERR_AB(data_field_len==4u);
                stat = SdPlaybackParseUlong(pEntry, in_match_id); 
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
                (*data_actually_read_rsi_mask) |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN;
                ASM_LOG_LOW_REPORT_1("in_match_id=%d",*in_match_id);
                break;
            case E_ASMLIB_SD_RSI_TAG_MATCH_ID_OUT:
                /* read out_match_id, if there */
                ASM_ERR_AB(data_field_len==4u);
                stat = SdPlaybackParseUlong(pEntry, out_match_id); 
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
                (*data_actually_read_rsi_mask) |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT;
                ASM_LOG_LOW_REPORT_1("out_match_id=%d",*out_match_id);
                break;
            case E_ASMLIB_SD_RSI_TAG_SPLICE:
                ASM_ERR_AB(data_field_len==((1u+8u)+8u));
                /* read splice */
                ASM_LOG_LOW_REPORT_0("Printing splice section:");
                ASMLIB_SD_DEBUG_PRINT_BUFFER(pEntry->fetch_result_data.p_cursor, data_field_len, 1024u, HIGH_REPORT)/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */

                /* read point type */
                stat = SdPlaybackParseUchar(pEntry,&splice_point_type); 
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
                splice_event->point_type=(ASMLIB_SD_POINT_TYPE)splice_point_type;
                ASM_LOG_LOW_REPORT_1("point_type=%u",splice_event->point_type);
                ASM_ERR_AB(splice_event->point_type==E_ASMLIB_SD_POINT_OUT_POINT);

                /* read splice_point_pts */
                stat = SdPlaybackParseXI64(pEntry, &(splice_event->splice_point_pts));
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
                ASM_LOG_LOW_REPORT_1("splice_point_pts=%s",SD_XI64ToChar(&splice_event->splice_point_pts));

                /* read duration */
                stat = SdPlaybackParseXI64(pEntry, &(splice_event->duration_info.duration));
                ASM_LOG_LOW_REPORT_1("splice_event.duration=%s",SD_XI64ToChar(&splice_event->duration_info.duration));
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

                (*data_actually_read_rsi_mask) |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE;
                break;

            case E_ASMLIB_SD_RSI_TAG_RULES:
                /* save payload length */
                rules_event->payload_length=data_field_len;
                /* check that we are not getting out of bounds */
                ASM_ERR_AB((pEntry->fetch_result_data.byteRead+rules_event->payload_length)<=pEntry->fetch_result_data.nSectionLength);
                /* read payload */
                ASM_LOG_LOW_REPORT_1("Copies rules of len=%d",rules_event->payload_length);
                memcpy(rules_event->rules_payload,
                    pEntry->fetch_result_data.p_cursor,
                    (size_t)(rules_event->payload_length));
                stat = SdPlaybackMoveCurser(pEntry, (int)(rules_event->payload_length)/*(int)((pp_out_event_buf)->signaling_data.p_rules_event->payload_length)*/);
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

                (*data_actually_read_rsi_mask) |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES;

                break;
            default:
                break;
            }
            ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);

        }
        ASM_LOG_LOW_REPORT_2("data_actually_read_rsi_mask=%d read_data_bytes=%d",
            *data_actually_read_rsi_mask, pEntry->fetch_result_data.byteRead);
        ASM_ERR_AB((*data_actually_read_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX)>0u);
        ASM_ERR_AB(((*data_actually_read_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u) 
            || ((*data_actually_read_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u));
    }

    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

    ASM_LOG_FN_EXIT(return_status);

    return return_status;
}

static SYSTEM_STATUS SdProcessSavedBofOrBos(SD_PLAYBACK_ENTRY* pEntry,uint32_t data_format,uint32_t *rsi_mask,
                                            ASMLIB_SD_INDEX_EVENT *index_event,
                                            ASMLIB_SD_REGION_TYPE *in_point_region_type,ASMLIB_SD_MATCH_ID *in_point_match_id,ASMLIB_SD_POINT_TYPE *in_point_index_type,
                                            ASMLIB_SD_REGION_TYPE *out_point_region_type,ASMLIB_SD_MATCH_ID *out_point_match_id,ASMLIB_SD_POINT_TYPE *out_point_index_type,
                                            ASMLIB_SD_MATCH_ID in_match_id,ASMLIB_SD_MATCH_ID out_match_id)
{
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;
    xint64_t duration_in_pts=i64zero;
    xint64_t asmlibPtsInMilliSecond=i64zero;
    xint64_t asmlibMaxPtsValue=i64zero;

    DIAG_DECLARE_FUNCTION("SdProcessSavedBofOrBos");
    ASM_LOG_FN_ENTRY();

    asmlibPtsInMilliSecond=SD_GetAsmlibPtsInMilliSecond();
    asmlibMaxPtsValue=SD_GetAsmlibMaxPtsValue();

    *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
    if (pEntry->fetch_request_details->is_bof_data_found)
    {
        ASM_LOG_LOW_REPORT_0("Create BOF IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_BOF;
        *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
    }
    else
    {
        ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
        *in_point_match_id=pEntry->fetch_request_details->saved_gap_match_id;
    }
    
    /* decide on the out_point region type */
    if ((pEntry->fetch_result_data.nReadStatus!=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE) && 
        (pEntry->fetch_result_data.nReadStatus!=E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT))
    {
        if (pEntry->fetch_request_details->is_bof_data_found)
        {
            pEntry->fetch_result_data.nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE;
        }
        else
        {
            pEntry->fetch_result_data.nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT;
        }
        ASM_ERR_AB((data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND) || 
            (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI));
        if (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND) 
        {
            /* if append found - out=Main */
            ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
            *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
            *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
            *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
            *rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;
        } /* append */
        else
        {
            /* if RSI: */
            /* if in_point found, out=skipped, otherwise - main */
            if((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u)
            {
                /* if in_point_found, out=Skipped_spot,in=BOF with saved hBOF and data */
                ASM_LOG_LOW_REPORT_0("Create Skipped OUT_POINT.");
                *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
                *out_point_match_id=in_match_id;
                *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
                /* calculate PTS of the skipped */
                ASM_LOG_LOW_REPORT_8("Calculates PTS for Skipped OUT_POINT.in_point_time_offset=(%u,%u) BOF_time_offset=(%u,%u) asmlibPtsInMilliSecond=(%u,%u) asmlibMaxPtsValue=(%u,%u)",
                    xint64_t_high(&(index_event->rap_before_splice.time_offset)),
                    xint64_t_low(&(index_event->rap_before_splice.time_offset)),
                    xint64_t_high(&(pEntry->fetch_request_details->saved_time_offset)),
                    xint64_t_low(&(pEntry->fetch_request_details->saved_time_offset)),
                    xint64_t_high(&asmlibPtsInMilliSecond),
                    xint64_t_low(&asmlibPtsInMilliSecond),
                    xint64_t_high(&asmlibMaxPtsValue),
                    xint64_t_low(&asmlibMaxPtsValue));
                /* difference(duration) in milli */
                duration_in_pts = xint64_t_sub(&index_event->rap_before_splice.time_offset/*Append-IN*/,&pEntry->fetch_request_details->saved_time_offset/*BOF_offset*/);
                /* duration in PTS units */
                duration_in_pts = xint64_t_mult(&duration_in_pts,&asmlibPtsInMilliSecond); /* now in pts */

                /* calculate BOF PTS */
                index_event->rap_before_splice.pts=SdPlaybackSubPts(&index_event->rap_before_splice.pts,&duration_in_pts);

                ASM_LOG_LOW_REPORT_4("Calculated PTS for Skipped OUT_POINT=(%d,%u) duration_in_pts=(%d,%u)",
                    xint64_t_high(&index_event->rap_before_splice.pts), 
                    xint64_t_low(&index_event->rap_before_splice.pts),
                    xint64_t_high(&duration_in_pts),
                    xint64_t_low(&duration_in_pts));

                *rsi_mask=((uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX | (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT);
            }
            else
            {
                ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
                *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
                *rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;
            }
        }
    }
    else /* pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE 
         or pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT */
    {
        /* if no data after saved BOF (in this case we were reading from disk, it means there in no
        unclosed spot that was created due to SFRB, so we can return BOF-MAIN transition here */
        ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
        *rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;
    }
    
    index_event->rap_before_splice.time_offset=pEntry->fetch_request_details->saved_time_offset;
    index_event->rap_before_splice.packet_number=pEntry->fetch_request_details->saved_packet_number;
    ASM_LOG_LOW_REPORT_5("is_bof_data_found: in_point_region_type=%d out_point_region_type=%d time_offset=%s pts=%s result_metadata_index=%d",
        *in_point_region_type,
        *out_point_region_type,
        SD_XI64ToChar(&index_event->rap_before_splice.time_offset),
        SD_XI64ToChar(&index_event->rap_before_splice.pts),
        pEntry->fetch_request_details->saved_metadata_index);

    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(return_status);

    return return_status;

}

static SYSTEM_STATUS SdProcessFoundBOF(SD_PLAYBACK_ENTRY* pEntry,
                                       ASMLIB_SD_REGION_TYPE *in_point_region_type,ASMLIB_SD_MATCH_ID *in_point_match_id,ASMLIB_SD_POINT_TYPE *in_point_index_type,
                                       ASMLIB_SD_REGION_TYPE *out_point_region_type,ASMLIB_SD_MATCH_ID *out_point_match_id,ASMLIB_SD_POINT_TYPE *out_point_index_type,
                                       const ASMLIB_SD_INDEX_EVENT *index_event,
                                       ASMLIB_METADATA_INDEX *result_metadata_index,
                                       bool *is_new_request_sent)
{
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;
    SYSTEM_STATUS stat=ASM_COMMON_SESSION_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("SdProcessFoundBOF");
    ASM_LOG_FN_ENTRY();

    *is_new_request_sent=false;
    /* if got to BOF from Append point, we know that its <BOF,Main> */
    if (pEntry->fetch_request_details->is_append_data_found)
    {
        *result_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

        ASM_LOG_LOW_REPORT_0("Create BOF IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_BOF;
        *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

        ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

    }
    else/* if BOF: save BOF and fetch_next from disk (tbd-maybe to return both BOF and next data from MPL) */
    {
        ASM_LOG_LOW_REPORT_0("Got BOF.Save it and read next data to determine out=MAIN/SKIPPED_SPOT.");
        /* save BOF data */
        pEntry->fetch_request_details->is_bof_data_found=true;
        pEntry->fetch_request_details->saved_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;
        pEntry->fetch_request_details->saved_time_offset=index_event->rap_before_splice.time_offset;
        pEntry->fetch_request_details->saved_packet_number=index_event->rap_before_splice.packet_number;
        pEntry->fetch_request_details->saved_pts=index_event->rap_before_splice.pts;
        ASM_LOG_LOW_REPORT_4("saved_metadata_index=%d saved_time_offset=%s saved_packet_number=%s saved_pts=%s",
            pEntry->fetch_request_details->saved_metadata_index,
            SD_XI64ToChar(&pEntry->fetch_request_details->saved_time_offset),
            SD_XI64ToChar(&pEntry->fetch_request_details->saved_packet_number),
            SD_XI64ToChar(&pEntry->fetch_request_details->saved_pts));
        /* make new fetch request */
        pEntry->fetch_request_details->is_read_by_position=false;
        pEntry->fetch_request_details->fetch_direction=E_ASMLIB_FETCH_DIRECTION_FORWARD;
        pEntry->fetch_request_details->fetch_return_data_order=E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD;
        pEntry->fetch_request_details->is_read_from_disk_on=true;
        pEntry->fetch_request_details->requested_position_by_milli_sec=false;
        pEntry->fetch_request_details->requested_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

        /* send input for new fetch to MPL to start */
        /* send FSM message (async. to playback thread) and return */
        stat = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_NEW_FETCH_REQUEST, true, false);
        ASM_ERR_OK_GO(stat);

        *is_new_request_sent=true;
        pEntry->fetch_result_data.fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL;
    }

    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(return_status);

    return return_status;

}

static SYSTEM_STATUS SdProcessFoundBOS(SD_PLAYBACK_ENTRY* pEntry,
                                       ASMLIB_SD_REGION_TYPE *in_point_region_type,ASMLIB_SD_MATCH_ID *in_point_match_id,ASMLIB_SD_POINT_TYPE *in_point_index_type,
                                       ASMLIB_SD_REGION_TYPE *out_point_region_type,ASMLIB_SD_MATCH_ID *out_point_match_id,ASMLIB_SD_POINT_TYPE *out_point_index_type,
                                       const ASMLIB_SD_INDEX_EVENT *index_event,
                                       ASMLIB_METADATA_INDEX *result_metadata_index,
                                       bool is_out_point_expected,
                                       bool *is_new_request_sent)
{
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;
    SYSTEM_STATUS stat=ASM_COMMON_SESSION_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("SdProcessFoundBOS");
    ASM_LOG_FN_ENTRY();

    *is_new_request_sent=false;

    /* if got to BOS from Append point, we know that its <Skipped,Main> */
    if (pEntry->fetch_request_details->is_append_data_found)
    {
        *result_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

        ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
        *in_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_result_data.nGapMatchId;
        *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

        ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

    }
    else
    {
        /* if we are in old segment (got result of next by handle request from prev. EOS handle), send next region type as Unknown */
        if (!pEntry->fetch_request_details->is_read_by_position && pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_FORWARD)
        {
            *result_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

            ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED IN_POINT.");
            *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
            *in_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_result_data.nGapMatchId;
            *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

            ASM_LOG_LOW_REPORT_0("Create Unknown OUT_POINT.");
            *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_UNKNOWN;
            *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
            *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
        }
        else
        {
            if (!pEntry->fetch_request_details->is_read_by_position && 
                pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD && 
                is_out_point_expected)
            {
                *result_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

                /* if FetchPrev() when we have uncompleted spot, create <skipped,skipped> */
                ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED IN_POINT.");
                *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
                *in_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_result_data.nGapMatchId;
                *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

                ASM_LOG_LOW_REPORT_0("Create Skipped OUT_POINT.");
                *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
                *out_point_match_id=pEntry->fetch_request_details->uncompleted_spot_match_id;
                *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

                ASM_LOG_LOW_REPORT_4("nGapMatchId=%d uncompleted_spot_match_id %d nBoundaryTimeOffset=(%d,%d)",
                    pEntry->fetch_result_data.nGapMatchId,
                    pEntry->fetch_request_details->uncompleted_spot_match_id,
                    xint64_t_high(&pEntry->fetch_result_data.nBoundaryTimeOffset),
                    xint64_t_low(&pEntry->fetch_result_data.nBoundaryTimeOffset));

            }
            else
            {
                /* if we got it by position or by prev handle request, save BOS and try getting next data from disk to determine next region type */
                ASM_LOG_LOW_REPORT_0("Got BOS.Save it and read next data to determine out=MAIN/SKIPPED_SPOT.");
                /* save BOS data */
                pEntry->fetch_request_details->is_bos_data_found=true;
                pEntry->fetch_request_details->saved_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;
                pEntry->fetch_request_details->saved_time_offset=index_event->rap_before_splice.time_offset;
                pEntry->fetch_request_details->saved_packet_number=index_event->rap_before_splice.packet_number;
                pEntry->fetch_request_details->saved_pts=index_event->rap_before_splice.pts;
                pEntry->fetch_request_details->saved_gap_match_id=pEntry->fetch_result_data.nGapMatchId;
                ASM_LOG_LOW_REPORT_5("saved_metadata_index=%d nGapMatchId=%d saved_time_offset=%s saved_packet_number=%s saved_pts=%s",
                    pEntry->fetch_request_details->saved_metadata_index,
                    pEntry->fetch_request_details->saved_gap_match_id,
                    SD_XI64ToChar(&pEntry->fetch_request_details->saved_time_offset),
                    SD_XI64ToChar(&pEntry->fetch_request_details->saved_packet_number),
                    SD_XI64ToChar(&pEntry->fetch_request_details->saved_pts));
                /* make new fetch request */
                pEntry->fetch_request_details->is_read_by_position=false;
                pEntry->fetch_request_details->fetch_direction=E_ASMLIB_FETCH_DIRECTION_FORWARD;
                pEntry->fetch_request_details->fetch_return_data_order=E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD;
                pEntry->fetch_request_details->is_read_from_disk_on=true;
                pEntry->fetch_request_details->requested_position_by_milli_sec=false;
                pEntry->fetch_request_details->requested_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

                /* send input for new fetch to MPL to start */
                /* send FSM message (async. to playback thread) and return */
                stat = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_NEW_FETCH_REQUEST, true, false);
                ASM_ERR_OK_GO(stat);

                *is_new_request_sent=true;
                pEntry->fetch_result_data.fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL;
            }
        }
    }

    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(return_status);

    return return_status;

}

static SYSTEM_STATUS SdProcessFoundEOS(const SD_PLAYBACK_ENTRY* pEntry,
                                       ASMLIB_SD_REGION_TYPE *in_point_region_type,ASMLIB_SD_MATCH_ID *in_point_match_id,ASMLIB_SD_POINT_TYPE *in_point_index_type,
                                       ASMLIB_SD_REGION_TYPE *out_point_region_type,ASMLIB_SD_MATCH_ID *out_point_match_id,ASMLIB_SD_POINT_TYPE *out_point_index_type,
                                       bool is_in_point_expected,
                                       ASMLIB_METADATA_INDEX *result_metadata_index)
{
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("SdProcessFoundEOS");
    ASM_LOG_FN_ENTRY();

    *result_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

    /* if got to EOS from Append point, we know that its <Main,Skipped> */
    if (pEntry->fetch_request_details->is_append_data_found)
    {
        ASM_LOG_LOW_REPORT_0("Create Main IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *in_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

        ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
        *out_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_result_data.nGapMatchId;
        *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

    }
    else if (pEntry->fetch_request_details->is_bof_data_found)
    {
        /* if got to EOS from BOF point, we know that its <BOF,Main> */
        ASM_LOG_LOW_REPORT_0("Create BOF IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_BOF;
        *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

        ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
    }
    else if (pEntry->fetch_request_details->is_bos_data_found)
    {
        /* if got to EOS from BOS point, we know that its <Skipped,Main> */
        ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
        *in_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_request_details->saved_gap_match_id;
        *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

        ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
    }
    else
    {
        ASM_ERR_GO(!pEntry->fetch_request_details->is_read_by_position);/* can't get EOS in FetchByPosition() */

        /* if got it from FetchPrev() request, create <Unknown,Skipped> */
        if (pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD)
        {
            ASM_LOG_LOW_REPORT_0("Create Unknown IN_POINT.");
            *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_UNKNOWN;
            *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
            *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

            ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED OUT_POINT.");
            *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
            *out_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_result_data.nGapMatchId;
            *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT; 
        }
        else
        {
            /* got to EOS from FetchNext() request */
            if (is_in_point_expected)
            {
                /* if in_point expected, create <Skipped,Skipped> */
                ASM_LOG_LOW_REPORT_0("Create Skipped IN_POINT.");
                *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
                *in_point_match_id=pEntry->fetch_request_details->uncompleted_spot_match_id;
                *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

                ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED OUT_POINT.");
                *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
                *out_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_result_data.nGapMatchId;
                *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

                ASM_LOG_LOW_REPORT_4("nGapMatchId=%d uncompleted_spot_match_id %d nBoundaryTimeOffset=(%d,%d)",
                    pEntry->fetch_result_data.nGapMatchId,
                    pEntry->fetch_request_details->uncompleted_spot_match_id,
                    xint64_t_high(&pEntry->fetch_result_data.nBoundaryTimeOffset),
                    xint64_t_low(&pEntry->fetch_result_data.nBoundaryTimeOffset));

            }
            else
            {
                /* else create <Main,Skipped> */
                ASM_LOG_LOW_REPORT_0("Create Main IN_POINT.");
                *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                *in_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

                ASM_LOG_LOW_REPORT_0("Create GAP_SKIPPED OUT_POINT.");
                *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT;
                *out_point_match_id=(ASMLIB_SD_MATCH_ID)pEntry->fetch_result_data.nGapMatchId;
                *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

                ASM_LOG_LOW_REPORT_3("nGapMatchId=%d nBoundaryTimeOffset=(%d,%d)",
                    pEntry->fetch_result_data.nGapMatchId,
                    xint64_t_high(&pEntry->fetch_result_data.nBoundaryTimeOffset),
                    xint64_t_low(&pEntry->fetch_result_data.nBoundaryTimeOffset));

            }  
        }
    }

    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(return_status);

    return return_status;

}

static SYSTEM_STATUS SdProcessFoundAppend(SD_PLAYBACK_ENTRY* pEntry,
                                          ASMLIB_SD_REGION_TYPE *in_point_region_type,ASMLIB_SD_MATCH_ID *in_point_match_id,ASMLIB_SD_POINT_TYPE *in_point_index_type,
                                          ASMLIB_SD_REGION_TYPE *out_point_region_type,ASMLIB_SD_MATCH_ID *out_point_match_id,ASMLIB_SD_POINT_TYPE *out_point_index_type,
                                          bool is_in_point_expected,bool is_out_point_expected,
                                          const ASMLIB_SD_INDEX_EVENT *index_event,
                                          bool *is_new_request_sent)
{
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;
    SYSTEM_STATUS stat=ASM_COMMON_SESSION_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("SdProcessFoundAppend");
    ASM_LOG_FN_ENTRY();

    *is_new_request_sent=false;
    if (is_out_point_expected)
    {
        ASM_LOG_LOW_REPORT_0("Create Main IN_POINT.");
        /* if out_expected - create out=skipped_out point, in=Main */
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

        ASM_LOG_LOW_REPORT_0("Create SKIPPED OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
        *out_point_match_id=pEntry->fetch_request_details->uncompleted_spot_match_id;
        *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

    }
    else if (is_in_point_expected)
    {
        ASM_LOG_LOW_REPORT_0("Create SKIPPED IN_POINT.");
        /* if in_expected - create in=skipped_in point, out=Main */
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
        *in_point_match_id=pEntry->fetch_request_details->uncompleted_spot_match_id;
        *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

        ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
        *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
        *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
    }
    else
    {
        /* else save append point and fetch next in the same direction */
        ASM_LOG_LOW_REPORT_2("Got append inside main.Read next data.is_read_by_position=%d uncompleted_spot_match_id=%u",
            pEntry->fetch_request_details->is_read_by_position,
            pEntry->fetch_request_details->uncompleted_spot_match_id);
        pEntry->fetch_request_details->is_append_data_found=true;
        pEntry->fetch_request_details->saved_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;
        pEntry->fetch_request_details->saved_packet_number=index_event->rap_before_splice.packet_number;
        pEntry->fetch_request_details->saved_pts=index_event->rap_before_splice.pts;
        pEntry->fetch_request_details->saved_time_offset=index_event->rap_before_splice.time_offset;

        /* append point inside of main or in read_by_position - continue to read data */
        if (pEntry->fetch_request_details->is_read_by_position)
        {
            /* for read_by_position read prev data with force_from_disk */
            pEntry->fetch_request_details->is_read_by_position=false;
            pEntry->fetch_request_details->fetch_direction=E_ASMLIB_FETCH_DIRECTION_BACKWARD;
            pEntry->fetch_request_details->fetch_return_data_order=E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD;
            pEntry->fetch_request_details->is_read_from_disk_on=true;
            pEntry->fetch_request_details->requested_position_by_milli_sec=false;
            pEntry->fetch_request_details->requested_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;
        }
        else
        {
            /* for fetch_next/prev continue to read with the same direction */
            if(pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_CURRENT)
            {
                /* tbd - if it is current_direction, have to know in which direction to continue (set direction in request and update here) */
                pEntry->fetch_request_details->fetch_direction=E_ASMLIB_FETCH_DIRECTION_BACKWARD;
            }
            pEntry->fetch_request_details->requested_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;

        }
        /* send input for new fetch to MPL to start */
        /* send FSM message (async. to playback thread) and return */
        stat = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_NEW_FETCH_REQUEST, true, false);
        ASM_ERR_OK_GO(stat);

        *is_new_request_sent=true;
        pEntry->fetch_result_data.fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL;
    }
    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(return_status);

    return return_status;

}

static SYSTEM_STATUS SdProcessFoundRSI(const SD_PLAYBACK_ENTRY* pEntry,
                                       ASMLIB_SD_REGION_TYPE *in_point_region_type,ASMLIB_SD_MATCH_ID *in_point_match_id,ASMLIB_SD_POINT_TYPE *in_point_index_type,
                                       ASMLIB_SD_REGION_TYPE *out_point_region_type,ASMLIB_SD_MATCH_ID *out_point_match_id,ASMLIB_SD_POINT_TYPE *out_point_index_type,
                                       bool is_in_point_expected,bool is_out_point_expected,
                                       ASMLIB_SD_INDEX_EVENT *index_event,
                                       ASMLIB_SD_MATCH_ID in_match_id,ASMLIB_SD_MATCH_ID out_match_id,
                                       uint32_t *rsi_mask,ASMLIB_METADATA_INDEX *result_metadata_index,
                                       xint64_t bof_offset)
{
    SYSTEM_STATUS return_status=ASM_COMMON_SESSION_STATUS_FAILURE;
    xint64_t asmlibPtsInMilliSecond;
    xint64_t duration_in_pts = i64zero;

    DIAG_DECLARE_FUNCTION("SdProcessFoundRSI");
    ASM_LOG_FN_ENTRY();

    asmlibPtsInMilliSecond=SD_GetAsmlibPtsInMilliSecond();

    ASM_ERR_AB(pEntry!=NULL);

    if (is_out_point_expected && !pEntry->fetch_request_details->is_append_data_found)/* backward direction with uncompleted prev. spot - must be out_point present, otherwise assert */
    {
        ASM_ERR_AB((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u);
        ASM_ERR_AB(out_match_id==pEntry->fetch_request_details->uncompleted_spot_match_id);
        ASM_LOG_LOW_REPORT_0("Create spot OUT_POINT.");
        *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
        *out_point_match_id=out_match_id;
        *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
        if ((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u)
        {
            ASM_LOG_LOW_REPORT_0("Create spot IN_POINT.");
            *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
            *in_point_match_id=in_match_id;
            *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
        }
        else
        {
            /* check offsets to see if it is MAIN or BOF */
            if (index_event->rap_before_splice.time_offset==bof_offset) 
            {
                ASM_LOG_LOW_REPORT_0("Create BOF IN_POINT.");
                *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_BOF;
                *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

            }
            else
            {
                ASM_LOG_LOW_REPORT_0("Create Main IN_POINT.");
                *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                *in_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
            }
        }

    }
    else if(is_in_point_expected && !pEntry->fetch_request_details->is_append_data_found && !pEntry->fetch_request_details->is_bof_data_found && !pEntry->fetch_request_details->is_bos_data_found)
    {
        /* forward direction with uncompleted prev. spot - must be in_point present, otherwise assert */
        ASM_ERR_AB((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u);
        ASM_ERR_AB(in_match_id==pEntry->fetch_request_details->uncompleted_spot_match_id);
        ASM_LOG_LOW_REPORT_0("Create spot IN_POINT.");
        *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
        *in_point_match_id=in_match_id;
        *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
        if ((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u)
        {
            ASM_LOG_LOW_REPORT_0("Create spot OUT_POINT.");
            *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
            *out_point_match_id=out_match_id;
            *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
        }
        else
        {
            ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
            *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
            *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
            *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
        }
    }
    else /* neigther out nor in must be here */
    {
        if (pEntry->fetch_request_details->is_append_data_found || pEntry->fetch_request_details->is_bof_data_found || pEntry->fetch_request_details->is_bos_data_found)
        {
            if (pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_FORWARD)
            {
                if ((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u)
                {
                    ASM_LOG_LOW_REPORT_0("Create Main IN_POINT.");
                    *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                    *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                    *in_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

                    ASM_LOG_LOW_REPORT_0("Create SKIPPED spot OUT_POINT.");
                    *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
                    *out_point_match_id=in_match_id;
                    *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
                    /* take saved append/bof/bos data */
                    *result_metadata_index=pEntry->fetch_request_details->saved_metadata_index;
                    index_event->rap_before_splice.packet_number=pEntry->fetch_request_details->saved_packet_number;
                    /* Calculate PTS for skipped point */
                    /* duration in milli */
                    duration_in_pts=xint64_t_sub(&index_event->rap_before_splice.time_offset,&pEntry->fetch_request_details->saved_time_offset);
                    /* duration in pts */
                    duration_in_pts = xint64_t_mult(&duration_in_pts,&asmlibPtsInMilliSecond);
                    /* calculate Skipped PTS */
                    index_event->rap_before_splice.pts=SdPlaybackSubPts(&index_event->rap_before_splice.pts,&duration_in_pts);

                    index_event->rap_before_splice.time_offset=pEntry->fetch_request_details->saved_time_offset;

                    ASM_LOG_LOW_REPORT_4("Calculated PTS for Skipped OUT_POINT=(%d,%u) duration_in_pts=(%d,%u)",
                        xint64_t_high(&index_event->rap_before_splice.pts), 
                        xint64_t_low(&index_event->rap_before_splice.pts),
                        xint64_t_high(&duration_in_pts),
                        xint64_t_low(&duration_in_pts));

                    *rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;

                }
                else
                {
                    ASM_LOG_LOW_REPORT_0("Create Main IN_POINT.");
                    *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                    *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                    *in_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;

                    ASM_LOG_LOW_REPORT_0("Create Spot OUT_POINT.");
                    *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
                    *out_point_match_id=out_match_id;
                    *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
                }
            }
            else /* E_ASMLIB_FETCH_DIRECTION_BACKWARD */
            {
                if ((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u)
                {
                    ASM_LOG_LOW_REPORT_0("Create SKIPPED spot IN_POINT.");
                    *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_SKIPPED_SPOT;
                    *in_point_match_id=out_match_id; /* match id of the known part of the skipped spot */
                    *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

                    ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
                    *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                    *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                    *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
                    /* take saved append data */
                    *result_metadata_index=pEntry->fetch_request_details->saved_metadata_index;
                    index_event->rap_before_splice.packet_number=pEntry->fetch_request_details->saved_packet_number;

                    /* duration in milli */
                    duration_in_pts=xint64_t_sub(&pEntry->fetch_request_details->saved_time_offset,&index_event->rap_before_splice.time_offset);
                    /* duration in pts */
                    duration_in_pts = xint64_t_mult(&duration_in_pts,&asmlibPtsInMilliSecond);
                    /* calculate Skipped PTS */
                    index_event->rap_before_splice.pts=SdPlaybackAddPts(&index_event->rap_before_splice.pts,&duration_in_pts);

                    index_event->rap_before_splice.time_offset=pEntry->fetch_request_details->saved_time_offset;

                    ASM_LOG_LOW_REPORT_4("Calculated PTS for Skipped OUT_POINT=(%d,%u) duration_in_pts=(%d,%u)",
                        xint64_t_high(&index_event->rap_before_splice.pts), xint64_t_low(&index_event->rap_before_splice.pts),
                        xint64_t_high(&duration_in_pts),xint64_t_low(&duration_in_pts));

                    *rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;

                }
                else
                {
                    ASM_LOG_LOW_REPORT_0("Create Spot IN_POINT.");
                    *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
                    *in_point_match_id=in_match_id;
                    *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;

                    ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
                    *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                    *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                    *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
                }
            }/* direction */
        }/* append was saved */
        else
        {
            /* usual RSI without saved append data before it */
            if ((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u)
            {
                ASM_LOG_LOW_REPORT_0("Create Spot IN_POINT.");
                *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
                *in_point_match_id=in_match_id;
                *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
            }
            else
            {
                if (xint64_t_cmp(&index_event->rap_before_splice.time_offset,&bof_offset)==0)
                {
                    ASM_LOG_LOW_REPORT_0("Create BOF IN_POINT.");
                    *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_BOF;
                    *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                    *in_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
                }
                else
                {
                    ASM_LOG_LOW_REPORT_0("Create Main IN_POINT.");
                    *in_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                    *in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                    *in_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
                }
            }
            if((*rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u)
            {
                ASM_LOG_LOW_REPORT_0("Create Spot OUT_POINT.");
                *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
                *out_point_match_id=out_match_id;
                *out_point_index_type=E_ASMLIB_SD_POINT_OUT_POINT;
            }
            else
            {
                ASM_LOG_LOW_REPORT_0("Create Main OUT_POINT.");
                *out_point_region_type=E_ASMLIB_SD_REGION_TYPE_MAIN;
                *out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
                *out_point_index_type=E_ASMLIB_SD_POINT_IN_POINT;
            }
        }

    }

    return_status=ASM_COMMON_SESSION_STATUS_OK;

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(return_status);

    return return_status;

}

static void SD_PlaybackProcessData(SD_PLAYBACK_ENTRY* pEntry)
{
    SYSTEM_STATUS stat=ASM_COMMON_SESSION_STATUS_OK;
    uint32_t rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX; 
    uint32_t data_actually_read_rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INVALID;
    ASMLIB_SD_MATCH_ID out_match_id=ASMLIB_SD_MATCH_ID_INVALID;
    ASMLIB_SD_MATCH_ID in_match_id=ASMLIB_SD_MATCH_ID_INVALID;
    ASMLIB_SD_INDEX_EVENT index_event;
    ASMLIB_SD_SPLICE_EVENT splice_event;
    ASMLIB_SD_RULES_EVENT rules_event;
    ASMLIB_SD_EVENT* pp_in_event_buf = NULL;
    ASMLIB_SD_EVENT* pp_out_event_buf = NULL;
    uint32_t/*ASM_SESSION_EVENT_TYPE*/ in_type_flags=(uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
    uint32_t/*ASM_SESSION_EVENT_TYPE*/ out_type_flags=(uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
    bool is_in_buffer_allocated=false;
    bool is_out_buffer_allocated=false;
    bool need_to_parse_data=true; /* not need to parse data in case of BOF/EOF */
    xint64_t bof_offset;
    xint64_t eof_offset;
    uint32_t data_format=(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_INVALID;
    bool is_in_point_expected=false;
    bool is_out_point_expected=false;
    ASMLIB_SD_REGION_TYPE in_point_region_type=E_ASMLIB_SD_REGION_TYPE_INVALID;
    ASMLIB_SD_REGION_TYPE out_point_region_type=E_ASMLIB_SD_REGION_TYPE_INVALID;
    ASMLIB_METADATA_INDEX result_metadata_index=ASMLIB_METADATA_INDEX_INVALID;
    ASMLIB_SD_MATCH_ID in_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
    ASMLIB_SD_MATCH_ID out_point_match_id=ASMLIB_SD_MATCH_ID_INVALID;
    ASMLIB_SD_POINT_TYPE in_point_index_type=E_ASMLIB_SD_POINT_INVALID;
    ASMLIB_SD_POINT_TYPE out_point_index_type=E_ASMLIB_SD_POINT_INVALID;
    uint32_t data_len=0U;
    uint32_t header_len=0U;
    bool is_new_request_sent=false;
    int zero=0;

    /* parse data, allocate in and out buffers, raise data to client, raise completion status
    after allocate buffer put mask in order to release if request is canceled */

    DIAG_DECLARE_FUNCTION("SD_PlaybackProcessData");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_AB(pEntry!=NULL);

    memset(&index_event,0,sizeof(ASMLIB_SD_INDEX_EVENT));
    memset(&splice_event,0,sizeof(ASMLIB_SD_SPLICE_EVENT));
    memset(&rules_event,0,sizeof(ASMLIB_SD_RULES_EVENT));

    if(pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE)
    {
        if (!pEntry->fetch_request_details->is_bof_data_found && !pEntry->fetch_request_details->is_bos_data_found)
        {
            /* if is_bof_saved=false and is_bos_saved=false, go to completion_state */
            ASM_LOG_LOW_REPORT_0("nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE,go to last state.");
            pEntry->fetch_result_data.fetchCompletionStatus = E_ASMLIB_SD_FETCH_REQUEST_STATUS_DATA_NOT_AVAILABLE;
            stat = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_FETCH_DONE, true,false);
            ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
            ASM_JMP_GO_S(zero);
        }
        /* if no data after saved BOF/BOS (in this case we were reading from disk, it means there in no
        unclosed spot that was created due to SFRB, so we can return BOF-MAIN (or Skipped-MAIN) transition here */
        need_to_parse_data=false;
        ASM_LOG_LOW_REPORT_0("Got nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE after BOF/BOS.");
    }

    /* if fetch by handle */
    is_out_point_expected=((pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_BACKWARD) && (pEntry->fetch_request_details->uncompleted_spot_match_id!=ASMLIB_SD_MATCH_ID_INVALID)) ? true : false;
    is_in_point_expected=((pEntry->fetch_request_details->fetch_direction==E_ASMLIB_FETCH_DIRECTION_FORWARD) && (pEntry->fetch_request_details->uncompleted_spot_match_id!=ASMLIB_SD_MATCH_ID_INVALID)) ? true : false;

    ASM_LOG_LOW_REPORT_3("is_out_point_expected=%d is_in_point_expected=%d uncompleted_spot_match_id=%d",is_out_point_expected,is_in_point_expected,pEntry->fetch_request_details->uncompleted_spot_match_id);

    /* decide if the data should be parsed */
    if ((pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE)
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_FILE) ||
        (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT)
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT)) 
    {
        ASM_LOG_LOW_REPORT_1("No need to parse data - BOF/BOS/EOF/EOS recieved. nReadStatus=%d",
            pEntry->fetch_result_data.nReadStatus);
        need_to_parse_data=false;
    }

    /* if parsing error will occur, it will send "error" completion status */
    pEntry->fetch_result_data.fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_ERROR;

    ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);

    if (need_to_parse_data) 
    {
        /* parse "header" - version, data_format, (length and mask - for RSI data only) */
        stat=SdParseDataHeader(pEntry,&data_format,&rsi_mask,&data_len,&header_len);
        ASM_ERR_OK_GO(stat);
        /* parse the data */
        stat=SdParseData(pEntry,data_format,(header_len+data_len),&data_actually_read_rsi_mask,&index_event,&splice_event,&rules_event,&in_match_id,&out_match_id);
        ASM_ERR_OK_GO(stat);
        ASM_LOG_LOW_REPORT_3("rsi_mask=%d data_actually_read_rsi_mask=%d read_data_bytes=%d",
            rsi_mask,data_actually_read_rsi_mask, pEntry->fetch_result_data.byteRead);
        ASM_ERR_AB(rsi_mask==data_actually_read_rsi_mask);
    }

    /* for EOF/BOF get RAP values from MFS */
    stat=ASM_MPL_MFS_GetFileBoundariesData(pEntry->hSession,
        &bof_offset,
        &eof_offset);
    ASM_ERR_OK_GO(stat);
    ASM_LOG_LOW_REPORT_5("need_to_parse_data=%d bof_offset=(%d,%u) eof_offset=(%d,%u)",
        need_to_parse_data,
        xint64_t_high(&(bof_offset)),
        xint64_t_low(&(bof_offset)),
        xint64_t_high(&(eof_offset)),
        xint64_t_low(&(eof_offset)));

    /* if the assignment point is actually before BOF, it's an ERROR in MSM */
    if (need_to_parse_data && (xint64_t_cmp(&bof_offset, &index_event.rap_before_splice.time_offset)>0))
    {
        ASM_LOG_ERROR_5("Got assignment point before BOF! bof_offset=(%d,%u) assignment_offset=(%d,%u) hMetadataIndex=%d",
            xint64_t_high(&(bof_offset)),
            xint64_t_low(&(bof_offset)),
            xint64_t_high(&(index_event.rap_before_splice.time_offset)),
            xint64_t_low(&(index_event.rap_before_splice.time_offset)),
            pEntry->fetch_result_data.hNewMetadataIndex);
        ASM_ERR_AB(!(need_to_parse_data && (xint64_t_cmp(&bof_offset, &index_event.rap_before_splice.time_offset)>0)));
    }

    if (!need_to_parse_data) 
    {
        if (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE)
        {
            /* for BOF save values from MFS into index and splice structure */
            index_event.rap_before_splice.time_offset=bof_offset;
        }
        else if ((pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT) || 
            (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT))  
        {
            /* for BOS save boundary values into index and splice structure */
            index_event.rap_before_splice.packet_number=pEntry->fetch_result_data.nBoundaryPacketNumber;
            index_event.rap_before_splice.time_offset=pEntry->fetch_result_data.nBoundaryTimeOffset;
            ASM_LOG_LOW_REPORT_2("nBoundaryTimeOffset=(%d,%d)",
                xint64_t_high(&index_event.rap_before_splice.time_offset),
                xint64_t_low(&index_event.rap_before_splice.time_offset));
        }
        else if (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE)
        {
            /* restore saved values from BOF/BOS */
            index_event.rap_before_splice.packet_number=pEntry->fetch_request_details->saved_packet_number;
            index_event.rap_before_splice.time_offset=pEntry->fetch_request_details->saved_time_offset;
            in_point_match_id=pEntry->fetch_request_details->saved_gap_match_id;
        }
        else
        {
            ASM_LOG_ERROR_1("Unexpected nReadStatus=%d",pEntry->fetch_result_data.nReadStatus);
            ASM_ERR_AB(need_to_parse_data);
        }
    }

    /* logic how to decide which region_type to send (or if to fetch next data) */
    /* if bof was found and in this fetch we check what is the next data saved */
    if (pEntry->fetch_request_details->is_bof_data_found || pEntry->fetch_request_details->is_bos_data_found)
    {
        result_metadata_index=pEntry->fetch_request_details->saved_metadata_index;
        data_actually_read_rsi_mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;
        stat=SdProcessSavedBofOrBos(pEntry,data_format,&rsi_mask,&index_event,
            &in_point_region_type,&in_point_match_id,&in_point_index_type,
            &out_point_region_type,&out_point_match_id,&out_point_index_type,
            in_match_id,out_match_id);
        ASM_ERR_OK_GO(stat);
    } 
    else/* nothing was saved */
    {
        ASM_ERR_AB((pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE) ||
            (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT) ||
            (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT) ||
            (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND) || 
            (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI));

        if (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE)
        {
            stat=SdProcessFoundBOF(pEntry,
                &in_point_region_type,&in_point_match_id,&in_point_index_type,
                &out_point_region_type,&out_point_match_id,&out_point_index_type,
                &index_event,
                &result_metadata_index,
                &is_new_request_sent);
            ASM_ERR_OK_GO(stat);
            /* exit from the function if new fetch request has been sent */
            ASM_JMP_GO_S(!is_new_request_sent);
            
        }/* BOF */
        else if (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT)
        {
            /* process found BOS */
            stat=SdProcessFoundBOS(pEntry,
                &in_point_region_type,&in_point_match_id,&in_point_index_type,
                &out_point_region_type,&out_point_match_id,&out_point_index_type,
                &index_event,
                &result_metadata_index,
                is_out_point_expected,
                &is_new_request_sent);
            ASM_ERR_OK_GO(stat);
            /* exit from the function if new fetch request has been sent */
            ASM_JMP_GO_S(!is_new_request_sent);
        }
        else if (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT)
        {
            /* process found EOS */
            stat=SdProcessFoundEOS(pEntry,
                &in_point_region_type,&in_point_match_id,&in_point_index_type,
                &out_point_region_type,&out_point_match_id,&out_point_index_type,
                is_in_point_expected,
                
                &result_metadata_index);
            ASM_ERR_OK_GO(stat);
        }
        else /* rsi or append */
        {
            result_metadata_index=pEntry->fetch_result_data.hNewMetadataIndex;
            /* if append_point: */
            if (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND)
            {
                stat=SdProcessFoundAppend(pEntry,
                    &in_point_region_type,&in_point_match_id,&in_point_index_type,
                    &out_point_region_type,&out_point_match_id,&out_point_index_type,
                    is_in_point_expected,is_out_point_expected,
                    &index_event,
                    &is_new_request_sent);
                ASM_ERR_OK_GO(stat);
                /* exit from the function if new fetch request has been sent */
                ASM_JMP_GO_S(!is_new_request_sent);
            }/* append */
            /* if RSI data: */
            if (data_format==(uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI)
            {
                stat=SdProcessFoundRSI(pEntry,
                    &in_point_region_type,&in_point_match_id,&in_point_index_type,
                    &out_point_region_type,&out_point_match_id,&out_point_index_type,
                    is_in_point_expected,is_out_point_expected,
                    &index_event,
                    in_match_id,out_match_id,
                    &rsi_mask,
                    &result_metadata_index,
                    bof_offset);
                ASM_ERR_OK_GO(stat);
            }/* rsi */
        }/* nReadStatus */
    }/* if it was primary or secondary request */

    /* parsed the data. fill in/out structures correctly */
    /* allocate buffers to send data to clients */

    /* allocate "in" buffer */
    ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);

    if ((in_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) && (out_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
    {
        in_type_flags |= (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT; /* must be also splice because main/bof/eof/skipped_spot need it */
    }
    stat = SD_EVENT_AllocateEventBuffer((ASM_SESSION_EVENT_TYPE)in_type_flags,
        &pp_in_event_buf);
    ASM_ERR_AB((SYSTEM_STATUS_IS_OK(stat)) && (pp_in_event_buf != NULL));	
    is_in_buffer_allocated=true;

    /* allocate "out" buffer */
    if ((in_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) && (out_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
    {
        out_type_flags |= (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT;/* must be also splice because main/bof/eof need splice.pts */
    }
    if ((rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) 
    {
        out_type_flags |= (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT;
    }
    ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);
    stat = SD_EVENT_AllocateEventBuffer((ASM_SESSION_EVENT_TYPE)out_type_flags,
        &pp_out_event_buf);
    ASM_ERR_AB((SYSTEM_STATUS_IS_OK(stat)) && (pp_out_event_buf != NULL));
    is_out_buffer_allocated=true;

    /* Fill data for IN event */
    /* save index event */
    memcpy((pp_in_event_buf)->signaling_data.p_index_event, &index_event, sizeof(ASMLIB_SD_INDEX_EVENT));
    (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice= 
        &((pp_in_event_buf)->signaling_data.p_index_event->rap_before_splice);
    SD_XI64Set(&((pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice->pts), 
        &(index_event.rap_before_splice.pts));
    SD_XI64Set(&((pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice->packet_number), 
        &(index_event.rap_before_splice.packet_number));
    SD_XI64Set(&((pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice->time_offset), 
        &(index_event.rap_before_splice.time_offset));
    /* save splice event pts (always except "GAP", when there is no PTS) */
    if ((in_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) && (out_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
    {
        SD_XI64Set(&((pp_in_event_buf)->signaling_data.p_splice_event->splice_point_pts), 
            &(index_event.rap_before_splice.pts));
        (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.p_splice_event.splice_point_pts=&((pp_in_event_buf)->signaling_data.p_splice_event->splice_point_pts);		
    }

    /* fill general data for in_event */
    (pp_in_event_buf)->signaling_data_to_raise.hSharedSessionHandle = pEntry->hSharedSession;
    (pp_in_event_buf)->signaling_data_to_raise.status = ((pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_OK) 
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT)
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT)
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE)
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE) 
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_FILE)) ? ASM_COMMON_SESSION_STATUS_OK: ASM_COMMON_SESSION_STATUS_FAILURE;
    (pp_in_event_buf)->signaling_data_to_raise.asmlib_sd_event_buffer_handle = (uint32_t*)(pp_in_event_buf);/*lint !e740 expose general data type since ASMLIB_SD_EVENT is internal */
    (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.event_type_mask = (ASM_SESSION_EVENT_TYPE)in_type_flags;

    (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.region_type=in_point_region_type;
    (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.match_id = in_point_match_id;
    (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.point_type = in_point_index_type;
	(pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.isNearGC = false;

    /* Fill data for OUT event */
    /* save index event */
    memcpy((pp_out_event_buf)->signaling_data.p_index_event, &index_event, sizeof(ASMLIB_SD_INDEX_EVENT));
    (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice= 
        &((pp_out_event_buf)->signaling_data.p_index_event->rap_before_splice);
    SD_XI64Set(&((pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice->pts), 
        &(index_event.rap_before_splice.pts));
    SD_XI64Set(&((pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice->packet_number), 
        &(index_event.rap_before_splice.packet_number));
    SD_XI64Set(&((pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice->time_offset), 
        &(index_event.rap_before_splice.time_offset));
    /* save splice event pts (for real splice_out it is equal to index.pts) - except GAP when there is no PTS */
    if ((in_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) && (out_point_region_type!=E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT))
    {
        SD_XI64Set(&((pp_out_event_buf)->signaling_data.p_splice_event->splice_point_pts), 
            &(index_event.rap_before_splice.pts));
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_splice_event.splice_point_pts=&((pp_out_event_buf)->signaling_data.p_splice_event->splice_point_pts);		
    }

    /* save splice if there is splice event */
    if ((rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u) 
    {
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_splice_event.point_type=splice_event.point_type;
        SD_XI64Set(&((pp_out_event_buf)->signaling_data.p_splice_event->splice_point_pts),&(splice_event.splice_point_pts));
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_splice_event.splice_point_pts=&((pp_out_event_buf)->signaling_data.p_splice_event->splice_point_pts);
        SD_XI64Set(&((pp_out_event_buf)->signaling_data.p_splice_event->duration_info.duration),&(splice_event.duration_info.duration));
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_splice_event.duration=&((pp_out_event_buf)->signaling_data.p_splice_event->duration_info.duration);
    }

    /* save rules if there are rules */
    if ((rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) 
    {
        (pp_out_event_buf)->signaling_data.p_rules_event->payload_length=rules_event.payload_length;
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_rules_event.payload_length=&((pp_out_event_buf)->signaling_data.p_rules_event->payload_length);
        memcpy(((pp_out_event_buf)->signaling_data.p_rules_event->rules_payload),
            rules_event.rules_payload,
            (size_t)((pp_out_event_buf)->signaling_data.p_rules_event->payload_length));
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_rules_event.rules_payload=(pp_out_event_buf)->signaling_data.p_rules_event->rules_payload;
    }

    /* fill general data for out_event */
    (pp_out_event_buf)->signaling_data_to_raise.hSharedSessionHandle = pEntry->hSharedSession;
    (pp_out_event_buf)->signaling_data_to_raise.status = ((pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_OK) 
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE) 
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_FILE)) ? ASM_COMMON_SESSION_STATUS_OK: ASM_COMMON_SESSION_STATUS_FAILURE;
    (pp_out_event_buf)->signaling_data_to_raise.asmlib_sd_event_buffer_handle = (uint32_t*)(pp_out_event_buf);/*lint !e740 expose general data type since ASMLIB_SD_EVENT is internal */

    /* fill external signaling data for out_event */
    (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.event_type_mask = (ASM_SESSION_EVENT_TYPE)out_type_flags;

    (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.region_type=out_point_region_type;
    (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.match_id = out_point_match_id;
    (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.p_index_event.point_type = out_point_index_type;
	(pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.isNearGC = false;
	 
	/* set special flag for main which is near GC hole */
	if ( (in_point_region_type == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) &&
		 (out_point_region_type == E_ASMLIB_SD_REGION_TYPE_MAIN))
	{
		(pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.isNearGC = true;
	}
	if ( (out_point_region_type == E_ASMLIB_SD_REGION_TYPE_GAP_SKIPPED_SPOT) &&
		 (in_point_region_type == E_ASMLIB_SD_REGION_TYPE_MAIN))
	{
		(pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.isNearGC = true;
	}
		
    /* If not cancelled, call callback func. 
    Decide on order of callbacks based on return_order */
    ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);
    ASM_ERR_AB(pEntry->fetch_request_details!=NULL);
    ASM_ERR_AB(pEntry->fetch_request_details->dataNfyClbk!=NULL);

    if ((pp_in_event_buf)->signaling_data.p_splice_event!=NULL)
    {
        ASM_LOG_LOW_REPORT_4("in_splice_pts=%s out_splice_pts=%s in_type_flags=%d out_type_flags=%d",
            SD_XI64ToChar(&((pp_in_event_buf)->signaling_data.p_splice_event->splice_point_pts)),
            SD_XI64ToChar(&((pp_out_event_buf)->signaling_data.p_splice_event->splice_point_pts)),
            in_type_flags,
            out_type_flags);
    }
    
    ASM_LOG_LOW_REPORT_4("in_timeoffset=(%d,%d) out_timeoffset=(%d,%d)",
        xint64_t_high(&(pp_in_event_buf)->signaling_data.p_index_event->rap_before_splice.time_offset),
        xint64_t_low(&(pp_in_event_buf)->signaling_data.p_index_event->rap_before_splice.time_offset),
        xint64_t_high(&(pp_out_event_buf)->signaling_data.p_index_event->rap_before_splice.time_offset),
        xint64_t_low(&(pp_out_event_buf)->signaling_data.p_index_event->rap_before_splice.time_offset));

    if (pEntry->fetch_request_details->fetch_return_data_order==E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD) 
    {
        /* send in_event first */
        pEntry->raised_match_counter++;
        (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.match_counter=pEntry->raised_match_counter;
        pEntry->fetch_request_details->dataNfyClbk(pEntry->fetch_request_details->hRequest,
            pEntry->hSession,
            result_metadata_index,
            &(pp_in_event_buf)->signaling_data_to_raise);
        is_in_buffer_allocated=false; /* will be released by the client */

        ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);

        pEntry->raised_match_counter++;
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.match_counter=pEntry->raised_match_counter;
        pEntry->fetch_request_details->dataNfyClbk(pEntry->fetch_request_details->hRequest,
            pEntry->hSession,
            result_metadata_index,
            &(pp_out_event_buf)->signaling_data_to_raise);
        is_out_buffer_allocated=false; /* will be released by the client */
        pEntry->fetch_result_data.fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_COMPLETED;
    }
    else
    {
        /* send out_event first */
        pEntry->raised_match_counter++;
        (pp_out_event_buf)->signaling_data_to_raise.signaling_data_ext.match_counter=pEntry->raised_match_counter;
        pEntry->fetch_request_details->dataNfyClbk(pEntry->fetch_request_details->hRequest,
            pEntry->hSession,
            result_metadata_index,
            &(pp_out_event_buf)->signaling_data_to_raise);
        is_out_buffer_allocated=false; /* will be released by the client */

        ASM_SD_PLAYBACK_CHECK_AND_SET_CANCEL_STATUS((!pEntry->is_cancelling_fetch), pEntry->fetch_result_data.fetchCompletionStatus, E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED);

        pEntry->raised_match_counter++;
        (pp_in_event_buf)->signaling_data_to_raise.signaling_data_ext.match_counter=pEntry->raised_match_counter;
        pEntry->fetch_request_details->dataNfyClbk(pEntry->fetch_request_details->hRequest,
            pEntry->hSession,
            result_metadata_index,
            &(pp_in_event_buf)->signaling_data_to_raise);
        is_in_buffer_allocated=false; /* will be released by the client */
        pEntry->fetch_result_data.fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_COMPLETED;
    }

    ASM_EXIT_POINT

        /* if buffer was allocated but not sent to client, release buffer */
        if (is_in_buffer_allocated==true) 
        {
            stat=SD_EVENT_ReleaseEventBuffer(
                pp_in_event_buf);
            ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
        }
        if (is_out_buffer_allocated==true) 
        {
            stat=SD_EVENT_ReleaseEventBuffer(
                pp_out_event_buf);
            ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
        }

        if(pEntry != NULL)
        {
            if (pEntry->fetch_result_data.fetchCompletionStatus==E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED)
            {
                /* sync. call */
                stat = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_CANCEL_FETCH, false,true);
                ASM_ERR_OK_GO(stat);
            }
            else 
            {
                if(pEntry->fetch_result_data.fetchCompletionStatus!=E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL)
                {
                    /* if E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL it means that new fetch request has been called */
                    /* sync. call */
                    stat = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_FETCH_DONE, false,true);
                    ASM_ERR_OK_GO(stat);
                }
            }
        }
        ASM_LOG_FN_EXIT(stat);
        return;
}

static void SD_PlaybackFetchComplete(SD_PLAYBACK_ENTRY* pEntry)
{
    SYSTEM_STATUS return_status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SD_PlaybackFetchComplete");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_GO(pEntry!=NULL);
    ASM_ERR_GO(pEntry->fetch_request_details!=NULL);
    ASM_ERR_GO(pEntry->fetch_request_details->completeClbk!=NULL);


    return_status = ((pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_OK) 
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE)
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE) 
        || (pEntry->fetch_result_data.nReadStatus==E_ASMLIB_MPL_API_READ_STATUS_END_OF_FILE)) ? ASM_COMMON_SESSION_STATUS_OK: ASM_COMMON_SESSION_STATUS_FAILURE;

    /* in case request was cancelled before it was completed, update completion status as "cancelled" */
    if((pEntry->is_cancelling_fetch==true) && (pEntry->fetch_result_data.fetchCompletionStatus==E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL)) 
    {
        pEntry->fetch_result_data.fetchCompletionStatus = E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED;
    }

    if (pEntry->fetch_result_data.fetchCompletionStatus == E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED) 
    {
        return_status = ASM_COMMON_SESSION_STATUS_OK;
    }


    ASM_LOG_LOW_REPORT_4("Calling completion callback: hRequest=%d fetchStatus=%d nReadStatus=%d return_status=0x%x",
        pEntry->fetch_request_details->hRequest,
        pEntry->fetch_result_data.fetchCompletionStatus,
        pEntry->fetch_result_data.nReadStatus,
        return_status);
    pEntry->fetch_request_details->completeClbk(pEntry->fetch_request_details->hRequest,
        pEntry->hSession,
        pEntry->fetch_result_data.fetchCompletionStatus,
        return_status);

    /* clean fetch request and result relevant data */
    SdCleanFetchRequestData(pEntry->fetch_request_details);
    pEntry->fetch_request_details=NULL;
    SdCleanFetchResultData(&pEntry->fetch_result_data);
    pEntry->is_cancelling_fetch=false;

    ASM_EXIT_POINT


        return;

}

/** 
* @brief main thread's function.
* @pre SD_PLAYBACK_Init
* 
* @param p_user_data private data
* 
* @return oid
* 
* @temporal synchronous, long 
* @sa SD_PLAYBACK_Init
*/
static void *SdPlaybackThreadMain(void  *p_user_data)
{
    bool                  is_running = true;
    PLAYBACK_CONTROL_MESSAGE msg;
    SD_PLAYBACK_OUT_PARAMS   out_params;
    SYSTEM_STATUS                status = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SdPlaybackNfyThread");

    ASM_LOG_LOW_REPORT_0("Aquiring SdPlaybackThreadSem");
    status=SD_OS_PORT_AcquireSemaphore(&SdPlaybackThreadSem);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    ASM_LOG_LOW_REPORT_0("Releasing SdPlaybackThreadSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdPlaybackThreadSem);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    /* At this point the thread id is guaranteed to be valid */

    /* This call will release the INITERM semaphore and allow the next thread
    to be created */
    SD_INITERM_ThreadIsUp("asmlib_sd_playback_nfy");

    /* Start running the server until a server termination request is received */
    while (is_running)
    {
        ASM_LOG_HIGH_REPORT_0("Playback Reading message");

        /* block until a request is received */
        status = SD_OS_PORT_GetMessage(
            &SdPlaybackQHandle,
            (void *)&msg,
            sizeof(msg));
        ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

        ASM_LOG_HIGH_REPORT_1("Playback got message: %d", msg.tag);

        switch (msg.tag)
        {
        case E_SD_PLAYBACK_FSM_INPUT_CONTROL_MESSAGE:
            status = SdPlayback_HandleFSMInput(&msg);
            ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
            break;
        case E_SD_PLAYBACK_DATA_BUFFER_UPDATED_CONTROL_MESSAGE:
            HandleBufferUpdatedNfy(msg.data.buffer_updated_event.hSession);
            break;
        case E_SD_PLAYBACK_CREATE_SESSION_CONTROL_MESSAGE:
            status = HandleOpenSession(
                msg.data.create_session_event.hSharedSession,
                msg.data.create_session_event.hSession);

            if (msg.done_callback != NULL)
            {
                out_params.tag = E_SD_PLAYBACK_CREATE_SESSION_CONTROL_MESSAGE;
                out_params.params.session_status.return_status = status;
                msg.done_callback(&out_params,
                    NULL,
                    status);
            }
            break;

        case E_SD_PLAYBACK_DESTROY_SESSION_CONTROL_MESSAGE:
            status = HandleCloseSession(
                msg.data.destroy_session_event.hSession);
            if (msg.done_callback != NULL)
            {
                out_params.tag = E_SD_PLAYBACK_DESTROY_SESSION_CONTROL_MESSAGE;
                out_params.params.session_status.return_status = status;
                msg.done_callback(&out_params,
                    NULL,
                    status);
            }

            break;

        case E_SD_PLAYBACK_CHANGE_SESSION_STATE_CONTROL_MESSAGE:
            status = HandleChangeSessionState(
                msg.data.change_session_state_event.hSession,
                msg.data.change_session_state_event.eSessionState);
            if (msg.done_callback != NULL)
            {
                out_params.tag = E_SD_PLAYBACK_CHANGE_SESSION_STATE_CONTROL_MESSAGE;
                out_params.params.session_status.return_status = status;
                msg.done_callback(&out_params,
                    NULL,
                    status);
            }

            break;

        case E_SD_PLAYBACK_FETCH_REQUEST_CONTROL_MESSAGE:

            status = HandleFetchRequest(msg.data.fetch_request_event.hSession,
                msg.data.fetch_request_event.fetch_data);
            /* update client's output parameter */
            *(msg.data.fetch_request_event.hRequest)=msg.data.fetch_request_event.fetch_data->hRequest;
            if (!SYSTEM_STATUS_IS_OK(status)) 
            {
                /* release fetch_data */
                SdCleanFetchRequestData(msg.data.fetch_request_event.fetch_data);
            }
            else
            {
                status = ASM_COMMON_STATUS_ASYNCHRONOUS;
            }
            if (msg.done_callback != NULL)
            {
                out_params.tag = E_SD_PLAYBACK_FETCH_REQUEST_CONTROL_MESSAGE;
                out_params.params.fetch_request.return_status = status;
                out_params.params.fetch_request.hRequest = *(msg.data.fetch_request_event.hRequest);
                msg.done_callback(&out_params,
                    NULL,
                    status);
            }
            break;
        case E_SD_PLAYBACK_TERM_CONTROL_MESSAGE:
            HandlePlaybackTerm(&is_running);
            break;

        case E_SD_PLAYBACK_CONTROL_MESSAGE_INVALID:
        case E_SD_PLAYBACK_CONTROL_MESSAGE_LAST:
            ASM_LOG_ERROR_0("Invalid message to task");
            break;
        }
    } /* while (is_running) */

    status=SD_OS_PORT_DestroyThread(&SdPlaybackQHandle,&SdPlaybackThread,&SdPlaybackContextHandle);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    SD_INITERM_ThreadIsDown("asmlib_sd_playback_nfy");

    ASM_LOG_HIGH_REPORT_0("SD Playback thread down");

    ASM_EXIT_POINT
        return NULL;
}

/** 
* @brief Handle open new playback session, on playback thread
* @pre SD_PLAYBACK_OpenSession
* 
* @param 
* @param 
* 
* @return ASM_COMMON_STATUS_OK upon success
*         ASM_COMMON_STATUS_FAILURE otherwise 
*
* @temporal synchronous, immediate
* @sa SD_PLAYBACK_OpenSession
*/
static SYSTEM_STATUS HandleOpenSession(
                                       ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
                                       ASM_COMMON_SESSION_HANDLE hSession)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SD_PLAYBACK_ENTRY* pEntry=NULL;
    ASMLIB_SUBSCRIPTION_STATUS subscriptionStatus;

    DIAG_DECLARE_FUNCTION("HandleOpenSession");

    /* get if dynamic is enabled */
    status=ASMLIB_MPL_GetCurrentSubscriptionStatus(&subscriptionStatus);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    pEntry=SdFindPlaybackEntryBySession(hSession);
    if (pEntry) 
    {
        ASM_LOG_ERROR_1("Session with hSession=0x%x already exists!",hSession);
        ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

    pEntry=SdGetFreePlaybackEntry();
    if (!pEntry) 
    {
        ASM_LOG_ERROR_1("No more room for hSession=0x%x!",hSession);
        ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }


    /* all the rest of struct values are initialized at "clean" */
    pEntry->hSession=hSession;
    pEntry->hSharedSession=hSharedSession;
    pEntry->is_session_running = false;
    pEntry->is_subscription_enabled = (subscriptionStatus==E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED) ? true : false;

    ASM_EXIT_POINT

        return status;

}

/** 
* @brief Handle open new playback session, on playback thread
* @pre SD_PLAYBACK_CloseSession
* 
* @param 
* @param 
* 
* @return ASM_COMMON_STATUS_OK upon success
*         ASM_COMMON_STATUS_FAILURE otherwise 
*
* @temporal synchronous, immediate
* @sa SD_PLAYBACK_CloseSession
*/
static SYSTEM_STATUS HandleCloseSession(
                                        ASM_COMMON_SESSION_HANDLE hSession)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS lock_status = ASM_COMMON_STATUS_OK;
    SD_PLAYBACK_ENTRY* pEntry=NULL;
    bool bLocked=false;

    DIAG_DECLARE_FUNCTION("HandleCloseSession");

    pEntry=SdFindPlaybackEntryBySession(hSession);
    if (!pEntry) 
    {
        ASM_LOG_ERROR_1("Session with hSession=0x%x doesnt exist!",hSession);
        ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    ASM_ERR_AB(hSession==pEntry->hSession);

    /* stop getting from MPL notifications about data buffer updates in MSM */
    /*status=ASMLIB_MPL_API_UnRegisterIndexMonitorCallback(pEntry->hSession);
    ASM_ERR_OK_GO(status);*/

    /* cancel active fetch request, if any */
    if (pEntry->fetch_request_details!=NULL) 
    {
        ASM_LOG_LOW_REPORT_2("Playback session with hSession=0x%x has active fetch request hRequest=0x%x.Cancelling request.",
            hSession,pEntry->fetch_request_details->hRequest);
        /* sync. */
        pEntry->is_cancelling_fetch = true;
        (void)SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_CANCEL_FETCH, false,false);
    }

    /* clean entry */
    status = ASMLIB_SD_Playback_Lock(&bLocked);
    ASM_ERR_OK_GO(status);
    SdCleanPlaybackEntry(pEntry);

    status=ASM_COMMON_STATUS_OK;

    ASM_EXIT_POINT	 
        (void)ASMLIB_SD_Playback_Unlock(&bLocked, &lock_status);

    return status;

}

/** 
* @brief Handle change playback session state, on playback thread.
* @pre SD_PLAYBACK_ChangeSessionState
* 
* @param 
* @param 
* 
* @return ASM_COMMON_STATUS_OK upon success
*         ASM_COMMON_STATUS_FAILURE otherwise 
*
* @temporal synchronous, immediate
* @sa SD_PLAYBACK_ChangeSessionState
*/
static SYSTEM_STATUS HandleChangeSessionState(
    ASM_COMMON_SESSION_HANDLE hSession,
    ASMLIB_SD_ASM_SESSION_STATE eSessionState)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SD_PLAYBACK_ENTRY* pEntry=NULL;

    DIAG_DECLARE_FUNCTION("HandleChangeSessionState");

    pEntry=SdFindPlaybackEntryBySession(hSession);
    if (!pEntry) 
    {
        ASM_LOG_ERROR_1("Session with hSession=0x%x doesnt exist!",hSession);
        ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    ASM_ERR_AB(hSession==pEntry->hSession);

    switch(eSessionState) {
    case E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING:
        if (pEntry->is_session_running) 
        {
            ASM_LOG_WARNING_0("Got E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING while session is already in running state!");

        }
        else
        {
            pEntry->is_session_running=true;
            /* inside this MPL saves this clbk and register index to MSM with MPL's clbk */
            status=ASMLIB_MPL_API_RegisterIndexMonitorCallback(pEntry->hSession,
                ASMLIB_SD_PLAYBACK_BufferUpdatedNfy,
                (void *)pEntry->hSession);/*lint !e923 expose general data type to enable generic cookie */
            ASM_ERR_OK_GO(status);
        }
        break;
    case E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED:
        if (!pEntry->is_session_running) 
        {
            ASM_LOG_WARNING_0("Got E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED while session is already in suspended state!");
        }
        else
        {
            /* stop getting from MPL notifications about data buffer updates in MSM */
            status=ASMLIB_MPL_API_UnRegisterIndexMonitorCallback(pEntry->hSession);
            ASM_ERR_OK_GO(status);
            /* cancel active fetch request, if any */
            if (pEntry->fetch_request_details!=NULL) 
            {
                ASM_LOG_LOW_REPORT_2("Playback session with hSession=0x%x has active fetch request hRequest=0x%x.Cancelling request.",
                    hSession,pEntry->fetch_request_details->hRequest);
                /* sync. */
                pEntry->is_cancelling_fetch = true;
                status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_CANCEL_FETCH, false,false);
            }
        }

        break;
    default:
        break;
    }

    ASM_EXIT_POINT

        return status;

}

/** 
* @brief Handle new fetch request, on playback thread
* @pre SD_PLAYBACK_OpenSession
* 
* @param 
* @param 
* 
* @return ASM_COMMON_STATUS_OK upon success
*         ASM_COMMON_STATUS_FAILURE otherwise 
*
* @temporal synchronous, immediate
* @sa SD_PLAYBACK_OpenSession
*/
static SYSTEM_STATUS HandleFetchRequest(ASM_COMMON_SESSION_HANDLE hSession,
                                        SD_PLAYBACK_FETCH_REQUEST_DATA *fetch_data)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SD_PLAYBACK_ENTRY* pEntry=NULL;

    DIAG_DECLARE_FUNCTION("HandleFetchRequest");

    /* find session with this session_id (error if not found or not running) */
    pEntry=SdFindPlaybackEntryBySession(hSession);
    if (!pEntry) 
    {
        ASM_LOG_ERROR_1("Playback session with hSession=0x%x not exists!",hSession);
        ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    if (pEntry->is_session_running==false) 
    {
        ASM_LOG_ERROR_1("Playback session with hSession=0x%x is not in running state!",hSession);
        ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    /* check that no active fetch is running on this session (error if found) */
    if (pEntry->fetch_request_details!=NULL) 
    {
        ASM_LOG_ERROR_2("Playback session with hSession=0x%x has active fetch request hRequest=0x%x!",
            hSession,pEntry->fetch_request_details->hRequest);
        ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

    /* allocate new hRequest, update playback_entry and assign handle to given *hRequest */
    fetchRequestCounter++;
    pEntry->fetch_request_details = fetch_data;
    pEntry->fetch_request_details->hRequest = fetchRequestCounter;

    /* send FSM message (async. to playback thread) and return */
    status = SdPlayback_SendInput(pEntry, E_SD_PLAYBACK_EV_NEW_FETCH_REQUEST, true, false);
    ASM_ERR_OK_GO(status);

    ASM_EXIT_POINT

        return status;

}


/** 
* @brief Terminate playback thread
* @pre SD_PLAYBACK_Term
* 
* @param p_is_running thread status to be changed
* 
* @temporal synchronous, immediate
* @sa SD_PLAYBACK_Term
*/
static void HandlePlaybackTerm(bool *p_is_running)
{ 
    uint32_t i = 0u;
    SYSTEM_STATUS stat;

    DIAG_DECLARE_FUNCTION("HandlePlaybackTerm");

    /* time to stop the loop, and exit this thread */
    *p_is_running = false;

    /* validity check */
    if((DsdMemoryPool == NULL) || (SdPlaybackList == NULL) || (DsdPlaybackListAllocator == NULL) ||(DsdFetchDataListAllocator==NULL))
    {
        stat = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
        ASM_ERR_OK_GO(stat);
    }

    /* deallocate fetch data list */
    for (i = 0u; i < (sd_max_playbacks*SD_PLAYBACK_MAX_FETCH_REQUESTS_PER_SESSION); i++)
    {
        SdCleanFetchRequestData(&(fetch_data_pool[i]));
    }  
    stat = MEMMAN_API_FreeElementP(DsdMemoryPool,DsdFetchDataListAllocator,fetch_data_pool);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
    fetch_data_pool=NULL;
    stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool,DsdFetchDataListAllocator);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
    DsdFetchDataListAllocator = NULL;

    /* deallocate SdPlaybackList */
    for (i = 0u; i < sd_max_playbacks; i++)
    {
        SdCleanPlaybackEntry(&(SdPlaybackList[i]));
        stat=ASMLIB_FSM_DestroyInstance(SdPlaybackList[i].playback_fsm);
        SdPlaybackList[i].playback_fsm = ASMLIB_FSM_ILLEGAL_INSTANCE_HANDLE;
        ASM_ERR_OK_GO(stat);
    }  
    stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdPlaybackListAllocator, SdPlaybackList);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
    SdPlaybackList=NULL;
    stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdPlaybackListAllocator);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
    DsdPlaybackListAllocator = NULL;

    sd_max_playbacks = 0U;

    DsdMemoryPool = NULL;

    /* destroy the FSM definition */
    stat = ASMLIB_FSM_DestroyDefinition(hAsmFsmDefinition);
    if(!SYSTEM_STATUS_IS_OK(stat))
    {
        ASM_LOG_ERROR_1("ASMLIB_FSM_DestroyDefinition finished with status = 0x%x", stat);
    }

    stat = ASMLIB_FSM_Term();
    if(!SYSTEM_STATUS_IS_OK(stat))
    {
        ASM_LOG_ERROR_1("ASMLIB_FSM_Term finished with status = 0x%x", stat);
    }

    ASM_EXIT_POINT

        /* deallocate all common resources */
        ASM_LOG_HIGH_REPORT_0("SD Playback closes SdPlaybackQSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_DestroySemaphore(&SdPlaybackQSem)));

    return;
}

/* find free entry in playbacks table */
static SD_PLAYBACK_ENTRY* SdGetFreePlaybackEntry(void)
{
    uint32_t i = 0u;
    SD_PLAYBACK_ENTRY* ret = NULL;

    DIAG_DECLARE_FUNCTION("SdGetFreePlaybackEntry");

    for (i = 0u; i<sd_max_playbacks; i++) {
        if (SdPlaybackList[i].hSession == ASM_COMMON_SESSION_HANDLE_INVALID) {
            ret = &SdPlaybackList[i];
            break;
        }
    }

    ASM_ERR_GO(ret);

    ASM_EXIT_POINT

        return ret;
}

/* find playback entry with a given session_id */
static SD_PLAYBACK_ENTRY* SdFindPlaybackEntryBySession(const ASM_COMMON_SESSION_HANDLE hSession)
{
    uint32_t i = 0u;
    SD_PLAYBACK_ENTRY* ret = NULL;

    DIAG_DECLARE_FUNCTION("SdFindPlaybackEntryBySession");

    for (i = 0u; i<sd_max_playbacks; i++) {
        if (SdPlaybackList[i].hSession == hSession) {
            ret = &SdPlaybackList[i];
            break;
        }
    }

    return ret;
}

/* find playback entry by fetch request */
static SD_PLAYBACK_ENTRY* SdFindPlaybackEntryByFetchRequest(const ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest)
{
    uint32_t i = 0u;
    SD_PLAYBACK_ENTRY* ret = NULL;

    DIAG_DECLARE_FUNCTION("SdFindPlaybackEntryBySession");

    for (i = 0u; i<sd_max_playbacks; i++) {
        if (SdPlaybackList[i].fetch_request_details!=NULL) 
        {
            if ((SdPlaybackList[i].fetch_request_details->is_set) &&
                (SdPlaybackList[i].fetch_request_details->hRequest==hRequest)) {
                    ret = &SdPlaybackList[i];
                    break;
            }
        }
    }

    return ret;
}

/* find free entry in fetch_data */
static SD_PLAYBACK_FETCH_REQUEST_DATA* SdGetFreeFetchEntry(void)
{
    uint32_t i = 0u;
    SD_PLAYBACK_FETCH_REQUEST_DATA* ret = NULL;

    DIAG_DECLARE_FUNCTION("SdGetFreeFetchEntry");

    for (i = 0u; i<(sd_max_playbacks*SD_PLAYBACK_MAX_FETCH_REQUESTS_PER_SESSION); i++) {
        if (!fetch_data_pool[i].is_set) {
            ret = &fetch_data_pool[i];
            break;
        }
    }

    ASM_ERR_GO(ret);

    ASM_EXIT_POINT

        return ret;
}

/* clean entry in playbacks table */
static void SdCleanPlaybackEntry(SD_PLAYBACK_ENTRY* pEntry)
{
    DIAG_DECLARE_FUNCTION("SdCleanPlaybackEntry");

    pEntry->hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
    pEntry->hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
    pEntry->is_session_running = false;
    pEntry->is_cancelling_fetch = false;
    pEntry->is_subscription_enabled = false;
    pEntry->raised_match_counter = ASMLIB_SD_MATCH_COUNTER_INVALID;

    SdCleanFetchResultData(&pEntry->fetch_result_data);

    ASM_ERR_AB(pEntry->fetch_request_details==NULL);

    ASM_EXIT_POINT

        return;

}
/* clean fetch data in fetch data buffer */
static void SdCleanFetchRequestData(SD_PLAYBACK_FETCH_REQUEST_DATA* pFetchRequest)
{
    pFetchRequest->completeClbk = NULL;
    pFetchRequest->dataNfyClbk = NULL;
    pFetchRequest->fetch_direction = E_ASMLIB_FETCH_DIRECTION_INVALID;
    pFetchRequest->fetch_return_data_order = E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID;
    pFetchRequest->hRequest = ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID;
    pFetchRequest->is_monitor_on = false;
    pFetchRequest->is_read_by_position = false;
    pFetchRequest->is_read_from_disk_on = false;
    pFetchRequest->requested_position_by_milli_sec = i64zero;
    pFetchRequest->requested_metadata_index = ASMLIB_METADATA_INDEX_INVALID;
    pFetchRequest->uncompleted_spot_match_id = ASMLIB_SD_MATCH_ID_INVALID;
    pFetchRequest->is_set=false;

}
/* clean fetch data in fetch data buffer */
static void SdCleanFetchResultData(SD_PLAYBACK_FETCH_RESULT_DATA* pFetchResultData)
{
    pFetchResultData->byteRead=0u;
    pFetchResultData->fetchCompletionStatus=E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL;
    pFetchResultData->hNewMetadataIndex = ASMLIB_METADATA_INDEX_INVALID;
    pFetchResultData->nReadStatus=E_ASMLIB_MPL_API_READ_STATUS_OK;
    pFetchResultData->nSectionLength=0u;
    memset(pFetchResultData->pSectionData,0,ASMLIB_SD_MAX_RECORDED_INFO_SIZE);
    pFetchResultData->p_cursor=pFetchResultData->pSectionData;	
}



/*----------------------------------------------------------------------------*/
/* called at init time once for on each entry */
static SYSTEM_STATUS SdPlayback_InitFSM(const SD_PLAYBACK_ENTRY* pEntry)
{
    SYSTEM_STATUS	stat = ASM_COMMON_SESSION_STATUS_OK;
    ASMLIB_FSM_INIT	init; /* FSM initialization structure */
    int8_t			name_str[20];

    DIAG_DECLARE_FUNCTION("SdPlayback_InitFSM");
    ASM_LOG_FN_ENTRY();
    /* initialize identical values for all fsm instances */
    memset( &init, 0, sizeof(ASMLIB_FSM_INIT)); 

    init.fsm_definition_handle	= hAsmFsmDefinition;
    init.callback				= NULL;
    init.init_state				= (uint16_t)SD_PLAYBACK_ST_IDLE;
    init.timeout_callback		= NULL; 

    /* create an associated finite state machine per item */
    init.data = (void *)(pEntry);

    stat = ASMLIB_FSM_CreateInstance (&init, (ASMLIB_FSM_INSTANCE_HANDLE*)(&(pEntry->playback_fsm)));

    if (SYSTEM_STATUS_IS_OK (stat)) 
    {
        sprintf ((char *)name_str, "SD_Play:0x%08X", pEntry->hSession);
        stat = ASMLIB_FSM_SetName ((pEntry->playback_fsm), name_str);
    }

    ASM_LOG_FN_EXIT(stat);

    return stat;
}

/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS SdPlayback_SendInput(const SD_PLAYBACK_ENTRY* pEntry,
                                          SD_PLAYBACK_REQUEST_TYPE fsm_input, 
                                          bool is_async,
                                          bool is_action)
{
    SYSTEM_STATUS stat = ASM_COMMON_SESSION_STATUS_OK;
    PLAYBACK_CONTROL_MESSAGE	msg;     /* message to be sent in case of asynchronous handling */

    DIAG_DECLARE_FUNCTION("SdPlayback_SendInput");
    ASM_LOG_FN_ENTRY();

    if (is_async == true) 
    {
        /* send message to handle state transitions */
        msg.tag = E_SD_PLAYBACK_FSM_INPUT_CONTROL_MESSAGE;
        msg.data.fsm_input_data.eInput = fsm_input;
        msg.data.fsm_input_data.hSession = pEntry->hSession;
        stat = SD_OS_PORT_SendMessage(&SdPlaybackQHandle,
            (void *)&msg,
            sizeof(msg));
        ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
    } 
    else 
    {
        /* process the input by the FSM immediately */
        if ((pEntry != NULL) && (pEntry->hSession != ASM_COMMON_SESSION_HANDLE_INVALID)) 
        {
            if (is_action == false)
            {
                stat = ASMLIB_FSM_Input(pEntry->playback_fsm, (uint16_t)fsm_input);
            }
            else
            {
                stat = ASMLIB_FSM_SetNextInput(pEntry->playback_fsm, (uint16_t)fsm_input);
            }
        }
        else
        {
            ASM_LOG_WARNING_0("Illegal starter handle");
        }
    }

    ASM_ASSERT(SYSTEM_STATUS_IS_OK (stat));

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(stat);
    return stat;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS SdPlayback_HandleFSMInput(const PLAYBACK_CONTROL_MESSAGE* msg)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
    SD_PLAYBACK_ENTRY* pEntry = NULL;

    DIAG_DECLARE_FUNCTION("SdPlayback_HandleFSMInput");
    ASM_LOG_FN_ENTRY();

    ASM_ERR_CHECK_RAISE(msg != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    pEntry=SdFindPlaybackEntryBySession(msg->data.fsm_input_data.hSession);
    ASM_ERR_CHECK_RAISE(pEntry!=NULL,status,ASM_COMMON_SESSION_STATUS_NOT_FOUND);

    if(pEntry->playback_fsm != ASMLIB_FSM_ILLEGAL_INSTANCE_HANDLE)
    {
        status = SdPlayback_SendInput(pEntry, msg->data.fsm_input_data.eInput, false, false);
    }

    ASM_EXIT_POINT

        ASM_LOG_FN_EXIT(status);
    return status;

}


/** 
* @brief parses one byte from the buffer, 
* including buffer boundries checks
* @pre 
* 
* @param p_parser 
* @param p_one_uchar 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS SdPlaybackParseUchar(
    SD_PLAYBACK_ENTRY *pEntry, 
    uint8_t *p_one_uchar)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SdPlaybackParseUchar");

    *p_one_uchar = *(pEntry->fetch_result_data.p_cursor);

    stat = SdPlaybackMoveCurser(pEntry, 1); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

    ASM_EXIT_POINT
        return stat;
}

/** 
* @brief parses 4 bytes from the buffer, into a long, 
* in an big/little endian safe mode, including buffer boundries checks
* @pre 
* 
* @param p_parser 
* @param p_one_ulong 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS SdPlaybackParseUlong(
    SD_PLAYBACK_ENTRY *pEntry, 
    uint32_t *p_one_ulong)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
    int i;

    DIAG_DECLARE_FUNCTION("SdPlaybackParseUlong");

    *p_one_ulong = 0u;

    for (i=0; i<4; i++)
    {
        stat = SdPlaybackParseUchar(pEntry, &oneChar); 
        ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
        *p_one_ulong <<= 8u;
        *p_one_ulong += oneChar;

    }

    ASM_EXIT_POINT
        return stat;
}

static SYSTEM_STATUS SdPlaybackParseXI64(
    SD_PLAYBACK_ENTRY *pEntry, 
    xint64_t *p_one_xi64)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint32_t low;
    int32_t high;

    DIAG_DECLARE_FUNCTION("SdPlaybackParseXI64");

    SD_XI64SetLong(p_one_xi64, 0, 0u);

    stat = SdPlaybackParseUlong(pEntry, (uint32_t*)&high); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    stat = SdPlaybackParseUlong(pEntry, &low); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

    SD_XI64SetLong(p_one_xi64, high, low);


    ASM_EXIT_POINT
        return stat;
}

/** 
* @brief parses 2 bytes from the buffer, into a short, 
* in an big/little endian safe mode, including buffer boundries checks
* @pre 
* 
* @param p_parser 
* @param p_one_ushort 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
/*static SYSTEM_STATUS SdPlaybackParseUshort(
SD_PLAYBACK_ENTRY *pEntry, 
uint16_t *p_one_ushort)
{
SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
uint8_t oneChar;
int i;

DIAG_DECLARE_FUNCTION("SdPlaybackParseUshort");

*p_one_ushort = 0u;

for (i=0; i<2; i++)
{
stat = SdPlaybackParseUchar(pEntry, &oneChar); 
ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
*p_one_ushort = (uint16_t)(*p_one_ushort << 8);
*p_one_ushort += oneChar;
}

ASM_EXIT_POINT
return stat;
}*/


/** 
* @brief move the parser forword or backwords (negitave n values) n bytes. 
* The function will make sure that buffer boundries aren't passed.
* @pre 
* 
* @param p_parser 
* @param n 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS SdPlaybackMoveCurser(
    SD_PLAYBACK_ENTRY *pEntry, 
    int n)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    int bytesReadInt = (int)pEntry->fetch_result_data.byteRead + n;

    DIAG_DECLARE_FUNCTION("SdPlaybackMoveCurser");

    ASM_ERR_CHECK_RAISE((bytesReadInt >= 0), stat, ASM_COMMON_STATUS_FAILURE);

    (pEntry->fetch_result_data.p_cursor) += n;
    pEntry->fetch_result_data.byteRead = (uint32_t)bytesReadInt;

    ASM_ERR_CHECK_RAISE((pEntry->fetch_result_data.byteRead <= pEntry->fetch_result_data.nSectionLength), stat, ASM_COMMON_STATUS_FAILURE);	

    ASM_EXIT_POINT
        return stat;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SD_Playback_Lock(bool *pbLocked)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SD_Playback_Lock");

    *pbLocked = false;

    status = SYSTEMUTIL_THR_MutexLock(&ASMLIB_SD_Playback_Mutex);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        *pbLocked = true;
    }

    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_SD_Playback_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SD_Playback_Unlock");

    if(true == *pbLocked)
    {
        status = SYSTEMUTIL_THR_MutexUnlock(&ASMLIB_SD_Playback_Mutex);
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

static xint64_t SdPlaybackAddPts(const xint64_t* pVar, const xint64_t* pAddPts)
{
    xint64_t nVar = *pVar;
    xint64_t asmlibMaxPtsValue=SD_GetAsmlibMaxPtsValue();

    nVar = xint64_t_add(&nVar, pAddPts);

    if(xint64_t_cmp(&nVar, &asmlibMaxPtsValue) >= 0)
    {
        nVar = xint64_t_sub(&nVar, &asmlibMaxPtsValue);
    }

    return nVar;
}

static xint64_t SdPlaybackSubPts(const xint64_t* pVar, const xint64_t* pSubPts)
{
    xint64_t nVar = *pVar;
    xint64_t wrapEndPts = i64zero;
    xint64_t asmlibMaxPtsValue=SD_GetAsmlibMaxPtsValue();

    if(xint64_t_cmp(pSubPts, pVar) > 0)
    {
        wrapEndPts = xint64_t_add(pVar, &asmlibMaxPtsValue);
    }
    else
    {
        wrapEndPts = *pVar;
    }

    nVar = xint64_t_sub(&wrapEndPts, pSubPts);

    return nVar;
}


