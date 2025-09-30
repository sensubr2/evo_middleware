/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cloud sync
*  Task/Module Name    : cloud sync
*  File Name           : cloud_sync.c
*  Author              : Megha G
*  Originated          : 16th dec 2018
*
*  Description         : This file provides the interfaces for creation of threadpool
*                   to be used for background activities for instance syncing to cloud
*
******************************************************************************/


/* Threadpool Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include <stdint.h>
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "diag_log.h"
#include "apippm.h"
#include "memman_api.h"
#include "memman.h"
#include "dp_db_service.h"
#include "threadpool_api.h"
#include "dp_db_planner.h"
#include "cloudsync.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "nwm.h"
#include "cloud_sync.h"
#include "safe_lib.h"

#include "apirtc.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "xtv1_037.h"
#include "locator.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "db_client_api.h"
#include "dpp_service_api.h"
#include "service_common.h"
#include "service_api.h"
#include "linear_booking.h"
#include "systemutil_json.h"
#include "vwsc_common.h"
#include "sek_update.h"
#ifdef FEATURE_VOD_DLD_SUPPORT
#include "vod_dld_sync.h"
#endif
/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#else
#include <string.h>
#endif

/* NOTE: pool name should be less then 64 characters */
#define CLOUD_SYNC_MEM_POOL_NAME            ("CLOUD_SYNC_POOL")
/* flags, reserved for future use */
#define CLOUD_SYNC_MEM_POOL_FLAG            (0u)
/* pool size is 512KB */
#define CLOUD_SYNC_MEM_POOL_SIZE            (512u*1024u)

#define CLOUD_SYNC_SEGMENT_STRING           "CLSYNC"
#define INVALID_BOUQUET_ID (0xFFFF)
#define INVALID_BOUQUET_VERSION (0xFF)

/* vod download and LPS */
#define INVALID_SESSION_SLOT (0xFFFFFFFF)

/************************Global variables************************************/
/* Cloud sync segment ID for DIAG */
DIAG_LOG_uiSegmentId_t cloud_sync_diag_segment_id = DIAG_LOG_INVALID_SEGMENTID;

/************************internal variables**********************************/
static THREADPOOL_API_POOLHANDLE f_cloud_sync_threadpool_handle = 0U;
static USHORT f_bouquet_id = INVALID_BOUQUET_ID;
static UBYTE f_bouquet_version = INVALID_BOUQUET_VERSION;

/** Memory pool for use by SYSTEMUTIL */
static MEMMAN_API_MemoryPoolHandle *f_cloud_sync_sys_pool_handle = NULL;

/*Cloud sync initialization parameters*/
static bool f_memman_init;
static bool f_systemitc_init;
static bool f_systemthr_init;


/** Cloud Sync SYSTEMUTIL context */
static SYSTEMUTIL_CTX_Context f_cloud_sync_ctx;
static CLOUD_SYNC_SESSION f_cloud_sync_session[MAX_CLOUD_SYNC_SESSIONS];
static SYSTEMUTIL_THR_Mutex_t f_cloud_sync_session_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Mutex_t f_cloud_sync_notif_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static VWS_NWM_CONN_STATUS f_cloud_sync_conn_status = VWS_NWM_CONN_STATUS_NONE;
static VWS_NWM_SYNCHRONIZATION_HANDLE f_cloud_sync_syncronization_handle = VWS_NWM_INVALID_SYNCHRONIZATION_HANDLE;
static DVR_SYSTEM_MODE f_cloud_sync_pvr_mode = DVR_SYSTEM_MODE_NONE;
static DBC_CLIENT_HANDLE f_cloud_sync_client_handle = DP_API_INVALID_HANDLE;
static CLOUD_SYNC_BAT_UPDATE f_bat_update = CLOUD_SYNC_NOTIF_BAT_INVALID;
static CLOUD_SYNC_CONN_STATUS_CB f_cloud_sync_notif_callback[CLOUD_SYNC_NOTIF_CLIENT_MAX] = {{CLOUD_SYNC_NOTIF_TYPE_INVALID, NULL}};
static CLOUD_SYNC_CONN_STATUS_CB f_cloud_sync_notify_sync_cb[CLOUD_SYNC_NOTIFY_SYNC_CLIENT_MAX] = {{CLOUD_SYNC_NOTIFY_SYNC_CLIENT_INVALID, NULL}};
/************************internal functions**********************************/
static int CloudSyncCtxInfo(char *msg);
static int CloudSyncCtxError(char *msg);

