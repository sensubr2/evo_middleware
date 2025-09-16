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
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   msptypes.h
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Structures & Types for MSP I/F
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        vijayr          Initial version
*
******************************************************************************/

#ifndef MSPTYPES_H
#define MSPTYPES_H

#ifdef __cplusplus
extern "C" {
#endif

#include "basictypes.h"
#include "tv_core.h"
#include "xtv1_037.h"
#include "list.h"

#define IN
#define OUT
#define INOUT

#define MAX_DLD_URL_SUFFIX_LEN                   (50)    /* URL suffix max length */

#define MSP_CLIENT_ID_ALL                        XCLIENT_ILLEGAL_ID
#define MSP_CLIENT_ID_HNSM_SRV_TRANSFER          (0x05)
#define MSP_CLIENT_ID_ALL_PLANNER                (XCLIENT_ILLEGAL_ID - 1)   /*Added New Client ID for PPM registration with MSP for OSN project, since both AppEngine & PPM are active */

#define MSP_IP_EVENT_TYPE_CA_PDL    (1)
#define MSP_IP_EVENT_TYPE_ABR_VOD (2)

/* Session Configuration -- To be passed during Create Session (session_config_info) */

#define RESERVE_DISK_ON_START_FLAG      (0x00000001)    /* Default behaviour is to reserve disk space on CreateSession */
                                                        /* [Option to be added in case of no reservation for item] */
#define IGNORE_PREV_XFER_ON_START_FLAG  (0x00000002)    /* Clear previously downloaded contents if any */
                                                        /* Use when re-queuing (failed & pre-maturely destroyed) downloads */
                                                        /* Default behaviour is to start normally / resume */

#define TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED      (0x00000004)  /* check for ca viewed before starting the transcode*/

#define MAX_PAS_URL_LENGTH                              (256)

#define MAX_MEDIA_SESSION_TYPES                    (4)   /* CA PDL Download + Transcode + Transfer + ABR Download*/

#define ILLEGAL_PROGRAM_ID                         (0)
/* MSP Status -- Not Complete */

#define MSP_STATUS_OK                               0   /* No Error */
#define MSP_STATUS_ERR                              1   /* Generic Error */
#define MSP_STATUS_ASYNC                            2   /* Asynchronous */
#define MSP_STATUS_ALLOC_FAILED                     3   /* Unable to Allocate Suffcient Memory */
#define MSP_STATUS_INIT_FAILED                      4   /* Error On Initialization */
#define MSP_STATUS_INVALID_PARAM                    5   /* Parameter Not Valid */
#define MSP_STATUS_INVALID_HANDLE                   6   /* Handle Not Valid */
#define MSP_STATUS_INVALID_REQUEST                  7   /* Invalid operation */
#define MSP_STATUS_MESSAGING_ERROR                  8   /* Internal Messaging Error */
#define MSP_STATUS_NOT_AUTHORISED                   9   /* Not authorized */
#define MSP_STATUS_ALREADY_EXISTS                   10  /* Asset etc. already exists */
#define MSP_STATUS_NOT_FOUND                        11  /* Item searched for not found */
#define MSP_STATUS_DISK_ALLOC_FAILED                12  /* Indicates disk resource allocation failed */
#define MSP_STATUS_IP_ALLOC_FAILED                  13  /* Indicates IP resource allocation failed */
#define MSP_STATUS_BUSY                             14  /* MSP's is currently waiting on few pending async session
                                                           operations to complete */
#define MSP_STATUS_ERR_NFF_FORMAT                   15  /* Error NFF Format */
#define MSP_STATUS_ERR_CATALOG                      16  /* Error with XTV catalog */
#define MSP_STATUS_ERR_INTERNAL                     17  /* Unexpected internal error (no more memory, handles etc.) */
#define MSP_STATUS_NOT_SUPPORTED                    18  /* Feature / Operation not supported yet */
#define MSP_STATUS_DISK_FAIL                        19  /* STB is not in PVR MODE */
#define MSP_STATUS_ERR_ALREADY_COMPLETED            20  /* when we start session which is about to end (2 sec is left to complete),
                                                           Session is already completed error returned from pvr */
#define MSP_STATUS_ERR_UNKNOWN                      21  /* Transcode session failed with error unknown */
#define MSP_STATUS_ERR_NO_CONTENT                   22  /* Transcode session failed with error no content */
#define MSP_STATUS_ERR_TRANSFER_FAILED              23  /* Transfer of transcoded content failed.*/
#define MSP_STATUS_SOURCE_NOT_FOUND                 24  /* Source searched for is not found */
#define MSP_STATUS_CANNOT_REMOVE_SESSION            25  /* Session cannot be removed since session is active/suspended */

/* Some more errors will be listed as a part of common error file */

typedef ULONG   SESSION_CONTEXT_HANDLE;
typedef ULONG   MEDIA_SESSION_HANDLE;
typedef ULONG   MSP_VIEW_HANDLE;
typedef ULONG   CTM_SESSION_HANDLE;
typedef LONG    MSP_STATUS;

typedef XCLIENT_ID  MSP_CLIENT_ID;

/* Session type is entered as the tag of SESSION_INIT_INFO */

typedef enum MEDIA_SESSION_TYPE_ {

    E_CDL_MEDIA_SESSION,            /*indicates download session */
    E_TRANSCODE_MEDIA_SESSION,      /* indicates the transcoding session*/
    E_TRANSFER_MEDIA_SESSION,       /* indicates transfer of transcoded content */
    E_ABR_VOD_DLD_MEDIA_SESSION,       /* indicates abr vod download session */
    /* NOTE: More sesssion types will be added as need arises
       When a new session type is added MAX_MEDIA_SESSION_TYPES has to be updated*/
    E_UNDEFINED_MEDIA_SESSION = 0xFFFFFFFF

} MEDIA_SESSION_TYPE;

typedef enum MEDIA_SESSION_STATE_ {

    E_SESSION_STATE_UNDEF = 0,      /* Initial Session State */
    E_SESSION_STATE_QUEUED,         /* Session is Queued */
    E_SESSION_STATE_ACTIVE,         /* Session is Active -- Download / Upload / Streaming is in progress */
    E_SESSION_STATE_SUSPENDED,      /* Session is Suspended -- Retry Failed / Paused by User */
    E_SESSION_STATE_SCHEDULED,      /* Session is scheduled to start at particular time */
    E_SESSION_STATE_COMPLETED       /* Session is completed -- Either failed / downloaded completely */

} MEDIA_SESSION_STATE;

/*
  Note:
  -----
  A Session that is completed is automatically destroyed. Items marked with SESSION_STATE_COMPLETED
  are not picked by MSP after reboot. However, a session can be created with an item whose state is
  marked as completed (to download item again).
*/

typedef enum MEDIA_SESSION_START_TYPE_ {

    E_SESSION_START_TYPE_IMMEDIATE = 0,     /* Start Immediately. Can also get queued. */
    E_SESSION_START_TYPE_SCHEDULED,         /* Try to start at particular time. */
    E_SESSION_START_TYPE_MANUAL             /* Manual Start -- Equivalent to paused by user. */

} MEDIA_SESSION_START_TYPE;

typedef enum MEDIA_SESSION_QUEUE_OPTION_ {

    E_SESSION_ADD_TO_BOTTOM = 0,            /* Add to bottom of Client's list */
    E_SESSION_ADD_TO_TOP,                   /* Add to top of Client's list */
    E_SESSION_ADD_AFTER_CURRENT             /* Add after the current active of Client's list */

} MEDIA_SESSION_QUEUE_OPTION;

typedef enum MEDIA_SESSION_START_OPTION_ {

    E_SESSION_START_NOW = 0,                /* Start the session now. */
    E_SESSION_START_IN_TURN                 /* Queue session and start when turn arrives */
                                            /* Changes suspended sessions to queued */
                                            /* Has no impact on scheduled & queued sessions */

} MEDIA_SESSION_START_OPTION;

typedef enum MEDIA_SESSION_SUSPEND_REASON_ {

    E_SUSPEND_REASON_UNKNOWN = 0,                 /* Reason is unknown */
    E_SUSPEND_REASON_STOPPED_BY_USER,             /* When session is paused by user etc. */
    E_SUSPEND_REASON_NON_RETRYABLE_ERROR,         /* Session stopped because of errors such as "Authorization failed",
                                                     "Bad Request", Unspecified error etc. */
                                                  /* Check E_SESSION_PROP_LAST_ERROR for error details */
    E_SUSPEND_REASON_STOPPED_RETRY_FAILED,        /* Session stopped because retry failed */
                                                  /* Check E_SESSION_PROP_LAST_ERROR for error details */
    E_SUSPEND_REASON_STOPPED_FOR_DELETION,        /* When session is stopped for deletion */
    E_SUSPEND_REASON_DEFERRED,                    /* Session stopped to allow a higher priority
                                                     session to start. [Session is queued not suspended] */
    E_SUSPEND_REASON_RECOVERABLE_ERROR,           /* session stopped because of errors such as TCP error,
                                                     server error */
    E_SUSPEND_REASON_INSUFFICIENT_CREDIT,         /* session stopped because of insufficient credit limit*/
    E_SUSPEND_REASON_IPPV_SLOT_FULL,              /* session stopped because of ippv slot full */
    E_SUSPEND_REASON_INSUFFICIENT_DISK_SPACE,     /* session stopped due to insufficient disk space*/
    E_SUSPEND_REASON_ABORTED_BY_USER,             /* session stopped for cancellation of on-going transcode
                                                     or booked transcode item*/
    E_SUSPEND_REASON_STOPPED_FOR_SOFTWARE_UPDATE, /* session stopped due to software update ..*/
    E_SUSPEND_REASON_STOPPED_FOR_THERMAL_SHUTDOWN, /* session stopped due to thermal shutdown. */

    E_SUSPEND_REASON_DECODER_UNAVAILABLE /* session suspended beacuse of decoder unavailability */

} MEDIA_SESSION_SUSPEND_REASON;

typedef enum MEDIA_SESSION_DESTROY_OPTION_ {

    E_SESSION_DESTROY_NORMAL = 0,               /* When session is completed. */
    E_SESSION_DESTROY_REMOVE_HISTORY,           /* Remove catalog entry on destroying */
    E_SESSION_DESTROY_ON_SOFTWARE_UPDATE,       /* To be used when Transfer session to be stopped on Software Update   */
    E_SESSION_DESTROY_ON_THERMAL_SHUTDOWN,       /* To be used when Transfer session to be stopped on Thermal Shutdown  */
    E_SESSION_DESTROY_ALL_SESSIONS,              /* To be used when removing all MSP sessions */
    E_SESSION_DESTROY_BOOKED_SESSIONS            /* To be used when removing all booked MSP sessions  */
} MEDIA_SESSION_DESTROY_OPTION;

typedef enum MEDIA_SESSION_SCHEDULE_STRATEGY_ {

    E_SCHEDULE_STRATEGY_SOURCE_COMPLETION,        /* Applicable for transcoding items.
                                                     Item will be moved from scheduled state
                                                     following recording / download completion.
                                                     By default, we also await CA_VIEWED for all PPV items */
    E_SCHEDULE_STRATEGY_TIME                      /* Applicable if transcoding has to be started
                                                     at particular time */

} MEDIA_SESSION_SCHEDULE_STRATEGY;

typedef enum MEDIA_SESSION_SCHEDULE_REASON_ {

    E_SCHEDULE_REASON_INVALID,                      /* New reasons to be added only before this */

    E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION,   /* Applicable for transcoding items. REC/DLD completion.
                                                       In case of REC present in RB, only after
                                                       chop & save is done is the recording considered complete */
    E_SCHEDULE_REASON_AWAITING_CA_VIEWED,           /* Applicable for transcoding items.
                                                       For PPV items, we await for CA viewed notification prior to
                                                       moving from scheduled state unless explicitly mentioned in
                                                       config_info during session creation */
    E_SCHEDULE_REASON_AWAITING_START_TIME          /* If session has to be started at specified time */

} MEDIA_SESSION_SCHEDULE_REASON;


typedef struct CDL_PROGRESS_PARAMS_ {

    ULONG byte_granularity;                     /* Byte granularity for download progress */
    ULONG min_notify_time_interval;             /* Minimum time between notifications */
    ULONG max_notify_time_interval;             /* Maximum time between notifications */

} CDL_PROGRESS_PARAMS;

typedef struct CDL_MEDIA_SESSION_INIT_INFO_ {

    ULONG                       config_info;            /* Use the RESERVE_DISK_ON_START_FLAG or IGNORE_PREV_XFER_ON_START_FLAG flags */
    MEDIA_SESSION_START_TYPE    start_type;             /* Immediate / Scheduled / Manual */
    MEDIA_SESSION_QUEUE_OPTION  queue_option;           /* Add to Bottom / Add to Top */
    XPROGRAM_ID                 prog_id;                /* Prog Id used for booking */
    XTIME                       start_time;             /* Start Time in case of Scheduled Start */

} CDL_MEDIA_SESSION_INIT_INFO;

typedef struct ABR_VOD_DLD_MEDIA_SESSION_INIT_INFO_ {

    ULONG                       config_info;            /* Use the RESERVE_DISK_ON_START_FLAG or IGNORE_PREV_XFER_ON_START_FLAG flags */
    MEDIA_SESSION_START_TYPE    start_type;             /* Immediate / Scheduled / Manual */
    MEDIA_SESSION_QUEUE_OPTION  queue_option;           /* Add to Bottom / Add to Top */
    XPROGRAM_ID                 prog_id;                /* Prog Id used for booking */
    XTIME                       start_time;             /* Start Time in case of Scheduled Start */

} ABR_VOD_DLD_MEDIA_SESSION_INIT_INFO;

typedef struct TRANSCODE_MEDIA_SESSION_INFO_{
    UBYTE   src_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];/* content identifier of source item */
    UBYTE   dest_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]; /* content identifier of item to be transcoded */
    ULONG   config_info;            /* config info can be set to TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED,
                                       if CA Viewed is not required to be checked for PPV items
                                       to start transcoding.
                                       By default CA viewed is checked*/
    MEDIA_SESSION_START_TYPE        start_type;             /* Immediate / Scheduled / Manual */
    MEDIA_SESSION_QUEUE_OPTION      queue_option;           /* Add to Bottom / Add to Top */
    MEDIA_SESSION_SCHEDULE_STRATEGY schedule_strategy;      /*  schedule strategy */
    XTIME                           start_time;             /* Start Time in case of Scheduled Start */
    UBYTE                           profile_id;             /* profile id of to be transcoded item */
    MSP_CLIENT_ID                   client_id;              /* client id of component initiating transcode session*/
}TRANSCODE_MEDIA_SESSION_INFO;

