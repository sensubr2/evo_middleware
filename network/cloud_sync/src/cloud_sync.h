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
*  File Name           : cloud_sync.h
*  Author              : Megha G
*  Originated          : 16th dec 2018
*
*  Description         : This file provides the interfaces for creation of threadpool
*                   to be used for background activities for instance syncing to cloud
******************************************************************************/

#ifndef CLOUD_SYNC_H_
#define CLOUD_SYNC_H_


#if DIAG_DEBUG_LEVEL >= 9
#define DIAG_LOG_FN_ENTRY(x)        printf(" %s CLSYNC ENTRY \n",__func__);
#define DIAG_LOG_INFO(x,msg)        printf("CLSYNC INFO "); printf msg; printf("\n");
#define DIAG_LOG_WARN(x,msg)        printf("CLSYNC WARN "); printf msg; printf("\n");
#define DIAG_LOG_ERROR(x,msg)       printf("CLSYNC ERR "); printf msg; printf("\n");
#define DIAG_LOG_FATAL(x,msg)       printf("CLSYNC FATL "); printf msg; printf("\n");
#define DIAG_LOG_PARAMS(x,msg)      printf("CLSYNC PARM "); printf msg; printf("\n");
#define DIAG_LOG_RETURN(x,msg)      printf("CLSYNC RET "); printf msg; printf("\n");
#define DIAG_LOG_EVENT(x,msg)       printf("CLSYNC EVENT "); printf msg; printf("\n");
#define DIAG_LOG_FN_EXIT(x,msg)     printf(" %s CLSYNC EXIT status[0x%x] \n",__func__,msg);
#endif

#ifdef IVP_CLOUD_SYNC_DEBUG_WITH_PRINTF
#define DIAG_LOG_INFO(x,msg)        printf("CLSYNC INFO [%s:%d] :",__FUNCTION__,__LINE__); printf msg; printf("\n"); fflush(stdout);
#define DIAG_LOG_WARN(x,msg)        printf("CLSYNC WARN [%s:%d] :",__FUNCTION__,__LINE__); printf msg; printf("\n"); fflush(stdout);
#define DIAG_LOG_ERROR(x,msg)       printf("CLSYNC ERR [%s:%d] :",__FUNCTION__,__LINE__); printf msg; printf("\n"); fflush(stdout);
#define DIAG_LOG_FATAL(x,msg)       printf("CLSYNC FATL [%s:%d] :",__FUNCTION__,__LINE__); printf msg; printf("\n"); fflush(stdout);
#define DIAG_LOG_MIL(x,msg)         printf("CLSYNC MIL [%s:%d] :",__FUNCTION__,__LINE__); printf msg; printf("\n"); fflush(stdout);
#endif

#define CLOUD_SYNC_CONFIG_FILE  ("cloud_sync.cfg")
#define MAX_CLOUD_SYNC_SESSIONS (10)
#define MAX_REQ_URL_LEN (1024)
#define HTTP_STATUS_CODE_200 (200)
#define HTTP_STATUS_CODE_500 (500)
#define HTTP_STATUS_CODE_502 (502)
#define HTTP_STATUS_CODE_503 (503)

typedef void (*HttpAsyncNotificationCallback)(HTTP_API_Handle_t * http_handle, HTTP_API_ASYNC_Event_t async_event, SYSTEM_STATUS status, void *user_data);
typedef size_t (*HttpHeaderCallback)(const char *buffer, size_t size, size_t nitems, void *outstream);
typedef size_t (*HttpWriteCallback)(const char *buffer, size_t size, size_t nitems, void *outstream);
typedef void (*ConnectionStatusCallback)(void* notif);

typedef enum _CLOUD_SYNC_NOTIF_TYPE_
{
    CLOUD_SYNC_NOTIF_TYPE_INVALID = 0x0,
    CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS = 0x01,
    CLOUD_SYNC_NOTIF_TYPE_DVR_MODE = 0x02,
    CLOUD_SYNC_NOTIF_TYPE_BAT_UPDATE = 0x03,
    CLOUD_SYNC_NOTIF_TYPE_SYNC_EVENT = 0x04,
    CLOUD_SYNC_NOTIF_TYPE_DEP_MODE_SYNC_EVENT = 0x05,
    CLOUD_SYNC_NOTIF_TYPE_FTI_SETUP_DONE = 0x06,
    CLOUD_SYNC_NOTIF_TYPE_MAX
} CLOUD_SYNC_NOTIF_TYPE;