static uint32_t CloudSyncGetFreeSessionSlot(void);
static void CloudSyncConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_code);
static void CloudSyncNetworkEventStatusCallback(VWS_NWM_SYNC_EVENT event);


static SYSTEM_STATUS RegisterClientSITableNotification(void);
static void CloudSyncBATUpdateCB(
                    DBC_CLIENT_HANDLE   client_handle,
                    uint32_t            event,
                    void *              payload);
static BOOLEAN IsBATVersionChange(void);

SYSTEMUTIL_CTX_Context CLOUD_SYNC_GetContext()
{
    return f_cloud_sync_ctx;
}

void *CLOUD_SYNC_Malloc(size_t size)
{
    void* ptr = NULL;

    ptr = (void*)MEMMAN_API_AllocStaticP(f_cloud_sync_sys_pool_handle, (uint32_t) size);

    return ptr;
}

SYSTEM_STATUS CLOUD_SYNC_Free(void *ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = MEMMAN_API_FreeStaticP(f_cloud_sync_sys_pool_handle, ptr);

    return status;
}

void *CLOUD_SYNC_Realloc(void *ptr, size_t size)
{
    return MEMMAN_API_ReallocStaticP(f_cloud_sync_sys_pool_handle, ptr, (uint32_t) size);
}

uint32_t CLOUD_SYNC_GetThreadPoolHandle(void)
{
    return f_cloud_sync_threadpool_handle;
}

/******************************************************************************
 *  Function Name : CLOUD_SYNC_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the cloud sync service.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         SYSTEM_STATUS_OK - Upon success.
 *                  SYSTEM_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Cloud sync service is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS CLOUD_SYNC_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    NWM_CONNECTION_STATUS_CLIENT handler;

    handler.callback = CloudSyncConnectivityStatusCallback;
    handler.notify_retry_status = FALSE;

    #ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t safec_status = EOK;

    safec_status = memset_s(handler.client_name, sizeof(handler.client_name),
        '\0', sizeof(handler.client_name));

    if (safec_status == EOK)
    {
        safec_status = strncpy_s(handler.client_name, sizeof(handler.client_name),
            CLOUD_SYNC_SEGMENT_STRING, strnlen_s(CLOUD_SYNC_SEGMENT_STRING,
            (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
        if(safec_status != EOK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Cloud Sync Diag strncpy_s has failed status: 0x%08X\n", safec_status));
        }
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Cloud Sync Diag memset_s has failed status: 0x%08X\n", safec_status));
    }
    #else
    memset(handler.client_name, '\0', sizeof(handler.client_name));
    strncpy(handler.client_name, CLOUD_SYNC_SEGMENT_STRING, (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1));
    #endif


    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_Init");

    status = DIAG_LOG_RegisterTraceSegment(
                            (char *)CLOUD_SYNC_SEGMENT_STRING,
                            strlen(CLOUD_SYNC_SEGMENT_STRING),
                            (DIAG_CMN_tRPCTable_t * )0,
                            &cloud_sync_diag_segment_id);

    if(SYSTEM_STATUS_OK != status)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Cloud Sync Diag registration has failed status: 0x%08X\n", status));
    }

    if (!(f_memman_init = SYSTEM_STATUS_IS_OK(MEMMAN_API_Init())))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("MEMMAN_API_Init Failed"));
    }
    else if(!SYSTEM_STATUS_IS_OK( status = MEMMAN_API_MemoryPoolCreateP(&f_cloud_sync_sys_pool_handle,
                                            CLOUD_SYNC_MEM_POOL_NAME,
                                            CLOUD_SYNC_MEM_POOL_FLAG,
                                            NULL,
                                            CLOUD_SYNC_MEM_POOL_SIZE,
                                            MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                            0U)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("MEMMAN_API_MemoryPoolCreateP Failed with status: 0x%08X\n", status));
    }
    else if (!(f_systemitc_init = SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_Init())))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMITC_API_Init Failure; status:0x[%x]", status));
    }
    else if(!(f_systemthr_init = SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Init())))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_THR_Init Failure; status:0x[%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_CTX_ContextCreate(&f_cloud_sync_ctx,
                                              CLOUD_SYNC_Malloc,
                                              CLOUD_SYNC_Free,
                                              CloudSyncCtxInfo,
                                              CloudSyncCtxError)))

    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
            ("Cloud SyncContext creation Failed with status: 0x%08X\n", status));
    }
#if (defined ENABLE_CLOUD_SYNC_SEK_UPDATE  || defined ENABLE_CLOUD_SYNC_CHANNEL_LOGO_UPDATE)
    else if (!SYSTEM_STATUS_IS_OK(SEK_UPDATE_Init()))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SEK_UPDATE_Init() Failed"));
    }
#endif
#ifdef FEATURE_VOD_DLD_SUPPORT
    else if (SYSTEM_STATUS_OK != VOD_DLD_SYNC_Init())
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("VOD_DLD_SYNC_Init failed...!!"));
    }
#endif
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
    else if(!SYSTEM_STATUS_IS_OK(LINEAR_BOOKING_Init()))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("LINEAR_BOOKING_Init() Failed"));
    }
#endif
    else if (SYSTEM_STATUS_OK != VWS_NWM_RegisterConnectionStatusHandler(handler))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("NWM connection status handler registeration failed...!!"));
    }
    else if(SYSTEM_STATUS_OK != VWS_NWM_RegisterSynchronizationCallback(CloudSyncNetworkEventStatusCallback,
                                            &f_cloud_sync_syncronization_handle))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("NWM Event status handler registeration failed...!!"));
    }
    else if (SYSTEM_STATUS_OK != RegisterClientSITableNotification())
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Si Table  handler registeration failed...!!"));
    }
    else
    {
        status = SYSTEM_STATUS_OK;
    }

    if(status != SYSTEM_STATUS_OK)
    {
        CLOUD_SYNC_Term();
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);

    return status;
}


/******************************************************************************
 *  Function Name : CLOUD_SYNC_Term
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  terminate the Cloud sync service
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         None.
 *
 *  \pre            None.
 *
 *  \post           Cloud sync service is no longer avialable
 *
 *****************************************************************************/
