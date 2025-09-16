/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Internal interfaces prototypes
*  File Name           : ppm_internal.h
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM Internal interfaces.prototypes.
*
******************************************************************************/

#ifndef _PPM_INTERNAL_H_
#define _PPM_INTERNAL_H_

#include "ppm_event.h"
#include "ppm_log.h"

#define PPM_COMPONENT_NAME                      "PPM_MOD"
#define PPM_DIAG_SEGMENT_NAME                   "PPM_MOD"
#define PPM_DIAG_SEGMENT_NAME_LEN               (7U)

#define PREFIX_AND_TER_LEN  (3)
#define SYNOPSIS_MAX_SIZE   (255)

#define PPM_UNUSED_ARG(x)                       ((x) = (x))

/* Max number of clients that can register with PPM */
#define PPM_MAX_CLIENTS                         (4U)

/* Max number of simultaneous requests that can be made by a PPM client */
#define PPM_MAX_REQUEST_SESSIONS_PER_CLIENT     (10U)

/* Invalid Transcode ID */
#define INVALID_TRANSCODE_ID (0)

/* Toatal Max simultaneous requests that can be made with PPM */
#define PPM_MAX_REQUEST_SESSIONS                (PPM_MAX_CLIENTS * PPM_MAX_REQUEST_SESSIONS_PER_CLIENT)

#define BITS_IN_BYTE                            (8)

/* set param mask (bit in byte array) */
#define PPM_PMASK_SET(p, n)           (p[(n)/BITS_IN_BYTE] |=  (0x01 << ((n)% BITS_IN_BYTE)))

/* clear param mask (bit in byte array) */
#define PPM_PMASK_CLR(p, n)           (p[(n)/BITS_IN_BYTE] &= ~(0x01 << ((n)% BITS_IN_BYTE)))

/* check param mask (bit in byte array) */
#define PPM_PMASK_CHECK(p, n)         (p[(n)/BITS_IN_BYTE] &   (0x01 << ((n)% BITS_IN_BYTE)))


#define IS_PPM_BOOKING_TYPE_REMIND(Btype) \
    ((Btype & PPM_API_BOOKING_TYPE_REMIND) == PPM_API_BOOKING_TYPE_REMIND)

#define IS_PPM_BOOKING_TYPE_RECORD(Btype) \
    ((Btype & PPM_API_BOOKING_TYPE_RECORD) == PPM_API_BOOKING_TYPE_RECORD)

#define IS_PPM_BOOKING_TYPE_XPUSH(Btype)  \
    ((Btype & PPM_API_BOOKING_TYPE_XPUSH) == PPM_API_BOOKING_TYPE_XPUSH)

#define IS_PPM_BOOKING_TYPE_REMOTE_RECORD(Btype)  \
        ((Btype & PPM_API_BOOKING_TYPE_REMOTE_RECORD) == PPM_API_BOOKING_TYPE_REMOTE_RECORD)

#define IS_PPM_BOOKING_TYPE_REMOTE_REMIND(Btype)  \
        ((Btype & PPM_API_BOOKING_TYPE_REMOTE_REMIND) == PPM_API_BOOKING_TYPE_REMOTE_REMIND)

#define IS_PPM_BOOKING_TYPE_REMOTE_DOWNLOAD(Btype)  \
        ((Btype & PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD) == PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD)

#define IS_PPM_BOOKING_TYPE_DOWNLOAD(Btype)  \
        ((Btype & PPM_API_BOOKING_TYPE_DOWNLOAD) == PPM_API_BOOKING_TYPE_DOWNLOAD)

#define IS_PPM_BOOKING_TYPE_TRANSCODE(Btype)  \
        ((Btype & PPM_API_BOOKING_TYPE_TRANSCODE) == PPM_API_BOOKING_TYPE_TRANSCODE)

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

