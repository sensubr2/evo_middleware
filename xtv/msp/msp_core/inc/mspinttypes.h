   /*****************************************************************************
   *  Copyright (c) 2007  : NDS Limited
   *
   *  P R O P R I E T A R Y        C O N F I D E N T I A L
   *
   *  The copyright of this document is vested in NDS Limited without
   *  whose prior written permission its contents must not be published,adapted
   *  or reproduced in any form or disclosed or issued to any third party.
   ******************************************************************************
   *
   *  Project Name         :  PDL
   *  Task/Module Name     :  Media Session Provider (MSP)
   *  File Name         :  mspinttypes.h
   *  Author            :  R.Vijay
   *  Originated        :  14/05/2007
   *
   *  Description       :  MSP Component Internal types & definitions
   *
   ******************************************************************************
   *
   *  Modification History
   *  ---------------------------------------------------------------------------
   *  Date           Version     Author         Changes
   *  ---------------------------------------------------------------------------
   *  May 14, 2007      1.00     vijayr         Initial version
   *
   ******************************************************************************/

#ifndef MSPINTTYPES_H
#define MSPINTTYPES_H

#ifdef __cplusplus
   extern "C" {
#endif

#include "msptypes.h"

#define INVALID_PROG_ID                        XPROGRAM_ID_ILLEGAL
#define INVALID_PROG_HANDLE                    XPROGHANDLE_ILLEGAL
#define INVALID_XCONN                          XCONNECTION_INVALID

#define MAX_SRC_TYPES                          E_EVENT_SRC_TYPE_LAST
#define MAX_SESSION_STATE_TYPES                E_SESSION_STATE_COMPLETED
#define MAX_URL_LEN                            XCATALOG_MAX_CONTENT_SRC_URL_LEN
#define CTM_INVALID_HANDLE_VALUE               (0xFFFFFFFF)
#define MAX_CATALOG_PROPERTY_LISTNER           (5)

#define CLIENT_DEVICE_IP_MAX_LENGTH            (46)

   /* Define the events sources */
typedef enum MEDIA_SESSION_EVENT_SRC_TYPE_ {

   E_EVENT_SRC_TYPE_UNDEF = -1,
   E_EVENT_SRC_TYPE_INTERNAL,
   E_EVENT_SRC_TYPE_CTM,
   E_EVENT_SRC_TYPE_IMPEXP,
   E_EVENT_SRC_TYPE_RCM,
   E_EVENT_SRC_TYPE_XCONN,
   E_EVENT_SRC_TYPE_VERIFIER,
   E_EVENT_SRC_TYPE_FLM,
   E_EVENT_SRC_TYPE_UNIFIED_PLAYER,
   E_EVENT_SRC_TYPE_AVCU,
   E_EVENT_SRC_TYPE_LAST

} MEDIA_SESSION_EVENT_SRC_TYPE;

typedef enum MEDIA_SESSION_EVENT_SRC_LIFETIME_ {

   E_LIFETIME_UNDEF = 0,
   E_LIFETIME_ACTIVE_DURATION,
   E_LIFETIME_SESSION_DURATION

} MEDIA_SESSION_EVENT_SRC_LIFETIME;


typedef struct MEDIA_SESSION_EVENT_SRC_PARAMS_ {

   MEDIA_SESSION_EVENT_SRC_LIFETIME src_lifetime;

} MEDIA_SESSION_EVENT_SRC_PARAMS;

typedef ULONG MEDIA_SESSION_EVENT_SRC_HANDLE;

typedef struct MEDIA_SESSION_SRC_INFO_ {

   MEDIA_SESSION_EVENT_SRC_HANDLE   src_handle;
   MEDIA_SESSION_EVENT_SRC_PARAMS   src_params;
   MEDIA_SESSION_HANDLE             sess_handle;

} MEDIA_SESSION_SRC_INFO;


typedef struct MEDIA_SESSION_EVENT_SRC_INFO_ {

   MEDIA_SESSION_EVENT_SRC_TYPE  src_type;
   MEDIA_SESSION_SRC_INFO        src_info;

} MEDIA_SESSION_EVENT_SRC_INFO;

typedef struct MEDIA_GROUP_SESSION_DELETE_ {
   void                                     *payload;
   ULONG                                    payload_size;
   ULONG                                    *handle;
   MEDIA_SESSION_DESTROY_OPTION             destroy_option;
   MSP_GROUP_DELETION_CONFIRMATION_CALLBACK cb_func_ptr;
} MEDIA_GROUP_SESSION_DELETE;

typedef struct MEDIA_SESSION_EVENT_ {

   MEDIA_SESSION_HANDLE            sess_handle;
   MEDIA_SESSION_EVENT_SRC_TYPE    src_type;
   MEDIA_SESSION_EVENT_SRC_HANDLE  src_handle;
   ULONG                   event;
   ULONG                   data;
   ULONG                   xtra_data;
   void                    *payload;
   ULONG                   payload_size;
   MEDIA_GROUP_SESSION_DELETE mspGroupDel;
} MEDIA_SESSION_EVENT;

typedef struct MEDIA_SESSION_CATALOG_UPDATE_LIST_{

   ULONG src_handle;
   ULONG data;
   ULONG num_prog_handles;
   ULONG notify_reason;
   XPROGHANDLE prog_handles[XCATALOG_MAX_TRANS_PROFILE_IDS];
   ULONG trans_prog_id;

}MEDIA_SESSION_CATALOG_UPDATE_LIST;

typedef enum MEDIA_SESSION_CTM_NOTIFY_TYPE_ {

   E_CTM_NOTIFY_TYPE_PROGRESS,
   E_CTM_NOTIFY_TYPE_STATE

} MEDIA_SESSION_CTM_NOTIFY_TYPE;

typedef struct MEDIA_SESSION_CTM_PAYLOAD_ {

   XI64          prev_byte_count;
   XDURATION     prev_time_stamp;
   XI64          curr_byte_count;
   XDURATION     curr_time_stamp;
   XI64          total_byte_count;

} MEDIA_SESSION_CTM_PAYLOAD;

typedef enum MSP_EVENT_TYPE_ {

   E_MSP_EVENT_ADD_SESSION = 0,           /* Posted from MSP_AddSession */
   E_MSP_EVENT_START_SESSION,             /* Posted from MSP_StartSession */
   E_MSP_EVENT_STOP_SESSION,              /* Posted from MSP_StopSession */
   E_MSP_EVENT_REMOVE_SESSION,            /* Posted from MSP_DestroySession */
   E_MSP_EVENT_START_SUSPENDED_SESSIONS,  /* Posted from MSP_StartSuspendedSessions */
   E_MSP_EVENT_DELETE_CATALOG_ITEM,       /* Posted on request from PCAT */
   E_MSP_EVENT_UPDATE_STATUS,             /* Posted within MSP to update Manager of session status */
   E_MSP_EVENT_TIMER_MSG,                 /* Posted by MW */
   E_MSP_EVENT_TIME_AVAILABLE,            /* Posted by MW */
   E_MSP_EVENT_ETHERNET_DISCONNECTED,     /* Posted from NW Monitor */
   E_MSP_EVENT_ETHERNET_CONNECTED,        /* Posted from NW Monitor */
   E_MSP_EVENT_SMART_CARD_READY,          /* Posted by CA Helper */
   E_MSP_EVENT_SMART_CARD_NOT_READY,      /* Posted by CA Helper */
   E_MSP_EVENT_XTV_NOT_ENTITLED,          /* Posted by CA Helper */
   E_MSP_EVENT_XTV_ENTITLED,              /* Posted by CA Helper */
   E_MSP_EVENT_RCM_RETRY,                 /* Posted on request from RCM */
   E_MSP_EVENT_RCM_INSTRUCTION_SET,       /* Posted on request from RCM */
   E_MSP_EVENT_XINIT_MODE_CHANGE,         /* Posted when there is a change in XTV mode */
   E_MSP_EVENT_STOP_DEVICE_ACTIVITY,      /* Posted when there is a safe/unsafe removal */
   E_MSP_EVENT_SIDELOADING_NOT_ENTITLED,  /* Posted by CA Helper when sideloading Feature disabled  */
   E_MSP_EVENT_SIDELOADING_ENTITLED,      /* Posted by CA Helper when sideloading Feature enabled  */
   E_MSP_EVENT_SMART_CARD_PAIRED,         /* Posted by CA Helper  when smart card is paired */
   E_MSP_EVENT_SMART_CARD_NOT_PAIRED,     /* Posted by CA Helper when smart card is not paired */
   E_MSP_EVENT_DISK_FREE_SPACE_AVAILABLE, /* Posted by Event Manager when sufficient disk free space
                                             is available on catalog deleted notifycation */
   E_MSP_EVENT_REORDER_SESSION,           /* Posted from MSP_SetSessionPosition */
   E_MSP_EVENT_DRM_READY,                 /* Posted by CA Helper when DRM is ready */
   E_MSP_EVENT_DRM_NOT_READY,             /* Posted by CA Helper when DRM is not ready */
   E_MSP_EVENT_XSETUP_PROPERTY_UPDATE,    /* Posted by Event Manager on xsetup property update is received */
   E_MSP_EVENT_CHECK_QUEUE_FOR_ITEMS,      /* Posted by session manager to pick next item from queue */
   E_MSP_EVENT_DRM_PVR_READY,             /* Posted by CA Helper when DRM PVR is ready */
   E_MSP_EVENT_DRM_PVR_NOT_READY,          /* Posted by CA Helper when DRM PVR is not ready */
   E_MSP_EVENT_CLEAR_MSP_SESSIONS_IN_GROUP, /* Posted by MSP_DestoryAllSessions when MSP sessions are to be removed in groups*/
   E_MSP_EVENT_CONN_STATUS_CONNECTED,       /* Posted from NW Monitor to notify the connectivity status */
   E_MSP_EVENT_CONN_STATUS_DISCONNECTED     /* Posted from NW Monitor to notify the connectivity status */
} MSP_EVENT_TYPE;

typedef enum FLM_EVENT_TYPE_{

   E_MSP_EVENT_FLM_OPEN_DONE,          /* Posted from Event Mgr on FLM_NotifyOpen CB */
   E_MSP_EVENT_FLM_READ_DATA_DONE,     /* Posted from Event Mgr on FLM_NotifyReadData CB */
   E_MSP_EVENT_FLM_SETOPT_DONE,        /* Posted from Event Mgr on FLM_NotifySetOpt CB */
   E_MSP_EVENT_FLM_CLOSE_DONE,         /* Posted from Event Mgr on FLM_NotifyAbort CB */
   E_MSP_EVENT_FLM_READINFO_DONE,      /* Posted from Event Mgr on FLM_NotifyReadInfo CB */
   E_MSP_EVENT_FLM_CANCEL_READ_DONE,   /* Posted from Event Mgr on FLM_NotifyAbort CB */
   E_MSP_EVENT_FLM_READ_HEADER_DONE,   /* Currently not used */
   E_MSP_EVENT_FLM_WRITE_HEADER_DONE,  /* Currently not used */
   E_MSP_EVENT_FLM_WRITE_DATA_DONE,    /* Currently not used */
   E_MSP_EVENT_FLM_ERROR,              /* Currently not used */
}FLM_EVENT_TYPE;


typedef enum MSP_TASK_ {

   E_MSP_TASK_RETRY_SESSION = 0,           /* Used by session to internally retry for recoverable errors */
   E_MSP_TASK_ENABLE_DOWNLOADS,            /* Used by Mgr to enable all downloads */
   E_MSP_TASK_DISABLE_DOWNLOADS,           /* Used by Mgr to disable all downloads */
   E_MSP_TASK_ENABLE_ALL,                  /* Used by Mgr to enable all sessions */
   E_MSP_TASK_DISABLE_ALL,                 /* Used by Mgr to disable all sessions */
   E_MSP_TASK_TRANSCODE_SESSION_TIMER_MSG, /* Used by Mgr to start transcode session for a partialy recorded event */
   E_MSP_TASK_TRANSCODE_START_TIMER_MSG,   /* Used by Mgr to start transcode session on boot up */
   E_MSP_TASK_CATALOG_UPDATE_TIMER_MSG

} MSP_TASK;

typedef struct MEDIA_SESSION_ALARM_EVENT_ {

   MEDIA_SESSION_HANDLE session_handle;
   ULONG                event;
   ULONG                data;
}MEDIA_SESSION_ALARM_EVENT;

typedef enum SESSION_PROPERTY_INT_ {

   E_SESSION_PROP_INTERNAL_START = 100,   /* Invalid Property */

   E_SESSION_PROP_CONFIG_OPTIONS,         /* Same as config options passsed during create session */
                                          /* [Type:ULONG] */
   E_SESSION_PROP_CLIENT_ID,              /* Booking Client Id (Client ID) */
                                          /* [Type:ULONG] */
   E_SESSION_PROP_RESUME_ORDER,           /* Order of resuming for deferred sessions */
                                          /* [Type:ULONG] */
   E_SESSION_PROP_CONTEXT_HANDLE,         /* To store context handle if a part of context */
                                          /* [Type:ULONG] */
   E_SESSION_PROP_TO_BE_STARTED,          /* To identify a session as to be started */
                                          /* [Type:BOOL] */
   E_SESSION_PROP_TO_BE_DELETED,          /* To identify a session as to be deleted */
                                          /* [Type:BOOL] */
   E_SESSION_PROP_IS_STOPPING,            /* To identify if a session is stopping */
                                          /* [Type:BOOL] */
   E_SESSION_PROP_SRC_PROG_HANDLE,        /* Source program handle */
                                          /* [Type:ULONG] */
   E_SESSION_PROP_CLIENT_DEVICE_IP,       /* To store client device IP information */
                                          /* [Type:STRING]*/
   E_SESSION_PROP_REPORT_ERR_TO_CLIENT    /* Used to report error to client on failure */
                                          /* [Type:Not applicable]*/

} SESSION_PROPERTY_INT;

typedef enum SESSION_FILTER_INT_ {

    E_FILTER_INTERNAL_START = 100,           /* Invalid filter */
    E_FILTER_ACTIVE_SESSIONS,                /* All active sessions */
    E_FILTER_RECOVERABLE_SUSPENDED_SESSIONS, /* All currently suspended sessions (beacuse retry failed) */
    E_FILTER_QUEUED_SESSIONS,                /* All currently queued sessions */
    E_FILTER_DEFERRED_SESSIONS,              /* All currently deferred sessions */
    E_FILTER_SCHEDULED_SESSIONS              /* All currently scheduled sessions */

} SESSION_FILTER_INT;

typedef enum SESSION_SORT_ORDER_INT_ {

    E_SORT_INTERNAL_START = 100,         /* No specific sort */
    E_SORT_REV_LIST_POSN,                /* Sort in descending order of list posn */
    E_SORT_END_TIME,                     /* sort by session end time */
    E_SORT_TO_BE_STARTED,                /* sort by to be started */
    E_SORT_EVENT_END_TIME                /* sort by event end time */

} SESSION_SORT_ORDER_INT;

typedef enum SESSION_TRANSFER_EVENT_ {

    E_SESSION_TRANSFER_EVENT_UNDEF   = 0,
    E_SESSION_TRANSFER_EVENT_STARTED,
    E_SESSION_TRANSFER_EVENT_STOPPED,
    E_SESSION_TRANSFER_EVENT_COMPLETED,
    E_SESSION_TRANSFER_EVENT_ERROR_OCCURED

} SESSION_TRANSFER_EVENT;

typedef enum SESSION_ERROR_TYPE_ {

    E_SESSION_ERROR_TYPE_NONE = 0,
    E_SESSION_ERROR_TYPE_RETRYABLE,        /* Notified after retry fails for particular error
                                              such as internal server error */
                                           /* Single server -- disable sessions of same type for fixed time interval
                                              Multiple server -- suspend item and proceed */
    E_SESSION_ERROR_TYPE_NON_RETRYABLE,    /* Notified after an non-retryable error such as
                                              "Authorisation failed" occurs */
                                           /* Disable sessions of same type with ability for user
                                               to resume */
    E_SESSION_ERROR_TYPE_INTERNAL_NON_RECOVERABLE,   /* Some unexplained internal error in STB */
                                                     /* Disable sessions of same type with no ability to
                                                        for user to resume */
    E_SESSION_ERROR_TYPE_INTERNAL_RECOVERABLE,       /* session failed due to insufficient disk space*/
                                                     /* reason - disk conflict ..disable session for transcode ...*/

    E_SESSION_ERROR_TYPE_FATAL                       /* Fatal error has occured */
                                                     /* Simply destroy the session */

} SESSION_ERROR_TYE;


typedef enum MSP_ENABLE_REASON_ {

    E_MSP_ENABLE_REASON_INVALID = 0,          /* Invalid Reason */
    E_MSP_ENABLE_REASON_SMART_CARD_READY,     /* Smart card failure/not ready/removed */
    E_MSP_ENABLE_REASON_IP_NW_AVAILABLE,      /* IP N/W unavailable */
    E_MSP_ENABLE_REASON_XTV_ENTITLED,         /* Not entitled to XTV services */
    E_MSP_ENABLE_REASON_PDL_ENTITLED,         /* Not entitled to PDL services */
    E_MSP_ENABLE_REASON_TIME_AVAILABLE,       /* Time not available yet */
    E_MSP_ENABLE_REASON_SIDELOADING_ENTITLED, /* sideloading(transcoding) Feature ENABLEd */
    E_MSP_ENABLE_REASON_SMART_CARD_PAIRED     /* Smart card not paired  */

} MSP_ENABLE_REASON;

typedef struct MEDIA_SESSION_PROCESS_EVENT_RESULT_ {

    SESSION_TRANSFER_EVENT  transfer_event;
    SESSION_ERROR_TYE       error_type;
    MSP_DISABLE_REASON      reason;

} MEDIA_SESSION_PROCESS_EVENT_RESULT;

typedef enum SESSION_INIT_TYPE_ {

    E_INIT_TYPE_NORMAL,
    E_INIT_TYPE_REBOOT

} SESSION_INIT_TYPE;

typedef enum CDL_DOWNLOAD_STAGE_ {

    E_DOWNLOAD_STAGE_IDLE = -1,
    E_DOWNLOAD_STAGE_OECM_DATA = 0,
    E_DOWNLOAD_STAGE_METADATA,
    E_DOWNLOAD_STAGE_POSTPROCESSING,
    E_DOWNLOAD_STAGE_CONTENT,
    E_DOWNLOAD_STAGE_JOB_XFER,
    E_DOWNLOAD_STAGE_DONE

} CDL_DOWNLOAD_STAGE;

typedef enum TRANCODE_STATUS_ {

    E_TRANSCODE_STATUS_UNDEFINED,
    E_TRANSCODE_STATUS_STARTED,
    E_TRANSCODE_STATUS_STOPPED,
    E_TRANSCODE_STATUS_COMPLETED,
    E_TRANSCODE_STATUS_ERROR_OCCURED

}TRANCODE_STATUS;

typedef enum TRANSFER_STATUS_ {

    E_TRANSFER_STATUS_UNDEFINED,
    E_TRANSFER_STATUS_STARTED,
    E_TRANSFER_STATUS_STOPPED,
    E_TRANSFER_STATUS_COMPLETED,
    E_TRANSFER_STATUS_ERROR_OCCURED
}TRANSFER_STATUS;

typedef enum ABR_VOD_DOWNLOAD_EVENT_TYPE_ {

    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_UNDEFINED,
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_STARTED,                /* event to notify that download is started. */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_COMPLETED,            /* event  to notify that download is completed */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR,   /* event  to notify that content is not available */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ERROR,            /* event  to notify disk errors */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_STATISTICS,            /* event to notify download statistics */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_REQ,               /* event to trigger provisioning request */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_REQ,  /* event to trigger auth token request */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_REQ,                   /* event to trigger license request */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_RESP,              /* event to handle provisioning response */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_RESP, /* event to handle auth token response */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_RESP,                 /* event to handle license response */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_READY,             /* event from CDM to notify keys are ready */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_ERROR,             /* event from CDM to notify keys are not loaded */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_FETCH_ERROR, /* event from CDM to notify provisioning certificate was not reterieved from server */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_UPDATE_ERROR, /* event from CDM to provisioning certificate update failed */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_AUTH_TOKEN_FETCH_ERROR,      /* event from CDM to notify license fetching failed */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_FETCH_ERROR,      /* event from CDM to notify license fetching failed */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_HTTP_WR_CB,           /* http event to handle auth token response from server */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_HTTP_ASYNC_NOTIF_CB, /* http event to notify that auth token request is completed  */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_PROV_RETRY,
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LIC_RETRY,
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_ERROR, /* key generation error */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_ERROR, /* decrypter creation error */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_DISK_ALLOC_FAILED,  /* event  to notify that disk allocation failed */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_ASSET_INFO,  /* event  to notify asset info details */
    E_ABR_VOD_DOWNLOAD_EVENT_TYPE_LAST
}ABR_VOD_DOWNLOAD_EVENT_TYPE;

/* Abr vod download flow.
    1. MSP requests AVCU to start download.
    2. AVCU starts the download and notifies download started event.
    3. Once all the segments are downloaded, CDM invokes MSP callback to trigger provisioning, if provisioning is not yet done.
    4. Once provisioning is done, certificate is stored in global storage (/mnt/flash) as well cache folder.
    5. Once provisioning is done, CDM invokes MSP callback to fetch the license.
    6. As part of license fetching, MSP requests download aggregator for drm auth token.
    7. Once auth token is received, MSP requests WideVine drm server for license.
    8. Once lincense is received from DRM server, license is stored in cache folder (same license is used for playback).
    9. Once license is stored in XTVS, download completed is notified to MSP.
    10. If user pause the download, then MSP destorys the AVCU session. And once avcu session is destoryed, the download stopped event is notified to MSP.
    11. If user cancel the download, then MSP destorys the AVCU session and deletes the asset folder.
*/

typedef enum ABR_VOD_DOWNLOAD_STATE_ {

    E_ABR_VOD_DOWNLOAD_STATE_UNDEFINED,
    E_ABR_VOD_DOWNLOAD_STATE_STARTED,                                 /* download started */ 
    E_ABR_VOD_DOWNLOAD_STATE_STOPPED,                                 /* download stopped (paused) */ 
    E_ABR_VOD_DOWNLOAD_STATE_PROV_REQ_IN_PROG,               /* provisioning request in progress */ 
    E_ABR_VOD_DOWNLOAD_STATE_PROV_RESP_RECVD,                 /* provisioning response received */
    E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_FAILED,     /* auth token request failed */
    E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_REQ_IN_PROG,  /* auth token request to fetch the license is in progress */
    E_ABR_VOD_DOWNLOAD_STATE_AUTH_TOKEN_RESP_RECVD,    /* auth token request completed */
    E_ABR_VOD_DOWNLOAD_STATE_LIC_REQ_FAILED,                    /* license request failed */
    E_ABR_VOD_DOWNLOAD_STATE_LIC_REQ_IN_PROG,                 /* license request in progress */
    E_ABR_VOD_DOWNLOAD_STATE_LIC_RESP_RECVD,                   /* license response received */
    E_ABR_VOD_DOWNLOAD_STATE_COMPLETED,                            /* download completed */
    E_ABR_VOD_DOWNLOAD_STATE_ERROR_OCCURED,                   /* download failed */  
    E_ABR_VOD_DOWNLOAD_STATE_PROV_LIC_RETRY                   /* prov/license retry */
} ABR_VOD_DOWNLOAD_STATE;

typedef struct DOWNLOAD_SESSION_INIT_PARAMS_ {

   XPROGRAM_ID             prog_id;             /* Prog Id used for booking */
   SESSION_INIT_TYPE       init_type;           /* Indicate type of init */
   ULONG                   config_info;         /* Configuration options */

} DOWNLOAD_SESSION_INIT_PARAMS;

typedef struct TRANSCODE_SESSION_INIT_PARAMS_ {
   UBYTE              src_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]; /* source item content identifier */
   UBYTE              dest_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]; /* Transcode item content identifier */
   SESSION_INIT_TYPE  init_type;           /* Indicate type of init */
   ULONG              config_info;         /* Configuration options */
   MEDIA_SESSION_SCHEDULE_STRATEGY schedule_strategy;    /*  schedule strategy */
   XTIME              start_time;             /* Start Time in case of Scheduled Start */
   UBYTE              profile_id;             /* profile id to identify profile information of the item to be transcoded */
} TRANSCODE_SESSION_INIT_PARAMS;