void CLOUD_SYNC_Term(void)
{
    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_Term");

    if(f_cloud_sync_ctx &&
        !SYSTEM_STATUS_IS_OK (SYSTEMUTIL_CTX_ContextDestroy(f_cloud_sync_ctx)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Context destruction has failed"));
    }
    else
    {
        f_cloud_sync_ctx = 0;
    }

    if(f_cloud_sync_sys_pool_handle &&
        !SYSTEM_STATUS_IS_OK (MEMMAN_API_MemoryPoolDestroyP(f_cloud_sync_sys_pool_handle)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory pool destruction has failed"));
    }
    else
    {
        f_cloud_sync_sys_pool_handle = NULL;
    }

    if(f_systemitc_init)
    {
        SYSTEMITC_API_Term();
        f_systemitc_init = 0;
    }

    if(f_memman_init)
    {
        MEMMAN_API_Term();
        f_memman_init = 0;
    }

    if(f_systemthr_init)
    {
        SYSTEMUTIL_THR_Term();
        f_systemthr_init = 0;
    }
}

/******************************************************************************
 *  Function Name : CLOUD_SYNC_RegisterNotifCallback
 *****************************************************************************/
 /*!
 *  \brief        This function provides an interface to the cloud sync plugins to
 *                  register connection status callback
 *
 *  \param[IN]      callback
 *
 *
 *  \return      status
 *
 *
 *  \pre            Cloud sync service is initialized.
 *
 *  \post           callback is registered
 *
 *****************************************************************************/
SYSTEM_STATUS CLOUD_SYNC_RegisterNotifCallback(CLOUD_SYNC_NOTIF_CLIENT notif_client, CLOUD_SYNC_CONN_STATUS_CB *notif_cb)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_RegisterNotifCallback");

    if ((notif_cb == NULL) || (notif_client >= CLOUD_SYNC_NOTIF_CLIENT_MAX))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUD_SYNC_RegisterNotifCallback::Invalid params....!!"));
        return (status);
    }

    /* Since this function is going to be called in CLOUD_SYNC_Init() context, there is no need to have mutex for synchronization */
    f_cloud_sync_notif_callback[notif_client].notif_cb    = notif_cb->notif_cb;
    f_cloud_sync_notif_callback[notif_client].notif_type = notif_cb->notif_type;

    status = SYSTEM_STATUS_OK;

    return (status);
}