/* PPM internal status */
typedef enum _PPM_INT_STATUS
{
    PPM_INT_STATUS_OK                               = 0,        /*<! Status OK */
    PPM_INT_STATUS_NOT_OK                           = 1,        /*<! Status Not OK, reason unknown */
    PPM_INT_STATUS_INVALID_PARAMETER                = 2,        /*<! Status Not OK, reason invalid parameters */
    PPM_INT_STATUS_FEATURE_NOT_SUPPORTED            = 3,        /*<! Status Not OK, reason feature is not supported */
    PPM_INT_STATUS_INVALID_HANDLE                   = 4,        /*<! Status Not OK, reason invalid request handle */
    PPM_INT_STATUS_LISTENER_IS_NOT_REGISTERED       = 5,        /*<! Status Not OK, reason listener is not registered */
    PPM_INT_STATUS_RESOURCE_CREATION_FAILED         = 6,        /*<! Status Not OK, reason resolure / request creation failed */
    PPM_INT_STATUS_NOT_ALLOWED_DURING_EXECUTION     = 7,        /*<! Status Not OK, as request operation cannot per performed now */
    PPM_INT_STATUS_EXCEEDING_MAX_NUMBER_OF_CLIENTS  = 8,        /*<! Status Not OK, MAX clients reached, cannot create new clients */
    PPM_INT_STATUS_UNINTIALIZED                     = 9,        /*<! Status Not OK, PPM is uninitialized */
    PPM_INT_STATUS_ALREADY_INTIALIZED               = 10,       /*<! Status Not OK, PPM / PPM Agent is is already initialized */
    PPM_INT_STATUS_NOT_ENOUGH_MEMORY                = 11,       /*<! Status Not OK, No memory */
    PPM_INT_STATUS_BOOKING_FAILED                   = 12,       /*<! Booking Failed, reason unknown */
    PPM_INT_STATUS_ALREADY_BOOKED                   = 13,       /*<! Booking Failed, reason already booked */
    PPM_INT_STATUS_MAXIMUM_BOOKINGS                 = 14,       /*<! Booking Failed, reason Max bookings are already booked */
    PPM_INT_STATUS_MAXIMUM_COLLECTION_BOOKINGS      = 15,       /*<! Booking Failed, reason Max collection bookings are already booked */
    PPM_INT_STATUS_SYSTEM_TIME_NOT_AVAILABLE        = 16,       /*<! Booking Failed, reason System time is not available */
    PPM_INT_STATUS_NO_PVR_SUBSCRIPTION              = 17,       /*<! Booking Failed, reason no PVR subscription */
    PPM_INT_STATUS_PVR_NOT_READY                    = 18,       /*<! Booking Failed, reason PVR is not ready */
    PPM_INT_STATUS_CARD_NOT_PRESENT                 = 19,       /*<! Booking Failed, reason CA card is not inserted */
    PPM_INT_STATUS_CARD_NOT_PAIRED                  = 20,       /*<! Booking Failed, reason CA card is not paired */
    PPM_INT_STATUS_RESOURCE_CONFLICT                = 21,       /*<! Booking Failed, reason resource conflict */
    PPM_INT_STATUS_CHANNEL_NOT_AUTHORIZED           = 22,       /*<! Booking Failed, reason service is not recordable */
    PPM_INT_STATUS_RECORDING_NOT_AUTHORIZED         = 23,       /*<! Booking Failed, reason event is not recordable */
    PPM_INT_STATUS_NO_SERVICE_SUBSCRIPTION          = 24,       /*<! Booking Failed, reason service is not subscribed */
    PPM_INT_STATUS_DEFER_EXEC_RESPONSE              = 25,       /*<! Internal status, hold PPM response */
    PPM_INT_STATUS_INVALID_TARGET                   = 26,       /*<! PPM request failed, reason invalid target */
    PPM_INT_STATUS_INVALID_REQUEST_PARAMETER        = 27,       /*<! Parameter(s) provided is invalid */
    PPM_INT_STATUS_MAXIMUM_SESSIONS                 = 28,       /*<! PPM request failed, reason max sesion count reached */
    PPM_INT_STATUS_SESSION_PROVIDER_BUSY            = 29,       /*<! PPM request failed, reason MSP is busy */
    PPM_INT_STATUS_RESUME_RECORDING                 = 30,       /*<! Existing booking has to be resumed for recording */
    PPM_INT_STATUS_CHANGE_STRATEGY                  = 31,       /*<! Existing booking has to be changed to remind/record */
    PPM_INT_STATUS_PPS_ACCEPTED                     = 32,       /*<! PPS booking request resulted in HTTP response code 202 Accepted */
    PPM_INT_STATUS_COMMUNICATION_ERROR              = 33,       /*<! STB has acquired IP, but error communicating to server */
    PPM_INT_STATUS_INTERNAL_SERVER_ERROR            = 34,       /*<! CDVR internal server error */
    PPM_INT_STATUS_NOT_IMPLEMENTED                  = 35,       /*<! Requested planner operation is not yet implemented. */
    PPM_INT_STATUS_BAD_REQUEST                      = 36,       /*<! Request failed as it was erroneous request. */
    PPM_INT_STATUS_SERVICE_UNAVAILABLE              = 37,       /*<! Service / functionality requested is not available. */
    PPM_INT_STATUS_NOT_AUTHORIZED                   = 38,       /*<! Requested operation is not authorized. */
    PPM_INT_STATUS_BOOKING_NOT_AUTHORIZED           = 39,       /*<! Requested booking operation is not authorized. */
    PPM_INT_STATUS_DISK_SPACE_CONFLICT_DETECTED     = 40,       /*<! Booking request failed due to DISK conflict. */
    PPM_INT_STATUS_TUNER_CONFLICT_DETECTED          = 41,       /*<! Booking request failed due to TUNER conflict. */
    PPM_INT_STATUS_PVR_CONFLICTS                    = 42,       /*<! Booking request failed due to PVR conflicts. */
    PPM_INT_STATUS_PRIVACY_CHECK_FAILED             = 43,       /*<! Requested operation failed as associated privacy check failed. */
    PPM_INT_STATUS_FORBIDDEN                        = 44,       /*<! Requested operation failed as it is forbidden. */
    PPM_INT_STATUS_OBJECT_ID_DOES_NOT_EXIST         = 45,       /*<! Non existence of CDS object id. */
    PPM_INT_STATUS_RESOURCE_DOES_NOT_EXIST          = 46,       /*<! Non existence of resource, associated with the request */
    PPM_INT_STATUS_INVALID_HEADER                   = 47,       /*<! Invalid HTTP header. */
    PPM_INT_STATUS_TRANSACTION_TIMEOUT              = 48,       /*<! Transaction timeout, Remote PVR could not be contacted via the network to execute the requested action */
    PPM_INT_STATUS_METADATA_MISSING                 = 49,       /*<! Missing metatdata, CDVR catalogue subsystem couldn't provide metadata information. */
    PPM_INT_STATUS_INVALID_CONTENT                  = 50,       /*<! Provided content is either un-available or invalid */

    PPM_INT_STATUS_LAST_VALUE
} PPM_INT_STATUS;