typedef struct TRANSFER_MEDIA_SESSION_INFO_{
    UBYTE           src_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]; /* content identifier of transcoded item */
    ULONG           offset;                   /* to be used when byte range is supported. currenty, value 0 to be passed */
    USHORT          context_id;               /* context id representing transfer context */
    MSP_CLIENT_ID   client_id;                /* client id of component initiating transfer session*/
}TRANSFER_MEDIA_SESSION_INFO;

typedef struct SESSION_INIT_INFO_ {

    MEDIA_SESSION_TYPE          session_type;           /* Mention session type here */

    union SESSION_INIT_INFO_UNION_ {

        CDL_MEDIA_SESSION_INIT_INFO         cdl;
        TRANSCODE_MEDIA_SESSION_INFO        transcode;
        TRANSFER_MEDIA_SESSION_INFO         transfer;
        ABR_VOD_DLD_MEDIA_SESSION_INIT_INFO abr_vod_dld;
        /* More session init's can be added here */

    } type;

} SESSION_INIT_INFO;

/* Legend:
RW - Read Write
RO - Read Only
NS - Not supported
*/

/* Session Properties -- Not Complete */

typedef enum SESSION_PROPERTY_EXT_ {

    E_SESSION_PROP_UNDEFINED = 0,       /* Invalid Property */

    E_SESSION_PROP_TYPE,                /* (RO) Session type -- CDL, VOD etc. */
                                        /* [Type:MEDIA_SESSION_TYPE] */
    E_SESSION_PROP_STATE,               /* (RO) Session State [Type:MEDIA_SESSION_STATE] */
                                        /* [Type:MEDIA_SESSION_STATE] */
    E_SESSION_PROP_PROG_ID,             /* (RO) XPROGRAM_ID corresponding to the download request */
                                        /* [Type:XPROGRAM_ID] */
    E_SESSION_PROP_PROG_HANDLE,         /* (RO) XPROGRAM_HANDLE corr to the prog id */
                                        /* [Type:XPROGHANDLE] */
    E_SESSION_PROP_SUSPEND_REASON,      /* (RO) Suspend reason (Paused by user, Retry failed etc.) */
                                        /* [Type:MEDIA_SESSION_SUSPEND_REASON] */
    E_SESSION_PROP_START_TIME,          /* (RO) Scheduled start time */
                                        /* [Type:XTIME] */
    E_SESSION_PROP_LAST_ERROR,          /* (RO) Last error occured */
                                        /* [Type:int (MSP_STATUS_ ...) / Common error code (XXX_ERR_ ...)] */
    E_SESSION_PROP_SIZE_XFERRED,        /* (RO) Total bytes xferred until now in KB */
                                        /* [Type:ULONG] */
    E_SESSION_PROP_CURR_XFER_RATE,      /* (RO) Current (last recorded) transfer rate in KBps */
                                        /* [Type:ULONG] */
    E_SESSION_PROP_RETRY_ATTEMPT,        /* (RO) Number of attempts carried by MSP for initiating dld */
                                        /* [TYPE:ULONG]*/
    E_SESSION_PROP_LIST_POSN,            /* (RO) List position of session */
                                        /* [Type:ULONG] */
    E_SESSION_PROP_SRC_PROG_ID          /* (RO) SOURCE XPROGRAM_ID corresponding to the transcode request */
                                        /* [Type:XPROGRAM_ID] */
} SESSION_PROPERTY_EXT;