/*To distuguise the BAT update on different scenario*/
typedef enum _CLOUD_SYNC_BAT_UPDATE_
{
    CLOUD_SYNC_NOTIF_BAT_INVALID = 0x0,
    CLOUD_SYNC_NOTIF_BAT_ON_BOOT_UP = 0x01,
    CLOUD_SYNC_NOTIF_BAT_ON_SUBSEQUENT = 0x02
} CLOUD_SYNC_BAT_UPDATE;

typedef struct _CLOUD_SYNC_EVENT_CHANGE_NOTIF
{
    CLOUD_SYNC_NOTIF_TYPE notif_type;
    union
    {
        VWS_NWM_CONN_STATUS conn_status;
        DVR_SYSTEM_MODE pvr_mode;
        CLOUD_SYNC_BAT_UPDATE bat_update;
        VWS_NWM_SYNC_EVENT sync_event;
    } notif_payload;
} CLOUD_SYNC_EVENT_CHANGE_NOTIF;

/* Cloud sync session configuration (LPS and VOD DLD) */
typedef enum _CLOUD_SYNC_NOTIF_CLIENT_
{
    CLOUD_SYNC_NOTIF_CLIENT_INVALID = -1,
    CLOUD_SYNC_NOTIF_CLIENT_VOD_DLD = 0,
    CLOUD_SYNC_NOTIF_CLIENT_LPS = 1,
    CLOUD_SYNC_NOTIF_CLIENT_SEK_UPDATE = 2,
    CLOUD_SYNC_NOTIF_CLIENT_MAX = 3
} CLOUD_SYNC_NOTIF_CLIENT;

/* Cloud sync session configuration (LPS) */
typedef enum _CLOUD_SYNC_NOTIFY_SYNC_CLIENT_
{
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_INVALID = -1,
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_LPS = 0,
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_MAX
} CLOUD_SYNC_NOTIFY_SYNC_CLIENT;

typedef enum _CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_
{
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_INVALID = 0,
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_UPDATED = 1,
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_CONFIRMED = 2,
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS_MAX
} CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS;

typedef struct _CLOUD_SYNC_CONN_STATUS_CB_
{
    CLOUD_SYNC_NOTIF_TYPE notif_type;
    ConnectionStatusCallback notif_cb;
    CLOUD_SYNC_NOTIFY_SYNC_CLIENT_STATUS notify_status;
} CLOUD_SYNC_CONN_STATUS_CB;

typedef struct _CLOUD_SYNC_HTTP_REQ_PAYLOAD
{
   uint8_t url[MAX_REQ_URL_LEN];
   HTTP_REQUEST_METHOD req_method;
   ULONG user_data;
   HTTP_OPTION_VALUES *req_header_options;
   USHORT req_header_options_len;
   HttpHeaderCallback pHdrCallback;
   HttpWriteCallback pWriteCallback;
   HttpAsyncNotificationCallback pReqCompCallback;
} CLOUD_SYNC_HTTP_REQ_PAYLOAD;

typedef struct _CLOUD_SYNC_SESSION
{
   bool is_sess_allocated; /* flag to check if session is allocated or not */
   HTTP_API_Handle_t *http_session_handle; /* http request handle */
   CLOUD_SYNC_HTTP_REQ_PAYLOAD http_req_payload; /* http request payload */
} CLOUD_SYNC_SESSION;

/* Cloud sync segment ID for DIAG */
extern DIAG_LOG_uiSegmentId_t cloud_sync_diag_segment_id;



/**  @brief Cloud Sync dynamic Memory allocaton
  *  @param[in] size - size in bytes for the required memory
  *  @retval void * - the pointer pointing to the allocated memory region.
  *  Request the component to allocate memory of size bytes from its memory pool.
  */
void *CLOUD_SYNC_Malloc(size_t size);


