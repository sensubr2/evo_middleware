
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>

/* Intermodule includes */
#include <semaphore.h>
#include <pthread.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "ucos.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"

/* SFM mock headers */
#include "sfm_api.h"
#include "mhc_mock_sfm.h"

#define MHC_DIAG_ID                               (g_mhc_mock_sfm_logging_id)

/* SFM session macros */
#define MHC_MOCK_MHCORE_SFM_SESSION_BUFFER_SIZE   (1024u)

/* MHC MOCK MHCORE thread related configurations */
#define MHC_MOCK_MHCORE_THREAD_CONFIG_FILE_NAME   ("mhc_test.cfg")
#define MHC_MOCK_MHCORE_THREAD_CONFIG_SECTION     ("SYSTEMUTIL_THREAD")
#define MHC_MOCK_MHCORE_THREAD_CONFIG_NAME        ("MHC_MOCK_MHCORE_THREAD_NAME")
#define MHC_MOCK_MHCORE_THREAD_STRING_LEN         (25u)

/* Events posted to MHCORE thread while processing SFM events */
#define MHC_MOCK_MHCORE_SECTION_ACQUIRED          (1u)
#define MHC_MOCK_MHCORE_SECTION_CANCELLED         (2u)
#define MHC_MOCK_MHCORE_THREAD_TERM               (3u)

#define MHC_MOCK_MHCORE_PAYLOAD_SIZE              (255u)

typedef unsigned long XCONNECTION;

/*! \brief Xconnection types */
typedef enum
{
    /* Basic xconnection types, to be opened through the PSC */
    XCONNTYPE_LIVE_VIEWING,
    XCONNTYPE_LIVE_PAUSE_RECORD,
    XCONNTYPE_SCHEDULED_RECORD,
    XCONNTYPE_PLAYBACK,
    /* xconnection used to keep tables updated when no other running with
    a frontend involved. opened automatically by the core when it is necessary */
    XCONNTYPE_NULL_CONSUMER,
    /* xconnection opened when application wants to check LNB-Cable-Tuner
    phisical connection with APIStartTuningMonitoring */
    XCONNTYPE_TUNING_MONITORING,
    XCONNTYPE_VOD_PLAYBACK,
    XCONNTYPE_SERVICE_GROUP_DISCOVERY,   /* Service Group Discovery*/
    XCONNTYPE_NETWORK_FILE_PLAYBACK     /* HTTP Streaming Player */
} XCONNTYPE;

typedef enum _MHC_SECTION_COLLECTION_STATUS_
{
    MHC_SECTION_ACQUIRED,
    MHC_SECTION_VERSION_UNCHANGED
}MHC_SECTION_COLLECTION_STATUS;

typedef enum _XCONNSTATE
{
    XCONN_STATE_START,         /*!< 0. Not to be used by client, It's
                                   only to validate the user input. */
    XCONN_STATE_CREATED,       /*!< 1. Media connection created. */
    XCONN_STATE_OPENED,        /*!< 2. Media connection opened. */
    XCONN_STATE_PREPARED,      /*!< 3. Media connection prepared. */
    XCONN_STATE_RUNNING,       /*!< 4. Media connection enters running state. */
    XCONN_STATE_STOPPED,       /*!< 5. Media connection stopped. */
    XCONN_STATE_FREED,         /*!< 6. Media connection freed. */
    XCONN_STATE_CLOSED,        /*!< 7. Media connection closed. */
    XCONN_STATE_SERVICE_START, /*!< 8. Media connection service start. */
    XCONN_STATE_SERVICE_STOP,  /*!< 9. Media connection service stop.  */
    XCONN_STATE_END            /*!< 10. Not to be used by client, It's
                                    only to validate the user input. */
} XCONNSTATE;

typedef void (*MHC_SECTION_LISTENER)(
                    ULONG  request_handle,
                    MHC_SECTION_COLLECTION_STATUS mhc_section_collection_status,
                    ULONG  user_tag,
                    void*  section_data,
                    USHORT section_length );