/* To include SESSION_PROPERTY_EXT & SESSION_PROPERTY_INT */
typedef int SESSION_PROPERTY;

/* MSP Properties -- Not Complete */
/* Applioation can set alternate values (project specific). */
/* Relevant properties shall be automatically persisted in INI files (in future) */

typedef enum MSP_PROPERTY_ {

    E_MSP_PROP_UNDEFINED = 0,                       /* Invalid Property */

    E_MSP_PROP_IS_BUSY,                             /* (RO) Indicates whether MSP is in the process of executing previously pending requests. */
                                                    /* [Type: BOOL] (Default value is FALSE) */
    E_MSP_PROP_MAX_ACTIVE_DLD_SESSIONS,             /* (RW) Max. Active Download Sessions (always >= 1) */
                                                    /* [Type: ULONG](Default value is 1.) */
    E_MSP_PROP_RETRY_COUNT,                         /* (RW) Max. Retry Count on recoverable errors */
                                                    /* [Type: ULONG](Default value is 5.) */
    E_MSP_PROP_RETRY_TIME_INTERVAL,                 /* (RW) Time interval b/w retries */
                                                    /* [Type: ULONG](Default value is 10 secs)[Resolution: milli secs] */
    E_MSP_PROP_DLD_PRG_PARAMS,                      /* (RW) Check comments on CDL_PROGRESS_PARAMS */
                                                    /* [Type: CDL_PROGRESS_PARAMS] (Default values is 100KB, 2 secs & 10 secs */
    E_MSP_PROP_MODE,                                /* (RW) Automatic / Manual mode */
                                                    /* [Type: MSP_MODE](Default value is E_MSP_MODE_AUTOMATIC) */
    E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED,           /* (RW) Enable / Disable downloads */
                                                    /* [Type: Boolean](Default value is TRUE) */

    E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_ALLOWED,  /* (RW) Enable / Disable ABR VOD downloads */
                                                    /* [Type: Boolean](Default value is TRUE) */

    E_MSP_PROP_DOWNLOAD_SESSIONS_DISABLED_REASON,   /* (RO) Reason why downloads was disabled */
                                                    /* [Type: MSP_DISABLE_REASON] */

    E_MSP_PROP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED_REASON,   /* (RO) Reason why downloads was disabled */
                                                    /* [Type: MSP_DISABLE_REASON] */

    E_MSP_PROP_DOWNLOAD_MULTIPLE_SERVERS,           /* (RW) Specify single / multiple servers.(to distinguish error handling) */
                                                    /* [Type: Boolean][Default value is TRUE] */
    E_MSP_PROP_DLD_PAS_URL,                         /* (RW) Specify PAS server URL */
                                                    /* [Type: UBYTE *][(Default value is NULL string)string should be NULL terminated] */
    E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER,   /* [RW] Specify resume order to be included in scheduling */
                                                    /* [Type: Boolean](Default value is TRUE) */
    E_MSP_PROP_DOWNLOAD_RETRY_POLICY,               /* [RW] Specify session retry policy */
                                                    /* [Type: MSP_RETRY_POLICY] (Default policy is E_MSP_RETRY_POLICY_SESSION_INTERNAL)*/
    E_MSP_PROP_INC_RETRY_FAILED,                    /* [RW] Specify retry attempt to be included or not after 'n' retries in scheduling*/
                                                    /* [Type: BOOL] (Default value is TRUE)*/
    E_MSP_PROP_URLSUFFIX_FOR_CDN,                   /* [Type: UBYTE *] (Default value is NULL) */
                                                    /* [RW] Specify the suffix to be added to the URL */
    E_MSP_PROP_DELAY_AFTER_MAX_RETRIES,             /* CQ 1118985- [TYPE: ULONG], (RW),(Default value is 0), [Resolution: milli secs]
                                                       delay aftre max retries attempted */
    E_MSP_PROP_MAX_ACTIVE_TRANSCODE_SESSIONS,       /* (RW) Max. Active Transcode Sessions (always >= 1) */

    E_MSP_PROP_MAX_ACTIVE_TRANSFER_SESSIONS,        /* (RW) Max. Active Transfer Sessions (always >= 1) */

    E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED,          /* (RW) Enable / Disable transcode */

    E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON,  /* (RO) Reason why transcode was disabled */

    E_MSP_PROP_TRANSFER_SESSIONS_ALLOWED,           /* (RW) Enable / Disable transfer */

    E_MSP_PROP_TRANSFER_SESSIONS_DISABLED_REASON,   /* (RO) Reason why transfer was disabled */

    E_MSP_PROP_IS_PDL_BUSY,                         /* (RO) Indicates whether MSP is in the process of executing previously pending PDL requests. */
                                                    /* [Type: BOOL] (Default value is FALSE) */

    E_MSP_PROP_IS_TRANSCODE_BUSY,                   /* (RO) Indicates whether MSP is in the process of executing previously pending TRANSCODE requests. */
                                                    /* [Type: BOOL] (Default value is FALSE) */

    E_MSP_PROP_IS_TRANSFER_BUSY,                    /* (RO) Indicates whether MSP is in the process of executing previously pending TRANSFER requests. */
                                                    /* [Type: BOOL] (Default value is FALSE) */
    E_MSP_PROP_IS_ABR_VOD_DLD_BUSY,                    /* (RO) Indicates whether MSP is in the process of executing previously pending ABR VOD DLD requests. */
                                                    /* [Type: BOOL] (Default value is FALSE) */
    E_MSP_UPDATE_LIST_POSITION_ON_START             /* (RW) Indicates whether list positions in catalog need to be updated after a session start*/
                                                    /* [Type: BOOL] (Default value is FALSE) */
                                                    /* On setting this property to TRUE, resume order(E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER)
                                                       is not considered for scheduling */

} MSP_PROPERTY;

