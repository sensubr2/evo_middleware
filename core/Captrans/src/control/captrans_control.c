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

#include <sys/mman.h>
#include <sys/stat.h>

#include "diag_log.h"
#include "sam.h"
#include "system_job.h"
#include "systemalarm.h"
#include "systemlang.h"
#include "captrans_private_common.h"
#include "captrans_control.h"
#include "captrans_config.h"
#include "captrans_input.h"
#include "captrans_output.h"
#include "captrans_input_if.h"
#include "captrans_itc.h"
#include "captrans_utils.h"
#include "captrans_decode_ttx.h"
#include "captrans_decode_dvb.h"
#include "captrans_decode_cc.h"
#include "captrans_encode_webvtt.h"
#include "captrans_encode_ttml.h"
#include "captrans_input_esdecode.h"
#include "captrans_http.h"
#include "errno.h"
#ifdef CAPTRANS_TEST
#include "../../test/inc/captrans_test_control.h"
#endif
#include "ms.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif
#include "xi64api.h"
#include "hnsm_api.h"

extern STATUS HNSMS_SessionGetXconnBySessionHandle(HNSMS_SESSION_HANDLE playSessionID, XCONNECTION *xconn);

#define CAPTRANS_CONTROL_MAX_PENDING_REQUESTS 4U

#define CAPTRANS_SAM_CLIENT_ID (5)

#define BEGIN_END_TIME_LENGTH (10)
#define END_TIME_STRING "end=\""
#define BEGIN_TIME_STRING "begin=\""
#define TEMP_NAME "\\TEMP.TTM"
#define VALID_FLAG "\\TEMP_V.TTM"
#define CAPTRANS_READ_CHUNK_SIZE 16384 /*16k bytes*/

typedef struct CAPTRANS_CONTROL_PendingRequest_tag
{
    CAPTRANS_HTTP_Handle        connection_handle;
    CAPTRANS_CONNECTION_TYPE    connection_type;
    SYSTEMLOCATOR_Handle        content_loc;
    uint8_t                     destination_address[CAPTRANS_MAX_IP_STRING];
    CAPTRANS_CONTROL_MIME_TYPE  mime_type;
    uint32_t                    TTLMs;
}CAPTRANS_CONTROL_PendingRequest;

/* EVO_PORT START */
typedef struct
{
    CAPTRANS_Handle handle;
    CAPTRANS_ConnPset pset;
    XLONG file_handle;
}CAPTRANS_Transcode_JobData;
/* EVO_PORT END */

PRIVATE uint8_t f_captrans_control_pending_requests_count = 0U;
static CAPTRANS_CONTROL_PendingRequest f_captrans_control_pending_requests[CAPTRANS_CONTROL_MAX_PENDING_REQUESTS];
static SYSTEMALARM_ALARM_HANDLE f_captrans_control_pending_tll_hdl = SYSTEMALARM_HANDLE_ILLEGAL;

CAPTRANS_CONTROL_JOB *captrans_job;
sem_t captrans_job_list_sem;
PRIVATE int f_captrans_control_gob_list_sem_timeout = CAPTRANS_SEM_TIMEOUT;

static MPM_ESDECODE_COMPONENT_HANDLE f_comp_handle = SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID;
static uint32_t f_supported_types = SVM_CAPTRANS_ESDECODE_DATA_TYPE_NONE;

static SYSTEM_STATUS CAPTRANS_CONTROL_LockJobs(void);
static void CAPTRANS_CONTROL_UnlockJobs(void);
static CAPTRANS_CONTROL_JOB *CAPTRANS_CONTROL_GetJobByHandle(uint32_t stream_handle);
static SYSTEM_STATUS CAPTRANS_CONTROL_InitJobLists(void);

static SYSTEM_STATUS CAPTRANS_CONTROL_CloseJobLists(void);

static void CAPTRANS_CONTROL_ResetControlJob(CAPTRANS_CONTROL_JOB *job);

static SYSTEM_STATUS CAPTRANS_CONTROL_HandleConnection(CAPTRANS_CONTROL_JOB *job, CAPTRANS_Handle connection_handle, CAPTRANS_CONNECTION_TYPE connection_type, CAPTRANS_CONTROL_MIME_TYPE mime_type);

static void CAPTRANS_CONTROL_MpmStcAlarmCallback(MPM_STC_TAG tag, ClockValue pts, MPM_STC_USER_COOKIE cookie);

static void CAPTRANS_CONTROL_UpdatePendingCues(CAPTRANS_CONTROL_JOB *job);
static void CAPTRANS_CONTROL_DoUpdatePendingCues(const void* params);

static void CAPTRANS_CONTROL_TransferSubtitleFile(const void* params);
static void CAPTRANS_CONTROL_TranscodeTimingNotify(MCM_MEDIACONN_HANDLE hMC, xint64_t orig_PTS, xint64_t tx_PTS, xint64_t tx_ms);
static xint64_t CAPTRANS_CONTROL_ConvertPTSToMilliseconds(const CAPTRANS_CONTROL_JOB *job, ClockValue pts);

static void * CAPTRANS_CONTROL_JOB_ThreadEntry(void * arg);
static void CAPTRANS_CONTROL_DecodeData(CAPTRANS_CONTROL_Handle control_handle, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data);
static void CAPTRANS_CONTROL_DoDecodeData(const void* params);

static void CAPTRANS_CONTROL_CheckPendingRequests(void);
static void CAPTRANS_CONTROL_RemovePendingConnection(bool needsClose, CAPTRANS_HTTP_Handle connection_handle);

static void CAPTRANS_CONTROL_CheckPendingTTL(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle);
static void CAPTRANS_CONTROL_TransferAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle);
static void CAPTRANS_CONTROL_StartTransferTimer(CAPTRANS_CONTROL_JOB *control_job);
static void CAPTRANS_CONTROL_StopTransferTimer(CAPTRANS_CONTROL_JOB *control_job);
static void CAPTRANS_CONTROL_FlushJobCueListOnSeek(MCM_MEDIACONN_HANDLE hMC);

static SYSTEM_STATUS ValidateStartAndEndTime(xint64_t *start_time, xint64_t *end_time);

static int32_t ExtractBeginTimeFromChunkData(uint8_t* chunk_data, uint32_t chunk_length);
static void ParseEndTimeMs(char *data,int offset, int32_t *end_time_ms);
static SYSTEM_STATUS FindTheResumePointToWriteNewSubtitleData(XLONG sam_handle,int32_t begin_time_ms,XLONG sam_handle_temp);
static SYSTEM_STATUS DeleteIfTempFileExistsOrCreate(char *temp_file_name, XLONG *sam_handle_temp);
static void GetFolderNameFromFilePath(char *file_path, char *folder_name);



/* ITC Events and Payloads */
#define CAPTRANS_CONTROL_JOB_EV_BASE                0x00U
#define CAPTRANS_CONTROL_JOB_DECODE_DATA            (CAPTRANS_CONTROL_JOB_EV_BASE + 0x01U)
#define CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES    (CAPTRANS_CONTROL_JOB_EV_BASE + 0x02U)
#define CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE     (CAPTRANS_CONTROL_JOB_EV_BASE + 0x03U)
#define CAPTRANS_CONTROL_SHUTDOWN_THREAD                (CAPTRANS_CONTROL_JOB_EV_BASE + 0x04U)

typedef struct
{
    CAPTRANS_CONTROL_Handle control_handle;
}CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES_PL;

typedef struct
{
    CAPTRANS_CONTROL_Handle control_handle;
    CAPTRANS_HTTP_Handle    http_job_handle;
} CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD;
/* Define the CAPTRANS CONTROL JOB event handler table */
static CAPTRANS_EVENT_HANDLER CAPTRANS_CONTROL_JOB_handler[] =
{
    {CAPTRANS_CONTROL_JOB_DECODE_DATA,          CAPTRANS_CONTROL_DoDecodeData,              "CAPTRANS_CONTROL_EV_DECODE_DATA"},
    {CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES,  CAPTRANS_CONTROL_DoUpdatePendingCues,       "CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES"},
    {CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE,   CAPTRANS_CONTROL_TransferSubtitleFile,       "CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE"},
    {CAPTRANS_EV_TERMINATION,               NULL,                                           "CAPTRANS_EV_TERMINATION"} /* terminate list */
};

/*===========================================================================*/
/**  @brief Performs the initialisation of the CAPTRANS_CONTROL module. This
  *  includes the allocation of dynamic memory for the control job array, the
  *  vbi job array and the alarm call array. In addition, CAPTRANS's decoding
  *  control functions are registered with MPM via the MPM_ESDECODE interface.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  None
  *  @post Memory for the various job arrays will have been allocated
  *  @post CAPTRANS's decoding functions will have been registered with MPM
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    SVM_CAPTRANS_ESDECODE_SET_LOCATORS pfn;
    MPM_ESDECODE_COMPONENT_HANDLE comp_handle_http;
    MPM_ESDECODE_COMPONENT_HANDLE comp_handle_transfer;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* Initialise job list semaphore */
    if (sem_init(&captrans_job_list_sem, 0, 1U) != CAPTRANS_POSIX_OK)
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to initialise job list semaphore"));
        l_status = CAPTRANS_STATUS_NOT_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Init()))
    {
        l_status |= CAPTRANS_STATUS_NOT_OK;
    }

    /* Initialise job lists */
    l_status |= CAPTRANS_CONTROL_InitJobLists();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to initialise job list"));
    }

    /* Also initialise CAPTRANS input */
    l_status |= CAPTRANS_INPUT_EsDecode_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to initialise CAPTRANS_INPUT_EsDecode"));
    }

    /* Add more types as they become supported */
    f_supported_types  = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
    f_supported_types += SVM_CAPTRANS_ESDECODE_DATA_TYPE_TELETEXT;
    f_supported_types += SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE;
    f_supported_types += SVM_CAPTRANS_ESDECODE_DATA_TYPE_CC_708;

    /* Register callbacks with MPM */
    l_status |= SVM_CAPTRANS_ESDECODE_RegisterMCType(
#ifdef ENABLE_LP64_SUPPORT
                          (uintptr_t)MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP,
#else
                                     MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP,
#endif
                                     f_supported_types,
                                     CAPTRANS_CONTROL_Open,
                                     CAPTRANS_CONTROL_Configure,
                                     CAPTRANS_CONTROL_StartFiltering,
                                     CAPTRANS_CONTROL_StartDecoding,
                                     CAPTRANS_CONTROL_FlushBuffer,
                                     CAPTRANS_CONTROL_StopFiltering,
                                     CAPTRANS_CONTROL_StopDecoding,
                                     CAPTRANS_CONTROL_Close,
                                     &comp_handle_http);

    l_status |= SVM_CAPTRANS_ESDECODE_RegisterMCType(
#ifdef ENABLE_LP64_SUPPORT
	                  (uintptr_t)MCM_MEDIACONN_TYPE_TRANSCODE_TO_DISK,
#else
                                 MCM_MEDIACONN_TYPE_TRANSCODE_TO_DISK,
#endif
                                 f_supported_types,
                                 CAPTRANS_CONTROL_Open,
                                 CAPTRANS_CONTROL_Configure,
                                 CAPTRANS_CONTROL_StartFiltering,
                                 CAPTRANS_CONTROL_StartDecoding,
                                 CAPTRANS_CONTROL_FlushBuffer,
                                 CAPTRANS_CONTROL_StopFiltering,
                                 CAPTRANS_CONTROL_StopDecoding,
                                 CAPTRANS_CONTROL_Close,
                                 &comp_handle_transfer);

    l_status |= SVM_CAPTRANS_ESDECODE_RegisterMCType(
#ifdef ENABLE_LP64_SUPPORT
                      (uintptr_t)MCM_MEDIACONN_TYPE_TRANSFER_TO_HTTP,
#else
                                 MCM_MEDIACONN_TYPE_TRANSFER_TO_HTTP,
#endif
                                 f_supported_types,
                                 CAPTRANS_CONTROL_Open,
                                 CAPTRANS_CONTROL_Configure,
                                 NULL,
                                 NULL,
                                 NULL,
                                 NULL,
                                 NULL,
                                 CAPTRANS_CONTROL_Close,
                                 NULL);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to register with MPM"));
    }

    pfn = CAPTRANS_CONTROL_SetLocators;
    l_status |= SVM_CAPTRANS_ESDECODE_RegisterEx(comp_handle_http, pfn);
    l_status |= SVM_CAPTRANS_ESDECODE_RegisterEx(comp_handle_transfer, pfn);
    l_status |= SVM_CAPTRANS_ESDECODE_RegisterLocatorConfigForTransfer(pfn);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to register TYPE_SET_LOCATORS call-back with MPM"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return (status);
}

/*===========================================================================*/
/**  @brief Performs the termination of the CAPTRANS_CONTROL module. This
  *  includes the freeing of previously allocated dynamic memory and the
  *  unregistering of CAPTRANS's decoding control functions.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  None
  *  @post The CAPTRANS_CONTROL module will be ready for re-initialisation, if
  *        required.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* UnRegister callbacks with MPM */
    l_status |= SVM_CAPTRANS_ESDECODE_UnRegister(f_comp_handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to un-register with MPM"));
    }

    l_status |= CAPTRANS_INPUT_EsDecode_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate CAPTRANS_INPUT_EsDecode"));
    }

    /* Stop and/or close any active jobs, freeing memory as appropriate */
    (void)sem_destroy(&captrans_job_list_sem);

    (void)SYSTEMALARM_Cancel(f_captrans_control_pending_tll_hdl);

    (void)SYSTEMALARM_Term();

    /* Free pending connections */
    for(i = 1U; i < CAPTRANS_CONTROL_MAX_PENDING_REQUESTS; i++)
    {
        if(f_captrans_control_pending_requests[i].connection_type == CAPTRANS_CONNECTION_TYPE_HTTP)
        {
            status = CAPTRANS_HTTP_Close(f_captrans_control_pending_requests[i].connection_handle);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("could not close pending connection"));
            }
        }
        if(f_captrans_control_pending_requests[i].content_loc != SYSTEMLOCATOR_NULL_HANDLE)
        {
            (void)SYSTEMLOCATOR_Delete(f_captrans_control_pending_requests[i].content_loc);
        }
    }

    /* Free decoder list */
    l_status |= CAPTRANS_CONTROL_CloseJobLists();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to close and destroy job list"));
    }

    /* Re-initialise supported types */
    f_supported_types = SVM_CAPTRANS_ESDECODE_DATA_TYPE_NONE;

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return (status);
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  open a decoder instance. CAPTRANS is capable of providing multiple decoder
  *  instances with decoding services for a range of caption stream types.
  *  MPM must call this function for every decoder instance that it wishes to
  *  open, providing a unique stream handle in each case.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMTER_ERROR if the supplied handle is
  *          invalid or already in use.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  None
  *  @post The decoder will have been initialised
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Open(MPM_ESDECODE_STREAM_HANDLE stream_handle, bool is_transcode)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_Open");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Open stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        if (stream_handle != SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID)
        {
            uint32_t l_free_index = captrans_num_captrans_jobs;

            for (i = 0U; i < captrans_num_captrans_jobs; i++)
            {
                if (captrans_job[i].stream_handle == (uint32_t)stream_handle)
                {
                    /* stream_handle already exists */
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u already exists", stream_handle));
                    status = MPM_ESDECODE_STATUS_PARAMETER_ERROR;
                    break;
                }
                else if ((captrans_job[i].state == CAPTRANS_CONTROL_JOB_STATE_UNDEF) &&
                         (l_free_index == captrans_num_captrans_jobs))
                {
                    l_free_index = i;
                }
                else
                {
                    /* check next entry */
                }
            }

            if (l_free_index != captrans_num_captrans_jobs)
            {
                /* Found a free slot, initialise the output and open a corresponding CAPTRANS_INPUT_EsDecode */
                if( is_transcode==true && SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_Init(&captrans_job[l_free_index].output_handle))==false )
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to initialise output"));
                }
                else if (is_transcode==true && SYSTEM_STATUS_IS_OK(CAPTRANS_INPUT_EsDecode_Open(stream_handle))==false)
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to open CAPTRANS_INPUT_EsDecode"));
                    (void)CAPTRANS_OUTPUT_Term(captrans_job[l_free_index].output_handle);
                }
                else
                {
                    status = MPM_ESDECODE_STATUS_OK;
                    captrans_job[l_free_index].state = CAPTRANS_CONTROL_JOB_STATE_OPENED;
                    captrans_job[l_free_index].stream_handle = (uint32_t)stream_handle;
                    captrans_job[l_free_index].is_transcode = is_transcode;
                    captrans_job[l_free_index].transfer_alarm = (uint32_t)NULL;
                }
            }
        }
        else
        {
            /* Invalid handle passed in */
            status = MPM_ESDECODE_STATUS_PARAMETER_ERROR;
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid handle passed in"));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  configure a decoder instance. CAPTRANS will then make preparations to start
  *  filtering, processing and delivering the data associated with the
  *  specified media connection.
  *
  *  The data_source parameter is a generic means of providing the decoder with
  *  access to the data that is to be decoded. For data types that are carried in
  *  PES packets, the structure consists of a tpid filter id and the path of an
  *  es filter that decoder can use to filter the incoming data stream. The
  *  tpid filter must have previously been attached to a ts channel and
  *  configured with the tpid value of the elementary stream bearing the data.
  *
  *  @param[in] connection_handle - the current media connection handle
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] data_source - used by CAPTRANS to access the data
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMETER_ERROR if there is an error or
  *          inconsistency in a supplied parameter.
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must have been opened
  *  @pre  This decoder instance must not be currently decoding data.
  *  @pre  MPM must have made the necessary preparations in order to give
  *        CAPTRANS access to the elementary stream carrying the data.
  *  @post The decoder will have connected to the source of the data and will
  *        have prepared a buffer to accept it.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Configure(
                                        MCM_MEDIACONN_HANDLE connection_handle,
                                        MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                        MPM_ESDECODE_DATA_SOURCE data_source,
                                        MCM_MEDIACONN_TYPE connection_type)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_PARAMETER_ERROR;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_Configure");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Configure stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);
        if (current_job != NULL)
        {
            /* Just check that we are in the right state */
            if (current_job->state == CAPTRANS_CONTROL_JOB_STATE_OPENED)
            {
                if(current_job->is_transcode==true)
                {
                    /* Stream handle has been recognised and job is in right state */
                    c_status = CAPTRANS_STATUS_OK;

                    /* Save data in job list */
                    current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_UNDEF;
                    CAPTRANS_MEMCPY(&current_job->data_source, &data_source, sizeof(current_job->data_source));

#ifdef CAPTRANS_TEST
                    if (current_job->data_source.data_type != MPM_ESDECODE_DATA_TYPE_TEST)
#endif
                    {
                        /* Call CAPTRANS_INPUT_EsDecode_Configure() to set up incoming buffer et al */
                        /* Stream handle has been recognised and job is in right state */
                        c_status = CAPTRANS_INPUT_EsDecode_Configure(connection_handle,
                                                                     stream_handle,
                                                                     data_source,
                                                                     connection_type);
                    }

                    switch (current_job->data_source.data_type)
                    {
                        case SVM_CAPTRANS_ESDECODE_DATA_TYPE_TELETEXT:
                            current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_TELETEXT;
                            break;

                        case SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES:
                            current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES;
                            break;

                        case SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE:
                            current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE;
                            break;

                        case SVM_CAPTRANS_ESDECODE_DATA_TYPE_CC_708:
                            current_job->data_type = CAPTRANS_INPUT_DATA_TYPE_CC_708;
                            break;

#ifdef CAPTRANS_TEST
                        case MPM_ESDECODE_DATA_TYPE_TEST:
                            current_job->data_type  = CAPTRANS_INPUT_DATA_TYPE_TEST;
                            break;
#endif

                        default:
                            c_status = CAPTRANS_STATUS_NOT_OK;
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("Data type 0x%x not handled", (unsigned int)current_job->data_source.data_type));
                            break;
                    }
                }
                else
                {
                    /*
                     * Setting status to OK because in case of transfer use case
                     * only updating media connection alone required and no decoder
                     * configuration is needed.
                     */
                    c_status = CAPTRANS_STATUS_OK;
                }
                if (c_status == CAPTRANS_STATUS_OK)
                {
                    current_job->state = CAPTRANS_CONTROL_JOB_STATE_CONFIGURED;
                    current_job->media_connection = connection_handle;
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Can't configure from job state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  start filtering on a decoder instance. CAPTRANS will then start the CDI
  *  elementary filter device allocated for this stream and will store any
  *  incoming data in a buffer.
  *
  *  Note that MPM must then call CAPTRANS_CONTROL_StartDecoder before any
  *  processing of the incoming data will be done.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must have previously been configured
  *  @post If successful, this decoder will have commenced filtering of data.
  *  @post In the event of an error, this decoder will remain in the
  *        "configured" state.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StartFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_StartFiltering");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Start filtering for stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_CONTROL_JOB_STATE_CONFIGURED)
            {
                /* Change state early in case data arrives before next function returns */
                current_job->state = CAPTRANS_CONTROL_JOB_STATE_FILTERING;

                c_status = CAPTRANS_STATUS_OK;
                if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TELETEXT)
                {
                    c_status |= CAPTRANS_DECODE_TTX_New(&current_job->decoder_handle);
                    c_status |= CAPTRANS_DECODE_TTX_Init(current_job->decoder_handle, current_job->output_handle, current_job->stream_handle, CAPTRANS_CONTROL_PostCue, current_job->data_source.data_system_object);
                    c_status |= CAPTRANS_INPUT_EnableCaptionDelivery(current_job->stream_handle,
                                                                    CAPTRANS_CONTROL_DecodeData,
                                                                    current_job->stream_handle,
                                                                    &current_job->input_handle);
                    if(!SYSTEM_STATUS_IS_OK(MS_RegisterTranscodeOutputTimingHandler( current_job->media_connection, CAPTRANS_CONTROL_TranscodeTimingNotify)))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("MS_RegisterTranscodeOutputTimingHandler FAILED"));
                    }

                }
                else if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
                {
                    c_status |= CAPTRANS_DECODE_DVB_New(&current_job->decoder_handle);
                    c_status |= CAPTRANS_DECODE_DVB_Init(current_job->decoder_handle, current_job->output_handle, current_job->stream_handle, CAPTRANS_CONTROL_PostCue, current_job->data_source.data_system_object);
                    c_status |= CAPTRANS_INPUT_EnableCaptionDelivery(current_job->stream_handle,
                                                                    CAPTRANS_CONTROL_DecodeData,
                                                                    current_job->stream_handle,
                                                                    &current_job->input_handle);
                    if(!SYSTEM_STATUS_IS_OK(MS_RegisterTranscodeOutputTimingHandler( current_job->media_connection, CAPTRANS_CONTROL_TranscodeTimingNotify)))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("MS_RegisterTranscodeOutputTimingHandler FAILED"));
                    }

                    if(!SYSTEM_STATUS_IS_OK(MS_RegisterNfyTranscodeSeek(current_job->media_connection, (MS_TRANSCODE_SEEK_NOTIFY_FUNC)CAPTRANS_CONTROL_FlushJobCueListOnSeek)))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("MS_RegisterNfyTranscodeSeek FAILED"));
                    }

                }