/******************************************************************************
 *  Function Name : CLOUDSYNC_RegisterSyncNotifyCallback
 *****************************************************************************/
 /*!
 *  \brief      This function provides an interface to the cloud sync plugins to
 *              register sync status callback which means, before going to connected mode
 *
 *  \param[IN]  notify_client: client registered(currently only linear booking sync)
 *
 *  \param[IN]  notify_cb: callback to be registered
.*
 *  \return     status
 *
 *
 *  \pre        Cloud sync service is initialized.
 *
 *  \post       callback is registered
 *
 *****************************************************************************/
SYSTEM_STATUS CLOUDSYNC_RegisterSyncNotifyCallback(CLOUD_SYNC_NOTIFY_SYNC_CLIENT notify_client, CLOUD_SYNC_CONN_STATUS_CB *notify_cb)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("CLOUDSYNC_RegisterSyncNotifyCallback");

    if ((notify_cb == NULL) || (notify_client >= CLOUD_SYNC_NOTIFY_SYNC_CLIENT_MAX))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUDSYNC_RegisterSyncNotifyCallback::Invalid params....!!"));
        return (status);
    }
    f_cloud_sync_notify_sync_cb[notify_client].notif_cb = notify_cb->notif_cb;
    f_cloud_sync_notify_sync_cb[notify_client].notif_type = notify_cb->notif_type;
    status = SYSTEM_STATUS_OK;

    return (status);
}
/******************************************************************************
 *  Function Name : CLOUDSYNC_NotifySyncComplete
 *****************************************************************************/
 /*!
 *  \brief     This function is called by clients, to notify cloud sync that it's done with syncing
 *
 *  \param[IN] sync_client_hdl: enum of client registered
.*
 *  \return    status
 *
 *
 *  \pre        Cloud sync service is initialized and clients were notified about event connecting.
 *
 *  \post       Notify NWM if all clients are done syncing.
 *
 *****************************************************************************/
SYSTEM_STATUS CLOUDSYNC_NotifySyncComplete(CLOUD_SYNC_NOTIFY_SYNC_CLIENT sync_client_hdl)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    USHORT sync_client_index = 0;

    DIAG_DECLARE_FUNCTION("CLOUDSYNC_NotifySyncComplete");

    if(sync_client_hdl >= CLOUD_SYNC_NOTIFY_SYNC_CLIENT_MAX)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUDSYNC_NotifySyncComplete::Invalid client handle.!!"));
        return (status);
    }
    f_cloud_sync_notify_sync_cb[sync_client_hdl].notify_status = CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_CONFIRMED;
    status = SYSTEM_STATUS_OK;

    for(sync_client_index = 0; sync_client_index < CLOUD_SYNC_NOTIFY_SYNC_CLIENT_MAX; ++sync_client_index)
    {
        if(f_cloud_sync_notify_sync_cb[sync_client_index].notify_status != CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_CONFIRMED)
        {
            break;
        }
    }

    if(sync_client_index == CLOUD_SYNC_NOTIFY_SYNC_CLIENT_MAX)
    {
        VWS_NWM_SynchronizationConfirmed(f_cloud_sync_syncronization_handle);
    }

    return (status);
}

void CLOUD_SYNC_PvrModeChanged(DVR_SYSTEM_MODE new_mode)
{
    CLOUD_SYNC_EVENT_CHANGE_NOTIF change_notif = {0};
    uint8_t idx = 0;
    bool is_status_changed = TRUE;

    (void)SYSTEMUTIL_THR_MutexLock(&f_cloud_sync_notif_mutex);

    if (f_cloud_sync_pvr_mode != new_mode)
    {
        f_cloud_sync_pvr_mode = new_mode;
    }
    else
    {
        is_status_changed = FALSE;
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_cloud_sync_notif_mutex);

    /* notify about change in connectivity status to all the clients */
    if (is_status_changed)
    {
        change_notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_DVR_MODE;
        change_notif.notif_payload.pvr_mode = new_mode;

        for (; idx < CLOUD_SYNC_NOTIF_CLIENT_MAX; idx++)
        {
            if ((f_cloud_sync_notif_callback[idx].notif_cb != NULL) &&
                (f_cloud_sync_notif_callback[idx].notif_type & change_notif.notif_type))
            {
                f_cloud_sync_notif_callback[idx].notif_cb((void*)&change_notif);
            }
        }
    }
}