/* PPM internal structure to hold request params that are common to ADD, UPDATE */
/* and CANCEL requests */
typedef struct _PPM_COMMON_REQUEST_PARAMS
{
    PPM_API_PURCHASE_INFO *purchase_info;           /*!< purchase info */
    PPM_API_DVB_EVENT_INFO *dvb_event_info;         /*!< DVB Event info */
    PPM_API_IBSI_EVENT_INFO *ibsi_event_info;       /*!< DVB Event info from IBSI DBs */
    PPM_API_SERVICE_INFO *service_info;             /*!< Service info */
    PPM_API_IP_EVENT_INFO *ip_event_info;            /*!< IP event info */
    PPM_API_SESSION_CONFIG *session_config;         /*!< Session configuration infomration*/
    PPM_API_SESSION_CONTROL_DATA *session_control;  /*!< Session control operation [PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL] */
    PPM_API_TIMEDATE final_expiration_date;         /*!< Final Expiry date */
    PPM_API_STRING collection_title;                /*!< collection title */
    PPM_API_STRING content_id;                      /*!< content id */
    PPM_API_STRING instance_id;                     /*!< instance id */
    PPM_API_STRING media_info;                      /*!< media object information */
    PPM_API_STRING audio_lang;                      /*!< Transcode language codes preference */
    PPM_API_STRING subt_lang;                       /*!< Transcode subtitle language codes preference */
    PPM_API_BOOKING_PRIORITY booking_priority;      /*!< Booking priority */
    PPM_API_PURCHASE_AUXILIARY_DATA *aux_data;      /*!< Purchase auxiliary data for head end purchase */
    PPM_API_TIMEDATE start_guard_time;              /*!< Derived from PPS Spec., start guard time for single/collection of recording events, not applicable for XTV */
    PPM_API_TIMEDATE end_guard_time;                /*!< Derived from PPS Spec., end guard time for single/collection of recording events, not applicable for XTV */
    uint32_t last_viewed_position;                  /*!< Last viewed position */
    uint32_t group_id;                              /*!< series/push id, will be decided based on booking type or cancellation type */
    uint32_t folder_id;                             /*!< Folder ID */
    uint32_t max_collection_events;                 /*!< Maximum number of events stored onto the disk for collection */
    uint32_t link_episode_type;                     /*!< Derived from PPS-API Spec. only for recurrence booking (not support in XTV) */
    uint32_t link_channel_type;                     /*!< Derived from PPS-API Spec. only for series/show type of recurrence booking (not support in XTV) */
    uint32_t user_profile_id;                       /*!< Derived from PPS-API Spec. The user profile that initiated the request (not support in XTV) */
    /*transcode_id is depricated beacause instead of using the transcode_id,
    now onwards using the transcode content identifier as content_identifier*/
    uint32_t transcode_id;                          /*!< Transcode Id. Used to identify individual transcode item. */
    bool lock;                                      /*!< Lock/unlock the planner item */
    bool keep;                                      /*!< Enable/Disable Keep flag */
    bool copy_flag;                                 /*!< Copy flag */
    bool auto_delete_option;                        /*!< Auto deletion options */
    bool save_from_rb_option;                       /*!< Save from Review Buffer */
    bool ignore_conflict;                           /*!< To ignore the conflict and book */
    bool viewed_status;                             /*!< Content is viewd or not */
    bool progressive_playback_option;               /*!< progressive playback is allowed or not */
    bool is_autotune;                               /*!< To set Auto Tune reminder */
} PPM_COMMON_REQUEST_PARAMS;