#ifdef CAPTRANS_TEST
                else if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TEST)
                {
                    c_status |= CAPTRANS_TEST_EnableCaptionDelivery(current_job->stream_handle, CAPTRANS_CONTROL_DecodeData);
                    if(!SYSTEM_STATUS_IS_OK(MS_RegisterTranscodeOutputTimingHandler( current_job->media_connection, CAPTRANS_CONTROL_TranscodeTimingNotify)))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("MS_RegisterTranscodeOutputTimingHandler FAILED"));
                    }

                }
#endif
                else if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE) ||
                         (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708))
                {
                    c_status = CAPTRANS_STATUS_OK;
                }
                else
                {
                    c_status = CAPTRANS_STATUS_NOT_OK;
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Data type %d not recognised", current_job->data_source.data_type));
                }

#ifdef CAPTRANS_TEST
                if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
                {
                    /* Now start filtering on the CAPTRANS_INPUT_EsDecode interface */
                    c_status |= CAPTRANS_INPUT_EsDecode_StartFiltering(stream_handle);
                }

                if (c_status != CAPTRANS_STATUS_OK)
                {
                    /* Start filter operation failed - go back to configured */
                    current_job->state = CAPTRANS_CONTROL_JOB_STATE_CONFIGURED;
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to start filter %08x", c_status));
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Cannot start filtering from state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  start decoding on a decoder instance. CAPTRANS will then start to process
  *  any incoming data from the stream.
  *
  *  Note that final data delivery and display may be further controlled by
  *  other external factors: e.g. for STB displayed captions, delivery can be
  *  enabled or disabled by the caption presentation component using the
  *  CAPTRANS_INPUT interface.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMETER_ERROR if the stream handle is not
  *          recognised.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  Filtering must have previously been started for this stream
  *  @post If successful, this decoder will have commenced processing of data.
  *  @post In the event of an error, this decoder will remain in the
  *        "filtering" state.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StartDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;
    SYSTEMLOCATOR_Type locator_type;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_StartDecoding");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Start decoding for stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_CONTROL_JOB_STATE_FILTERING)
            {
                c_status = CAPTRANS_STATUS_OK;
                current_job->state = CAPTRANS_CONTROL_JOB_STATE_DECODING;

#ifdef CAPTRANS_TEST
                if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
                {
                    c_status = CAPTRANS_INPUT_EsDecode_StartDecoding(stream_handle);
                }

                /* Set size to write all available data in one go here */
                if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708)
                {
                    c_status |= CAPTRANS_DECODE_CC_New(&current_job->decoder_handle);
                    c_status |= CAPTRANS_DECODE_CC_Init(current_job->decoder_handle, current_job->output_handle, current_job->stream_handle, CAPTRANS_CONTROL_PostCue, current_job->data_source.data_system_object);
                    c_status |= CAPTRANS_INPUT_EnableCaptionDelivery(current_job->stream_handle,
                                                                    CAPTRANS_CONTROL_DecodeData,
                                                                    current_job->stream_handle,
                                                                    &current_job->input_handle);
                    if(!SYSTEM_STATUS_IS_OK(MS_RegisterTranscodeOutputTimingHandler( current_job->media_connection, CAPTRANS_CONTROL_TranscodeTimingNotify)))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("MS_RegisterTranscodeOutputTimingHandler FAILED"));
                    }

                }

                status = SYSTEMLOCATOR_GetType(current_job->dst_locator, &locator_type);
                if (locator_type == SYSTEMLOCATOR_TYPE_FILE)
                {
                    CAPTRANS_CONTROL_InitiateTranscodeContentToDisk(current_job->dst_locator);
                }
                else
                {
                    CAPTRANS_CONTROL_CheckPendingRequests();
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Job not in right state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle not recognised %u", (uint32_t)stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  flush CAPTRANS's PES data buffer. CAPTRANS will then reset the buffer
  *  pointers and notify decoders that the reset has occurred.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_PARAMETER_ERROR if the stream handle is not
  *          recognised.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @post If successful, the incoming buffer for this .
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_FlushBuffer(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_FlushBuffer");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Flush buffer for stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            c_status = CAPTRANS_STATUS_OK;
            if (current_job->state > CAPTRANS_CONTROL_JOB_STATE_OPENED)
            {
#ifdef CAPTRANS_TEST
                if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
                {
                    c_status = CAPTRANS_INPUT_EsDecode_FlushBuffer(stream_handle);
                }

                /* TODO: Flush pending cue list */
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Job not in right state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle not recognised %u", (uint32_t)stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the low threshold notification level of the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] low_threshold - the low threshold level to set in bytes
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any error.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_SetSubLowThreshold(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                 uint32_t low_threshold)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_SetSubLowThreshold");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Set low threshold %d on stream_handle %u", low_threshold, stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
#ifdef CAPTRANS_TEST
            if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
            {
                c_status = CAPTRANS_INPUT_EsDecode_SetSubLowThreshold(stream_handle,
                                                                      low_threshold);
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  write data into the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] address - the address of the source data
  *  @param[in] nm_bytes - the number of bytes of data to write
  *
  *  @return the number of bytes written (may be less than the number requested)
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
uint32_t CAPTRANS_CONTROL_WriteSubData(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                      uint8_t *address,
                                      uint32_t num_bytes)
{
    CAPTRANS_CONTROL_JOB *current_job = NULL;
    uint32_t num_bytes_written = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_WriteSubData");

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
#ifdef CAPTRANS_TEST
            if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
            {
                num_bytes_written = CAPTRANS_INPUT_EsDecode_WriteSubData(stream_handle,
                                                                         address,
                                                                         num_bytes);
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    return num_bytes_written;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  write data into the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] pts - PTS timestamp associated with the data being written
  *  @param[in] address - the address of the source data
  *  @param[in] nm_bytes - the number of bytes of data to write
  *
  *  @return the number of bytes written (may be less than the number requested)
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
uint32_t CAPTRANS_CONTROL_WriteSubDataEx(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                         PTS pts,
                                         uint8_t *address,
                                         uint32_t num_bytes)
{
    CAPTRANS_CONTROL_JOB *current_job = NULL;
    uint32_t num_bytes_written = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_WriteSubDataEx");

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_CONTROL_JOB_STATE_OPENED)
            {
#ifdef CAPTRANS_TEST
                if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
                {
                    num_bytes_written = CAPTRANS_INPUT_EsDecode_WriteSubDataEx(stream_handle,
                                                                               pts,
                                                                               address,
                                                                               num_bytes);
                }
            }
            else
            {
                /* Job not in right state */
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Job not in right state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    return num_bytes_written;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  get the status of the incoming subtitle buffer.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] size - the address of a uint32_t in which to place the size of the buffer
  *  @param[in] occupancy - the address of a uint32_t in which to place the number of used bytes
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_GetSubBufferState(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                uint32_t *size,
                                                uint32_t *occupancy)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;
    CAPTRANS_INPUT_DATA_TYPE data_type = CAPTRANS_INPUT_DATA_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_GetSubBufferState");

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            data_type = current_job->data_type;
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();

#ifdef CAPTRANS_TEST
        if (data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
        {
            c_status = CAPTRANS_INPUT_EsDecode_GetSubBufferState(stream_handle,
                                                                 size,
                                                                 occupancy);
        }
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    return status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the discard mode of the decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] discard_mode - the discard mode to set for the decoder (true for discard, false for don't discard)
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_SetSubDiscardMode(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                bool discard_mode)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_SetSubDiscardMode");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Set discard mode %d on stream_handle %u", discard_mode, stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
#ifdef CAPTRANS_TEST
            if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
            {
                c_status = CAPTRANS_INPUT_EsDecode_SetSubDiscardMode(stream_handle,
                                                                     discard_mode);
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  set the media-connection locators for the decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *  @param[in] src_locator - the media-connection source locator
  *  @param[in] dst_locator - the media-connection destination locator
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on failure.
  *
  *  @pre  This decoder must previously have been configured.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_SetLocators(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                SYSTEMLOCATOR_Handle src_locator,
                                                SYSTEMLOCATOR_Handle dst_locator)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_SetLocators");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Set locators on stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state > CAPTRANS_CONTROL_JOB_STATE_OPENED)
            {
                if(current_job->src_locator != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    (void)SYSTEMLOCATOR_Delete(current_job->src_locator);
                }
                if(current_job->dst_locator != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    (void)SYSTEMLOCATOR_Delete(current_job->dst_locator);
                }
                c_status = SYSTEMLOCATOR_Clone(src_locator,&current_job->src_locator);
                c_status |= SYSTEMLOCATOR_Clone(dst_locator,&current_job->dst_locator);
                if(SYSTEM_STATUS_IS_OK(c_status))
                {
                    c_status = CAPTRANS_STATUS_OK;
                }
                DIAG_LOG_INFO(CAPTRANS_LogID, ("Locators set for stream_handle %d", stream_handle));
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Job not in right state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u not recognised", stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  stop decoding on a caption stream.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  Decoding on this decoder instance must previously have been started.
  *  @post CAPTRANS will have halted the processing of data, returning to the
  *        "filtering" state.
  *  @post MPM may choose to either resume decoding or stop filtering.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StopDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_StopDecoding");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Stop decoding on stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_CONTROL_JOB_STATE_DECODING)
            {
                CAPTRANS_CONTROL_DECODEDATA_LOCK(current_job);
                c_status = CAPTRANS_STATUS_OK;
                /* Stop decoder succeeded - we are back to filtering */
                current_job->state = CAPTRANS_CONTROL_JOB_STATE_FILTERING;

#ifdef CAPTRANS_TEST
                if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
                {
                    c_status = CAPTRANS_INPUT_EsDecode_StopDecoding(stream_handle);
                }

                if(current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708)
                {
                    (void)MS_UnregisterTranscodeOutputTimingHandler(current_job->media_connection);
                    c_status |= CAPTRANS_INPUT_DisableCaptionDelivery(current_job->input_handle);
                    c_status |= CAPTRANS_DECODE_CC_Term(current_job->decoder_handle);
                    c_status |= CAPTRANS_DECODE_CC_Delete(current_job->decoder_handle);
                }
                CAPTRANS_CONTROL_DECODEDATA_UNLOCK(current_job);
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Job not in right state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle not recognised %u", (uint32_t)stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  stop filtering on a decoder instance. CAPTRANS will then stop filtering on
  *  the caption stream for which it is currently configured. Internal data
  *  buffers will be flushed at this time, discarding any data that has been
  *  received but not yet displayed.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion,
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails.
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  Filtering on this decoder instance must previously have been started.
  *  @post CAPTRANS will have halted the filtering of data, returning to the
  *        "configured" state.
  *  @post MPM may choose to either resume filtering or to close the decoder
  *        instance.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_StopFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_StopFiltering");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Stop filtering on stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if (current_job->state == CAPTRANS_CONTROL_JOB_STATE_FILTERING)
            {
                c_status = CAPTRANS_STATUS_OK;

                /* Change state immediately to stop any new data from being processed */
                current_job->state = CAPTRANS_CONTROL_JOB_STATE_CONFIGURED;

#ifdef CAPTRANS_TEST
                if (current_job->data_type != CAPTRANS_INPUT_DATA_TYPE_TEST)
#endif
                {
                    c_status = CAPTRANS_INPUT_EsDecode_StopFiltering(stream_handle);
                }

                if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TELETEXT)
                {
                    (void)MS_UnregisterTranscodeOutputTimingHandler(current_job->media_connection);
                    c_status |= CAPTRANS_INPUT_DisableCaptionDelivery(current_job->input_handle);
                    c_status |= CAPTRANS_DECODE_TTX_Term(current_job->decoder_handle);
                    c_status |= CAPTRANS_DECODE_TTX_Delete(current_job->decoder_handle);
                }
                else if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
                {
                    (void)MS_UnregisterTranscodeOutputTimingHandler(current_job->media_connection);
                    (void)MS_UnRegisterNfyTranscodeSeek(current_job->media_connection);
                    c_status |= CAPTRANS_INPUT_DisableCaptionDelivery(current_job->input_handle);
                    c_status |= CAPTRANS_DECODE_DVB_Term(current_job->decoder_handle);
                    c_status |= CAPTRANS_DECODE_DVB_Delete(current_job->decoder_handle);
                }
#ifdef CAPTRANS_TEST
                else if (current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_TEST)
                {
                    (void)MS_UnregisterTranscodeOutputTimingHandler(current_job->media_connection);
                    c_status = CAPTRANS_STATUS_OK;
                }
#endif
                else if ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE) ||
                         ((current_job->data_type == CAPTRANS_INPUT_DATA_TYPE_CC_708)))
                {
                    c_status = CAPTRANS_STATUS_OK;
                }
                else
                {
                    DIAG_LOG_ERROR(CAPTRANS_LogID, ("Unrecognised data type 0x%x", current_job->data_source.data_type));
                }

                if (c_status != CAPTRANS_STATUS_OK)
                {
                    /* Stop operation failed */
                    current_job->state = CAPTRANS_CONTROL_JOB_STATE_FILTERING;
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Stop operation failed"));
                }
                else /* remove cues in case same job is restarted */
                {
                    for(i = 0U; i < MAXIMUM_PENDING_CUES; i++)
                    {
                        if(current_job->pending_cue_list[i] != CAPTRANS_HANDLE_INVALID)
                        {
                            (void)CAPTRANS_OUTPUT_removeCue(current_job->pending_cue_list[i]);
                            current_job->pending_cue_list[i] = CAPTRANS_HANDLE_INVALID;
                        }
                    }
                }
            }
            else
            {
                /* Job not in right state */
                c_status = CAPTRANS_STATUS_NOT_OK;
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Job not in right state %d", current_job->state));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle not recognised %u", (uint32_t)stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief A callback function, supplied to MPM, called when MPM wishes to
  *  close a decoder instance. CAPTRANS will then free those resources allocated
  *  to the specified decoder instance.
  *
  *  @param[in] stream_handle - identifies the decoder instance
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_HARDWARE_ERROR if some operation on a CDI
  *          device fails
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  *
  *  @pre  This decoder instance must be in an "opened" or "configured" state
  *  @post The resources used by the decoder instance will have been freed.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_Close(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_NOT_OK;
    SYSTEM_STATUS c_status = CAPTRANS_STATUS_PARAMETER_ERROR;
    CAPTRANS_CONTROL_JOB *current_job = NULL;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_Close");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Close stream_handle %u", stream_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        current_job = CAPTRANS_CONTROL_GetJobByHandle((uint32_t)stream_handle);

        if (current_job != NULL)
        {
            if(current_job->is_transcode==true)
            {
                /* Allow close from OPENED and CONFIGURED states */
                if ((current_job->state == CAPTRANS_CONTROL_JOB_STATE_OPENED) ||
                    (current_job->state == CAPTRANS_CONTROL_JOB_STATE_CONFIGURED))
                {
                    /* Now send termination data and close any open connections */
                    for(i = 0U; i < current_job->output_count; i++)
                    {
                        switch(current_job->outputs[i].mime_type)
                        {
                        case CAPTRANS_CONTROL_MIME_TYPE_WEBVTT:
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_ENCODE_WEBVTT_Term(current_job->outputs[i].encoder_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate WebVTT context for job %d", (int)current_job->stream_handle));
                            }
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_ENCODE_WEBVTT_Delete(current_job->outputs[i].encoder_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete WebVTT context for job %d", (int)current_job->stream_handle));
                            }
                            break;
                        case CAPTRANS_CONTROL_MIME_TYPE_TTML:
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_ENCODE_TTML_Term(current_job->outputs[i].encoder_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate TTML context for job %d", (int)current_job->stream_handle));
                            }
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_ENCODE_TTML_Delete(current_job->outputs[i].encoder_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete TTML context for job %d", (int)current_job->stream_handle));
                            }
                            break;
#ifdef CAPTRANS_TEST
                        case CAPTRANS_CONTROL_MIME_TYPE_TEST:
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_CONTROL_TEST_MIME_Term(current_job->outputs[i].encoder_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate TEST_MIME context for job %d", current_job->stream_handle));
                            }
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_CONTROL_TEST_MIME_Delete(current_job->outputs[i].encoder_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete TEST_MIME context for job %d", current_job->stream_handle));
                            }
                            break;
#endif
                        default:
                            break;
                        }
                        if(current_job->outputs[i].connection_type == CAPTRANS_CONNECTION_TYPE_HTTP)
                        {
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_HTTP_Close(current_job->outputs[i].connection_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to close HTTP connection %u", (unsigned int)current_job->outputs[i].connection_handle));
                            }
                        }
                        else if (current_job->outputs[i].connection_type == CAPTRANS_CONNECTION_TYPE_LOCAL)
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_Close: File_Close"));
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_CONTROL_TranscodeFile_Close(current_job->outputs[i].connection_handle)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to close Transfer connection %u", (unsigned int)current_job->outputs[i].connection_handle));
                            }
                        }

                        /* Clean the array for good measure */
                        current_job->outputs[i].connection_type = CAPTRANS_CONNECTION_TYPE_UNDEF;
                        current_job->outputs[i].mime_type = CAPTRANS_CONTROL_MIME_TYPE_UNDEF;
                        current_job->outputs[i].encoder_handle = CAPTRANS_HANDLE_INVALID;
                        current_job->outputs[i].connection_handle = CAPTRANS_HANDLE_INVALID;
                    }
                    /* Empty the array for good measure */
                    current_job->output_count = 0U;

                    c_status = CAPTRANS_INPUT_EsDecode_Close(stream_handle);

                    CAPTRANS_CONTROL_ResetControlJob(current_job);
                }
                else
                {
                    /* Job not in right state */
                    c_status = CAPTRANS_STATUS_NOT_OK;
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Job not in right state %d", current_job->state));
                }
            }
            else
            {
                if(CAPTRANS_HANDLE_INVALID!=current_job->transfer_http_job_handle)
                {
                    CAPTRANS_HTTP_SendDataEx(current_job->transfer_http_job_handle, NULL, 0);
                    if(current_job->file_handle!=SAM_INVALID_FILE_HANDLE)
                    {
                        SAM_Close(CAPTRANS_SAM_CLIENT_ID, current_job->file_handle);
                        current_job->file_handle = SAM_INVALID_FILE_HANDLE;
                    }
                }
                CAPTRANS_CONTROL_ResetControlJob(current_job);
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle not recognised %u", (uint32_t)stream_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        c_status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    CAPTRANS_UTILS_MapCaptransStatusToMpm(c_status, &status);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}

/* EVO_PORT START */
/**  @brief Callback to find out any matched node in a list.
  */
static int32_t matchJobHandle(const void *data, const void *key)
{
    int32_t ret = -1;
    CAPTRANS_Transcode_JobData *p_job_data = (CAPTRANS_Transcode_JobData*)data;

    if (p_job_data->handle == *(CAPTRANS_Handle*)key)
    {
        ret = 0;
    }

    return ret;
}

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS CONTROL, called when
  *  a Control job terminates, or the request is removed from the pending queue.
  *  Subtitle file in disk is closed and corresponding job is freed up.
  *
  *  @param[in] job_handle - identifies the job
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_TranscodeFile_Close(CAPTRANS_Handle job_handle)
{
    CAPTRANS_Transcode_JobData *p_job_data = NULL;
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TranscodeFile_Close");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(job_handle, (void**)&p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_LockHandle() failed."));
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("p_job_data->file_handle %d", p_job_data->file_handle));
        SAM_Close(CAPTRANS_SAM_CLIENT_ID, p_job_data->file_handle);
        if (SYSTEMLOCATOR_NULL_HANDLE != p_job_data->pset.content_loc)
        {
            (void)SYSTEMLOCATOR_Delete(p_job_data->pset.content_loc);
            p_job_data->pset.content_loc = SYSTEMLOCATOR_NULL_HANDLE;
        }

        node = SYSTEMUTIL_DLIST_Find(f_captrans_jobList, &job_handle, matchJobHandle);
        if (NULL == node)
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Handle %#x not found in request list.", job_handle));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Remove(f_captrans_jobList, node)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_Remove() failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeDestroy(node)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_NodeDestroy() failed."));
        }
        else
        {
            (void)SYSTEMUTIL_HDL_UnlockHandle(job_handle);
            (void)CAPTRANS_FREE(p_job_data);
            (void)SYSTEMUTIL_HDL_Destroy(job_handle);
            status = CAPTRANS_STATUS_OK;
        }
    }
    return status;
}
/* EVO_PORT END */

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS decoders, called when
  *  a decoder wishes to output a cue. A decoder may call this function twice,
  *  initially with valid_end_time set to false to indicate a pending cue with no
  *  valid end time, and later set to true to complete posting the cue.
  *  Control may output the cue whilst it is still pending if the stream time
  *  becomes too close to the current STC.
  *
  *  @param[in] cue_handle      - the handle of the cue to post
  *  @param[in] cue_handle      - the handle of the cue to post.
  *                                 If cue_handle = CAPTRANS_HANDLE_INVALID
  *                                 all pending cues are reparsed
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_PostCue(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_CONTROL_JOB *job = NULL;
    uint32_t i;
    bool bFound = true;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_PostCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_CONTROL_GetJobByHandle(control_handle);

        if (job != NULL)
        {
            if(CAPTRANS_HANDLE_INVALID != cue_handle)
            {
                bFound = false;
                for(i = 0U; i < MAXIMUM_PENDING_CUES; i++)
                {
                    if(job->pending_cue_list[i] == CAPTRANS_HANDLE_INVALID)
                    {
                        job->pending_cue_list[i] = cue_handle;
                        bFound = true;
                        break;
                    }
                }
                if(bFound == false)
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Pending cue list full"));
                }
            }
            else
            {
                CAPTRANS_CONTROL_UpdatePendingCues(job);
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("control handle not recognised %u", (uint32_t)control_handle));
        }
        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }


    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/* EVO_PORT START */
/*===========================================================================*/
/**  @brief Initiates encoding of the subtitle data and dumps the data to
  *  a file in disk. Once the user books for transcode, this function gets
  *  called.
  *
  *  @param[in] dst_locator      - the file path where the subt data has to be
  *                                stored.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_InitiateTranscodeContentToDisk(SYSTEMLOCATOR_Handle dst_locator)
{
    CAPTRANS_Transcode_JobData *p_job_data = NULL;
    CAPTRANS_Handle handle = CAPTRANS_HANDLE_INVALID;
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint8_t file_name[CAPTRANS_HTTP_MAX_IP_LEN];

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_InitiateTranscodeContentToDisk");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    p_job_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_Transcode_JobData));

    if (NULL == p_job_data)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to allocate mmeory."));
        return status;
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id,
                                                                        p_job_data,
                                                                        &handle)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_Create() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_AddDataInList(f_captrans_jobList, (void*)p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_CONTROL_InitiateTranscodeContentToDisk: CAPTRANS_UTILS_AddDataInList() failed."));
    }
    else
    {
        p_job_data->handle = handle;
        p_job_data->pset.connection_type = CAPTRANS_CONNECTION_TYPE_LOCAL;
        p_job_data->file_handle = SAM_INVALID_FILE_HANDLE;
        strncpy((char*)p_job_data->pset.mime_type, (char*)"application/ttml+xml", (size_t)CAPTRANS_HTTP_MAX_MIME_LEN);

        status |= SYSTEMLOCATOR_GetStringProperty(dst_locator,
                                SYSTEMLOCATOR_PROPID_S_FILE,
                                (uint32_t)sizeof(file_name),
                                file_name);
        DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_InitiateTranscodeContentToDisk:file_name %s ",file_name));
        strncpy((char*)p_job_data->pset.destination,(char*)file_name, sizeof(file_name));

       (void)CAPTRANS_CONTROL_ConnectionRequest(handle, CAPTRANS_CONNECTION_TYPE_LOCAL);
       status = CAPTRANS_STATUS_OK;
    }
    return status;
}

/*===========================================================================*/
/**  @brief Interface that returns the property set for the specified http or
  *  transcode job.
  *  It is the caller's responsibitlity to free any resource potentially used
  *  by this pset.
  *
  *  @param[in] job_handle - identifies the job
  *  @param[out] pset      - struct containing all properties
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_RetrieveConnPset(CAPTRANS_Handle job_handle,
                                             CAPTRANS_ConnPset *pset,CAPTRANS_CONNECTION_TYPE conn_type)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    void *p_job_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_RetrieveConnPset");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(job_handle, (void**)&p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed (handle %#x).", job_handle));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
         DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_RetrieveConnPset: conn_type %d",conn_type));
        if (conn_type == CAPTRANS_CONNECTION_TYPE_HTTP)
        {
            CAPTRANS_MEMCPY(pset, &(((CAPTRANS_HTTP_JobData*)p_job_data)->pset), sizeof(CAPTRANS_ConnPset));
        }
        else if (conn_type == CAPTRANS_CONNECTION_TYPE_LOCAL)
        {
            CAPTRANS_MEMCPY(pset, &(((CAPTRANS_Transcode_JobData*)p_job_data)->pset), sizeof(CAPTRANS_ConnPset));
        }
#ifdef CAPTRANS_TEST
        else if (conn_type == CAPTRANS_CONNECTION_TYPE_TEST)
        {
            CAPTRANS_MEMCPY(pset, &(((CAPTRANS_HTTP_JobData*)p_job_data)->pset), sizeof(CAPTRANS_ConnPset));
        }
#endif

        (void)SYSTEMUTIL_HDL_UnlockHandle(job_handle);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}
/* EVO_PORT END */

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS HTTP, called when
  *  HTTP receives a request from an external client over HTTP. Control will
  *  either assign the request to an existing control job, or add the
  *  request to the pending requests queue. When assigned to a control job, Control
  *  will call CAPTRANS_HTTP_ConectionEstablished.
  *
  *  @param[in] connection_handle       - identifies the connection request
  *  @param[in] connection_type         - identifies the source type of connection (i.e. HTTP)
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_ConnectionRequest(CAPTRANS_Handle connection_handle, CAPTRANS_CONNECTION_TYPE connection_type)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_ITC_CONNECTION_REQUEST_PL connection_request_pl;
    CAPTRANS_ConnPset connection_pset;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_ITC_CONNECTION_REQUEST_PL);