/* MSP Sessions Disabled Reasons -- Not Complete */

typedef enum MSP_DISABLE_REASON_ {

    E_MSP_DISABLE_REASON_INVALID = 0,                     /* Invalid Reason  */
    E_MSP_DISABLE_REASON_UNEXPECTED_ERR,                  /* Disabled owing to unexpected errors
                                                             such as low memory etc.  */
    E_MSP_DISABLE_REASON_USER_REQUEST,                    /* Disabled by user. Disabling downloads by user is not persistent in MSP,
                                                             if required then peristence needs to be handled from client side. */
    E_MSP_DISABLE_REASON_SMART_CARD_NOT_READY,            /* Smart card failure/not ready/removed  */
    E_MSP_DISABLE_REASON_SESSION_ERROR,                   /* Can occur if we have multiple servers set to FALSE  */
    E_MSP_DISABLE_REASON_DISK_CONFLICT,                   /* Triggered by RCM  */
    E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE,               /* IP N/W unavailable */
    E_MSP_DISABLE_REASON_INIT_FAILED,                     /* Initialisation failed  */
    E_MSP_DISABLE_REASON_NOT_ENTITLED_XTV,                /* Not entitled to XTV services  */
    E_MSP_DISABLE_REASON_NOT_ENTITLED_PDL,                /* Not entitled to PDL services  */
    E_MSP_DISABLE_REASON_TIME_UNAVAILABLE,                /* Time not available yet  */
    E_MSP_DISABLE_REASON_NOT_IN_PVR_MODE,                 /* Added for DVRLite. Device removed or not connected */
    E_MSP_DISABLE_REASON_NOT_ENTITLED_SIDELOADING,        /* sideloading(transcoding) Feature disabled .*/
    E_MSP_DISABLE_REASON_SMART_CARD_NOT_PAIRED,           /* Smart card not paired  */
    E_MSP_DISABLE_REASON_DRM_NOT_READY,                   /* DRM identity Expired/Failed to renew the identity  */
    E_MSP_DISABLE_REASON_DRM_SERVER_TIMEDOUT,             /* DRM server timedout for renewing identity (the DRM server is not responding)*/
    E_MSP_DISABLE_REASON_DRM_SERVER_COMMUNICATION_FAILED, /* Failed to communicate with DRM server .*/
    E_MSP_DISABLE_REASON_DRM_INVALID_CREDENTIALS,         /* session establishment failed due to invalid user credentials*/
    E_MSP_DISABLE_REASON_DRM_SERVER_ERROR,                /* backend H/E server fails to response */
    E_MSP_DISABLE_REASON_DRM_SECURITY_DEVICE_ERROR,       /* session can't be established without the security device,
                                                             which is not found or malfunctioning*/
    E_MSP_DISABLE_REASON_DRM_ONLINE_REQUIRED,              /* DRM service is facing communication issues with head end.. */
    E_MSP_DISABLE_REASON_DRM_PVR_NOT_READY                 /* DRM PVR service not ready */

} MSP_DISABLE_REASON;