typedef void (*MHC_PMT_UPDATE)(
                            XCONNECTION     xconnection,
                            XCONNTYPE       xconn_type,
                            uint16_t        pmt_data_length,
                            uint8_t *       pmt_data,
                            uint8_t         pmt_version );

typedef void (*MHC_XCONN_UPDATE)(
                            XCONNECTION     xconnection,
                            XCONNTYPE       xconn_type,
                            XCONNSTATE      new_state );

typedef struct _MHC_SECTION_ACQUISITION_PARAMS_
{
    MHC_SECTION_LISTENER    mhc_section_listener;
    ULONG                   xconnection;
    ULONG                   user_tag;
    USHORT                  module_id;
    USHORT                  pid;
    UBYTE                   table_id;
    UBYTE                   application_id;
    UBYTE                   version_number;
}MHC_SECTION_ACQUISITION_PARAMS;

typedef struct _MHC_MOCK_MHCORE_LISTENER_STRUCT_
{
    MHC_SECTION_LISTENER                  f_mhc_section_listener;
    SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params;
    SFM_API_REQUEST_HANDLE                request_handle;
    ULONG                                 f_user_tag;
    bool                                  cancel_requested;
} MHC_MOCK_MHCORE_LISTENER_STRUCT;

typedef struct mhc_mock_mhcore_sfm_data
{
    SFM_API_SESSION_HANDLE   session_handle;
    ULONG                    h_mc;
} MHC_MOCK_MHCORE_SFM_DATA;

typedef struct mhc_mock_mhcore_cancel_request
{
    SFM_API_REQUEST_HANDLE  request_handle;
    uint32_t                user_tag;
} MHC_MOCK_MHCORE_CANCEL_REQUEST;

/* SFM mock diag segment */
extern DIAG_LOG_uiSegmentId_t g_mhc_mock_sfm_logging_id;

/* MHC SFM mock system util context */
extern SYSTEMUTIL_CTX_Context g_mhc_mock_sfm_thread_sysutil_context;

/* PMT and xconnection callbak functions */
static MHC_PMT_UPDATE   g_pmt_update_callbk = NULL;
static MHC_XCONN_UPDATE g_xconn_update_callbk = NULL;

/* SFM session handle to be used for acquisition */
static MHC_MOCK_MHCORE_SFM_DATA f_mhc_mock_mhcore_sfm_session_data;
static sem_t                    f_mhc_mock_mhcore_sfm_sync_sem;

static SYSTEMITC_API_QUEUE      f_mhc_mock_mhcore_queue_handle;           /**< Queue for posting section events. */
static SYSTEMUTIL_THR_Thread_t  f_mhc_mock_mhcore_thread_handle;          /**< The system utils thread object for the handle SFM events. */


/*******************************************************************************
 * Internal interfaces                                                         *
 ******************************************************************************/

/**
 * @brief Post given event to MHC mock core thread.
 *
 * @param[in] event         Event to be posted.
 * @param[in] p_payload     Payload.
 * @param[in] payload_size  Payload size.
 *
 * @retval #MHC_INT_STATUS_OK       If event posted successfully.
 * @retval #MHC_INT_STATUS_NOT_OK   In case of failure.
 */