void CLOUD_SYNC_NotifyFTIDone(void)
{
    uint8_t idx = 0;
    CLOUD_SYNC_EVENT_CHANGE_NOTIF change_notif = {0};

    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_NotifyFTIDone");

    change_notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_FTI_SETUP_DONE;

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("CLOUD_SYNC_NotifyFTIDone -> Success "));

    for (; idx < CLOUD_SYNC_NOTIF_CLIENT_MAX; idx++)
    {
        if ((f_cloud_sync_notif_callback[idx].notif_cb != NULL) &&
            (f_cloud_sync_notif_callback[idx].notif_type & change_notif.notif_type ))
        {
            f_cloud_sync_notif_callback[idx].notif_cb((void*)&change_notif);
        }
    }
}

/******************************************************************************
 *  Function Name : CLOUD_SYNC_CreateSession
 *****************************************************************************/
 /*!
 *  \brief        This function provides an interface to the client to
 *                  create the sync session
 *
 *  \param[IN]      none
 *
 *  \param[OUT]     cloud sync session pointer
 *
 *  \return      cloud sync session, if successfull
 *
 *
 *  \pre            Cloud sync service is initialized.
 *
 *  \post           Cloud sync sesison is created
 *
 *****************************************************************************/
void CLOUD_SYNC_CreateSession(CLOUD_SYNC_SESSION **cloud_sync_session)
{
    uint32_t session_slot = INVALID_SESSION_SLOT;
    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_CreateSession");

    (void)SYSTEMUTIL_THR_MutexLock(&f_cloud_sync_session_mutex);

    if (cloud_sync_session != NULL)
    {
         if (INVALID_SESSION_SLOT == (session_slot = CloudSyncGetFreeSessionSlot()))
         {
             *cloud_sync_session = NULL;
             DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("create cloud sync session failed, no free session slot available...!!"));
         }
         else
         {
             /* return cloud sync session to client */
             *cloud_sync_session = &f_cloud_sync_session[session_slot];
              DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("cloud sync session %p", cloud_sync_session));
         }
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Invalid cloud_sync_session pointer...!!"));
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_cloud_sync_session_mutex);
}

/******************************************************************************
 *  Function Name : CLOUD_SYNC_SendRequest
 *****************************************************************************/
 /*!
 *  \brief        This function provides an interface to the client to
 *                  session sync request
 *
 *  \param[IN]      none
 *
 *  \param[OUT]     cloud sync session pointer
 *
 *  \return      status
 *
 *
 *  \pre            Cloud sync session is created with valid http request payload
 *
 *  \post           Cloud sync request is sent
 *
 *****************************************************************************/
SYSTEM_STATUS CLOUD_SYNC_SendRequest(CLOUD_SYNC_SESSION *cloud_sync_session)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_SendRequest");

    /* Send the request only if conn status is connected and pvr mode is PVR */
    if ((cloud_sync_session != NULL) &&
        (CLOUD_SYNC_GetConnectivityStatus() == VWS_NWM_CONN_STATUS_CONNECTED))
    {
        if (OK != HTTPCLIENT_API_SendAsyncRequest(&cloud_sync_session->http_req_payload.url[0],
                                        cloud_sync_session->http_req_payload.pReqCompCallback,
                                        cloud_sync_session->http_req_payload.pWriteCallback,
                                        cloud_sync_session->http_req_payload.pHdrCallback,
                                        cloud_sync_session->http_req_payload.req_method,
                                        cloud_sync_session->http_req_payload.user_data,
                                        cloud_sync_session->http_req_payload.req_header_options,
                                        cloud_sync_session->http_req_payload.req_header_options_len,
                                        &cloud_sync_session->http_session_handle))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("http request failed for (%s)", cloud_sync_session->http_req_payload.url));
            status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("http request req  sent for  (%s)", cloud_sync_session->http_req_payload.url));
        }
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Invalid cloud_sync_session pointer (%p) or connected mode (%d) pvr mode (%d)",
                 cloud_sync_session, CLOUD_SYNC_GetConnectivityStatus(), CloudSyncGetPvrMode()));
    }

    return (status);
}