/* MSP Notifications -- Not Complete */
/* Session specific notifications are sent only to booking client */
/* MSP specific notifications are sent to all clients */

typedef enum MSP_NOTIFY_REASON_ {

    E_MSP_NOTIFY_SESSION_PENDING = 0,       /* Session is either queued or scheduled */
                                            /* Payload (data) is NULL */
    E_MSP_NOTIFY_SESSION_STARTED,           /* Session started */
                                            /* Payload (data) is NULL */
    E_MSP_NOTIFY_SESSION_STOPPED,           /* Session stopped -- Also check reason for stopping */
                                            /* Payload (data) contains MEDIA_SESSION_SUSPEND_REASON */
    E_MSP_NOTIFY_SESSION_PROGRESS,          /* Progress update -- KBytes xferred. Curr xfer rate in Kbps */
                                            /* Payload is pointer to MSP_SESSION_PROGRESS_PAYLOAD */
    E_MSP_NOTIFY_SESSION_ERROR_OCCURED,     /* Error occured in session */
                                            /* Payload (data) is MSP_STATUS_XXX (XSTATUS_IP_ERR_XXX in case of CDL)*/
    E_MSP_NOTIFY_SESSION_WAITING_FOR_RETRY, /* Notifies client that session is currently waiting prior to retry */
                                            /* Payload (data) contains time interval */
    E_MSP_NOTIFY_SESSION_RETRY_ATTEMPT,     /* Notifies client that retry is attempted */
                                            /* Payload (data) contains retry attempt no. */
    E_MSP_NOTIFY_SESSION_COMPLETED,         /* Xfer Completed. */
                                            /* Payload (data) contains reason for failure code
                                               if session has failed. (Failure reason to be
                                               defined in X37 (XRECORD_REASON) */
    E_MSP_NOTIFY_SESSION_DESTROYED,         /* Session is destroyed */
                                            /* Payload (data) is NULL */
    E_MSP_NOTIFY_SESSION_REDIRECT_ATTEMPT,  /* Notifies client that session is getting started with redirected URL */
                                            /* Payload (data) contains redirect attempt no. */

    E_MSP_NOTIFY_SESSION_READY_FOR_PLAYBACK, /* CQ1490410: notification for redy for playback and download complete*/

    E_MSP_NOTIFY_SESSION_ACTIVE_SUMMARY,     /*ULive01926247: Notify Active Download session summary i.e. event posted
                                             after every E_MSP_NOTIFY_SESSION_COMPLETED & E_MSP_NOTIFY_SESSION_STOPPED*/

    /* Identifier is always 0 (INVALID_HANDLE_VALUE) for non session specific notifications */

    E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_DISABLED = 50,   /* MSP downloads disabled */
                                                        /* Payload (data) contains MSP_DISABLE_REASON */

    E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_DISABLED,   /* MSP abr vod downloads disabled */
                                                        /* Payload (data) contains MSP_DISABLE_REASON */

    E_MSP_NOTIFY_MSP_DOWNLOAD_SESSIONS_ENABLED,         /* MSP downloads enabled */
                                                        /* Payload (data) is NULL */

    E_MSP_NOTIFY_MSP_ABR_VOD_DOWNLOAD_SESSIONS_ENABLED,         /* MSP downloads enabled */
                                                        /* Payload (data) is NULL */

    E_MSP_NOTIFY_MSP_TRANSCODE_SESSIONS_DISABLED,       /* Transcode sessions disabled */
                                                        /* Payload (data) contains MSP_DISABLE_REASON */

    E_MSP_NOTIFY_MSP_TRANSCODE_SESSIONS_ENABLED,        /* MSP Transcode sessions enabled */
                                                        /* Payload (data) is NULL */

    E_MSP_NOTIFY_MSP_TRANSFER_SESSIONS_DISABLED,        /* Transfer  sessions disabled */
                                                        /* Payload (data) contains MSP_DISABLE_REASON */

    E_MSP_NOTIFY_MSP_TRANSFER_SESSIONS_ENABLED,         /* MSP Transfer sessions enabled*/
                                                        /* Payload (data) is NULL */
    E_MSP_NOTIFY_REORDERING_COMPLETED,                  /* Notifies client that reordering is complete */
                                                        /* Payload contains user_data(cookie) */
    E_MSP_NOTIFY_REORDERING_FAILED                      /* Notifies client that reordering failed */
                                                        /* Payload contains user_data and error reason */

} MSP_NOTIFY_REASON;