/**  @brief Cloud Sync dynamic Memory allocaton free function
  *  @param[in] ptr - the allocated memory pointer
  *  @retval SYSTEM_STATUS_OK - Upon success.
  *  @retval SYSTEM_STATUS_NOT_OK - Otherwise.
  *  Request the component to free the memory pointed to by ptr
  */
SYSTEM_STATUS CLOUD_SYNC_Free(void *ptr);


/**  @brief Cloud Sync Component Termination
  *  @param[in] none
  *  @retval None.
  *  Request the component terminate its memory pool, thread pool, context
  */
void CLOUD_SYNC_Term(void);


/**  @brief Cloud Sync fetch context information
  *  @param[in] System util context
  *  @retval SYSTEMUTIL_CTX_Context - context Upon success.
  *  @retval NULL - Otherwise.
  *  Request the component to give its context information to be used by other files
  *  for allocation and deallocation purposes.
  */
SYSTEMUTIL_CTX_Context CLOUD_SYNC_GetContext(void);


/**  @brief Cloud Sync fetch thread pool handle
  *  @param[in] none
  *  @retval thread pool handle - Upon success.
  *  Request the component to provide its threadpool handle to be used by other files
  *     for job creation and execution,
  */
uint32_t CLOUD_SYNC_GetThreadPoolHandle(void);


/**  @brief Cloud Sync reallocate the memory area
  *  @param[in] ptr: previously allocated area
  *  @param[in] size: new size to be allocated
  *  @retval pointer to the memory area - Upon success.
  *  Request the component to reallocate the memory area pointer by ptr
  *   due to change in the size that is needed.
  */
void *CLOUD_SYNC_Realloc(void *ptr, size_t size);

/**  @brief Create cloud sync session
  *  @retval pointer to the cloud session session - Upon success.
  *  allocate free session and return the same
  */
void CLOUD_SYNC_CreateSession(CLOUD_SYNC_SESSION **cloud_sync_session);

/**  @brief Free cloud sync session
  *  @param[in] ptr: allocated session ptr.
  *  free the allocated session.
  */
SYSTEM_STATUS CLOUD_SYNC_FreeSession(CLOUD_SYNC_SESSION *cloud_sync_session);

/**  @brief Send cloud sync request
  *  @param[in] ptr: allocated clound sync session ptr.
  *  send http request
  */
SYSTEM_STATUS CLOUD_SYNC_SendRequest(CLOUD_SYNC_SESSION *cloud_sync_session);

/**  @brief Register conn status and pvr mode change callback
  *  @param[in] ptr: callback to be registered
  *  Register conn status and pvr mode change handler.
  */
SYSTEM_STATUS CLOUD_SYNC_RegisterNotifCallback(CLOUD_SYNC_NOTIF_CLIENT notif_client, CLOUD_SYNC_CONN_STATUS_CB *notif_cb);

/**  @brief Register for sync event to be received, before vws moves to connected state
  *  @param[in] notify_client: client(currently only linear booking sync)
  *  @param[in] notify_cb: callback to be registered
  *  Register Sync event handler.
  */
SYSTEM_STATUS CLOUDSYNC_RegisterSyncNotifyCallback(CLOUD_SYNC_NOTIFY_SYNC_CLIENT notify_client, CLOUD_SYNC_CONN_STATUS_CB *notify_cb);

/**  @brief Sync function called by clients, to notify cloud sync that it's done with syncing
  *  @param[in] sync_client_hdl: enum of client registered
  *  Notify NWM if all clients are done syncing.
  */
SYSTEM_STATUS CLOUDSYNC_NotifySyncComplete(CLOUD_SYNC_NOTIFY_SYNC_CLIENT sync_client_hdl);

/**  @brief This API is used to get network connectivity status
  *  @param[in] none
  *  @retval None.
  *  To retrieve NWM connectivity status
  */
VWS_NWM_CONN_STATUS CLOUD_SYNC_GetConnectivityStatus(void);

/**  @brief This API is used to get PVR Mode
  *  @param[in] none
  *  @retval None.
  *  To retrieve PVR Mode Satatus
  */
DVR_SYSTEM_MODE CloudSyncGetPvrMode(void);

#endif /* !CLOUD_SYNC_H_ */