#else
    uint32_t l_size = sizeof(CAPTRANS_ITC_CONNECTION_REQUEST_PL);
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_ConnectionRequest");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMSET(&connection_pset, 0, sizeof(connection_pset));

    if ((connection_type == CAPTRANS_CONNECTION_TYPE_HTTP) ||
         (connection_type == CAPTRANS_CONNECTION_TYPE_LOCAL))
    {
        status = CAPTRANS_CONTROL_RetrieveConnPset(connection_handle, &connection_pset, connection_type);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Could not retrieve pset from connection"));
        }

        connection_request_pl.connection_handle = connection_handle;
        connection_request_pl.connection_type = connection_type;
        /* To be done */
#if 0
        connection_request_pl.content_loc = connection_pset.content_loc;
#endif
        strncpy(connection_request_pl.destination_address, connection_pset.destination, sizeof(connection_request_pl.destination_address)-1U);
    }
#ifdef CAPTRANS_TEST
    else if(connection_type == CAPTRANS_CONNECTION_TYPE_TEST)
    {
        status = CAPTRANS_CONTROL_TEST_RetrieveConnPset(connection_handle, &connection_pset);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Could not retrieve pset from connection"));
        }

        connection_request_pl.connection_handle = connection_handle;
        connection_request_pl.connection_type = connection_type;
        connection_request_pl.content_loc = connection_pset.content_loc;
        strncpy(connection_request_pl.destination_address, connection_pset.destination, sizeof(connection_request_pl.destination_address)-1U);
    }
#endif
    else
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Invalid connection type"));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("connection_pset.mime_type %s ",connection_pset.mime_type));
        if(0 == strncmp("text/vtt", (const char*)connection_pset.mime_type, CAPTRANS_HTTP_MAX_MIME_LEN))
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("WebVTT request"));
            connection_request_pl.mime_type = CAPTRANS_CONTROL_MIME_TYPE_WEBVTT;
        }
        else if(0 == strncmp("application/ttml+xml", (const char*)connection_pset.mime_type, CAPTRANS_HTTP_MAX_MIME_LEN))
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("TTML request"));
            connection_request_pl.mime_type = CAPTRANS_CONTROL_MIME_TYPE_TTML;
        }
#ifdef CAPTRANS_TEST
        else if(0 == strncmp("test", (const char*)connection_pset.mime_type, CAPTRANS_HTTP_MAX_MIME_LEN))
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("TEST_MIME request"));
            connection_request_pl.mime_type = CAPTRANS_CONTROL_MIME_TYPE_TEST;
        }
#endif
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Unknown MIME type %s", connection_pset.mime_type));
            connection_request_pl.mime_type = CAPTRANS_CONTROL_MIME_TYPE_UNDEF;
            status = CAPTRANS_STATUS_NOT_OK;
        }

        DIAG_LOG_INFO(CAPTRANS_LogID, ("Posting CAPTRANS_ITC_EV_CONNECTION_REQUEST"));
#ifdef ENABLE_LP64_SUPPORT
        if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                    (uintptr_t)CAPTRANS_ITC_EV_CONNECTION_REQUEST,
                                    (uint8_t *)&connection_request_pl,
                                    l_size) != SYSTEMITC_OK)
#else
        if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                    CAPTRANS_ITC_EV_CONNECTION_REQUEST,
                                    (uint8_t *)&connection_request_pl,
                                    l_size) != SYSTEMITC_OK)
#endif
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_ITC_EV_CONNECTION_REQUEST event"));
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Event handler function, for CAPTRANS_ITC_EV_CONNECTION_REQUEST
  *  triggered from CAPTRANS_CONTROL_ConnectionRequest
  *
  *  @param[in] params       - CAPTRANS_ITC_CONNECTION_REQUEST_PL message payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoConnectionRequest(const void* params)
{
    CAPTRANS_ITC_CONNECTION_REQUEST_PL *connection_request_pl = (CAPTRANS_ITC_CONNECTION_REQUEST_PL *)params;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoConnectionRequest");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        if(f_captrans_control_pending_requests_count == CAPTRANS_CONTROL_MAX_PENDING_REQUESTS)
        {
            /* Free oldest pending request */
            CAPTRANS_CONTROL_RemovePendingConnection(true, f_captrans_control_pending_requests[0U].connection_handle);
        }

        f_captrans_control_pending_requests_count++;

        f_captrans_control_pending_requests[f_captrans_control_pending_requests_count-1U].connection_type = connection_request_pl->connection_type;
        f_captrans_control_pending_requests[f_captrans_control_pending_requests_count-1U].connection_handle = connection_request_pl->connection_handle;
        f_captrans_control_pending_requests[f_captrans_control_pending_requests_count-1U].content_loc = connection_request_pl->content_loc; /* locator cloned in HTTP */
        CAPTRANS_MEMCPY(f_captrans_control_pending_requests[f_captrans_control_pending_requests_count-1U].destination_address,
            connection_request_pl->destination_address, sizeof(f_captrans_control_pending_requests[f_captrans_control_pending_requests_count-1U].destination_address));
        f_captrans_control_pending_requests[f_captrans_control_pending_requests_count-1U].mime_type = connection_request_pl->mime_type;
        f_captrans_control_pending_requests[f_captrans_control_pending_requests_count-1U].TTLMs = captrans_pending_max_ttl;

        CAPTRANS_CONTROL_CheckPendingRequests();
        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS HTTP, called when
  *  HTTP detects a HTTP connection has closed.
  *
  *  @param[in] connection_handle       - identifies the connection request
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_ConnectionClosed(CAPTRANS_Handle connection_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_ITC_CONNECTION_CLOSED_PL connection_closed_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_ITC_CONNECTION_CLOSED_PL);
#else
    uint32_t l_size = sizeof(CAPTRANS_ITC_CONNECTION_CLOSED_PL);
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_ConnectionClosed");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    connection_closed_pl.connection_handle = connection_handle;
#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                (uintptr_t)CAPTRANS_ITC_EV_CONNECTION_CLOSED,
                                (uint8_t *)&connection_closed_pl,
                                l_size) != SYSTEMITC_OK)