/* MSP Modes */

typedef enum MSP_MODE_ {

    E_MSP_MODE_AUTOMATIC = 0,
    E_MSP_MODE_MANUAL

} MSP_MODE;

/* MSP RETRY POLICY */

typedef enum MSP_RETRY_POLICY
{
    E_MSP_RETRY_POLICY_SESSION_INTERNAL, /* MSP does internal retries continously */
                                         /* untill max retries are reached */
    E_MSP_RETRY_POLICY_SESSION_EXTERNAL  /* After first attempt if session fails with retryable error, session manager */
                                         /* pick queued session if any before retrying the retry failed items*/
}MSP_RETRY_POLICY;

/* Notification reasons for reordering operation */

typedef enum MSP_REORDER_NOTIFY_REASON_ {

   E_REORDER_NOTIFY_REASON_INVALID,                /* set in case of reordering complete */
   E_REORDER_NOTIFY_REASON_REORDERING_NOT_ALLOWED, /* request can't be served as client view is not sorted by list position */
   E_REORDER_NOTIFY_REASON_POSN_OUT_OF_RANGE,      /* new position is out of bound*/
   E_REORDER_NOTIFY_REASON_SOURCE_NOT_READY,       /* If the user tries to promote scheduled item on-top of ACTIVE session */
   E_REORDER_NOTIFY_REASON_INVALID_OPERATION       /* generic error when reordering cannot be permitted */

} MSP_REORDER_NOTIFY_REASON;