/******************************************************************************
 *  Function Name : CLOUD_SYNC_FreeSession
 *****************************************************************************/
 /*!
 *  \brief        This function provides an interface to the client to
 *                  free the sync session
 *
 *  \param[IN]      cloud_sync_session
 *
 *  \param[OUT]     None
 *
 *  \return      status
 *
 *
 *  \pre            Cloud sync session is allocated
 *
 *  \post           Cloud sync session is freed
 *
 *****************************************************************************/
SYSTEM_STATUS CLOUD_SYNC_FreeSession(CLOUD_SYNC_SESSION *cloud_sync_session)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_FreeSession");

    (void)SYSTEMUTIL_THR_MutexLock(&f_cloud_sync_session_mutex);

    if ((cloud_sync_session != NULL) && (cloud_sync_session->is_sess_allocated == TRUE))
    {
        if (cloud_sync_session->http_session_handle != NULL)
        {
            /* Free http session */
            HTTP_API_SessionDestroy(cloud_sync_session->http_session_handle);
            cloud_sync_session->http_session_handle = NULL;
        }

        /* Reset cloud sync structure */
        memset_s(cloud_sync_session, sizeof(CLOUD_SYNC_SESSION), 0, sizeof(CLOUD_SYNC_SESSION));
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Invalid cloud_sync_session pointer %p", cloud_sync_session));
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_cloud_sync_session_mutex);

    return (status);
}


/******************************************************************************
 *  Function Name : CLOUD_SYNC_DeploymentModeSynced
 *****************************************************************************/
 /*!
 *  \brief        This function provides an interface to the client to
 *                get notified about any changes in deployment mode
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return      None
 *
 *
 *  \pre            Cloud sync module is initialized
 *
 *  \post           All clients interested in getting the deployment mode
 *                  change notification are notified.
 *
 *****************************************************************************/
void CLOUD_SYNC_DeploymentModeSynced(void)
{
    uint8_t idx = 0;
    CLOUD_SYNC_EVENT_CHANGE_NOTIF change_notif = {0};

    DIAG_DECLARE_FUNCTION("CLOUD_SYNC_DeploymentModeSynced");

    change_notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_DEP_MODE_SYNC_EVENT;

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("CLOUD_SYNC_DeploymentModeSynced-> Change in deployment mode"));

    for (; idx < CLOUD_SYNC_NOTIF_CLIENT_MAX; idx++)
    {
        if ((f_cloud_sync_notif_callback[idx].notif_cb != NULL) &&
            (f_cloud_sync_notif_callback[idx].notif_type & change_notif.notif_type ))
        {
            f_cloud_sync_notif_callback[idx].notif_cb((void*)&change_notif);
        }
    }
}


/** DIAG function passed to SYSTEMUTIL for info messages.
 *
 * @param[in] msg - Message to print
 *
 * @retval 0
 */
static int CloudSyncCtxInfo(char *msg)
{
    DIAG_DECLARE_FUNCTION("CloudSyncCtxInfo");
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, (msg));

    msg = msg;

    return 0;
}

/** DIAG function passed to SYSTEMUTIL for error messages.
 *
 * @param[in] msg - Error message to print
 *
 * @retval 0
 */
static int CloudSyncCtxError(char *msg)
{
    DIAG_DECLARE_FUNCTION("CloudSyncCtxError");
    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (msg));
    msg = msg;
    return 0;
}