#else
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                CAPTRANS_ITC_EV_CONNECTION_CLOSED,
                                (uint8_t *)&connection_closed_pl,
                                l_size) != SYSTEMITC_OK)
#endif
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_ITC_EV_CONNECTION_REQUEST event"));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Event handler function, for CAPTRANS_ITC_EV_CONNECTION_CLOSED
  *  triggered from CAPTRANS_CONTROL_ConnectionClosed
  *
  *  @param[in] params       - CAPTRANS_ITC_CONNECTION_CLOSED_PL message payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoConnectionClosed(const void* params)
{
    CAPTRANS_ITC_CONNECTION_CLOSED_PL *connection_closed_pl = (CAPTRANS_ITC_CONNECTION_CLOSED_PL *)params;
    SYSTEM_STATUS status;
    uint32_t i;
    uint32_t j;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoConnectionClosed");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        /* Check and cleanup and jobs using this connection handle */
        for (i = 0U; i < captrans_num_captrans_jobs; i++)
        {
            for(j = 0U; j < captrans_job[i].output_count; j++)
            {
                if(captrans_job[i].outputs[j].connection_handle == connection_closed_pl->connection_handle)
                {
                    switch(captrans_job[i].outputs[j].mime_type)
                    {
                    case CAPTRANS_CONTROL_MIME_TYPE_WEBVTT:
                        status = CAPTRANS_ENCODE_WEBVTT_Delete(captrans_job[i].outputs[j].encoder_handle);
                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete WebVTT context for job %d", captrans_job[i].stream_handle));
                        }
                        break;
                    case CAPTRANS_CONTROL_MIME_TYPE_TTML:
                        status = CAPTRANS_ENCODE_TTML_Delete(captrans_job[i].outputs[j].encoder_handle);
                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete TTML context for job %d", captrans_job[i].stream_handle));
                        }
                        break;
#ifdef CAPTRANS_TEST
                    case CAPTRANS_CONTROL_MIME_TYPE_TEST:
                        status = CAPTRANS_CONTROL_TEST_MIME_Delete(captrans_job[i].outputs[j].encoder_handle);
                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete TEST_MIME context for job %d", captrans_job[i].stream_handle));
                        }
                        break;
#endif
                    default:
                        break;
                    }
                    while((j+1U) < MAXIMUM_OUTPUTS_PER_JOB)
                    {
                        captrans_job[i].outputs[j].connection_handle = captrans_job[i].outputs[j+1U].connection_handle;
                        captrans_job[i].outputs[j].encoder_handle = captrans_job[i].outputs[j+1U].encoder_handle;
                        j++;
                    }
                    captrans_job[i].output_count--;
                    break;
                }
            }
        }

        /* Also check and cleanup any pending connections for this handle */
        CAPTRANS_CONTROL_RemovePendingConnection(false, connection_closed_pl->connection_handle);

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*===========================================================================*/
/**  @brief Finds the job in the captrans_job array that is associated with the
  *  supplied stream_handle and returns a pointer to it.
  *
  *  @param[in] stream_handle - identifies the decoder instance (job)
  *
  *  @return pointer to the CAPTRANS_CONTROL_JOB struct if successful
  *  @return NULL pointer otherwise
  */
/*===========================================================================*/
static CAPTRANS_CONTROL_JOB *CAPTRANS_CONTROL_GetJobByHandle(uint32_t stream_handle)
{
    CAPTRANS_CONTROL_JOB *job = NULL;
    uint32_t i;

    for (i = 0U; i < captrans_num_captrans_jobs; i++)
    {
        if (captrans_job[i].stream_handle == stream_handle)
        {
            job = &captrans_job[i];
            break;
        }
    }

    return job;
}


/*===========================================================================*/
/**  @brief Called from CAPTRANS_CONTROL_Init to initialise the various job
  *  lists that CAPTRANS maintains.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The configuration file must have already been read to obtain the
  *        sizes of the job lists
  *  @post Memory for the job list arrays will have been allocated and the
  *        parameters within them will have been initialised
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_CONTROL_InitJobLists(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint32_t captrans_job_array_size;
    uint32_t i,j;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_InitJobLists");

    captrans_job_array_size = sizeof(CAPTRANS_CONTROL_JOB) * captrans_num_captrans_jobs;

    captrans_job = (CAPTRANS_CONTROL_JOB *)CAPTRANS_ALLOC(captrans_job_array_size);

    if (captrans_job != NULL)
    {
        status = CAPTRANS_STATUS_OK;

        for (i = 0U; (i < captrans_num_captrans_jobs) && (status == CAPTRANS_STATUS_OK); i++)
        {
            /* Create event queues */
            if(!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&captrans_job[i].event_queue)))
            {
                /* Failed to create ITC event queue */
                DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create ITC event queue"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParam(&captrans_job[i].thread_id)))
            {
                /* Failed to create signal status thread */
                DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create main ITC thread"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else if(!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_ThreadCreate(&captrans_job[i].thread_id,
                                         "CAPTRANS_CONTROL_JOB_THREADENTRY",
                                         CAPTRANS_CONTROL_JOB_ThreadEntry,
                                         (void*)&captrans_job[i], SYSTEMUTIL_THR_STATE_JOINABLE)))
            {
                /* Failed to create signal status thread */
                DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create main ITC thread"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(&captrans_job[i].decodedata_mutex, NULL,
                                                                  g_captrans_utils_ctx)))
            {
                /* Failed to create signal status thread */
                DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to create decodedata mutex for job %d",i));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                /* Stop reset control job outputting spurious messages */
                captrans_job[i].src_locator = SYSTEMLOCATOR_NULL_HANDLE;
                captrans_job[i].dst_locator = SYSTEMLOCATOR_NULL_HANDLE;
                for(j = 0U; j < MAXIMUM_PENDING_CUES; j++)
                {
                    captrans_job[i].pending_cue_list[j] = CAPTRANS_HANDLE_INVALID;
                }
                captrans_job[i].output_handle = CAPTRANS_HANDLE_INVALID;
                /* Initialise the rest of the job */
                CAPTRANS_CONTROL_ResetControlJob(&captrans_job[i]);
            }
        }
    }

    f_captrans_control_pending_requests_count = 0U;
    for(i = 0U; i < CAPTRANS_CONTROL_MAX_PENDING_REQUESTS; i++)
    {
        f_captrans_control_pending_requests[i].connection_type = CAPTRANS_CONNECTION_TYPE_UNDEF;
        f_captrans_control_pending_requests[i].connection_handle = CAPTRANS_HANDLE_INVALID;
        f_captrans_control_pending_requests[i].content_loc = SYSTEMLOCATOR_NULL_HANDLE;
        CAPTRANS_MEMSET((void*)f_captrans_control_pending_requests[f_captrans_control_pending_requests_count].destination_address, 0, CAPTRANS_HTTP_MAX_IP_LEN);
        f_captrans_control_pending_requests[i].mime_type = CAPTRANS_CONTROL_MIME_TYPE_UNDEF;
        f_captrans_control_pending_requests[i].TTLMs = 0U;
    }


    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&f_captrans_jobList,
                                                              g_captrans_utils_ctx,
                                                              10U)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to create job list."));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        SYSTEMALARM_ALARM_INFO l_pendingCheck;

        l_pendingCheck.is_absolute = false;
        l_pendingCheck.alarm_data.rel_info.is_repeating = true;
        l_pendingCheck.alarm_data.rel_info.timeout = captrans_pending_ttl_period;
        l_pendingCheck.alarm_data.rel_info.callback = CAPTRANS_CONTROL_CheckPendingTTL;
        l_pendingCheck.alarm_data.rel_info.user_data = 0U;

        if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Set(&l_pendingCheck, &f_captrans_control_pending_tll_hdl)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create pending TTL alarm"));
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }

    return status;
}


/*===========================================================================*/
/**  @brief Called from CAPTRANS_CONTROL_Term to close the various job
  *  lists that CAPTRANS maintains.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  *
  *  @pre  The job lists must have previously been initialised
  *  @post Memory for the job list arrays will have been freed
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_CONTROL_CloseJobLists(void)
{
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint32_t i;
    uint32_t temp = 1U;
    uint32_t * thread_return_p = &temp;
    void ** thread_return;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_CloseJobLists");

    thread_return = (void **)&thread_return_p;

    for (i = 0U; i < captrans_num_captrans_jobs; i++)
    {
        if ((captrans_job[i].state != CAPTRANS_CONTROL_JOB_STATE_UNDEF))
        {
            if(captrans_job[i].src_locator != SYSTEMLOCATOR_NULL_HANDLE)
            {
                l_status |= SYSTEMLOCATOR_Delete(captrans_job[i].src_locator);
            }
            if(captrans_job[i].dst_locator != SYSTEMLOCATOR_NULL_HANDLE)
            {
                l_status |= SYSTEMLOCATOR_Delete(captrans_job[i].dst_locator);
            }
        }
        l_status |= SYSTEMITC_API_PostEvent(&captrans_job[i].event_queue,
#ifdef ENABLE_LP64_SUPPORT
                         (uintptr_t)CAPTRANS_CONTROL_SHUTDOWN_THREAD,
#else
                                    CAPTRANS_CONTROL_SHUTDOWN_THREAD,
#endif
                                    NULL,
                                    0U);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to send captrans_job[%u].event_queue SHUTDOWN Call", i));
        }

        l_status |= SYSTEMUTIL_THR_Join(&captrans_job[i].thread_id, thread_return);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to join captrans_job[%u].thread_id", i));
        }

        l_status |= SYSTEMITC_API_DeleteEventQueue(&captrans_job[i].event_queue);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to delete event queue: captrans_job[%u].event_queue", i));
        }
        (void)SYSTEMUTIL_THR_MutexDestroy(&captrans_job[i].decodedata_mutex);
    }

    l_status |= CAPTRANS_FREE(captrans_job);

    return (SYSTEM_STATUS_IS_OK(l_status)) ? CAPTRANS_STATUS_OK : CAPTRANS_STATUS_NOT_OK;
}


/*===========================================================================*/
/**  @brief Gets the semaphore that protects access to CAPTRANS's various job
  *  arrays. This function must be called before attempting to read or write
  *  to either a captrans_job or a vbi_job.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The static job arrays will be locked for exclusive access
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_CONTROL_LockJobs(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_LockJobs");
    /*DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);*/

    status = CAPTRANS_UTILS_SemTimedWait(&captrans_job_list_sem, f_captrans_control_gob_list_sem_timeout);

    if (status != CAPTRANS_STATUS_OK)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to lock job lists"));
    }

    return status;
}


/*===========================================================================*/
/**  @brief Releases the semaphore that protects access to CAPTRANS's various
  *  job arrays. This function must be called when access is no longer
  *  required.
  *
  *  @post The static job arrays will be unlocked
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_UnlockJobs(void)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_UnlockJobs");
    /*DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);*/

    if (sem_post(&captrans_job_list_sem) != CAPTRANS_POSIX_OK)
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to unlock job lists"));
    }
}


/*===========================================================================*/
/**  @brief Sets the parameters of the supplied CAPTRANS_CONTROL_JOB to their
  *  initial states
  *
  *  @param[in, out]  job - the CAPTRANS_CONTROL_JOB to be reset
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_ResetControlJob(CAPTRANS_CONTROL_JOB *job)
{
    uint32_t i;
    if(job->src_locator != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(job->src_locator);
    }
    job->src_locator          = SYSTEMLOCATOR_NULL_HANDLE;
    if(job->dst_locator != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(job->dst_locator);
    }
    /* Cancel any pending alarm */
    if(SVM_CAPTRANS_STC_TAG_INVALID != job->stc_tag)
    {
        (void)SVM_CAPTRANS_STC_AbortPtsAlarm(job->stc_tag);
        job->stc_tag = SVM_CAPTRANS_STC_TAG_INVALID;
    }

    job->dst_locator          = SYSTEMLOCATOR_NULL_HANDLE;
    job->state                = CAPTRANS_CONTROL_JOB_STATE_UNDEF;
    job->stream_handle        = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
    job->data_type            = CAPTRANS_INPUT_DATA_TYPE_UNDEF;
    CAPTRANS_MEMSET(&job->data_source, 0, sizeof(job->data_source));
    job->transcode_timing_orig_PTS.high = TIMING_INVALID;
    job->transcode_timing_orig_PTS.low = TIMING_INVALID;
    job->transcode_timing_tx_PTS.high = TIMING_INVALID;
    job->transcode_timing_tx_PTS.low = TIMING_INVALID;
    job->transcode_timing_tx_ms = i64minus_one;
    for(i = 0U; i < MAXIMUM_PENDING_CUES; i++)
    {
        if(job->pending_cue_list[i] != CAPTRANS_HANDLE_INVALID)
        {
            (void)CAPTRANS_OUTPUT_removeCue(job->pending_cue_list[i]);
            job->pending_cue_list[i] = CAPTRANS_HANDLE_INVALID;
        }
    }
    if(job->output_handle != CAPTRANS_HANDLE_INVALID)
    {
        (void)CAPTRANS_OUTPUT_Term(job->output_handle);
    }
    job->output_handle = CAPTRANS_HANDLE_INVALID;
    job->output_count = 0U;
    job->is_transcode = false;
    job->transfer_http_job_handle = CAPTRANS_HANDLE_INVALID;
    job->file_handle = SAM_INVALID_FILE_HANDLE;
}

/*===========================================================================*/
/**  @brief Adds a connection to a control job and initialises encoder.
  *
  *  @param[in]  job - the CAPTRANS_CONTROL_JOB associated with connection
  *  @param[in]  connection_handle - connection request handle
  *  @param[in]  connection_handle - connection request type
  *  @param[in]  mime_type - requested mime type
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_CONTROL_HandleConnection(CAPTRANS_CONTROL_JOB *job, CAPTRANS_Handle connection_handle, CAPTRANS_CONNECTION_TYPE connection_type, CAPTRANS_CONTROL_MIME_TYPE mime_type)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_ENCODE_New_func      newfunc  = NULL;
    CAPTRANS_ENCODE_Delete_func   delfunc  = NULL;
    CAPTRANS_ENCODE_Init_func     initfunc = NULL;
    CAPTRANS_ENCODE_SendData_func sendfunc = NULL;
    CAPTRANS_ENCODER_Handle       encoder_handle;
    CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD   transfer_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD);
#else
    uint32_t l_size = sizeof(CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_HandleConnection");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);


    if(job == NULL)
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("job is NULL"));
    }
    else
    {
        /*
        * In case of transcoding corresponding decoders and encoders needs to be initialized
        * in case of transfer just assigning the media xconnection is enough
        */
        if(job->is_transcode == true)
        {
            if(job->output_count >= MAXIMUM_OUTPUTS_PER_JOB)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Too many outputs for job %d", (int)job->stream_handle));
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_HandleConnection mime_type %u", mime_type));
                switch(mime_type)
                {
                    case CAPTRANS_CONTROL_MIME_TYPE_WEBVTT:
                        newfunc = CAPTRANS_ENCODE_WEBVTT_New;
                        initfunc = CAPTRANS_ENCODE_WEBVTT_Init;
                        delfunc = CAPTRANS_ENCODE_WEBVTT_Delete;
                        break;
                    case CAPTRANS_CONTROL_MIME_TYPE_TTML:
                        newfunc = CAPTRANS_ENCODE_TTML_New;
                        initfunc = CAPTRANS_ENCODE_TTML_Init;
                        delfunc = CAPTRANS_ENCODE_TTML_Delete;
                        break;
#ifdef CAPTRANS_TEST
                    case CAPTRANS_CONTROL_MIME_TYPE_TEST:
                        newfunc = CAPTRANS_CONTROL_TEST_MIME_New;
                        initfunc = CAPTRANS_CONTROL_TEST_MIME_Init;
                        delfunc = CAPTRANS_CONTROL_TEST_MIME_Delete;
                        sendfunc = CAPTRANS_CONTROL_TEST_SendData;
                        break;
#endif
                    default:
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Unknown mime_type %u.", mime_type));
                        break;
                }
                if(NULL != newfunc)
                {
                    status = newfunc(&encoder_handle);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create context for job %d - mime_type %u", (int)job->stream_handle, (int)mime_type));
                    }
                    else
                    {
                        if (connection_type == CAPTRANS_CONNECTION_TYPE_HTTP)
                        {
                            sendfunc = CAPTRANS_HTTP_SendData;
                        }
                        else if (connection_type == CAPTRANS_CONNECTION_TYPE_LOCAL)
                        {
                            if (mime_type == CAPTRANS_CONTROL_MIME_TYPE_TTML)
                            {
                                sendfunc = CAPTRANS_WriteTTMLSubDataIntoFile;
                            }
                            else
                            {
                                /* Only TTML file is supported as of now, show error for other types */
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("CAPTRANS_CONNECTION_TYPE_LOCAL is not supported for mimetype %d",mime_type));
                            }
                        }
                        status = initfunc(encoder_handle, job->output_handle, connection_handle, sendfunc, job->data_type);
                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise context for job %d - mime_type %u", (int)job->stream_handle, (int)mime_type));
                            (void) delfunc(encoder_handle);
                        }
                        else
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_HandleConnection: initfunc has returned OK"));
                            job->outputs[job->output_count].encoder_handle = encoder_handle;
                            job->outputs[job->output_count].connection_handle = connection_handle;
                            job->outputs[job->output_count].connection_type = connection_type;
                            job->outputs[job->output_count].mime_type = mime_type;
                            job->output_count++;
                        }
                    }
                }
            }
        }
        else
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, (
                "CAPTRANS_CONTROL_HandleConnection: called for transfer subtitle"));
                transfer_pl.control_handle = job->stream_handle;
                transfer_pl.http_job_handle = job->transfer_http_job_handle;
            status = CAPTRANS_STATUS_OK;