/* Payload and notification function format */

typedef struct MSP_NOTIFY_PAYLOAD_ {

    MEDIA_SESSION_HANDLE identifier;    /* Session handle [0 in case of non session specific notifications] */
    MSP_NOTIFY_REASON    reason;        /* Event */
    ULONG                data;          /* This may be a PVOID (pointer to structure). */
                                        /* Needs to be interpreted based on event. */

} MSP_NOTIFY_PAYLOAD;

/* Different Payload structures */

typedef struct MSP_SESSION_PROGRESS_PAYLOAD_ {

    ULONG   xfer_size_kb;               /* Net xferred content size in KB */
    ULONG   xfer_rate_kbps;             /* Average trnasfer rate in kbps calculated b/w last two progress
                                           reports */

} MSP_SESSION_PROGRESS_PAYLOAD;

typedef void (*MSP_NOTIFY_FUNC) (MSP_NOTIFY_PAYLOAD *payload);

/* The Sort & Filters shall be defined as need arises */

typedef enum SESSION_FILTER_EXT_ {

    E_FILTER_NONE = 0,                      /* No filter criteria */
    E_FILTER_CLIENT_ALL_SESSIONS,           /* All sessions of a particular client -
                                               If session_type is set to particular type then all sessions of that type will be returned
                                               else ALL sessions (PDL + Transcode + Tranfer ) will be returned. */
    E_FILTER_CLIENT_ACTIVE_SESSIONS,        /* All active sessions of a particular client -
                                               If session_type is set to particular type then all active sessions of that type will be returned
                                               else ALL ACTIVE sessions (PDL + Transcode + Tranfer ) will be returned. */
    E_FILTER_CLIENT_SUSPENDED_SESSIONS,     /* All suspended sessions of a particular client */
    E_FILTER_CLIENT_REGULAR_SESSIONS        /* All(PDL+TRANSOCDE+TRANSFER) except marketing videos, help videos and trailer videos */

} SESSION_FILTER_EXT;