/******************************************************************************
*  Function Name : CloudSyncGetFreeSessionSlot()
******************************************************************************/
static uint32_t CloudSyncGetFreeSessionSlot(void)
{
    uint32_t free_session_slot = INVALID_SESSION_SLOT;
    uint8_t idx = 0;

    for (; idx < MAX_CLOUD_SYNC_SESSIONS; idx++)
    {
        if (f_cloud_sync_session[idx].is_sess_allocated == FALSE)
        {
            free_session_slot = idx;
            memset_s(&f_cloud_sync_session[idx], sizeof(CLOUD_SYNC_SESSION), 0, sizeof(CLOUD_SYNC_SESSION));
            f_cloud_sync_session[idx].is_sess_allocated = TRUE;
            break;
        }
    }
    return (free_session_slot);
}
/******************************************************************************
*  Function Name : CloudSyncNetworkEventStatusCallback()
******************************************************************************/

static void CloudSyncNetworkEventStatusCallback(VWS_NWM_SYNC_EVENT event)
{
    CLOUD_SYNC_EVENT_CHANGE_NOTIF change_notif = {0};
    uint8_t idx = 0;
    bool is_client_registered = FALSE;

    DIAG_DECLARE_FUNCTION("CloudSyncNetworkEventStatusCallback");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("cloud sync NWM event:%u", event));

    /* notify about change in connectivity status to all the clients */
    change_notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_SYNC_EVENT;
    change_notif.notif_payload.sync_event = event;

    for (; idx < CLOUD_SYNC_NOTIFY_SYNC_CLIENT_MAX; idx++)
    {
        if((f_cloud_sync_notify_sync_cb[idx].notif_cb != NULL) &&
          (f_cloud_sync_notify_sync_cb[idx].notif_type & change_notif.notif_type))
        {
            f_cloud_sync_notify_sync_cb[idx].notify_status = CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_UPDATED;
            f_cloud_sync_notify_sync_cb[idx].notif_cb((void*)&change_notif);
            is_client_registered = TRUE;
        }
    }
    if(!is_client_registered)
    {
        VWS_NWM_SynchronizationConfirmed(f_cloud_sync_syncronization_handle);
    }
}

/******************************************************************************
*  Function Name : CloudSyncConnectivityStatusCallback()
******************************************************************************/

static void CloudSyncConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_code)
{
    CLOUD_SYNC_EVENT_CHANGE_NOTIF change_notif = {0};
    uint8_t idx = 0;
    bool is_status_changed = TRUE;

    DIAG_DECLARE_FUNCTION("CloudSyncConnectivityStatusCallback");

    (void)SYSTEMUTIL_THR_MutexLock(&f_cloud_sync_notif_mutex);

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("cloud sync NVM stats old:%u new:%u", f_cloud_sync_conn_status,status));

    if (f_cloud_sync_conn_status != status)
    {
        f_cloud_sync_conn_status = status;
    }
    else
    {
        is_status_changed = FALSE;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_cloud_sync_notif_mutex);

    /* notify about change in connectivity status to all the clients */
    if (is_status_changed)
    {
        change_notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS;
        change_notif.notif_payload.conn_status = status;

        for (; idx < CLOUD_SYNC_NOTIF_CLIENT_MAX; idx++)
        {
            if ((f_cloud_sync_notif_callback[idx].notif_cb != NULL) &&
                (f_cloud_sync_notif_callback[idx].notif_type & change_notif.notif_type ))
            {
                f_cloud_sync_notif_callback[idx].notif_cb((void*)&change_notif);
            }
        }
    }
}

/******************************************************************************
 *  Function Name : CLOUD_SYNC_GetConnectivityStatus
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  get NWM connectivity status
 *
 *  \param[IN]      none
 *
 *  \param[OUT]     VWS_NWM_CONN_STATUS ( VWS_NWM_CONN_STATUS_CONNECTED/VWS_NWM_CONN_STATUS_DISCONNECTED)
 *
 *  \return         status
 *
 *  \pre            Cloud sync session is created with valid http request payload
 *
 *  \post           Cloud sync request is sent
 *
 *****************************************************************************/
VWS_NWM_CONN_STATUS CLOUD_SYNC_GetConnectivityStatus(void)
{
    VWS_NWM_CONN_STATUS conn_status = VWS_NWM_CONN_STATUS_NONE;

    (void)SYSTEMUTIL_THR_MutexLock(&f_cloud_sync_notif_mutex);

    conn_status = f_cloud_sync_conn_status;

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_cloud_sync_notif_mutex);

    return (conn_status);
}