/* PPM internal structure to hold params that are specific to ADD request */
typedef struct _PPM_ADD_REQUEST_PARAMS
{
    PPM_API_BOOKING_TYPE booking_type;               /*!< Booking type */
    PPM_API_BOOKING_RECURRENCE booking_recurrence;   /*!< Booking recurrence type */
    PPM_API_BOOKING_STRATEGY booking_strategy;       /*!< Booking strategy. */
    PPM_API_TBR_INFO *tbr_info;                      /*!< TBR info to book Time Based recordings */
} PPM_ADD_REQUEST_PARAMS;

/* PPM internal structure to hold params that are specific to UPDATE request */
typedef struct _PPM_UPDATE_REQUEST_PARAMS
{
    PPM_API_BOOKING_UPDATE_TYPE         update_type;            /*!< Booking upgradation - rem->book, rem->ser, book->ser */
    PPM_API_BOOKMARK_OPERATION_INFO     *bookmark_info;         /*!< Bookmark Info */
    bool                                is_reminder_accepted;   /*!< To set the reminder accpeted flag */
    uint32_t                            queue_pos;              /*!< To Change the queue position in MSP */
} PPM_UPDATE_REQUEST_PARAMS;

/* PPM internal structure to hold params that are specific to CANCEL request */
typedef struct _PPM_CANCEL_REQUEST_PARAMS
{
    PPM_API_CANCELLATION_TYPE           cancellation_type;      /*!< Cancelling - stoping recording, deleting recording */
} PPM_CANCEL_REQUEST_PARAMS;

/* PPM internal structure to hold params that are specific to FETCH data request */
typedef struct _PPM_FETCH_REQUEST_PARAMS
{
    PPM_API_FETCH_TYPE           fetch_type;                    /*!< fetch - request type to say which data required by appl. */
    union {
        PPM_API_DISK_PARTITION_TYPE   disk_partition_type;      /*!< fetch - request type to say which data required by appl. */
    } req_params;
} PPM_FETCH_REQUEST_PARAMS;

/* Consolidated PPM Structure to hold all params */
typedef struct _PPM_INT_PARAMS
{
    unsigned char                          *content_identifier;     /*!< content_identifier */
    PPM_API_TARGET_TYPE                     target_type;            /*!< Target type */
    PPM_API_STRING                          target;                 /*!< Target used to specify in which device the operation to be done */
    PPM_API_REQUEST_OPERATION_TYPE          request_type;           /*!< PPM Request / Operation type */
    PPM_COMMON_REQUEST_PARAMS              *common_params;          /*!< PPM Params that are common across ADD / UPDATE / CANCEL request */
    union {
        PPM_ADD_REQUEST_PARAMS             *add;                    /*!< PPM Params for ADD request type */
        PPM_UPDATE_REQUEST_PARAMS          *update;                 /*!< PPM Params for UPDATE request type */
        PPM_CANCEL_REQUEST_PARAMS          *cancel;                 /*!< PPM Params for CANCEL request type */
        PPM_FETCH_REQUEST_PARAMS           *fetch;                  /*!< PPM Params for FETCH request type */
    } req_params;
    unsigned char                           pmask[((PPM_API_PARAMETER_TYPE_END - 1)/BITS_IN_BYTE) + 1];
                                                                    /*!< Byte array to hold param set mask (if a param is set,
                                                                         bit corresponding to PPM_API_PARAMETER_TYPE is also set) */
} PPM_INT_PARAMS;

/* List of PARAMS to hold multiple param sets */
typedef struct _PPM_INT_PARAM_LIST
{
    PPM_INT_PARAMS                         *int_params;             /*!< PPM internal param structure */
    uint32_t                                item_id;                /*!< Item id is used to differntiate between param sets, only used for UPDATE / DELETE requests */
    struct _PPM_INT_PARAM_LIST             *next;                   /*!< Pointer to next param set (list), */
} PPM_INT_PARAM_LIST;