#ifdef ENABLE_LP64_SUPPORT
            if (SYSTEMITC_API_PostEvent(&job->event_queue,
                                        (uintptr_t)CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE,
                                        (uint8_t *)&transfer_pl,
                                        l_size) != SYSTEMITC_OK)
#else
if (SYSTEMITC_API_PostEvent(&job->event_queue,
                                        CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE,
                                        (uint8_t *)&transfer_pl,
                                        l_size) != SYSTEMITC_OK)
#endif
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE event"));
            }
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_HandleConnection: returns status 0x%x ",status));
    return status;
}


/*===========================================================================*/
/**  @brief A callback function registered with SVM_CAPTRANS_STC_SetPtsAlarm() and
  *  called by it when the supplied PTS value is reached.
  *
  *  @param[in]  tag - MPM_STC generated tag that was supplied to CAPTRANS when
  *              the alarm was set.
  *  @param[in]  pts - the PTS value for which the alarm was requested.
  *  @param[in]  cookie - CAPTRANS value that was supplied to MPM_STC when the
  *              alarm was set.
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_MpmStcAlarmCallback(MPM_STC_TAG tag,
                            ClockValue pts,
                            MPM_STC_USER_COOKIE cookie)
{
    CAPTRANS_ITC_STC_PL_ALARM_EXPIRED alarm_data_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_ITC_STC_PL_ALARM_EXPIRED);
#else
    uint32_t l_size = sizeof(CAPTRANS_ITC_STC_PL_ALARM_EXPIRED);
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_MpmStcAlarmCallback");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    DIAG_LOG_INFO(CAPTRANS_LogID, ("Received callback for handle %d pts_low %u, stc_tag %d", cookie, (uint32_t)pts.low,tag));

    alarm_data_pl.stc_context = (uint32_t)cookie;
    alarm_data_pl.stc_tag = tag;

    /* This will cause the VBI insertion thread to run */
#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                (uintptr_t)CAPTRANS_ITC_EV_ALARM_EXPIRED,
                                (uint8_t *)&alarm_data_pl,
                                l_size) != SYSTEMITC_OK)
#else
if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                CAPTRANS_ITC_EV_ALARM_EXPIRED,
                                (uint8_t *)&alarm_data_pl,
                                l_size) != SYSTEMITC_OK)
#endif
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_ITC_EV_ALARM_EXPIRED event"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}


/*===========================================================================*/
/**  @brief A callback function to inform CAPTRANS_CONTROL when the supplied PTS value is reached.
  *
  *  @param[in] params  Callback parameters
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoStcAlarmCallback(const void* params)
{
    const CAPTRANS_ITC_STC_PL_ALARM_EXPIRED *alarm_data_pl = (const CAPTRANS_ITC_STC_PL_ALARM_EXPIRED *)params;
    CAPTRANS_CONTROL_JOB *job;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoStcAlarmCallback");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_CONTROL_GetJobByHandle(alarm_data_pl->stc_context);

        if (job != NULL)
        {
            if (job->stc_tag != SVM_CAPTRANS_STC_TAG_INVALID)
            {
                if (job->stc_tag == alarm_data_pl->stc_tag)
                {
                    /* Success - this is the tag we were expecting. */
                    DIAG_LOG_INFO(CAPTRANS_LogID, ("STC Alarm expired for stream : %u", job->stream_handle));
                    job->stc_tag = SVM_CAPTRANS_STC_TAG_INVALID;
                    CAPTRANS_CONTROL_UpdatePendingCues(job);
                }
                else
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Received tag %d expected tag %d", alarm_data_pl->stc_tag, job->stc_tag));
                }
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Received tag %d when not expecting one", alarm_data_pl->stc_tag));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Could not find control job with handle %d", alarm_data_pl->stc_context));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}


/*===========================================================================*/
/**  @brief Updates pending cues. Checks for valid end times, or approaching start
  *  times and encodes cues appropriately.
  *
  *  @param[in]  job - the CAPTRANS_CONTROL_JOB to update
  *
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_UpdatePendingCues(CAPTRANS_CONTROL_JOB *job)
{
    CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES_PL update_pending_cue_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES_PL);
#else
    uint32_t l_size = sizeof(CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES_PL);
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_UpdatePendingCues");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    update_pending_cue_pl.control_handle = job->stream_handle;
#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(&job->event_queue,
                                (uintptr_t)CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES,
                                (uint8_t *)&update_pending_cue_pl,
                                l_size) != SYSTEMITC_OK)
#else
    if (SYSTEMITC_API_PostEvent(&job->event_queue,
                                CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES,
                                (uint8_t *)&update_pending_cue_pl,
                                l_size) != SYSTEMITC_OK)
#endif
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES event"));
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*===========================================================================*/
/**  @brief Updates pending cues and checks if they can be encoded
  *
  *  @param[in] params      - event payload
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_DoUpdatePendingCues(const void* params)
{
    CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES_PL* update_pending_cue_pl = (CAPTRANS_CONTROL_JOB_UPDATE_PENDING_CUES_PL*)params;
    CAPTRANS_CONTROL_JOB *job;
    CAPTRANS_OUTPUT_CueHandle cue_handle;
    CAPTRANS_OUTPUT_CueHandle clone_cue_handle;
    CAPTRANS_OUTPUT_Time cue_start_time;
    CAPTRANS_OUTPUT_Time cue_end_time;
    uint32_t i;
    int32_t latency_ms;
    ClockValue stc;
    xint64_t stc_ms;
    char xint64_t_string[32];
    ClockValue next_stc_alarm = {TIMING_INVALID, TIMING_INVALID};
    CAPTRANS_OUTPUT_CueHandle complete_cue_list[MAXIMUM_PENDING_CUES];
    uint32_t complete_cue_count = 0U;
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoUpdatePendingCues");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_CONTROL_GetJobByHandle(update_pending_cue_pl->control_handle);

        DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_DoUpdatePendingCues: job 0x%x",job));

        if (job != NULL)
        {
            CAPTRANS_MEMSET(complete_cue_list, 0, sizeof(complete_cue_list));
            CAPTRANS_MEMSET(xint64_t_string, 0, sizeof(xint64_t_string));

              DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_DoUpdatePendingCues: job->stc_tag 0x%x", job->stc_tag));

            /* Cancel any pending alarm */
            if(SVM_CAPTRANS_STC_TAG_INVALID != job->stc_tag)
            {
                (void)SVM_CAPTRANS_STC_AbortPtsAlarm(job->stc_tag);
                job->stc_tag = SVM_CAPTRANS_STC_TAG_INVALID;
            }

            /* Get current stream time */
            if (OK != SVM_CAPTRANS_STC_GetCurrentStreamTime(job->media_connection, &stc))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SVM_CAPTRANS_STC_GetCurrentStreamTime failed"));
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("SVM_CAPTRANS_STC_GetCurrentStreamTime returns stc high:low = %d:%d",stc.high, stc.low));
            }

            /* If we have valid PTS to MS timing data update all pending cues and send for encoding necessary */
            if(job->transcode_timing_orig_PTS.high != TIMING_INVALID)
            {
                int32_t l_curPtsDrift, l_ptsDriftDiff;
                bool l_calcStartTime = true;

                /* First converts STC to ms offset into transcoded stream using data from MSM */
                stc_ms = CAPTRANS_CONTROL_ConvertPTSToMilliseconds(job, stc);

                DIAG_LOG_INFO(CAPTRANS_LogID, (" CAPTRANS_CONTROL_ConvertPTSToMilliseconds [%#x:%#x] ", xint64_t_high(&stc_ms), xint64_t_low(&stc_ms)));

                l_curPtsDrift = CAPTRANS_UTILS_GetMilliSecondsUntilPts(job->transcode_timing_orig_PTS, job->transcode_timing_tx_PTS);
                l_ptsDriftDiff = l_curPtsDrift - job->lastPTSDrift;
                l_ptsDriftDiff = (0 <= l_ptsDriftDiff) ? l_ptsDriftDiff : (0 - l_ptsDriftDiff);
                DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u Current drift %i Last Drift %i Drift diff %i",
                        job->stream_handle,
                        l_curPtsDrift,
                        job->lastPTSDrift, l_ptsDriftDiff));

                if (captrans_pts_drift_limit > l_ptsDriftDiff)
                {
                    /* No PTS discontinuity detected in ms provided values */
                    l_calcStartTime = false;
                }

                job->lastPTSDrift = l_curPtsDrift;

                /* loop through pending cues */
                for(i = 0U; i < MAXIMUM_PENDING_CUES; i++)
                {
                    if(job->pending_cue_list[i] != CAPTRANS_HANDLE_INVALID)
                    {
                        int low,high;
                        cue_handle = job->pending_cue_list[i];

                          DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_DoUpdatePendingCues: calling CAPTRANS_OUTPUT_getCueStartTime"));

                        /* Update start time */
                        if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_getCueStartTime(cue_handle, &cue_start_time))
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("Error getting cue start time"));
                        }
                        /* Check for PTS discontinuity in subtitle stream */
                        low  = xint64_t_low(&cue_start_time.ms);
                        high = xint64_t_high(&cue_start_time.ms);

                        if ((true == l_calcStartTime) ||
                            ((0 == low) && (0 == high)))
                        {
                            cue_start_time.ms = CAPTRANS_CONTROL_ConvertPTSToMilliseconds(job, cue_start_time.pts);
                            DIAG_LOG_INFO(CAPTRANS_LogID, (" CAPTRANS_CONTROL_ConvertPTSToMilliseconds Cue  Start Time ms [%ld:%ld] ", xint64_t_high(&cue_start_time.ms), xint64_t_low(&cue_start_time.ms)));

                            if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &cue_start_time))
                            {
                                DIAG_LOG_WARN(CAPTRANS_LogID, ("Error setting cue start time"));
                            }
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u setting cue 0x%08X start time to %s ms", job->stream_handle,
                                                                                                            cue_handle,
                                                                                                            xint64_t_to_string(&cue_start_time.ms, xint64_t_string, sizeof(xint64_t_string))));
                        }
                        else
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u Keeping cue 0x%08X existing start time of %s ms", job->stream_handle,
                                                                                                                     cue_handle,
                                                                                                                     xint64_t_to_string(&cue_start_time.ms, xint64_t_string, sizeof(xint64_t_string))));
                        }

                        /* Update end time and send if valid */
                        if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_getCueEndTime(cue_handle, &cue_end_time))
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Error getting cue end time", job->stream_handle));
                        }
                        if(cue_end_time.pts.high != TIMING_INVALID)
                        {
                            cue_end_time.ms = CAPTRANS_CONTROL_ConvertPTSToMilliseconds(job, cue_end_time.pts);
                              DIAG_LOG_INFO(CAPTRANS_LogID, (" CAPTRANS_CONTROL_ConvertPTSToMilliseconds Cue End Time ms [%ld:%ld] ", xint64_t_high(&cue_end_time.ms), xint64_t_low(&cue_end_time.ms)));
                            if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_setCueEndTime(cue_handle, &cue_end_time))
                            {
                                DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Error setting cue end time", job->stream_handle));
                            }
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u setting cue 0x%08X end time to %s ms", job->stream_handle,
                                                                                                          cue_handle,
                                                                                                          xint64_t_to_string(&cue_end_time.ms, xint64_t_string, sizeof(xint64_t_string))));
                            /* Send the cue to encoders */
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u Send the cue 0x%08X to encoder", job->stream_handle, cue_handle));
                            complete_cue_list[complete_cue_count++] = cue_handle;
                            /* If cue time is not valid, then we will just delete the cue from the pending list and not send it to Client */
                            status = ValidateStartAndEndTime(&cue_start_time.ms, &cue_end_time.ms);

                            /* Remove from list */
                            job->pending_cue_list[i] = CAPTRANS_HANDLE_INVALID;
                        }
                        else
                        {
                            latency_ms = CAPTRANS_UTILS_GetPtsMilliSecondsLatency(cue_start_time.pts, stc);
                             DIAG_LOG_INFO(CAPTRANS_LogID, (" Captrans: Latency = %d ",latency_ms));
                            /* Need to send cue now with stc as end time */
                            if(latency_ms >= (int32_t)captrans_max_latency_ms)
                            {
                                if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_cloneCue(cue_handle, &clone_cue_handle))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Error cloning cue", job->stream_handle));
                                }

                                cue_end_time.pts.high = stc.high;
                                cue_end_time.pts.low = stc.low;
                                cue_end_time.ms = stc_ms;
                                if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_setCueEndTime(clone_cue_handle, &cue_end_time))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Error setting cue end alarm", job->stream_handle));
                                }
                                DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u setting cue 0x%08X end time to %s ms", job->stream_handle,
                                                                                                              cue_handle,
                                                                                                              xint64_t_to_string(&cue_end_time.ms, xint64_t_string, sizeof(xint64_t_string))));

                                /* Send the cue to encoders */
                                DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u Send the cloned cue 0x%08X to encoder", job->stream_handle, clone_cue_handle));
                                complete_cue_list[complete_cue_count++] = clone_cue_handle;

                                /* If cue time is not valid, then we will just delete the cue from the pending list and not send it to Client */
                                status = ValidateStartAndEndTime(&cue_start_time.ms, &cue_end_time.ms);

                                /* Update start time to current STC for follow on cue */
                                cue_start_time.pts.high = stc.high;
                                cue_start_time.pts.low = stc.low;
                                cue_start_time.ms = stc_ms;
                                if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &cue_start_time))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Error setting cue start alarm", job->stream_handle));
                                }
                                DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u setting cue 0x%08X start time to %s ms", job->stream_handle,
                                                                                                                cue_handle,
                                                                                                                xint64_t_to_string(&cue_start_time.ms, xint64_t_string, sizeof(xint64_t_string))));
                            }
                        }
                    }
                    else
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Pending Cue handle is invalid!!"));
                    }
                }

                /* Send the complete cues to encoders */
                if ((complete_cue_count != 0U) && (status == CAPTRANS_STATUS_OK))
                {
                    for(i = 0U; i < job->output_count; i++)
                    {
                        switch(job->outputs[i].mime_type)
                        {
                        case CAPTRANS_CONTROL_MIME_TYPE_WEBVTT:
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_ENCODE_WEBVTT_EncodeCue(job->outputs[i].encoder_handle, complete_cue_list, complete_cue_count)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("stream_handle %u Failed to encode cues with WEBVTT encoder", job->stream_handle));
                            }
                            break;
                        case CAPTRANS_CONTROL_MIME_TYPE_TTML:
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("Call CAPTRANS_ENCODE_TTML_EncodeCue"));
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_ENCODE_TTML_EncodeCue(job->outputs[i].encoder_handle, complete_cue_list, complete_cue_count)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("stream_handle %u Failed to encode cues with TTML encoder", job->stream_handle));
                            }
                            break;
#ifdef CAPTRANS_TEST
                        case CAPTRANS_CONTROL_MIME_TYPE_TEST:
                            if(!SYSTEM_STATUS_IS_OK(CAPTRANS_CONTROL_TEST_MIME_EncodeCue(job->outputs[i].encoder_handle, complete_cue_list, complete_cue_count)))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("stream_handle %u Failed to encode cues with TEST_MIME encoder", job->stream_handle));
                            }
                            break;
#endif
                        default:
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Unknown mime_type %u.", job->stream_handle, job->outputs[i].mime_type));
                            break;
                        }
                    }
                }
                for(i = 0U; i < complete_cue_count; i++)
                {
                    (void)CAPTRANS_OUTPUT_removeCue(complete_cue_list[i]);
                }

            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_DoUpdatePendingCues: ELSE case of job->transcode_timing_orig_PTS.high 0x%x\n ",job->transcode_timing_orig_PTS.high));
            }

            /* loop through pending cues */
            for(i = 0U; i < MAXIMUM_PENDING_CUES; i++)
            {
                if(job->pending_cue_list[i] != CAPTRANS_HANDLE_INVALID)
                {
                    cue_handle = job->pending_cue_list[i];

                    /* Update start time */
                    if(CAPTRANS_STATUS_OK != CAPTRANS_OUTPUT_getCueStartTime(cue_handle, &cue_start_time))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Error getting cue start time", job->stream_handle));
                    }

                    if(next_stc_alarm.high == TIMING_INVALID)
                    {
                        next_stc_alarm.high = cue_start_time.pts.high;
                        next_stc_alarm.low = cue_start_time.pts.low;
                    }
                    else if(CAPTRANS_UTILS_GetMilliSecondsUntilPts(cue_start_time.pts, next_stc_alarm) < 0)
                    {
                        next_stc_alarm.high = cue_start_time.pts.high;
                        next_stc_alarm.low = cue_start_time.pts.low;
                    }
                    else
                    {
                        /* We have an earlier alarm */
                    }
                }
            }

            /* We need to set an alarm */
            if(next_stc_alarm.high != TIMING_INVALID)
            {
                /* we actually want alarm at STC + captrans_max_latency_ms */
                if(next_stc_alarm.low > (next_stc_alarm.low + CAPTRANS_MS_TO_STC(captrans_max_latency_ms)))
                {
                    next_stc_alarm.high++;
                }
                next_stc_alarm.low += CAPTRANS_MS_TO_STC(captrans_max_latency_ms);

                DIAG_LOG_INFO(CAPTRANS_LogID, ("stream_handle %u Current STC=0x%1x%08x Setting alarm for PTS=0x%1x%08x",
                                                     job->stream_handle, stc.high, stc.low, next_stc_alarm.high, next_stc_alarm.low));

                if (OK != SVM_CAPTRANS_STC_SetPtsAlarm(job->media_connection,
                                        next_stc_alarm,
                                        CAPTRANS_CONTROL_MpmStcAlarmCallback,
                                        job->stream_handle,
                                        &job->stc_tag))
                {
                    /* Error setting alarm. Reset stc_tag. */
                    job->stc_tag = SVM_CAPTRANS_STC_TAG_INVALID;
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("stream_handle %u Error setting STC alarm", job->stream_handle));
                }
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Could not find control job with handle %d", update_pending_cue_pl->control_handle));
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*========================================================================================================*/
/**  @brief Validates the cue start time and end time before sending it to CD
  *
  *  @param[in] params      -  cue start_time in ms
  *  @param[in] params      -  cue end_time in ms
  */