/******************************************************************************
*  Function Name : CloudSyncGetPvrMode
******************************************************************************/
DVR_SYSTEM_MODE CloudSyncGetPvrMode(void)
{
    DVR_SYSTEM_MODE dvr_mode = DVR_SYSTEM_MODE_NONE;

    (void)SYSTEMUTIL_THR_MutexLock(&f_cloud_sync_notif_mutex);

    dvr_mode = f_cloud_sync_pvr_mode;

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_cloud_sync_notif_mutex);

    return (dvr_mode);
}

static SYSTEM_STATUS RegisterClientSITableNotification(void)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    DIAG_DECLARE_FUNCTION("RegisterClientSITableNotification");

    client_info.callback = (DBC_CallbackFunction)CloudSyncBATUpdateCB;
    client_info.db_mask = DBC_DB_SERVICE_MASK;

    strcpy_s((char*)client_info.name, DBC_MAX_CLIENT_NAME_LENGTH, (const char*) CLOUD_SYNC_SEGMENT_STRING);

    if (!SYSTEM_STATUS_IS_OK(DBC_RegisterClient(&client_info, &f_cloud_sync_client_handle)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Failed to register with DBC_RegisterClient"));
    }
    else
    {
        status = SYSTEM_STATUS_OK;
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,(" register with DBP_RegisterClientHandle is succesfull"));
    }

    return status;
}

static void CloudSyncBATUpdateCB( DBC_CLIENT_HANDLE client_handle,
                                  uint32_t event,
                                  void * payload)
{
    uint8_t idx = 0;
    CLOUD_SYNC_EVENT_CHANGE_NOTIF change_notif = {0};
    DBS_PL_APP_NEW_BAT_SUB_TABLE *new_bat_payload = NULL;
    DIAG_DECLARE_FUNCTION("CloudSyncBATUpdateCB");

    if ((event != EVENT_DBS_BAT_UPDATED) || (payload == NULL) || !IsBATVersionChange())
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,(" CloudSyncBATUpdateCB Invalid Payload or Invalid Event or No Change in BAT version !!!!"));
        return;
    }

    new_bat_payload = (DBS_PL_APP_NEW_BAT_SUB_TABLE *)payload;

    /* notify about change in BAT to all the clients only if there is change in BAT */
    if (new_bat_payload->is_bat_changed)
    {
        change_notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_BAT_UPDATE;
        change_notif.notif_payload.bat_update = f_bat_update;

        for (; idx < CLOUD_SYNC_NOTIF_CLIENT_MAX; idx++)
        {
            if ((f_cloud_sync_notif_callback[idx].notif_cb != NULL) &&
                (f_cloud_sync_notif_callback[idx].notif_type & change_notif.notif_type ))
            {
                f_cloud_sync_notif_callback[idx].notif_cb((void*)&change_notif);
            }
        }
    }
}

static BOOLEAN IsBATVersionChange(void)
{
    TABLE_PARAMS table_params   = {0};
    STATUS status = ERROR;
    UBYTE version_number;
    BOOLEAN is_bat_change = FALSE;

    DIAG_DECLARE_FUNCTION("IsBATVersionChange");

    /*	Get the current bouquet id */
    if (OK != (status = VIDEOGUARD_GetBouquetID(&(table_params.bouquet_id))))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,(" VIDEOGUARD_GetBouquetID failed."));
    }/* get the current bouquet version*/
    if(OK != (status = APIGetTableVersion(BAT, &table_params, &version_number, XCONNECTION_INVALID)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,(" APIGetTableVersion failed."));
    }
    else
    {
        if (f_bouquet_id != table_params.bouquet_id || f_bouquet_version != version_number)
        {
            /* Need to check where BAT is received for the first time and its subsequent bat Update */
            f_bat_update = (f_bouquet_id == INVALID_BOUQUET_ID)? CLOUD_SYNC_NOTIF_BAT_ON_BOOT_UP : \
                CLOUD_SYNC_NOTIF_BAT_ON_SUBSEQUENT;
            is_bat_change = TRUE;
            f_bouquet_id = table_params.bouquet_id;
            f_bouquet_version = version_number;
        }
    }
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("IsBATVersionChange f_bat_update [%d] is_bat_change [%s]",
        f_bat_update, is_bat_change? "TRUE" : "FALSE"));
    return is_bat_change;
}