typedef struct TRANSFER_SESSION_INIT_PARAMS {
   UBYTE src_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];/* content identifier of transcoded item */
   ULONG offset;          /* to be used when byte range is supported.
                             currenty, value 0 to be passed */
   USHORT context_id;     /* context id representing transfer context */
}TRANSFER_SESSION_INIT_PARAMS;

typedef MSP_STATUS (*MSP_CALLBACK_FUNC) (MEDIA_SESSION_EVENT sess_event);

typedef struct MSP_FILTER_DATA_ {

   MSP_CLIENT_ID client_id;
   ULONG      data;

} MSP_FILTER_DATA;


typedef BOOL (*SESSION_VIEW_FILTER_FUNC) (MSP_FILTER_DATA filterData,
                                          MEDIA_SESSION_HANDLE sessHandle);

typedef int (*SESSION_VIEW_SORT_FUNC) (MEDIA_SESSION_HANDLE sessHandle1,
                                       MEDIA_SESSION_HANDLE sessHandle2);


typedef enum SCHEDULER_EVENT_TYPE_ {

   E_SCH_EVT_TYPE_ADD_SESSION,         /* Scheduler called after a new session is added */
                                       /* Scheduler returns sessions to be started & deferred */
   E_SCH_EVT_TYPE_SUSPEND_SESSION,     /* Scheduler called after an active session gets suspended */
                                       /* Scheduler returns session to be started */
   E_SCH_EVT_TYPE_COMPLETE_SESSION,    /* Scheduler notified of completed session */
                                       /* Scheduler returns session to be started */
   E_SCH_EVT_TYPE_USER_START_SESSION,  /* Scheduler called before a user-requested session is started */
                                       /* Scheduler returns sessions to be started & deferred */
   E_SCH_EVT_TYPE_REORDER_SESSION,     /* Scheduler called before reordering (promote / demote) operation */
                                       /* Scheduler returns sessions to be started & deferred */
   E_SCH_EVT_TYPE_MODE_CHANGE,         /* Scheduler called when mode gets changed */
                                       /* Scheduler returns sessions to be started & deferred */
   E_SCH_EVT_TYPE_DISABLE_SESSION      /* Scheduler called when a particular session type needs to be disabled */
                                       /* Scheduler returns sessions to be deferred */

} SCHEDULER_EVENT_TYPE;