/* To include SESSION_FILTER_EXT & SESSION_FILTER_INT */
typedef int SESSION_FILTER;

typedef enum SESSION_SORT_ORDER_EXT_ {

    E_SORT_NONE = 0,                       /* No specific sort */
    E_SORT_LIST_POSN,                      /* Same as in the order of queueing (ascending order of list posn) */
    E_SORT_ACTIVE_ON_TOP,                  /* Sort with active items on top & the remaining based on list posn */
    E_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED  /* sort in the order active, queued , paused and suspended */

} SESSION_SORT_ORDER_EXT;

/* To include SESSION_SORT_ORDER_EXT & SESSION_SORT_ORDER_INT */
typedef int SESSION_SORT_ORDER;

/* MSP View Create Params -- More can be added as need arises */

typedef struct MSP_VIEW_CREATE_PARAMS_ {

    MSP_CLIENT_ID           client_id;          /* Generally a client must get to see its own requests */
    SESSION_FILTER          sess_filter;        /* Filter options - See above */
    SESSION_SORT_ORDER      sess_sort_order;    /* Sort Options - See above */
    MEDIA_SESSION_TYPE      session_type;       /* session type to be specified if all sessions of a
                                                   specific type is required else E_UNDEFINED_MEDIA_SESSION is the default.
                                                   E_UNDEFINED_MEDIA_SESSION indicates ALL sessions (PDL+TRANSCODE+TRANSFER) */
    ULONG                   data;               /* Additional data for Filter */

} MSP_VIEW_CREATE_PARAMS;

typedef enum MEDIA_SESSION_QUERY_TYPE_ {

    E_QUERY_BY_XPROGRAM_ID = 0,            /* Query by program id */
    E_QUERY_BY_XPROGHANDLE,                /* Query by program handle */
    E_QUERY_BY_TRANSCODE_XPROGRAM_ID,      /* Query by transcode prog_id */
    E_QUERY_BY_TRANSCODE_XPROGHANDLE,      /* Query by transcode program handle */
    E_QUERY_BY_TRANSFER_XPROGRAM_ID,       /* Query by transfer prog_id */
    E_QUERY_BY_TRANSFER_XPROGHANDLE,        /* Query by transfer program handle */
    E_QUERY_BY_ABR_VOD_XPROGRAM_ID            /* Query by abr vod program id */
} MEDIA_SESSION_QUERY_TYPE;

typedef struct MEDIA_SESSION_QUERY_INFO_ {

    MEDIA_SESSION_QUERY_TYPE    query_type;     /* Mention query type here */

    union QUERY_INFO_UNION_ {

        XPROGRAM_ID    prog_id;
        XPROGHANDLE    prog_handle;

        /* More params can be added here */

    } type;

} MEDIA_SESSION_QUERY_INFO;

typedef struct MSP_REORDER_PAYLOAD_ {

    ULONG cookie;                      /* cookie passed by client */
    MSP_REORDER_NOTIFY_REASON reason;  /* reorder failure reason- in case of success will be set to */
} MSP_REORDER_PAYLOAD;

/*ULive01926247*/
typedef struct DOWNLOAD_SESSION_SUMMARY_ {
    XTIME   dld_start_time;     /*Content Download Start Time*/
    XTIME   dld_end_time;       /*Content Download end/completion time*/
    ULONG   dld_size;           /*Downloaded content size in bytes*/
    ULONG   dld_xfer_rate;      /*Transfer rate in kbps for downloaded content*/
    USHORT  dld_retry_count;    /*Retry attempts rolled in current active summary*/
    USHORT  dld_redirect_count; /*Redirection attempts rolled in current active summary*/
} MSP_CDL_SESSION_SUMMARY;

typedef struct TRANSCODE_SESSION_SUMMARY_ {
    XTIME transcode_start_time;    /*Transcode Start Time*/
    XTIME transcode_end_time;      /*Transcode End Time*/
} MSP_TRANSCODE_SESSION_SUMMARY;

typedef struct TRANSFER_SESSION_SUMMARY_ {
    XTIME transfer_start_time;     /*Transfer Start Time*/
    XTIME transfer_end_time;       /*Transfer End Time*/
} MSP_TRANSFER_SESSION_SUMMARY;

typedef struct SESSION_ACTIVE_SUMMARY_ {
    MEDIA_SESSION_TYPE session_type;

    union session_summary_info
    {
        MSP_CDL_SESSION_SUMMARY       download_session;  /*PDL Download Session*/
        MSP_TRANSCODE_SESSION_SUMMARY transcode_session; /*Transcode Session*/
        MSP_TRANSFER_SESSION_SUMMARY  transfer_session;  /*Transfer Session*/
    }info;
} MSP_SESSION_ACTIVE_SUMMARY;

#ifdef __cplusplus
}
#endif


#endif