typedef PPM_INT_PARAMS* PPM_INT_PARAMS_ARR;

/* PPM request session, each create request corresponds to a request session */
/* Max of PPM_MAX_REQUEST_SESSIONS are supported */
typedef struct _PPM_REQUEST_SESSION
{
    PPM_API_CLIENT_HANDLE                   client_handle;          /*!< Client handle to which this request belongs */
    PPM_API_REQUEST_HANDLE                  ppm_req_handle;         /*!< Resuest handle / reference that is unique for each request */
    PPM_INT_PARAM_LIST                     *int_param_list;         /*!< Request params as list, each node in list corresponds to a param set */
    PPM_API_REQUEST_OPERATION_TYPE          operation_type;         /*!< Request operation type (ANND / UPDATE / CANCEL) */
    PPM_INT_STATUS                          int_status;             /*!< Request execution status */
    PPM_API_USER_TAG                       *user_tag;               /*!< User tag, a client set reference for their use to be returned along with the response */
    PPM_API_EXECUTION_RESPONSE_LISTENER     exe_listener;           /*!< PPM response notification listener */
    uint8_t                                 agent_request_mask;     /*!< Targets / agents involved to execute request as mask */
    uint8_t                                 agent_response_mask;    /*!< Targets / agents that has responded to request as mask */
    bool                                    execute_started;        /*!< Is execure request started for current request */
    bool                                    in_use;                 /*!< Ident for session in use, there can only be PPM_MAX_REQUEST_SESSIONS_PER_CLIENT for each client */
} PPM_REQUEST_SESSION;

/* PPM Client instance - each client corresponds to a PPM client instance in f_ppm_client_info */
/* A max of PPM_MAX_CLIENTS are supported */
typedef struct _PPM_CLIENT_INSTANCE
{
    bool                                    in_use;
    char                                   *client_name;
    PPM_API_CLIENT_HANDLE                   client_handle;
    void                                   *conf_usertag;
    PPM_API_NOTIFICATION_LISTENER           notification_listener;
} PPM_CLIENT_INSTANCE;

/* @brief : This Initialize PPM Component. This should be called before
            any call made to the PPM Component. */
PPM_API_STATUS PPM_Initialise(void);

/* @brief : This Terminates PPM Component. */
PPM_API_STATUS PPM_Terminate(void);

/* @brief : Reset all clients that are registered with PPM. */
void           PPM_ResetClients(void);

/* @brief : Create client instance with PPM library. */
PPM_API_CLIENT_HANDLE PPM_CreateClientInstance(char *client_name);

/* @brief : Validate if given client handle is valid. */
PPM_INT_STATUS PPM_ValidateClientHandle(PPM_API_CLIENT_HANDLE client_handle);

/* @brief : Destroy a client instance with PPM. */
PPM_INT_STATUS PPM_DestroyClientInstance(PPM_API_CLIENT_HANDLE client_handle);

/* @brief : Get PPM API status from internal ppm status. */
PPM_API_STATUS PPM_GetAPIStatus(PPM_INT_STATUS int_status);

/* @brief : Set PPM API parameters array, with PPM internal param structure.
            PPM_SetParameters will be made multiple times, if same params
            are set they will be overriden. */
PPM_INT_STATUS PPM_SetParameters(PPM_API_REQUEST_HANDLE request_handle,
                                 uint32_t            no_of_params,
                                 PPM_API_PARAMETER   *params);

/* brief : Destroys already created / executed PPM request */
PPM_INT_STATUS PPM_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle);

/* brief : Given the request handle get the request session */
PPM_INT_STATUS PPM_GetRequestSession(PPM_API_REQUEST_HANDLE request_handle,
                                     PPM_REQUEST_SESSION  **request_session);

/* @brief : Get request type / operation type given the request handle. */
PPM_INT_STATUS PPM_GetOperationType(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_REQUEST_OPERATION_TYPE *operation_type);

/* @brief : Get request params given the request handle */
PPM_INT_STATUS PPM_GetRequestParams(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                uint32_t                        param_index,
                                PPM_INT_PARAMS                **int_params);

/* brief : Register planner notification listener / call back, each client can
           register one callback for planner events */
PPM_INT_STATUS PPM_RegisterNotificationListener(PPM_API_CLIENT_HANDLE client_handle,
                                                PPM_API_NOTIFICATION_LISTENER update_listener);

#endif /* _PPM_INTERNAL_H_ */