/*========================================================================================================*/
static SYSTEM_STATUS ValidateStartAndEndTime(xint64_t *start_time, xint64_t *end_time)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("ValidateStartAndEndTime");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if ((xint64_t_high(start_time) >= 0 && xint64_t_low(start_time) >= 0) &&
        (xint64_t_high(end_time)   >= 0 && xint64_t_low(end_time) >= 0)   &&
        ((xint64_t_high(start_time) < xint64_t_high(end_time)) ||
        ((xint64_t_high(start_time) == xint64_t_high(end_time)) &&
        (xint64_t_low(start_time) <= xint64_t_low(end_time)))))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_INFO(CAPTRANS_LogID, ("ValidateStartAndEndTime: start_time ms high:low = %ld:%ld, end_time ms high:low = %ld:%ld returns status 0x%x ",
       xint64_t_high(start_time),xint64_t_low(start_time),xint64_t_high(end_time),xint64_t_low(end_time), status));

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
    return status;
}


/*========================================================================================================*/
/**  @brief Callback function for next subtitle chunk transfer
  *
  *  @param[in] params      - alarm handle
  *  @param[in] params      - user_data_handle - from which user data associated with alarm can be retrieved
  */
/*========================================================================================================*/
static void CAPTRANS_CONTROL_TransferAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TransferAlarmCallback");
    CAPTRANS_CONTROL_JOB *control_job = (CAPTRANS_CONTROL_JOB *)user_data_handle;
    CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD transfer_payload={0};
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD);
#else
    uint32_t l_size = sizeof(CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD);
#endif
    if(control_job!=NULL)
    {
        transfer_payload.control_handle = control_job->stream_handle;
        transfer_payload.http_job_handle= control_job->transfer_http_job_handle;
        DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferAlarmCallback Positing CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE notification"));

        DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferAlarmCallback for stream handle :%d", control_job->stream_handle));
#ifdef ENABLE_LP64_SUPPORT
        if (SYSTEMITC_API_PostEvent(&control_job->event_queue,
                                    (uintptr_t)CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE,
                                    (uint8_t *)&transfer_payload,
                                    l_size) != SYSTEMITC_OK)
#else
        if (SYSTEMITC_API_PostEvent(&control_job->event_queue,
                                    CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE,
                                    (uint8_t *)&transfer_payload,
                                    l_size) != SYSTEMITC_OK)
#endif
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferAlarmCallback Failed to post CAPTRANS_CONTROL_JOB_DECODE_DATA event"));
        }
        else
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferAlarmCallback Posted CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_FILE notification"));
        }
    }
}

/*========================================================================================================*/
/**  @brief Initiate tranfer timer
  *
  *  @param[in] params      - control_job - control job of transfer session
  */
/*========================================================================================================*/
static void CAPTRANS_CONTROL_StartTransferTimer(CAPTRANS_CONTROL_JOB *control_job)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_StartTransferTimer");
    SYSTEMALARM_ALARM_INFO  alarm_info;
    DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_StartTransferTimer Trigger transfer timer for stream handle %d",control_job->stream_handle));
    if(control_job!=NULL)
    {
        if(control_job->transfer_alarm==(uint32_t)NULL)
        {
            alarm_info.alarm_data.rel_info.user_data = (uint32_t) control_job;
            alarm_info.alarm_data.rel_info.timeout = CAPTRANS_TRANSFER_INTERVAL;
            alarm_info.alarm_data.rel_info.is_repeating = true;
            alarm_info.alarm_data.rel_info.callback = CAPTRANS_CONTROL_TransferAlarmCallback;
            alarm_info.is_absolute = false;
            SYSTEMALARM_Set(&alarm_info, &control_job->transfer_alarm);
        }
    }
}

/*========================================================================================================*/
/**  @brief Stop transfer timer
  *
  *  @param[in] params      - control_job - control job of transfer session
  */
/*========================================================================================================*/
static void CAPTRANS_CONTROL_StopTransferTimer(CAPTRANS_CONTROL_JOB *control_job)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_StopTransferTimer");
    DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_StopTransferTimer Stopping transfer timer for stream handle %d",control_job->stream_handle));
    if(control_job!=NULL)
    {
        if(control_job->transfer_alarm!=(uint32_t)NULL)
        {
            SYSTEMALARM_Cancel(control_job->transfer_alarm);
            control_job->transfer_alarm = (uint32_t)NULL;
        }
    }
}

/*===========================================================================*/
/**  @brief Function to handle transfer subtitle file in chunks.
  * chunk size is configured in systemcommon.cgf. Once a chunk is tranfered next
  * chunk transfer will happen after a time gap. The time gap is defined using
  * CAPTRANS_TRANSFER_INTERVAL macro
  *
  *  @param[in] params  Callback parameters
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_TransferSubtitleFile(const void* params)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TransferSubtitleFile");
    char            file_name[CAPTRANS_SUBTITLE_FILENAME_MAX_SIZE];
    CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD   *p_transfer_payload = (CAPTRANS_CONTROL_JOB_TRANSFER_SUBTITLE_CHUNKS_PAYLOAD   *)params;
    CAPTRANS_CONTROL_JOB    *job;
    SAM_STATUS      fs_stat = SAM_OK;
    int             bytes_read = 0;
    char            *buffer;
    SYSTEMLOCATOR_Type  src_locator_type;
    char                    src_file_name[CAPTRANS_SUBTITLE_FILENAME_MAX_SIZE]="";
    SYSTEM_STATUS   status=CAPTRANS_STATUS_OK;
    DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile"));
    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_CONTROL_GetJobByHandle(p_transfer_payload->control_handle);

        DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile: stream handle %d",p_transfer_payload->control_handle));
        if (job != NULL)
        {
            if(SAM_INVALID_FILE_HANDLE==job->file_handle)
            {
                status=CAPTRANS_STATUS_NOT_OK;
                if(SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(job->src_locator,  &src_locator_type)))
                {
                    if(src_locator_type==SYSTEMLOCATOR_TYPE_FILE)
                    {
                        if(SYSTEM_STATUS_IS_OK(
                                        SYSTEMLOCATOR_GetStringProperty(
                                        job->src_locator,
                                        SYSTEMLOCATOR_PROPID_S_FILE,
                                        CAPTRANS_SUBTITLE_FILENAME_MAX_SIZE,
                                        (uint8_t *) src_file_name)))
                        {
                            sprintf(file_name,"%s\\SUBT.TTM",src_file_name);
                            fs_stat = SAM_Open(CAPTRANS_SAM_CLIENT_ID, (signed char*)file_name, SAM_MODE_RD_ONLY, NULL, &job->file_handle);
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> SAM_Open returns %d file_name:%s, file_handle 0x%x", (int)fs_stat, file_name, job->file_handle));
                            if(fs_stat==SAM_OK)
                            {
                                status=CAPTRANS_STATUS_OK;
                                DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile subtitle file %s opened successfully", file_name));
                            }
                            else
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID,("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile Failed to get file name property from source locator"));
                            }
                        }
                    }
                    else
                    {
                        DIAG_LOG_ERROR(CAPTRANS_LogID,("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile Incorrect locator type"));
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(CAPTRANS_LogID,("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile Failed to get locator type"));
                }
            }
            if(job->file_handle!= SAM_INVALID_FILE_HANDLE && status==CAPTRANS_STATUS_OK)
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile: file_handle 0x%x",job->file_handle));
                buffer = CAPTRANS_ALLOC(captrans_transfer_chunk_size);
                if(buffer!=NULL)
                {
                    fs_stat = SAM_Read(CAPTRANS_SAM_CLIENT_ID, job->file_handle, (signed char*)buffer, captrans_transfer_chunk_size, (signed long *)&bytes_read);
                    if(fs_stat == SAM_OK || bytes_read==0 )
                    {
                        if(bytes_read!=0)
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile. sending data of %d size", bytes_read));
                            status = CAPTRANS_HTTP_SendDataEx( p_transfer_payload->http_job_handle, (uint8_t*) buffer, (uint32_t)bytes_read);
                            CAPTRANS_CONTROL_StopTransferTimer(job);
                            CAPTRANS_CONTROL_StartTransferTimer(job);
                        }
                        else
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile. reached end of file. sending null"));
                            SAM_Close(CAPTRANS_SAM_CLIENT_ID, job->file_handle);
                            job->file_handle = SAM_INVALID_HANDLE;
                            CAPTRANS_CONTROL_StopTransferTimer(job);
                            status = CAPTRANS_HTTP_SendDataEx(p_transfer_payload->http_job_handle, NULL, 0);
                            CAPTRANS_CONTROL_ResetControlJob(job);
                        }
                    }
                    CAPTRANS_FREE(buffer);
                }
                else
                {
                    status = CAPTRANS_STATUS_NOT_OK;
                }
            }
        }
        else
        {
            status = CAPTRANS_STATUS_NOT_OK;
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("SUBTITLE_TRANSFER> CAPTRANS_CONTROL_TransferSubtitleFile failed to find a control job"));
        }

        if ((status != CAPTRANS_STATUS_OK) && (job != NULL))
        {
            CAPTRANS_CONTROL_StopTransferTimer(job);
            CAPTRANS_HTTP_SendDataEx(p_transfer_payload->http_job_handle, NULL, 0);
            CAPTRANS_CONTROL_ResetControlJob(job);
        }
        CAPTRANS_CONTROL_UnlockJobs();
    }
    return;
}

/*===========================================================================*/
/**  @brief
  * On Seek request, flush the pending job cues in Captrans to have the subtitles
  * in sync with the play position.
  *
  *  @param[in] params  MCM_MEDIACONN_HANDLE hMC
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_FlushJobCueListOnSeek(MCM_MEDIACONN_HANDLE hMC)
{
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(MCM_MEDIACONN_HANDLE);
#else
    uint32_t l_size = sizeof(MCM_MEDIACONN_HANDLE);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_FlushJobCueListOnSeek");

    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_FlushJobCueListOnSeek called with xconn %u",hMC));
#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                (uintptr_t)CAPTRANS_ITC_EV_FLUSH_JOB_CUES,
                                (uint8_t *)&hMC,
                                l_size) != SYSTEMITC_OK)
#else
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                CAPTRANS_ITC_EV_FLUSH_JOB_CUES,
                                (uint8_t *)&hMC,
                                l_size) != SYSTEMITC_OK)
#endif
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_ITC_EV_FLUSH_JOB_CUES event"));
    }
}

void CAPTRANS_CONTROL_DoFlushJobCuesCallback(const void* params)
{
    CAPTRANS_OUTPUT_CueHandle *pending_cue_list = NULL;
    uint32_t idx;
    const MCM_MEDIACONN_HANDLE *connection_handle = (const MCM_MEDIACONN_HANDLE *)params;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoFlushJobCuesCallback");

    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_DoFlushJobCuesCallback: connection_handle %u", *connection_handle));

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        for (idx = 0U; idx < captrans_num_captrans_jobs; idx++)
        {
            if (captrans_job[idx].media_connection == *connection_handle)
            {
                pending_cue_list = captrans_job[idx].pending_cue_list;
                break;
            }
        }

        if ((idx < captrans_num_captrans_jobs) && (NULL != pending_cue_list))
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("Reset the cue count"));
            CAPTRANS_DECODE_DVB_ResetCueCount(captrans_job[idx].decoder_handle);

            for (idx = 0; idx < MAXIMUM_PENDING_CUES; idx++)
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("Reset the pending_cue_list"));
                CAPTRANS_OUTPUT_removeCue(pending_cue_list[idx]);
                pending_cue_list[idx] = CAPTRANS_HANDLE_INVALID;
            }

        }
        CAPTRANS_CONTROL_UnlockJobs();
    }
}

/**
 * @brief transcodeoutput timing event notify callback prototype
 *
 * @param[in] hMC	media-connection handle.
 * @param[in] orig_PTS		original PTS value of video frame
 * @param[in] tx_PTS		PTS value of video frame after transcoding
 * @param[in] tx_ms		millisecond offset of transcoded stream.
*
**/
static void CAPTRANS_CONTROL_TranscodeTimingNotify(MCM_MEDIACONN_HANDLE hMC, xint64_t orig_PTS, xint64_t tx_PTS, xint64_t tx_ms)
{
    CAPTRANS_ITC_TRANSCODE_TIMING_PL transcode_timing_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_ITC_TRANSCODE_TIMING_PL);
#else
    uint32_t l_size = sizeof(CAPTRANS_ITC_TRANSCODE_TIMING_PL);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TranscodeTimingNotify");

    transcode_timing_pl.hMC = hMC;
    transcode_timing_pl.orig_PTS = orig_PTS;
    transcode_timing_pl.tx_PTS = tx_PTS;
    transcode_timing_pl.tx_ms = tx_ms;
#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                (uintptr_t)CAPTRANS_ITC_EV_TRANSCODE_TIMING,
                                (uint8_t *)&transcode_timing_pl,
                                l_size) != SYSTEMITC_OK)
#else
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                CAPTRANS_ITC_EV_TRANSCODE_TIMING,
                                (uint8_t *)&transcode_timing_pl,
                                l_size) != SYSTEMITC_OK)
#endif
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_ITC_EV_TRANSCODE_TIMING event"));
    }
}


/*===========================================================================*/
/**  @brief A callback function to inform CAPTRANS_CONTROL when transcode timing is received.
  *
  *  @param[in] params  Callback parameters
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoTranscodeTimingCallback(const void* params)
{
    CAPTRANS_ITC_TRANSCODE_TIMING_PL *transcode_timing_pl = (CAPTRANS_ITC_TRANSCODE_TIMING_PL*)params;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoTranscodeTimingCallback");

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        for (i = 0U; i < captrans_num_captrans_jobs; i++)
        {
            if (captrans_job[i].media_connection == transcode_timing_pl->hMC)
            {
                captrans_job[i].transcode_timing_orig_PTS.high = (uint32_t)xint64_t_high(&transcode_timing_pl->orig_PTS);
                captrans_job[i].transcode_timing_orig_PTS.low = xint64_t_low(&transcode_timing_pl->orig_PTS);
                captrans_job[i].transcode_timing_tx_PTS.high = (uint32_t)xint64_t_high(&transcode_timing_pl->tx_PTS);
                captrans_job[i].transcode_timing_tx_PTS.low = xint64_t_low(&transcode_timing_pl->tx_PTS);
                captrans_job[i].transcode_timing_tx_ms = transcode_timing_pl->tx_ms;
                break;
            }
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }

}

/*===========================================================================*/
/**  @brief Converts a PTS or STC value offset in milliseconds.
  *
  *  @param[in] job  CAPTRANS_CONTROL_JOB
  *  @param[in] pts  Value to convert
  *
  *  @return value in milliseconds
  */
/*===========================================================================*/
static xint64_t CAPTRANS_CONTROL_ConvertPTSToMilliseconds(const CAPTRANS_CONTROL_JOB *job, ClockValue pts)
{
    int32_t diff_ms;
    xint64_t big_diff_ms;
    xint64_t ms;

    diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, job->transcode_timing_orig_PTS);
    ms = job->transcode_timing_tx_ms;
    if(diff_ms >= 0)
    {
        big_diff_ms = i32_to_xint64_t(0,(uint32_t)diff_ms);
    }
    else
    {
        diff_ms = -diff_ms;
        big_diff_ms = i32_to_xint64_t(0,(uint32_t)diff_ms);
        big_diff_ms = xint64_t_sub(&i64zero,&big_diff_ms);
    }
    ms = xint64_t_add(&ms, &big_diff_ms);
    return ms;
}

/*===========================================================================*/
/**  @brief Handles incoming function calls arriving via ITC.
  */
/*===========================================================================*/
static void * CAPTRANS_CONTROL_JOB_ThreadEntry(void * arg)
{
    CAPTRANS_CONTROL_JOB *job = (CAPTRANS_CONTROL_JOB *)arg;

    uint8_t payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS ipc_status;
#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t event;
    size_t payload_size;
#else
    uint32_t event;
    uint32_t payload_size;
#endif
    uint32_t do_shutdown = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_JOB_ThreadEntry");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_ARG_COULD_BE_CONST(arg);

    DIAG_LOG_INFO(CAPTRANS_LogID, ("Started worker thread for job %p", job));

    while (do_shutdown == 0U)
    {
        /* wait for event */
        ipc_status = SYSTEMITC_API_PendEvent(&job->event_queue, SYSTEMITC_API_PEND_FOREVER);

        if (ipc_status == SYSTEMITC_OK)
        {
            /* read event */
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            ipc_status = SYSTEMITC_API_ReadEvent(&job->event_queue, &event, &payload[0], &payload_size);

            if (ipc_status == SYSTEMITC_OK)
            {
                CAPTRANS_EVENT_HANDLER *handler = CAPTRANS_CONTROL_JOB_handler;

                /* Find and call handler */
                while (handler->handler != NULL)
                {
                    if (handler->event == event)
                    {
                        /* CAPTRANS_CONTROL_JOB_DECODE_DATA is too noisy */
                        if(CAPTRANS_CONTROL_JOB_DECODE_DATA != event)
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("Got CAPTRANS_CONTROL job event %s (0x%x)", handler->debug_string, event));
                        }
                        (handler->handler)((void*)payload);
                        break;
                    }
                    else
                    {
                        handler++;
                    }
                }

                if (handler->handler == NULL)
                {
                    if (event == CAPTRANS_CONTROL_SHUTDOWN_THREAD)
                    {
                        do_shutdown = 1U;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Event not handled 0x%x", event));
                    }
                }
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("ITC_ReadEvent() ERROR 0x%x", ipc_status));
            }
        }
    }

    DIAG_LOG_INFO(CAPTRANS_LogID, ("Shutting down thread"));

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0);

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