static MHC_INT_STATUS MHC_mock_mhcore_PostEvent(uint32_t       event,
                                                const void    *p_payload,
                                                uint32_t       payload_size)
{
    MHC_INT_STATUS return_status = MHC_INT_STATUS_OK;
    SYSTEM_STATUS  ret_system_status;

    MHC_LOG_FN_ENTRY("MHC_mock_mhcore_PostEvent");

    ret_system_status = SYSTEMITC_API_PostEvent(&f_mhc_mock_mhcore_queue_handle,
                                                event,
                                                p_payload,payload_size);
    if (!SYSTEM_STATUS_IS_OK(ret_system_status))
    {
        MHC_LOG_ERROR(("MHC post to event queue failed return status 0x%08X event 0x%08X",
                       ret_system_status,
                       event));
        return_status = MHC_INT_STATUS_NOT_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/**
 * @brief Handle section received.
 *
 * @param[in]   p_section_received      Information with section data received.
 */
static void MHC_mock_mhcore_HandleSectionReceived(MHC_PL_SECTION_ACQUIRE *p_section_received)
{
    MHC_MOCK_MHCORE_LISTENER_STRUCT *p_listener_struct;
    uint8_t                         *p_section_data = NULL;
    uint8_t                         *p_local_section_data = NULL;
    uint32_t                        section_length;
    SYSTEM_STATUS                   status;

    MHC_LOG_FN_ENTRY("MHC_mock_mhcore_HandleSectionReceived");

    if (SFM_API_SECTION_HANDLE_INVALID != p_section_received->section_handle)
    {
        status = SFM_API_MPEG_GetSection(p_section_received->section_handle,
                                         &section_length,
                                         &p_section_data);
        if (SFM_API_STATUS_OK == status)
        {
            p_local_section_data = (uint8_t *)malloc(section_length);
            if (NULL != p_local_section_data)
            {
                memcpy(p_local_section_data, p_section_data, section_length);

                /* Section handle is no longer required */
                status = SFM_API_MPEG_DeleteSection(p_section_received->section_handle);
                if (SFM_API_STATUS_OK != status)
                {
                    MHC_LOG_ERROR(("SFM_API_MPEG_DeleteSection()=0x%08X FAILED", status));
                }

                p_listener_struct = (MHC_MOCK_MHCORE_LISTENER_STRUCT *) p_section_received->user_tag;

                p_listener_struct->f_mhc_section_listener(p_listener_struct->request_handle,
                                                          MHC_SECTION_ACQUIRED,
                                                          p_listener_struct->f_user_tag,
                                                          p_local_section_data,
                                                          section_length);
            }
        }
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Handle section cancelled successful.
 *
 * @param[in]   p_cancelled     Cancelled section information.
 */
static void MHC_mock_mhcore_HandleSectionCancelled(MHC_MOCK_MHCORE_CANCEL_REQUEST *p_cancelled)
{
    MHC_MOCK_MHCORE_LISTENER_STRUCT *p_listener_struct;

    if (NULL != p_cancelled)
    {
        p_listener_struct = (MHC_MOCK_MHCORE_LISTENER_STRUCT *) p_cancelled->user_tag;

        if (p_listener_struct->request_handle == p_cancelled->request_handle)
        {
            /* Free up filter parameters */
            if (NULL != p_listener_struct->p_filter_params)
            {
                free(p_listener_struct->p_filter_params);
            }

            free(p_listener_struct);
        }
    }
}

/**
 * @brief MHC mock mhcore SFM listener thread.
 *
 * @param[in]   data
 */
static void *MHC_mock_mhcore_thread_Task(void *data)
{
    char                                event_payload[MHC_MOCK_MHCORE_PAYLOAD_SIZE];
    MHC_PL_SECTION_ACQUIRE              *p_section_received;
    MHC_MOCK_MHCORE_CANCEL_REQUEST      *p_cancelled;
    uint32_t                            payload_size = MHC_MOCK_MHCORE_PAYLOAD_SIZE;
    uint32_t                            event;
    SYSTEM_STATUS                       status;
    bool                                run_for_ever = true;

    MHC_LOG_FN_ENTRY("MHC_mock_mhcore_thread_Task");

    /* MISRA */
    data = data;

    /* Process incoming events */
    while (true == run_for_ever)
    {
        status = SYSTEMITC_API_PendEvent(&f_mhc_mock_mhcore_queue_handle,
                                         SYSTEMITC_API_PEND_FOREVER);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            MHC_LOG_ERROR(("Failed to read event. Status = 0x%08X", status));
        }
        else
        {
            /* Process incoming events */
            status = SYSTEMITC_API_ReadEvent(&f_mhc_mock_mhcore_queue_handle,
                                             &event,
                                             &event_payload,
                                             &payload_size);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                MHC_LOG_ERROR(("SYSTEMITC_API_ReadEvent()=0x%08X FAILED", status));
            }
            else
            {
                switch (event)
                {
                    case MHC_MOCK_MHCORE_SECTION_ACQUIRED:
                        p_section_received = (MHC_PL_SECTION_ACQUIRE *) event_payload;
                        MHC_mock_mhcore_HandleSectionReceived(p_section_received);
                        break;

                    case MHC_MOCK_MHCORE_SECTION_CANCELLED:
                        p_cancelled = (MHC_MOCK_MHCORE_CANCEL_REQUEST *) event_payload;
                        MHC_mock_mhcore_HandleSectionCancelled(p_cancelled);
                        break;

                    case MHC_MOCK_MHCORE_THREAD_TERM:
                        run_for_ever = false;
                        break;

                    default:
                        break;
                }
            }
        }
    }

    MHC_LOG_FN_EXITX(NULL);
    return NULL;
}

/**
 * @brief Section listener.
 *
 * @param[in]   request_handle  SFM request_handle.
 * @param[in]   status          Section acquisition status.
 * @param[in]   user_param      User parameter passed while creating section.
 * @param[in]   section_handle  Section handle.
 */
static void MHC_MOCK_MHCORE_SectionListener(SFM_API_REQUEST_HANDLE request_handle,
                                            SYSTEM_STATUS status,
                                            uint32_t usertag,
                                            SFM_API_SECTION_HANDLE section_handle)
{
    MHC_INT_STATUS                      mhc_status;
    MHC_PL_SECTION_ACQUIRE              section_data;
    MHC_MOCK_MHCORE_CANCEL_REQUEST      request_cancelled;

    MHC_LOG_FN_ENTRY("MHC_MOCK_MHCORE_SectionListener");

    if (SFM_API_STATUS_CANCEL_SUCCESSFUL == status)
    {
        request_cancelled.request_handle = request_handle;
        request_cancelled.user_tag       = usertag;

        mhc_status = MHC_mock_mhcore_PostEvent(MHC_MOCK_MHCORE_SECTION_CANCELLED,
                                               &request_cancelled,
                                               sizeof(MHC_MOCK_MHCORE_CANCEL_REQUEST));
        if (MHC_INT_STATUS_OK != mhc_status)
        {
            MHC_LOG_ERROR(("Failed to send section acquired notification"));
        }
    }
    else
    {
        /* SFM timeout notifications will be ignored as timeout is handled
           using internal timer for CORE. */
        if ((SFM_API_STATUS_OK == status) ||
            (SFM_API_STATUS_TABLE_COMPLETE == status))
        {
            section_data.section_handle = section_handle;
            section_data.user_tag       = usertag;

            mhc_status = MHC_mock_mhcore_PostEvent(MHC_MOCK_MHCORE_SECTION_ACQUIRED,
                                                   &section_data,
                                                   sizeof(MHC_PL_SECTION_ACQUIRE));
            if (MHC_INT_STATUS_OK != mhc_status)
            {
                MHC_LOG_ERROR(("Failed to send section acquired notification"));
            }
        }
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Session listener.
 *
 * @param[in]   session_handle  Session handle.
 * @param[in]   status          Session status.
 */
void MHC_MOCK_MHCORE_SessionListener(SFM_API_SESSION_HANDLE session_handle,
                                     SYSTEM_STATUS status)
{
    MHC_LOG_FN_ENTRY("MHC_MOCK_MHCORE_SessionListener");

    session_handle = session_handle;

    switch (status)
    {
        case SFM_API_STATUS_CANCEL_ALL:
        case SFM_API_STATUS_SESSION_DESTROYED:
        case SFM_API_STATUS_SESSION_SUSPENDED:
            (void)sem_post(&f_mhc_mock_mhcore_sfm_sync_sem);
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Initialise SFM structures required for making all requests synchronous.
 *        Create default SFM session for making requests & semaphore to make request
 *        cancel MHC_DisableModuleAcquisition() synchronous.
 */
static void MHC_mock_mhcore_InitialiseSfmData(void)
{
    char                thread_name[MHC_MOCK_MHCORE_THREAD_STRING_LEN];
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS       status;
    int                 ret;
    uint32_t            thread_length;

    MHC_LOG_FN_ENTRY("MHC_mock_mhcore_InitialiseSfmData");

    status = SFM_API_SESSION_CreateSession(MHC_MOCK_MHCORE_SFM_SESSION_BUFFER_SIZE,
                                           &f_mhc_mock_mhcore_sfm_session_data.session_handle,
                                           MHC_MOCK_MHCORE_SectionListener,
                                           MHC_MOCK_MHCORE_SessionListener);
    if (SFM_API_STATUS_OK != status)
    {
        MHC_LOG_ERROR(("SFM_API_SESSION_CreateSession()=0x%08X FAILED", status));
    }
    else
    {
        f_mhc_mock_mhcore_sfm_session_data.h_mc = MHC_API_INVALID_MEDIA_CONNECTION;

        ret = sem_init(&f_mhc_mock_mhcore_sfm_sync_sem, 0, 0);
        if (0 != ret)
        {
            MHC_LOG_ERROR(("sem_init()=%d failed", ret));
        }
        else
        {
            status = SYSTEMITC_API_CreateEventQueue(&f_mhc_mock_mhcore_queue_handle);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                MHC_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue()=0x%08X FAILED", status));
            }
            else
            {
                status = SYSTEMCONFIG_OpenFile(MHC_MOCK_MHCORE_THREAD_CONFIG_FILE_NAME,
                                               &cfg_handle);
                if ((!SYSTEM_STATUS_IS_OK(status)) ||
                    (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
                {
                    MHC_LOG_ERROR(("MHC Open Config File failed return status %d", status));
                    status = MHC_INT_STATUS_NOT_OK;
                }
                else
                {
                    thread_length = MHC_MOCK_MHCORE_THREAD_STRING_LEN;
                    status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                                         MHC_MOCK_MHCORE_THREAD_CONFIG_SECTION,
                                                         MHC_MOCK_MHCORE_THREAD_CONFIG_NAME,
                                                         &thread_length,
                                                         &thread_name[0]);

                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        MHC_LOG_ERROR(("Failed to get thread name from configuration. Status = 0x%08X", status));
                        status = MHC_INT_STATUS_NOT_OK;
                    }
                    else
                    {
                        status = SYSTEMCONFIG_CloseFile(cfg_handle);
                        if (!SYSTEM_STATUS_IS_OK(status))
                        {
                            MHC_LOG_ERROR(("MHC thread config file close failed return status 0x%08X", status));
                            status = MHC_INT_STATUS_NOT_OK;
                        }
                        else
                        {
                            /* Create thread for processing SFM requests */
                            status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_mhc_mock_mhcore_thread_handle,
                                                                                  MHC_MOCK_MHCORE_THREAD_CONFIG_FILE_NAME,
                                                                                  &thread_name[0]);
                            if (!SYSTEM_STATUS_IS_OK(status))
                            {
                                MHC_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile()=0x%08X FAILED.", status));
                                status = MHC_INT_STATUS_NOT_OK;
                            }
                            else
                            {
                                status = SYSTEMUTIL_THR_Create(&f_mhc_mock_mhcore_thread_handle,
                                                               MHC_MOCK_MHCORE_THREAD_CONFIG_FILE_NAME,
                                                               MHC_mock_mhcore_thread_Task,
                                                               NULL,
                                                               g_mhc_mock_sfm_thread_sysutil_context);
                                if (!SYSTEM_STATUS_IS_OK(status))
                                {
                                    MHC_LOG_ERROR(("SYSTEMUTIL_THR_Create()=0x%08X", status));
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Terminate SFM structures required for making all requests synchronous.
 */
static void MHC_mock_mhcore_TermSfmData(void)
{
    SYSTEM_STATUS   status;
    uint32_t        payload;
    void            *p_thread_return;

    MHC_LOG_FN_ENTRY("MHC_mock_mhcore_TermSfmData");

    status = SFM_API_SESSION_DestroySession(f_mhc_mock_mhcore_sfm_session_data.session_handle);
    if (SFM_API_STATUS_OK != status)
    {
        MHC_LOG_ERROR(("SFM_API_SESSION_DestroySession()=0x%08X FAILED", status));
    }
    else
    {
        /* Wait for session destroyed notification */
        (void)sem_wait(&f_mhc_mock_mhcore_sfm_sync_sem);

        f_mhc_mock_mhcore_sfm_session_data.session_handle = SFM_API_SESSION_HANDLE_INVALID;
        f_mhc_mock_mhcore_sfm_session_data.h_mc = MHC_API_INVALID_MEDIA_CONNECTION;

        /* Destroy sync semaphore */
        (void)sem_destroy(&f_mhc_mock_mhcore_sfm_sync_sem);

        /* Terminate the thread */
        status = MHC_mock_mhcore_PostEvent(MHC_MOCK_MHCORE_THREAD_TERM,
                                           &payload,
                                           sizeof(uint32_t));
        if (MHC_INT_STATUS_OK != status)
        {
            MHC_LOG_ERROR(("MHC_MOCK_SFM_THREAD_PostEvent()=0x%08X FAILED", status));
        }
        else
        {
            /* Wait for thread exit */
            status = SYSTEMUTIL_THR_Join(&f_mhc_mock_mhcore_thread_handle,
                                         &p_thread_return);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                MHC_LOG_ERROR(("SYSTEMUTIL_THR_Join()=0x%08X FAILED", status));
            }
            else
            {
                status = SYSTEMITC_API_DeleteEventQueue(&f_mhc_mock_mhcore_queue_handle);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    MHC_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue()=0%08X FAILED", status));
                }
            }
        }
    }

    MHC_LOG_FN_EXITV();
}

/*******************************************************************************
 * External interfaces                                                         *
 ******************************************************************************/
/**
 * @brief Start section acquisition for given acquisition parameters.
 *
 * @param[in]   acquisition_params  Acquisition parameters.
 * @param[out]  request_handle      Request handle.
 *
 * @retval  OK      Section acquisition request successful.
 * @retval  NOT_OK  Section acquisition request failed.
 */
STATUS MHC_EnableModuleAcquisition (
            MHC_SECTION_ACQUISITION_PARAMS *    acquisition_params,
            ULONG *                             request_handle )
{
    SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params;
    MHC_MOCK_MHCORE_LISTENER_STRUCT       *p_listener_structure;
    SYSTEM_STATUS                         status;
    STATUS                                return_status = NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_EnableModuleAcquisition");

    /* Check if SFM session handle is using same media connection before making request */
    if (SFM_API_SESSION_HANDLE_INVALID != f_mhc_mock_mhcore_sfm_session_data.session_handle)
    {
        if (f_mhc_mock_mhcore_sfm_session_data.h_mc != acquisition_params->xconnection)
        {
            if (MHC_API_INVALID_MEDIA_CONNECTION != f_mhc_mock_mhcore_sfm_session_data.h_mc)
            {
                /* Suspend the SFM session & assign new media connection */
                status = SFM_API_SESSION_Suspend(f_mhc_mock_mhcore_sfm_session_data.session_handle);
                if (SFM_API_STATUS_OK != status)
                {
                    MHC_LOG_ERROR(("SFM_API_SESSION_Suspend()=0x%08X FAILED", status));
                }
                else
                {
                    /* Wait for session suspended notification */
                    (void)sem_wait(&f_mhc_mock_mhcore_sfm_sync_sem);
                }
            }

            /* Assign new media connection handle & resume */
            status = SFM_API_SESSION_AssignConnection(f_mhc_mock_mhcore_sfm_session_data.session_handle,
                                                      acquisition_params->xconnection,
                                                      SFM_API_SESSION_FlowMediumRateLargeSections);
            if (SFM_API_STATUS_OK != status)
            {
                MHC_LOG_ERROR(("SFM_API_SESSION_AssignConnection()=0x%08X FAILED", status));
            }
            else
            {
                return_status = OK;
                f_mhc_mock_mhcore_sfm_session_data.h_mc = acquisition_params->xconnection;
            }
        }
        else
        {
            return_status = OK;
        }
    }

    if (OK == return_status)
    {
        p_listener_structure = (MHC_MOCK_MHCORE_LISTENER_STRUCT *)malloc(sizeof(MHC_MOCK_MHCORE_LISTENER_STRUCT));
        if (NULL != p_listener_structure)
        {
            memset(p_listener_structure, 0, sizeof(MHC_MOCK_MHCORE_LISTENER_STRUCT));

            p_listener_structure->cancel_requested = false;
            p_listener_structure->f_mhc_section_listener = acquisition_params->mhc_section_listener;
            p_listener_structure->f_user_tag = acquisition_params->user_tag;

            p_filter_params = (SFM_API_MPEG_UserDefinedSectionFilter *)malloc(sizeof(SFM_API_MPEG_UserDefinedSectionFilter));
            if (p_filter_params != NULL)
            {
                memset(p_filter_params,0,sizeof(SFM_API_MPEG_UserDefinedSectionFilter));
                p_filter_params->tpid = acquisition_params->pid;

                p_filter_params->control = SFM_API_MPEG_COMMON_CONTROL_PRIORITY_SYSTEM;

                /* All requests are made with no timeout in CORE */
                p_filter_params->timeout = 0u;
                p_filter_params->usertag = (uint32_t)p_listener_structure;

                p_filter_params->value[0] = acquisition_params->table_id;
                p_filter_params->mask[0] = 0xFF;

                /* Open filter request not supported in CORE */
#ifdef OPEN_FILTER_SUPPORTED
                if((!MHC_IS_FLAG_SET(acquisition_params->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER))||
                   (0 == acquisition_params->module_id))
                {
#endif
                    p_filter_params->value[1] = acquisition_params->module_id >> 8;
                    p_filter_params->value[2] = acquisition_params->module_id & 0xFF;
                    p_filter_params->mask[1] = 0xFF;
                    p_filter_params->mask[2] = 0xFF;

                    if (MHC_SECTION_INVALID_VERSION != acquisition_params->version_number)
                    {
                        /* Negative filtering and enable mode */
                        p_filter_params->value[3] = (acquisition_params->version_number & 0x1F) << 1;
                        p_filter_params->mask[3] = 0x3E;
                        p_filter_params->mode[3] = 0x3E;
                        p_filter_params->control |= SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG;
                    }
#if OPEN_FILTER_SUPPORTED
                }
                else
                {
                    /*
                     * For Set Open filter with mask for module_id 0,
                     * to acquire sections with module_id != 0
                     */
                    p_filter_params->value[1] = 0x00;
                    p_filter_params->value[2] = 0x00;

                    p_filter_params->mode[1] = 0xFF;
                    p_filter_params->mode[2] = 0xFF;

                    p_filter_params->mask[1] = 0xFF;
                    p_filter_params->mask[2] = 0xFF;
                }
#endif

                p_filter_params->value[6] = acquisition_params->application_id;
                p_filter_params->mask[6] = 0xFF;
            }
        }

        status = SFM_API_MPEG_UserDefinedSectionRequestEx(f_mhc_mock_mhcore_sfm_session_data.session_handle,
                                                          p_filter_params,
                                                          true,
                                                          &p_listener_structure->request_handle);
        if (SFM_API_STATUS_OK != status)
        {
            MHC_LOG_ERROR(("SFM_API_MPEG_UserDefinedSectionRequest()=0x%08X FAILED", status));

            /* Free up filter parameters & listener structure */
            free(p_filter_params);
            free(p_listener_structure);
        }
        else
        {
            p_listener_structure->p_filter_params = p_filter_params;
            *request_handle = (ULONG)p_listener_structure;

            return_status = OK;
        }
    }

    MHC_LOG_FN_EXITU(return_status);
    return (return_status);
}

STATUS MHC_DisableModuleAcquisition (XCONNECTION     xconnection,
                                     ULONG           request_handle )
{
    MHC_MOCK_MHCORE_LISTENER_STRUCT *p_listener_struct = (MHC_MOCK_MHCORE_LISTENER_STRUCT *)request_handle;
    SYSTEM_STATUS                   sys_status;
    STATUS                          return_status = NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_DisableModuleAcquisition");

    xconnection = xconnection;

    if (NULL != p_listener_struct)
    {
        if (SFM_API_REQUEST_HANDLE_INVALID != p_listener_struct->request_handle)
        {
            sys_status = SFM_API_MPEG_CancelRequest(p_listener_struct->request_handle);
            if (SFM_API_STATUS_OK != sys_status)
            {
                MHC_LOG_ERROR(("SFM_API_MPEG_CancelRequest()=0x%08X FAILED", sys_status));
            }
            else
            {
                return_status = OK;
            }
        }
    }

    MHC_LOG_FN_EXITU(return_status);
    return(return_status);
}

void MHC_FreeSectionMemory(void* p_section_data)
{
    free(p_section_data);
}

STATUS MHC_RegisterPMTCallback (
            MHC_PMT_UPDATE mhc_pmt_update )
{
    STATUS  status = OK;

    g_pmt_update_callbk = mhc_pmt_update;

    return (status);
}

STATUS MHC_RegisterXconnCallback (
            MHC_XCONN_UPDATE mhc_xconn_update )
{
    STATUS  status = OK;

    g_xconn_update_callbk = mhc_xconn_update;

    return (status);
}

STATUS MHC_MOCK_PMT_SendUpdate(
                ULONG           media_conn,
                ULONG           media_conn_type,
                uint16_t        pmt_data_length,
                uint8_t *       pmt_data,
                uint8_t         pmt_version)
{
    if (g_pmt_update_callbk != NULL)
    {
        g_pmt_update_callbk(
                    media_conn,
                    media_conn_type,
                    pmt_data_length,
                    pmt_data,
                    pmt_version);
        return OK;
    }
    return (NOT_OK);
}

STATUS MHC_MOCK_MC_SendUpdate (
            ULONG   xconnection,
            ULONG   xconn_type,
            ULONG   new_state )
{
    if (g_xconn_update_callbk != NULL)
    {
        g_xconn_update_callbk(
                    xconnection,
                    xconn_type,
                    new_state);
        return OK;
    }
    return (NOT_OK);
}

/**
 * @brief Initialise fusion mock. This function will initialise necessary mocks
 * for fusion profile.
 */
void MHC_MOCK_Init(void)
{
    MHC_LOG_FN_ENTRY("MHC_MOCK_Init");

    /* Initialise SFM mock */
    MHC_MOCK_SFM_THREAD_Init();

    /* Create default SFM structures */
    MHC_mock_mhcore_InitialiseSfmData();

    MHC_LOG_FN_EXITV();
}

/** @link MHC_MOCK_Term() MHC_MOCK_Term() @endlink */
void MHC_MOCK_Term(void)
{
    MHC_LOG_FN_ENTRY("MHC_MOCK_Term");

    /* Remove SFM session structures */
    MHC_mock_mhcore_TermSfmData();

    /* Terminate SFM mock */
    MHC_MOCK_SFM_THREAD_Term();

    MHC_LOG_FN_EXITV();
}