typedef enum REORDER_TYPE_ {

   E_REORDER_TYPE_PROMOTE = 0,
   E_REORDER_TYPE_DEMOTE

} REORDER_TYPE;

typedef struct REORDER_PARAMS_ {

   REORDER_TYPE      type;
   MSP_VIEW_HANDLE   view_handle;
   ULONG             steps;
   ULONG             new_posn;
   ULONG             user_data;

} REORDER_PARAMS;

typedef enum SCHEDULER_INSTRUCTION_TYPE_ {

   E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION = 0,
   E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION

} SCHEDULER_INSTRUCTION_TYPE;

typedef enum SCHEDULER_INSTRUCTION_STATUS_ {

   E_SCHEDULER_INSTRUCTION_STATUS_TO_BE_EXECUTED = 0,
   E_SCHEDULER_INSTRUCTION_STATUS_EXECUTING,
   E_SCHEDULER_INSTRUCTION_STATUS_EXECUTION_COMPLETE

} SCHEDULER_INSTRUCTION_STATUS;

typedef struct SCHEDULER_EVENT_ {

   SCHEDULER_EVENT_TYPE    event_type;
   MEDIA_SESSION_HANDLE    session_handle;
   ULONG                   data;
   MEDIA_SESSION_TYPE      session_type;

} SCHEDULER_EVENT;

typedef struct SCHEDULER_INSTRUCTION_ {

   SCHEDULER_INSTRUCTION_TYPE    instruction_type;
   SCHEDULER_INSTRUCTION_STATUS  instruction_status;
   MEDIA_SESSION_HANDLE          session_handle;

} SCHEDULER_INSTRUCTION;

typedef ULONG MSP_ALARM_HANDLE;

typedef struct MSP_ALARM_DATA_ {

   XTIME                         start_time;
   MEDIA_SESSION_HANDLE          session_handle;
   MEDIA_SESSION_ALARM_EVENT     *alarm_event;
   ULONG                          data;
} MSP_ALARM_DATA;

typedef enum MSP_ETHERNET_STATUS_ {

   E_MSP_ETHERNET_STATUS_UNKNOWN = 0,
   E_MSP_ETHERNET_STATUS_CONNECTED,
   E_MSP_ETHERNET_STATUS_NOT_CONNECTED,
   E_MSP_ETHERNET_STATUS_CONNECTION_ERROR

} MSP_ETHERNET_STATUS;

typedef void*   MSP_ALARM_TAG;

#ifdef __cplusplus
   }
#endif

#endif