/*===========================================================================*/
/**  @brief Queues a section of data for decode
  *
  *  @param[in] decode      - decode handle of context
  *  @param[in] pts         - presentation time stamp associated with data
  *  @param[in] data        - data to decode
  *  @param[in] data_length - the number of bytes that are ready for reading from the
  *             transfer buffer
  *  @param[in] aux_data - a bitfield that contains the data_complete and
  *             reset_occurred flags
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_DecodeData(CAPTRANS_CONTROL_Handle control_handle, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data)
{
    CAPTRANS_CONTROL_JOB_DECODE_DATA_PL decode_data_pl;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_CONTROL_JOB_DECODE_DATA_PL);
#else
    uint32_t l_size = sizeof(CAPTRANS_CONTROL_JOB_DECODE_DATA_PL);
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DecodeData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    decode_data_pl.control_handle = control_handle;
    decode_data_pl.pts.high = pts.high;
    decode_data_pl.pts.low = pts.low;
    decode_data_pl.data = data;
    decode_data_pl.data_length = data_length;
    decode_data_pl.aux_data = aux_data;
#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                (uintptr_t)CAPTRANS_ITC_EV_DECODE_DATA,
                                (uint8_t *)&decode_data_pl,
                                l_size) != SYSTEMITC_OK)
#else
    if (SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
                                CAPTRANS_ITC_EV_DECODE_DATA,
                                (uint8_t *)&decode_data_pl,
                                l_size) != SYSTEMITC_OK)
#endif
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_ITC_EV_DECODE_DATA event"));
    }
}

/*===========================================================================*/
/**  @brief Forward data to job thread
  *
  *  @param[in] params      - event payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoDecodeDataForward(const void* params)
{
    CAPTRANS_CONTROL_JOB_DECODE_DATA_PL* decode_data_pl = (CAPTRANS_CONTROL_JOB_DECODE_DATA_PL*)params;
    CAPTRANS_CONTROL_JOB *job = NULL;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(CAPTRANS_CONTROL_JOB_DECODE_DATA_PL);
#else
    uint32_t l_size = sizeof(CAPTRANS_CONTROL_JOB_DECODE_DATA_PL);
#endif
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DecodeData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_CONTROL_GetJobByHandle(decode_data_pl->control_handle);

        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_CONTROL_DoDecodeDataForward"));
        if (job != NULL)
        {
#ifdef ENABLE_LP64_SUPPORT
            if (SYSTEMITC_API_PostEvent(&job->event_queue,
                                        (uintptr_t)CAPTRANS_CONTROL_JOB_DECODE_DATA,
                                        (uint8_t *)decode_data_pl,
                                        l_size) != SYSTEMITC_OK)
#else
            if (SYSTEMITC_API_PostEvent(&job->event_queue,
                                        CAPTRANS_CONTROL_JOB_DECODE_DATA,
                                        (uint8_t *)decode_data_pl,
                                        l_size) != SYSTEMITC_OK)
#endif
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post CAPTRANS_CONTROL_JOB_DECODE_DATA event"));
            }
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Control handle not recognised %u", (uint32_t)decode_data_pl->control_handle));
        }
        CAPTRANS_CONTROL_UnlockJobs();
    }
}

/*===========================================================================*/
/**  @brief Decodes a section of data
  *
  *  @param[in] params      - event payload
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_DoDecodeData(const void* params)
{
    CAPTRANS_CONTROL_JOB *job = NULL;
    CAPTRANS_DECODER_Handle decode_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_INPUT_DATA_TYPE data_type = CAPTRANS_INPUT_DATA_TYPE_UNDEF;
    CAPTRANS_CONTROL_JOB_DECODE_DATA_PL *decode_data_pl = (CAPTRANS_CONTROL_JOB_DECODE_DATA_PL *)params;
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoDecodeData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        job = CAPTRANS_CONTROL_GetJobByHandle(decode_data_pl->control_handle);

        if (job == NULL)
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Control handle not recognised %u", (uint32_t)decode_data_pl->control_handle));
        }
        else if (job->state != CAPTRANS_CONTROL_JOB_STATE_DECODING)
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("Ignoring data as decoder stopped"));
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_CONTROL_DoDecodeData aux_data %d",decode_data_pl->aux_data));
            decode_handle = job->decoder_handle;
            data_type = job->data_type;

            if(decode_data_pl->aux_data == CAPTRANS_INPUT_FLAG_RESET_OCCURRED)
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("Reset occured delete pending cues"));
                /* loop through pending cues */
                for(i = 0U; i < MAXIMUM_PENDING_CUES; i++)
                {
                    if(job->pending_cue_list[i] != CAPTRANS_HANDLE_INVALID)
                    {
                        (void)CAPTRANS_OUTPUT_removeCue(job->pending_cue_list[i]);
                        job->pending_cue_list[i] = CAPTRANS_HANDLE_INVALID;
                    }
                }
            }

            status = CAPTRANS_STATUS_OK;
            CAPTRANS_CONTROL_DECODEDATA_LOCK(job);
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }
    else
    {
        /* Failure to lock job list */
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failure to lock job list"));
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        switch(data_type)
        {
        case CAPTRANS_INPUT_DATA_TYPE_TELETEXT:
            status = CAPTRANS_DECODE_TTX_DecodeData(decode_handle, decode_data_pl->pts, decode_data_pl->data, decode_data_pl->data_length, decode_data_pl->aux_data);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to decode TELETEXT data"));
            }
            break;
        case CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES:
            status = CAPTRANS_DECODE_DVB_DecodeData(decode_handle, decode_data_pl->pts, decode_data_pl->data, decode_data_pl->data_length, decode_data_pl->aux_data);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to decode DVB Subtitle data"));
            }
            break;
        case CAPTRANS_INPUT_DATA_TYPE_CC_708:
            status = CAPTRANS_DECODE_CC_DecodeData(decode_handle, decode_data_pl->pts, decode_data_pl->data, decode_data_pl->data_length, decode_data_pl->aux_data);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to decode CC 708 data"));
            }
            break;
#ifdef CAPTRANS_TEST
        case CAPTRANS_INPUT_DATA_TYPE_TEST:
            status = CAPTRANS_CONTROL_TEST_DecodeData(decode_handle, decode_data_pl->pts, decode_data_pl->data, decode_data_pl->data_length, decode_data_pl->aux_data);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to decode CC 708 data"));
            }
            break;
#endif
        default:
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Data type %d not recognised", data_type));
            break;
        }
        CAPTRANS_CONTROL_DECODEDATA_UNLOCK(job);
    }
}


/*===========================================================================*/
/**  @brief Scan list of pending connections and media-connections to find matches
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_CheckPendingRequests(void)
{
    CAPTRANS_CONTROL_JOB *current_job = NULL;
    SYSTEMLOCATOR_Type locator_type;
    uint8_t mc_destination_ip_address[CAPTRANS_MAX_IP_STRING];
    char file_name[CAPTRANS_HTTP_MAX_IP_LEN];
    bool match;
    uint32_t i;
    uint32_t j;
    SYSTEM_STATUS status;
    /* EVO_PORT START */
    CAPTRANS_HTTP_JobData *p_job_data = NULL;
    XCONNECTION xconn = XCONNECTION_INVALID;
    /* EVO_PORT END */

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_CheckPendingRequests");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    for(i = 0U; i < f_captrans_control_pending_requests_count; i++)
    {
        match = false;

        for (j = 0U; j < captrans_num_captrans_jobs; j++)
        {
            current_job = &captrans_job[j];
            if ((current_job->state != CAPTRANS_CONTROL_JOB_STATE_UNDEF))
            {
                if (current_job->src_locator != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    status = SYSTEMLOCATOR_GetType(current_job->dst_locator, &locator_type);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Could not get destination locator type"));
                    }
                    if (locator_type == SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION)
                    {
                        status |= SYSTEMLOCATOR_GetStringProperty(current_job->dst_locator,
                                SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS,
                                (uint32_t)sizeof(mc_destination_ip_address),
                                mc_destination_ip_address);
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMLOCATOR_GetStringProperty returns status 0x%x",status));

                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("Could not get destination ip address"));
                            break;
                        }
                        DIAG_LOG_INFO(CAPTRANS_LogID, ("mc_destination_ip_address %s", (const char*)mc_destination_ip_address));
                        /* EVO_PORT START */
                        /* Fetch the Playsession ID from the URL triggered for subtitles */
                        SYSTEMUTIL_HDL_GetObject(f_captrans_control_pending_requests[i].connection_handle, (void**)&p_job_data);

                        if(p_job_data != NULL)
                        {
                            status = HNSMS_SessionGetXconnBySessionHandle(p_job_data->play_session_id, &xconn);
                            if (!SYSTEM_STATUS_IS_OK(status))
                            {
                                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get Xconn from Playsession ID"));
                                break;
                            }
                            else
                            {
                                DIAG_LOG_INFO(CAPTRANS_LogID, ("Xconn For Playsession id %d is %d", p_job_data->play_session_id, xconn));
                                if ((xconn == captrans_job[j].media_connection) &&
                                    (0 == strncmp((const char*)f_captrans_control_pending_requests[i].destination_address,
                                    (const char*)mc_destination_ip_address, CAPTRANS_MAX_IP_STRING)))
                                {
                                    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_CheckPendingRequests: Matched Xconnection is %d",captrans_job[j].media_connection));
                                    match = true;
                                }
                            }
                        }
                        else
                         {
                              #ifdef CAPTRANS_TEST
                              if (0 == strncmp((const char*)f_captrans_control_pending_requests[i].destination_address,
                                (const char*)mc_destination_ip_address, CAPTRANS_MAX_IP_STRING))
                                {
                                    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_CheckPendingRequests: Matched "));
                                    match = true;
                                }
                              #endif
                         }
                     }
                    else if (locator_type == SYSTEMLOCATOR_TYPE_FILE)
                    {
                        status |= SYSTEMLOCATOR_GetStringProperty(current_job->dst_locator,
                                SYSTEMLOCATOR_PROPID_S_FILE,
                                (uint32_t)sizeof(file_name),
                                file_name);
                        DIAG_LOG_INFO(CAPTRANS_LogID, ("SYSTEMLOCATOR_GetStringProperty returns status 0x%x",status));

                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("Could not get destination ip address"));
                            break;
                        }
                        DIAG_LOG_INFO(CAPTRANS_LogID, ("Current Job's file_name %s", (const char*)file_name));

                        if(0 == strncmp((const char*)f_captrans_control_pending_requests[i].destination_address,
                        (const char*)file_name, CAPTRANS_HTTP_MAX_IP_LEN))
                        {
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_CONTROL_CheckPendingRequests: Filenames Matched"));
                            match = true;
                        }
                    }    /* EVO_PORT END */
                }
            }

            if (true == match)
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("Found matching request for media connection %u", current_job->media_connection));
                if(current_job->is_transcode == false)
                {
                    current_job->transfer_http_job_handle = f_captrans_control_pending_requests[i].connection_handle;
                    current_job->file_handle = SAM_INVALID_FILE_HANDLE;
                }
                status = CAPTRANS_CONTROL_HandleConnection(current_job, f_captrans_control_pending_requests[i].connection_handle, f_captrans_control_pending_requests[i].connection_type, f_captrans_control_pending_requests[i].mime_type);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed in CAPTRANS_CONTROL_HandleConnection"));
                    if (f_captrans_control_pending_requests[i].connection_type == CAPTRANS_CONNECTION_TYPE_HTTP)
                    {
                        (void)CAPTRANS_HTTP_Close(f_captrans_control_pending_requests[i].connection_handle);
                    }
                    else if (f_captrans_control_pending_requests[i].connection_type == CAPTRANS_CONNECTION_TYPE_LOCAL)
                    {
                        CAPTRANS_CONTROL_TranscodeFile_Close(f_captrans_control_pending_requests[i].connection_handle);
                    }
                }

                CAPTRANS_CONTROL_RemovePendingConnection(false, f_captrans_control_pending_requests[i].connection_handle);
                i--;

                break;
            }
        }

    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0);
}


/*===========================================================================*/
/**
 * @brief Used to remove and optionally close a pending connection request
 * @param needsClose - Whether or not the connection should be closed
 * @param connection_handle - The connection that should be removed from the list
 */
/*===========================================================================*/
static void CAPTRANS_CONTROL_RemovePendingConnection(bool needs_close, CAPTRANS_HTTP_Handle connection_handle)
{
    uint32_t i, k;

    for (i = 0U; i < f_captrans_control_pending_requests_count; i++)
    {
        if (f_captrans_control_pending_requests[i].connection_handle == connection_handle)
        {
            if((true == needs_close) &&
               (f_captrans_control_pending_requests[i].connection_type == CAPTRANS_CONNECTION_TYPE_HTTP))
            {
                (void)CAPTRANS_HTTP_Close(f_captrans_control_pending_requests[i].connection_handle);
            }

            if(f_captrans_control_pending_requests[i].content_loc != SYSTEMLOCATOR_NULL_HANDLE)
            {
                (void)SYSTEMLOCATOR_Delete(f_captrans_control_pending_requests[i].content_loc);
            }

            /* remove from pending list */
            for(k = i; k < ((uint32_t)f_captrans_control_pending_requests_count-1U); k++)
            {
                f_captrans_control_pending_requests[k].connection_type = f_captrans_control_pending_requests[k+1U].connection_type;
                f_captrans_control_pending_requests[k].connection_handle = f_captrans_control_pending_requests[k+1U].connection_handle;
                f_captrans_control_pending_requests[k].content_loc = f_captrans_control_pending_requests[k+1U].content_loc;
                CAPTRANS_MEMCPY(f_captrans_control_pending_requests[k].destination_address,
                  f_captrans_control_pending_requests[k+1U].destination_address,
                  sizeof(f_captrans_control_pending_requests[k].destination_address));
                f_captrans_control_pending_requests[k].mime_type = f_captrans_control_pending_requests[k+1U].mime_type;
                f_captrans_control_pending_requests[k].TTLMs = f_captrans_control_pending_requests[k+1U].TTLMs;
            }

            f_captrans_control_pending_requests_count--;
            f_captrans_control_pending_requests[f_captrans_control_pending_requests_count].connection_type = CAPTRANS_CONNECTION_TYPE_UNDEF;
            f_captrans_control_pending_requests[f_captrans_control_pending_requests_count].connection_handle = CAPTRANS_HANDLE_INVALID;
            f_captrans_control_pending_requests[f_captrans_control_pending_requests_count].content_loc = SYSTEMLOCATOR_NULL_HANDLE;
            CAPTRANS_MEMSET((void*)f_captrans_control_pending_requests[f_captrans_control_pending_requests_count].destination_address, 0, CAPTRANS_HTTP_MAX_IP_LEN);
            f_captrans_control_pending_requests[f_captrans_control_pending_requests_count].mime_type = CAPTRANS_CONTROL_MIME_TYPE_UNDEF;
            f_captrans_control_pending_requests[f_captrans_control_pending_requests_count].TTLMs = 0U;

            break;
        }
    }
}

/*===========================================================================*/
/**  @brief SYSTEMALARM callback for TTL check on pending conection table
  *
  *  @param[in] handle            - SYSTEMALARM_Handle of expired alarm (ignored)
  *  @param[in] user_data_handle  - User data handle always 0 in this case (ignored)
  */
/*===========================================================================*/
static void CAPTRANS_CONTROL_CheckPendingTTL(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_CheckPendingTTL");

    UNUSED(handle);
    UNUSED(user_data_handle);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(CAPTRANS_ITC_QUEUE,
#ifdef ENABLE_LP64_SUPPORT
                                          (uintptr_t)CAPTRANS_ITC_EV_CHECK_TTL,
#else
                                                     CAPTRANS_ITC_EV_CHECK_TTL,
#endif
                                                     NULL,
                                                     0U)))
    {
        DIAG_LOG_WARN( CAPTRANS_LogID, ("Failed to post CAPTRANS_ITC_EV_CHECK_TTL to event queue"));
    }

}

/*===========================================================================*/
/**  @brief Perform TTL check on pending connection table
  *
  *  @param[in] params      - event payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoCheckPendingTTL(const void* params)
{
    uint32_t i = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_DoCheckPendingTTL");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (CAPTRANS_CONTROL_LockJobs() == CAPTRANS_STATUS_OK)
    {
        while (i < f_captrans_control_pending_requests_count)
        {
            if (f_captrans_control_pending_requests[i].TTLMs <= captrans_pending_ttl_period)
            {
                DIAG_LOG_WARN( CAPTRANS_LogID, ("Removing pending connection 0x%x due to timeout"));
                CAPTRANS_CONTROL_RemovePendingConnection(true, f_captrans_control_pending_requests[i].connection_handle);
                /* Do not increment i as all entries shuffle down by 1 on remove */
            }
            else
            {
                DIAG_LOG_INFO( CAPTRANS_LogID, ("Index %u TTLMs is %u reducing by %u", i, f_captrans_control_pending_requests[i].TTLMs, captrans_pending_ttl_period));
                f_captrans_control_pending_requests[i].TTLMs -= captrans_pending_ttl_period;
                i++;
            }
        }

        CAPTRANS_CONTROL_UnlockJobs();
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*===========================================================================*/
/**  @brief Extract the end time of subtitle data.
  *
  *  @param[in] params      - buffer_copy -> pointer to buffer.
  *  @param[in] params      - offset
  *  @param[out]params      - end_time_ms
  */
/*===========================================================================*/
static void ParseEndTimeMs(char *data,int offset, int32_t *end_time_ms)
{
    char *buffer = NULL;
    char end_time[BEGIN_END_TIME_LENGTH] = {0};
    char *token;
    char *buffer_addr = NULL;

    DIAG_DECLARE_FUNCTION("ParseEndTimeMs");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    buffer = CAPTRANS_ALLOC(offset+1); /* Offset + "1" to accomodate the terminating null character */

    if (buffer != NULL)
    {
        buffer_addr = buffer;
        CAPTRANS_MEMSET(buffer, '\0', offset+1);
        /* 'Data' here is one segment of subtitle data */
        CAPTRANS_MEMCPY(buffer, data, offset);

        *end_time_ms = 0;
        if (EOK == strstr_s(buffer, offset+1, END_TIME_STRING, strnlen_s(END_TIME_STRING,BEGIN_END_TIME_LENGTH),&buffer))
        {
           DIAG_LOG_INFO(CAPTRANS_LogID, (" ====================================================== "));
           DIAG_LOG_INFO(CAPTRANS_LogID, (" CAPTRANS_WriteTTMLSubDataIntoFile: parsed data %s ",buffer));
           DIAG_LOG_INFO(CAPTRANS_LogID, (" ====================================================== "));

           /*Extract only the end time by tokenising.Buffer shall have say,"end=123456ms",extract only 123456 here*/
           buffer += strnlen_s(END_TIME_STRING,BEGIN_END_TIME_LENGTH);
           token = strtok(buffer,"ms");
           if (token != NULL)
           {
              strncpy_s(end_time,BEGIN_END_TIME_LENGTH,token, strnlen_s(token,BEGIN_END_TIME_LENGTH));
              DIAG_LOG_INFO(CAPTRANS_LogID, ("End time parsed is %s ",end_time));
              CAPTRANS_UTILS_Atoi(end_time,end_time_ms);
           }
        }
        CAPTRANS_FREE(buffer_addr);
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("ParseEndTimeMs: Buffer alloc is NULL!!"));
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*===========================================================================*/
/**  @brief Extract the folder name from the full file path
  *
  *  @param[in] params      - file_path
  *  @param[out] params     - folder_name
  */
/*===========================================================================*/
static void GetFolderNameFromFilePath(char *file_path, char *folder_name)
{
    char *dirPtr = NULL;
    char *charPtr = NULL;
    char *tempPtr = NULL;

    DIAG_DECLARE_FUNCTION("GetFolderNameFromFilePath");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* File path will be say, A:\C0000001\SUBT.TTM, extract only A:\C0000001\ */
    DIAG_LOG_INFO(CAPTRANS_LogID,("GetFolderNameFromFilePath: Full file_path %s ",file_path));
    if ((NULL != file_path)&& (NULL != folder_name))
    {
        tempPtr = (char*)file_path;
        dirPtr = tempPtr;

        while(1)
        {
            charPtr = strchr((char*)tempPtr,'\\');
            if( NULL == charPtr )
            {
                break;
            }
            else
            {
                tempPtr = (charPtr + 1);
                DIAG_LOG_INFO(CAPTRANS_LogID,("GetFolderNameFromFilePath: dirPtr: %s \n tempPtr %s ",dirPtr, tempPtr));
            }
        }

        if (NULL != dirPtr)
        {
            strncpy_s((char*)folder_name,CAPTRANS_HTTP_MAX_IP_LEN, dirPtr,(tempPtr-dirPtr-1));
            DIAG_LOG_INFO(CAPTRANS_LogID,("GetFolderNameFromFilePath: folder_name retrived is %s ",folder_name));
        }
    }
    else
    {
      DIAG_LOG_INFO(CAPTRANS_LogID,("GetFolderNameFromFilePath: NULL arguments!"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*===========================================================================*/
/**  @brief if Temp File exists, delete the one and recreate another new one.
  *
  *  @param[in] params     - temp_file_name
  *  @param[out]params     - sam_handle_temp -> file handle of temp file
  */
/*===========================================================================*/
static SYSTEM_STATUS DeleteIfTempFileExistsOrCreate(char *temp_file_name, XLONG *sam_handle_temp)
{
   xint64_t fileSize_temp = 0;
   SAM_STATUS fs_stat = SAM_ERROR;
   SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

   fs_stat = SAM_Open(CAPTRANS_SAM_CLIENT_ID,(signed char*)temp_file_name ,SAM_MODE_CREATE|SAM_MODE_APPEND|SAM_MODE_RDWR,NULL,sam_handle_temp);

   SAM_GetSize(CAPTRANS_SAM_CLIENT_ID,*sam_handle_temp,(XI64*)&fileSize_temp);
   /* Temp File already exists, delete this and open a new one */
   if (xint64_t_high(&fileSize_temp) > 0 || xint64_t_low(&fileSize_temp) > 0)
   {
       fs_stat = SAM_Delete(CAPTRANS_SAM_CLIENT_ID,(signed char*)temp_file_name);
       if (fs_stat == SAM_OK)
       {
          fs_stat = SAM_Open(CAPTRANS_SAM_CLIENT_ID, (signed char*)temp_file_name ,SAM_MODE_CREATE|SAM_MODE_APPEND|SAM_MODE_RDWR,(XI64*)&fileSize_temp, (signed long *)sam_handle_temp);
          status = CAPTRANS_STATUS_OK;
       }
   }
   else
   {
       status = CAPTRANS_STATUS_OK;
   }
   return status;
}

/*===========================================================================*/
/**  @brief Finds the point in the orig subtitle file till which the data needs
  *  to be copied to the new file and resume copying the incoming subtitle data
  *  from then on.
  *
  *  @param[in] params      - sam_handle -> file handle of old subtitle file
  *                         - begin_time_ms -> start time of new subtitle data
  *                         - sam_handle_temp -> file handle of temp subt file
  */
/*===========================================================================*/
static SYSTEM_STATUS FindTheResumePointToWriteNewSubtitleData(XLONG sam_handle,int32_t begin_time_ms,XLONG sam_handle_temp)
{
    bool resume_point = false;
    char *p1buffer = NULL;
    char *p2buffer = NULL;
    char *buffer = NULL;
    int offset = 0;
    int bytes_to_write = 0;
    int bytes_read = 0;
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SAM_STATUS fs_stat = SAM_ERROR;
    int32_t bytes_written = 0;
    int32_t end_time_ms = 0;

    DIAG_DECLARE_FUNCTION("FindTheResumePointToWriteNewSubtitleData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: called"));

    buffer = CAPTRANS_ALLOC(CAPTRANS_READ_CHUNK_SIZE);
    if(buffer != NULL)
    {
        do
        {
            CAPTRANS_MEMSET(buffer, 0, CAPTRANS_READ_CHUNK_SIZE);
            /* Read the subtitle data in a chunk size of 16k each from the old subtitle file.
               Extract each segment of subtitle data from the chunk. Parse for "end_time" and
               keep checking it against the begin_time of the new incoming chunk data.
               Once end_time > begin_time, then we have to stop copying the data from old file and start
               appending the new incoming data to the file */
            fs_stat = SAM_Read(CAPTRANS_SAM_CLIENT_ID, sam_handle, (signed char*)buffer, CAPTRANS_READ_CHUNK_SIZE,(signed long*)&bytes_read);
            DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: bytes_read %d ",bytes_read));

            if ((fs_stat == SAM_OK) && (bytes_read != 0))
            {
                p1buffer = buffer;
                p2buffer = buffer;

                /* Each segment of subtitle data starts with <tt> and ends with </tt>,Check for the terminating
                    string in a block of subtitle data, i.e, each data ends with "</tt>" */
                while (EOK == strstr_s(p1buffer,CAPTRANS_READ_CHUNK_SIZE, "</tt>", strnlen_s("</tt>",BEGIN_END_TIME_LENGTH), &p1buffer))
                {
                    p1buffer += strnlen_s(("</tt>"),BEGIN_END_TIME_LENGTH);
                    /* Calculate the length of each segment of subtitle data */
                    offset = p1buffer - p2buffer;
                    DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: offset to write %d",offset));

                    ParseEndTimeMs(p2buffer, offset, &end_time_ms);

                    DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: end_time_ms %d ",end_time_ms));

                    if (end_time_ms > begin_time_ms)
                    {
                       /* do not write this segment of data in the temp file */
                        DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: End time parsed is greater than begin_time"));
                        resume_point = true;
                        break;
                    }
                    p2buffer += offset;
                    bytes_to_write += offset;
                }

                /* this is to take care of data which is half read into the buffer & not ending with </tt> */
                if (p1buffer == NULL && (resume_point == false) && ((bytes_read - bytes_to_write) > 0))
                {
                    DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: Still data is left with offset %d ",(bytes_read - bytes_to_write)));

                    ParseEndTimeMs(p2buffer, (bytes_read - bytes_to_write), &end_time_ms);
                    if (end_time_ms > begin_time_ms)
                    {
                        /* do not write this segment of data in the temp file */
                        DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: End time parsed is greater than begin_time"));
                        resume_point = true;
                    }
                    else
                    {
                        bytes_to_write = bytes_read;
                    }
                }

                if (bytes_to_write != 0)
                {
                    fs_stat = SAM_Write(CAPTRANS_SAM_CLIENT_ID, sam_handle_temp, (signed char*)buffer, bytes_to_write,(signed long *)&bytes_written);
                    bytes_to_write = 0;
                    if (resume_point == true)
                    {
                        CAPTRANS_FREE(buffer);
                        status = CAPTRANS_STATUS_OK;
                        DIAG_LOG_INFO(CAPTRANS_LogID,("Writing to temp file is completed, break the loop as end time is encountered"));
                        break;
                    }
                }
            }
            else if ((bytes_read == 0))
            {
                status = CAPTRANS_STATUS_OK;
                DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: SAM_Read Done"));
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: SAM_Read Failed"));
            }
        }while (bytes_read != 0);
        if (buffer != NULL)
        {
            CAPTRANS_FREE(buffer);
        }
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_LogID,("FindTheResumePointToWriteNewSubtitleData: Buffer allocation failed "));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);

    return status;
}

/*==================================================================================*/
/**  @brief This function would recieve the encoded subtitle data in a buffer
  *  and it would be written to a file in the disk.
  *
  *  During transcode, if it gets suspended due to some reason, then the logic to
  *  resume the subtitles back in the same file is undertaken in this function.
  *  A temp file would be created in the same folder as the old suspended transcoding,
  *  and the data from the old subt file would be copied to temp file till the new
  *  incoming data does not override the existing data(i.e the resume point)in the old
  *  subt file. Once copied, the temp file is renamed to temp_valid to indicate the copying
  *  of data is completed and it is ready to be renamed back to old subtitle file name and
  *  continue with appending the new incoming data from then on.
  *
  *  @param[in] job_handle - identifies the job
  *  @param[in] CAPTRANS_UTILS_ChunkList - Data buffer.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===================================================================================*/
SYSTEM_STATUS CAPTRANS_WriteTTMLSubDataIntoFile(CAPTRANS_Handle job_handle, const CAPTRANS_UTILS_ChunkList* chunk_list)
{
    xint64_t file_size = 0;
    XLONG sam_handle = SAM_INVALID_FILE_HANDLE;
    int status = CAPTRANS_STATUS_OK;
    int32_t bytes_written = 0;
    CAPTRANS_Transcode_JobData *p_job_data = NULL;
    XLONG sam_handle_temp = SAM_INVALID_FILE_HANDLE;
    SAM_STATUS  fs_stat = SAM_ERROR;
    int32_t begin_time_ms = 0;
    char folder_name[CAPTRANS_HTTP_MAX_IP_LEN] = {0};
    char valid_temp_file_name[CAPTRANS_HTTP_MAX_IP_LEN] = {0};
    char temp_file_name[CAPTRANS_HTTP_MAX_IP_LEN] = {0};
    bool rename_temp_file = false;

    DIAG_DECLARE_FUNCTION("CAPTRANS_WriteTTMLSubDataIntoFile");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (chunk_list && (chunk_list->chunk_data != NULL))
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(job_handle, (void**)&p_job_data)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed (handle %d).", job_handle));
            status = CAPTRANS_STATUS_NOT_OK;
        }

        DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: File to be updated is %s",p_job_data->pset.destination));

        /* Step 1: File handle will be invalid on every new xconn creation. New xconn creation can happen in two cases :
           a) On fresh start of event transcode.
           b) On resuming the transcode of suspended event.
           */
        if (p_job_data->file_handle == SAM_INVALID_FILE_HANDLE)
        {
            /* Step 2: Check now if it is fresh transcode or resuming the transcode */

            /* Extract the folder name of the subt file which was interrupted while transcoding */
            GetFolderNameFromFilePath(p_job_data->pset.destination,folder_name);
            DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: folder_name %s ",folder_name));

            /* Step 3: Check if a temp file with valid data (TEMP_V.TTM file) exists already in the same folder as Subt File.
              If it exists, then it implies that while copying the subt data to a temp file, again transcoding went to suspended
              state and now resuming back */
            CAPTRANS_MEMCPY(valid_temp_file_name, folder_name, CAPTRANS_HTTP_MAX_IP_LEN);
            strcat(valid_temp_file_name, VALID_FLAG);
            fs_stat = SAM_Open(CAPTRANS_SAM_CLIENT_ID, (signed char*)valid_temp_file_name,SAM_MODE_APPEND|SAM_MODE_RDWR, NULL,(signed long*)&sam_handle_temp);

            /*Step 4: If temp file does not exist, then check if a subtitle file(SUBT.TTM) exists*/
            if (fs_stat != SAM_OK)
            {
                status = SAM_Open(CAPTRANS_SAM_CLIENT_ID, (signed char*)p_job_data->pset.destination,SAM_MODE_CREATE|SAM_MODE_APPEND|SAM_MODE_RDWR, NULL,&sam_handle);
                p_job_data->file_handle = sam_handle;

                SAM_GetSize(CAPTRANS_SAM_CLIENT_ID,sam_handle,(XI64*)&file_size);

                /* Step 5:Check if the subtitle file already exists, if so then it was interrrupted during transcoding,
                        proceed with the resume logic */
                if (xint64_t_high(&file_size) > 0 || xint64_t_low(&file_size) > 0)
                {
                   DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: Already a Subtitle File Exists. Resume transcoding "));
                    /* Step 6: Create a temp file in the same folder to copy the old subtitle data */
                    CAPTRANS_MEMCPY(temp_file_name, folder_name, CAPTRANS_HTTP_MAX_IP_LEN);
                    strcat(temp_file_name, TEMP_NAME);

                    sam_handle_temp = SAM_INVALID_FILE_HANDLE;
                    status = DeleteIfTempFileExistsOrCreate(temp_file_name, &sam_handle_temp);
                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                       /* STep 6: Chunk_data is the first incoming data once transcoding is resumed, extract the begin time from this chunk */
                        DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: Incoming chunk data %s ",chunk_list->chunk_data));
                        begin_time_ms = ExtractBeginTimeFromChunkData(chunk_list->chunk_data, chunk_list->chunk_length);
                        DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: begin_time %d ",begin_time_ms));

                        /*Step 7: After begin_time is extracted, copy all the data from the old subtitle file to the temp file
                            till it encounters begin time */
                        status = FindTheResumePointToWriteNewSubtitleData(sam_handle, begin_time_ms, sam_handle_temp);
                        if (SYSTEM_STATUS_IS_OK(status))
                        {
                            /* Step 8: Once the temp file is filled with old subtitle data, rename the file to indicate the file is valid to use */
                            fs_stat = SAM_Rename(CAPTRANS_SAM_CLIENT_ID,(signed char*)temp_file_name, (signed char*)valid_temp_file_name);
                            if (fs_stat == SAM_OK)
                            {
                                rename_temp_file = true;
                                status = CAPTRANS_STATUS_OK;
                            }
                        }
                    }
                }
                else
                {
                    DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: It is a fresh transcode!"));
                }
            }
            else
            {
                /* If a valid temp file is present, close the file and rename it */
                SAM_Close(CAPTRANS_SAM_CLIENT_ID, sam_handle_temp);
                rename_temp_file = true;
                status = CAPTRANS_STATUS_OK;
                DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: Temp_Valid file exists!! "));
            }

            if (rename_temp_file == true && (SYSTEM_STATUS_IS_OK(status)))
            {
                /* Step 9: Delete the existing subtitle file in disk and rename the temp file with valid data, back to
                    old Subtitle file name inorder to start appending the new incoming data */
                fs_stat = SAM_Delete(CAPTRANS_SAM_CLIENT_ID, (signed char*) p_job_data->pset.destination);
                DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: SAM_Delete returns %ld ",fs_stat));

                if (fs_stat == SAM_OK)
                {
                    fs_stat = SAM_Rename(CAPTRANS_SAM_CLIENT_ID,(signed char*)valid_temp_file_name, (signed char*)p_job_data->pset.destination);
                    p_job_data->file_handle = sam_handle_temp;
                    DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: SAM_Rename returns %ld",fs_stat));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: SAM_Open returns handle %d",p_job_data->file_handle));

            status = SAM_Write(CAPTRANS_SAM_CLIENT_ID,p_job_data->file_handle,(signed char*)chunk_list->chunk_data, chunk_list->chunk_length,(signed long*)&bytes_written);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: SAM_Write Failed with status %d",status));
                SAM_Close(CAPTRANS_SAM_CLIENT_ID, p_job_data->file_handle);
                CAPTRANS_CONTROL_ConnectionClosed(job_handle);
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_WriteTTMLSubDataIntoFile: SAM_Write successful. Bytes written %d ",bytes_written));
            }
            SYSTEMUTIL_HDL_UnlockHandle(job_handle);
        }
        else
        {
            SYSTEMUTIL_HDL_UnlockHandle(job_handle);
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_WriteTTMLSubDataIntoFile: returns status 0x%x ",status));
    return status;
}

/*===========================================================================*/
/**  @brief Extracts the start time of subtitle data from the new chunk of data
  *
  *  @param[in] params      - chunk_data
  */
/*===========================================================================*/
static int32_t ExtractBeginTimeFromChunkData(uint8_t* chunk_data, uint32_t chunk_length)
{
     char* data = (char*) chunk_data;
     char* char_ptr = NULL;
     int offset = 50;
     char begin_time[BEGIN_END_TIME_LENGTH] = {0};
     const char* token;
     int32_t begin_time_ms = 0;

     DIAG_DECLARE_FUNCTION("ExtractBeginTimeFromChunkData");
     DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

     if (EOK == strstr_s(data, chunk_length, BEGIN_TIME_STRING, strnlen_s(BEGIN_TIME_STRING, BEGIN_END_TIME_LENGTH), &data))
     {
        data += strnlen_s(BEGIN_TIME_STRING,BEGIN_END_TIME_LENGTH);

        char_ptr = CAPTRANS_ALLOC(offset);
        if (char_ptr != NULL)
        {
            CAPTRANS_MEMSET(char_ptr, 0, offset);
            CAPTRANS_MEMCPY(char_ptr, data, offset);
            token = strtok(char_ptr,"ms");
            if (token != NULL)
            {
               strncpy_s(begin_time,BEGIN_END_TIME_LENGTH,token, strnlen_s(token, BEGIN_END_TIME_LENGTH));
               CAPTRANS_UTILS_Atoi(begin_time, &begin_time_ms);
            }
            CAPTRANS_FREE(char_ptr);
        }
     }

     DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
     return begin_time_ms;
}



