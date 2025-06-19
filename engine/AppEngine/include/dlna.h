/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for DLNA Module                    *
*  File Name           :  dlna.h                                              *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for DLNA Module.                         *
*                      :                                                      *
*                                                                             *
********************************************************************************/

#ifndef _DLNA_H_
#define _DLNA_H_

/*Invalid index for Browse result cache*/
/*Invalid index value. */
#define ENG_DLNA_INVALID_INDEX (0xFFFF)

/*Max length of User Agent string (defined in Upnp.h)*/
#define ENG_MAX_USER_AGENT_LEN 256

/*Max types of objects that can be filtered out in a query*/
#define MAX_OBJECT_TYPE_TO_FILTER 10

/* DLNA discovery filter masks*/
#define DLNA_DEV_DISCOVERY_FILTER_MASK_NONE       (0x0000)
#define DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIASHARE (0x0001)
#define DLNA_DEV_DISCOVERY_FILTER_MASK_MRDVR      (0x0002)
#define DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIAGATEWAY (0x0004)
#define DLNA_DEV_DISCOVERY_FILTER_MASK_VIDEOSCAPE    (0x0008)


/* These constants reflect Error codes used in Engine DLNA module. */
typedef enum _ENG_DLNA_STATUS
{
     ENG_DLNA_OK,
     ENG_DLNA_NOT_OK,
     ENG_DLNA_PARAM_SET_FAILED,
     ENG_DLNA_SLOT_NOT_FOUND,
     ENG_DLNA_UNKNOWN_ERROR,
     ENG_DLNA_UNKNOWN_NAV_OBJECT,
     ENG_DLNA_ASYNC
} ENG_DLNA_STATUS;

/* constants for Device authentication status. */
typedef enum _ENG_DLNA_DEVICE_AUTH_STATUS
{
    ENG_DLNA_DEVICE_AUTHENTICATED = 0,
    ENG_DLNA_DEVICE_UNAUTHENTICATED
} ENG_DLNA_DEVICE_AUTH_STATUS;

/* constants for various Device discovery statuses. */
typedef enum _ENG_DLNA_DEVICE_DISCOVERY_STATUS
{
     DISCOVERY_INITIATED = 0,
     DISCOVERY_FAILED,
     DISCOVERY_COMPLETED,
     DISCOVERY_STOP_SUCCESS,
     DISCOVERY_STOP_FAILED
} ENG_DLNA_DEVICE_DISCOVERY_STATUS;

typedef enum _DLNA_DEVICE_TYPE
{
    DLNA_DEVICE_TYPE_DMS = 1,   /*! \brief  Digital Media Server */
    DLNA_DEVICE_TYPE_DMR,       /*! \brief  Digital Media Renderer (currently not supported) */
    DLNA_DEVICE_TYPE_DMC,       /*! \brief  Digital Media Control point */
    DLNA_DEVICE_TYPE_DMP,       /*! \brief  Digital Media Player */
    DLNA_DEVICE_TYPE_DMU,       /*! \brief  Digital Media Uploader (currently not supported) */
    DLNA_DEVICE_TYPE_COMBO     /*! \brief  Digital Media Player,Server (currently not supported) */
} DLNA_DEVICE_TYPE;

/*Payload for dev discovery self notification*/
typedef struct _PL_ENG_DLNA_DEV_DISCOVERY_EVENT
{
    NAV_USHORT upnp_error_code;
    NAV_ULONG device_number;
    NAV_OPERATION_HANDLE discovery_session_handle;
    NAV_DEVICE_NOTIFY_TYPE notification;
    NAV_API_TYPE api_type;
} PL_ENG_DLNA_DEV_DISCOVERY_EVENT;

/*Payload for Browse response self notification*/
typedef struct _PL_ENG_DLNA_BROWSE_RESPONSE
{
    NAV_INT32 upnp_error_code;
    NAV_OPERATION_HANDLE browse_session_handle;
    NAV_BROWSE_RESPONSE browse_response;
    NAV_BROWSE_NOTIFY_TYPE ntfy_type;
    NAV_API_TYPE api_type;
    NAV_USER_COOKIE user_ctx;
} PL_ENG_DLNA_BROWSE_RESPONSE;

/*Payload for Session property query response self notification*/
typedef struct _PL_ENG_DLNA_SESSION_PROPERTIES
{
    NAV_USHORT num_properties_requested;
    NAV_SESSION_TYPE session_type;
    NAV_OPERATION_HANDLE  session_handle;
    NAV_SESSION_PROPERTY properties;
    NAV_USER_COOKIE user_ctx;
} PL_ENG_DLNA_SESSION_PROPERTIES;

typedef enum _ENG_RECORD_SCHEDULE_TYPE
{
    ENG_RECORD_SCHEDULE_TYPE_UNDEFINED,
    ENG_RECORD_SCHEDULE_TYPE_CREATE,
    ENG_RECORD_SCHEDULE_TYPE_DELETE
} ENG_RECORD_SCHEDULE_TYPE;

/*Payload for Create record schedule status callback */
typedef struct _PL_ENG_DLNA_RECORD_SCHEDULE_STATUS
{
    NAV_INT32 upnp_error_code;
    NAV_USER_COOKIE user_ctx;
    ENG_RECORD_SCHEDULE_TYPE type;
    NAV_INT32 xtv_prog_id;
    NAV_INT32 series_id;
    NAV_INT32 signup_id;
} PL_ENG_DLNA_RECORD_SCHEDULE_STATUS;


/*enumerations for various types of events selfposted in EPGE to indicate arrival of
 * Asynchronous response from Navigator.
 */
typedef enum _DLNA_EVENT
{
    DLNA_EV_INVALID,
    DLNA_EV_DEV_DISCOVERY_STATUS = 1,
    DLNA_EV_BROWSE_REQ_RESPONSE,
    DLNA_EV_SESSION_PROP_QUERY_RESPONSE,
    DLNA_EV_RECORD_SCHEDULE_STATUS,
    DLNA_EV_RECORD_SCHEDULE_STATUS_AGGREGATE,
    DLNA_EV_RECORD_SCHEDULE_STATUS_METADATA_RESPONSE
} DLNA_EVENT;

/*
*Enumeration constants for setting various configurations for DLNA
*/
typedef enum _DLNA_SETTINGS_COMMIT_MASK{
    DLNA_COMMIT_NONE = 0x0,
    DLNA_COMMIT_USER_AGENT = 0x1,
    DLNA_COMMIT_DEVICE_FILTER = 0x2,
    DLNA_COMMIT_AUTHENTICATION_SETTINGS = 0x4
}DLNA_SETTINGS_COMMIT_MASK;

/*
* Represent the type of property of the object that need to be updated
* in the server. These are not mask values.
*/
typedef enum _DLNA_UPDATE_PROPERRTY_TYPE{
    DLNA_PROPERRTY_TYPE_NONE = 0x0,
    DLNA_PROPERRTY_TYPE_LVP = 0x1,
    DLNA_PROPERRTY_TYPE_IS_FULLY_VIEWED = 0x2,
    DLNA_PROPERRTY_TYPE_IS_VIEWED = 0x3,
    DLNA_PROPERRTY_TYPE_VIEWED_REPORTED = 0x4,  // CR: Bill on View
    DLNA_PROPERRTY_TYPE_LAST = 0x5 /* This should be the last property value.
                                      Whenever addiong a new property move it
                                      down and increment the value. */
} DLNA_UPDATE_PROPERRTY_TYPE;

/* Type of servers that are discovered */
typedef enum _ENG_DLNA_SERVER_TYPE
{
   ENG_DLNA_SERVER_TYPE_INVALID,
   ENG_DLNA_SERVER_TYPE_MEDIASHARE,
   ENG_DLNA_SERVER_TYPE_MRDVR,
   ENG_DLNA_SERVER_TYPE_MAX
} ENG_DLNA_SERVER_TYPE;

/* This will specify what kind of authentication need to be done for upnp device */
typedef enum _ENG_DLNA_AUTHENTICATION_TYPE
{
    ENG_DLNA_AUTHENTICATION_TYPE_NONE = 0,
    ENG_DLNA_AUTHENTICATION_TYPE_SAC4 = 1,
    ENG_DLNA_AUTHENTICATION_TYPE_MAX
} ENG_DLNA_AUTHENTICATION_TYPE;

/* Booking/cancellation status. It is mapped to XTVEventNotificationType.java */
typedef enum _RECORD_SCHEDULE_STATUS
{
    RECORD_SCHEDULE_STATUS_BOOKING_SUCCESS      = 10000,
    RECORD_SCHEDULE_STATUS_BOOKING_FAILED,
    RECORD_SCHEDULE_STATUS_CANCELLATION_SUCCESS,
    RECORD_SCHEDULE_STATUS_CANCELLATION_FAILED
} RECORD_SCHEDULE_STATUS;

/* Error reason mapped to UPNP status code. It is mapped to BookingFailureReasonCode.java */
typedef enum _BOOKING_FAILURE_REASON_CODE
{
    FAILURE_REASON_NONE,
    FAILURE_REASON_UNKNOWN,
    FAILURE_REASON_TIME_OUT,
    FAILURE_REASON_INVALID_LOCATOR,
    FAILURE_REASON_INVALID_REQUEST,
    FAILURE_REASON_CAN_NOT_PROCESS_REQUEST,
    FAILURE_REASON_TIME_NOT_AVAILABLE,
    FAILURE_REASON_ITEM_CURRENTLY_PLAYING,
    FAILURE_REASON_CONFLICT_EXISTS,
    FAILURE_REASON_DISK_NOT_CONNECTED,
    FAILURE_REASON_DISK_FULL,
    FAILURE_REASON_DISK_ERROR,
    FAILURE_REASON_CARD_NOT_PRESENT,
    FAILURE_REASON_MAX_BOOKINGS_REACHED,
    FAILURE_REASON_NO_SUCH_BOOKING,
    FAILURE_REASON_INVALID_SUBSCRIPTION,
    FAILURE_REASON_NO_PDL_SUBSCRIPTION,
    FAILURE_REASON_NETWORK_ERROR,
    FAILURE_REASON_PURCHASE_REQUIRED,
    FAILURE_REASON_IPPV_PURCHASE_NOT_AVAILABLE,
    FAILURE_REASON_PURCHASE_FAILED,
    FAILURE_REASON_PURCHASE_FAILED_CARD_ERROR,
    FAILURE_REASON_PURCHASE_FAILED_INSUFFICIENT_CREDIT,
    FAILURE_REASON_PURCHASE_FAILED_PPV_SLOTS_FULL,
    FAILURE_REASON_CANNOT_PROCESS_OFFER_CARD_ERROR,
    FAILURE_REASON_ACTIVE_RECORDING,
    FAILURE_REASON_RESTRICTED_OBJECT,
    FAILURE_REASON_MAX
} BOOKING_FAILURE_REASON_CODE;

/* constants for various Device discovery failure reason. */
typedef enum _ENG_DLNA_DISCOVERY_FAILURE_REASON
{
     ENG_DLNA_DISCOVERY_FAILURE_REASON_NONE = 0,
     ENG_DLNA_DISCOVERY_FAILURE_REASON_UNKNOWN,
     ENG_DLNA_DISCOVERY_FAILURE_REASON_DOMAIN_ID_UNAVAILABLE
} ENG_DLNA_DISCOVERY_FAILURE_REASON;

/*Payload for DLNA module selfposted events*/
typedef struct _ENG_DLNA_PAYLOAD
{
    DLNA_EVENT event;
    union
    {
        PL_ENG_DLNA_DEV_DISCOVERY_EVENT discovery_pl;
        PL_ENG_DLNA_BROWSE_RESPONSE browse_pl;
        PL_ENG_DLNA_SESSION_PROPERTIES session_pl;
        PL_ENG_DLNA_RECORD_SCHEDULE_STATUS record_schedule_pl;
    } data;
} ENG_DLNA_PAYLOAD;

/* Configuration of STB as a DLNA device*/
typedef struct _ENG_DLNA_STB_SELF_CONFIGURATION
{
    DLNA_DEVICE_TYPE device_type;
    UBYTE user_agent[ENG_MAX_USER_AGENT_LEN];
} ENG_DLNA_STB_SELF_CONFIGURATION;

/*Client settings for Device discovery such as timeout for discovery*/
typedef struct _ENG_DLNA_CLIENT_SETTINGS
{
    UBYTE device_description[NAV_MAX_NUM_OF_DEVICE_FILTERS][NAV_MAX_DEVICE_FILTER_LEN];
    ULONG n_device_filters;
    ULONG discovery_timeout;
} ENG_DLNA_CLIENT_SETTINGS;

/*Structure to various DLNA settings values*/
typedef struct _ENG_DLNA_SETTINGS{
    USHORT commit_mask;
    UBYTE user_agent_str[ENG_MAX_USER_AGENT_LEN];
    ENG_DLNA_CLIENT_SETTINGS client_settings;
    NAV_PARAM_AUTHENTICATION_SETTINGS auth_setting;
} ENG_DLNA_SETTINGS;

/* Client settings for Device Filters. */
typedef struct _ENG_DLNA_DEVICE_DISCOVERY_CONFIG
{
    USHORT dev_filter_type;
    UBYTE *dev_filter_name;
    /* If this field is set, device discovery will be initiated with CORE on
       different scenarios like boot-up or card removal/re-insertion, feature bit
       updation in card etc. */
    BOOLEAN is_auto_discoverable;
    /*Used to define the authentication type required this device.*/
    ENG_DLNA_AUTHENTICATION_TYPE authentication_type;
} ENG_DLNA_DEVICE_DISCOVERY_CONFIG;

/*Locator structure for Home Network Device object*/
typedef struct _ENG_DLNA_HND_OBJECT_LOC
{
    UBYTE loc_type;
    UBYTE object_id[NAV_MAX_STR_LEN];
    USHORT object_type;
    USHORT list_index;
    USHORT obj_index;
} ENG_DLNA_HND_OBJECT_LOC;

/* Structure of Configurations required to create a browse session*/
typedef struct _ENG_DLNA_BROWSE_SESSION_SETTINGS
{
    NAV_UBYTE   accept_lang[NAV_MAX_STR_LEN];
    NAV_ULONG device_id;
    NAV_PARAM_SORT_CRITERIA sort_criteria;
} ENG_DLNA_BROWSE_SESSION_SETTINGS;

/*Structure of parameters required to do filtered browsing*/
typedef struct _ENG_DLNA_DEVICE_BROWSE_FILTER
{
    NAV_USHORT object_types[MAX_OBJECT_TYPE_TO_FILTER];
    NAV_USHORT num_obj_types;
}ENG_DLNA_DEVICE_BROWSE_FILTER;

/* Structure of Configurations required to request for contents in a browse session,
* say by providing object id, session handle, request for various contents from the server.
*/
typedef struct _ENG_DLNA_BROWSE_REQUEST
{
    NAV_UBYTE object_id[NAV_MAX_STR_LEN];
    NAV_USHORT  start_index;
    NAV_USHORT  requested_count;
    NAV_USHORT browse_type;
    NAV_OPERATION_HANDLE session_handle;
    ENG_DLNA_DEVICE_BROWSE_FILTER browse_filter;
} ENG_DLNA_BROWSE_REQUEST;

/*
* Structure to cache details of the browse results given by the Navigator
* for the browse request given by the application.
*/
typedef struct _ENG_DLNA_BROWSE_RESULT
{
    BOOLEAN in_use;
    BOOLEAN results_available; /*check why is this required*/
    NAV_OBJECT browsed_objects[MAX_RESULTS_PER_DLNA_BROWSE_REQUEST];
    NAV_BROWSE_RESPONSE nav_response;
    NAV_OPERATION_HANDLE session_handle;
    NAV_USER_COOKIE user_context;
    NAV_BROWSE_NOTIFY_TYPE ntfy_type;
    NAV_API_TYPE api_type;
    NAV_INT32 upnp_error_code;
} ENG_DLNA_BROWSE_RESULT;

/*node for every DLNA device discovered in device discovery session*/
typedef struct _ENG_DLNA_DEVICE
{
    NAV_PARTIAL_DEVICE_INFO partial_dev_info;
    struct _ENG_DLNA_DEVICE *next;
} ENG_DLNA_DEVICE;

/* Cache of list of devices found in device discovery*/
typedef struct _ENG_DLNA_DEVICE_LIST
{
    ENG_DLNA_DEVICE *device_list_head;
    USHORT device_count;
} ENG_DLNA_DEVICE_LIST;

/*Structure to hold the playlist query params*/
typedef struct _PLAYLIST_QUERY_PARAMS
{
    ENG_DLNA_BROWSE_REQUEST  *browse_req_params;
    NAV_UPNP_CDS_OBJECT  *hnd_object;
}PLAYLIST_QUERY_PARAMS;

/*Structure to hold parameters for session property queries*/
typedef struct _ENG_DLNA_SESSION_PROP_QUERY_PARAMS
{
    NAV_OPERATION_HANDLE session_handle;
    NAV_SESSION_PROPERTY_TYPE property_type;
    union _property_params
    {
        PLAYLIST_QUERY_PARAMS playlist_query_params;
        NAV_ULONG int_value;
        NAV_AGGREGATE_DATA aggr_data;
    }property_params;
}ENG_DLNA_SESSION_PROP_QUERY_PARAMS;

typedef void
    (*DeviceDiscoveryStatusHandler)(PL_ENG_DLNA_DEV_DISCOVERY_EVENT *pld, ENG_DLNA_DEVICE_DISCOVERY_STATUS status);

typedef void
    (*DeviceUpdateHandler)(ULONG session_handle, NAV_DEVICE_NOTIFY_TYPE device_update,
    _in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

typedef void
    (*BrowseResponseHandler)(_in_ ULONG session_handle, _in_ USHORT result_slot);

typedef void
    (*PlaylistQueryResponseHandler)( ULONG session_handle, _in_ NAV_PROPERTY_QUERY_STATUS query_status, _in_ NAV_PLYALIST_CALLBACK_DATA *nav_callback_data);

/*****************************************************************************
*
* Function Name :   DLNA_Init
* Description   :   Function to Initialise the DLNA settings.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS DLNA_Init(void);

/******************************************************************************
* Function Name :   DLNA_InitGlobals
* Description   :   Initialize all the global vairables of the module
*
* Parameters    :   None
*
* Returns       :   void
******************************************************************************/
void DLNA_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   DLNA_Handler
* Description   :   Handler EPGE Self-posted notifications in DLNA module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - pointer for selfposted payload structure
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS DLNA_Handler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
* Function Name : DLNA_UpdateObjectProperties
* Description   : API to update different properties of the object in server.
*                 Ex: last viewed position.
*
* parameters    : _in_ UBYTE property_type: The property that need to be updated
*                 _in_ UBYTE *content_id: Content identifier.
*                 _in_ void *property_value: The new value of the property.
*
* Returns       : STATUS
*
*****************************************************************************/
STATUS DLNA_UpdateObjectProperties(_in_ ULONG property_type,
                         _in_ UBYTE *content_id, _in_ void *property_value);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAStartDeviceDiscovery
* Description   :   API to start device discovery for the given device type.
*
* Parameters    :   _in_ NAV_DISCOVERY_TYPE device_type - Type of device to search for
                    _in_ USHORT dev_filter_type - The device filter mask set by the application.
*                   _out_ ULONG *session_handle - handle created for this session
*                   _out_ ENG_DLNA_DISCOVERY_FAILURE_REASON *reason - reason for discovery failure
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAStartDeviceDiscovery(_in_ NAV_DISCOVERY_TYPE device_type, _in_ USHORT dev_filter_type,
    _out_ ULONG *session_handle, _out_ ENG_DLNA_DISCOVERY_FAILURE_REASON *reason);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAStopDeviceDiscovery
* Description   :   API to stop the device discovery for the given session handle.
*
* Parameters    :   _in_ ULONG session_handle - handle of the session to be stopped
*
* Returns       :   STATUS
*                   OK - On successful stopping of the device discovery session
*
*****************************************************************************/
STATUS ENGAPIDLNAStopDeviceDiscovery(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNACreateBrowseSession
* Description   :   API to create Browse session with the given settings, such as
*                   control URL.
*
* Parameters    :   _in_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings
*                   _out_ ULONG *browse_session_handle - Handle created for session
*
* Returns       :   STATUS
*                   OK - on session creation success
*                   ERROR - on session creation fails
*
*****************************************************************************/
STATUS ENGAPIDLNACreateBrowseSession(_in_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings,
    _out_ ULONG *browse_session_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNADestroyBrowseSession
* Description   :   API to destroy the session for the given session handle.
*
* Parameters    :   _in_ ULONG session_handle
*
* Returns       :   OK - On stopping the session successfully,
*                   ERROR otherwise
*
*****************************************************************************/
STATUS ENGAPIDLNADestroyBrowseSession(_in_ ULONG session_handle);

/*****************************************************************************
* Function Name :   ENGAPIDLNAUpdateBrowseSessionSettings
* Description   :   API to destroy the session for the given session handle.
*
* Parameters    :   _in_ ULONG session_handle
*
* Returns       :   OK - On stopping the session successfully,
*                   ERROR otherwise
*
*****************************************************************************/
STATUS ENGAPIDLNAUpdateBrowseSessionSettings(_in_ ULONG browse_session_handle,
    _in_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNABrowse
* Description   :   API to start browse HND objects with given Browse session handle.
*
* Parameters    :   _in_ ENG_DLNA_BROWSE_REQUEST *browse_params - params to
*
*                   _out_ ULONG *browse_request_handle
*
* Returns       : STATUS
*                       OK - on successful browse request
*                       ERROR - if failed due to parameters, or if failed in Navigator
*
*****************************************************************************/
STATUS ENGAPIDLNABrowse(_in_ ENG_DLNA_BROWSE_REQUEST *browse_params,
    _out_ ULONG *browse_request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIGetBrowseResult
* Description   :   API to get the Browse result stored in a result slot. For every
*                   browse request, Engine allocates a slot to store the corresponding
*                   browse result, which is used to retrieve the result.
*
* Parameters    :   _in_ USHORT slot_index - the slot number where results are stored.
*                   _out_ NAV_BROWSE_RESPONSE **browse_response - buffer to copy the result
*                   _out_ ENG_DLNA_HND_OBJECT_LOC *loc_list - Locator for the result objects
*
* Returns       :   STATUS
*
*****************************************************************************/

STATUS ENGAPIGetBrowseResult(_in_ USHORT slot_index,
    _out_ NAV_BROWSE_RESPONSE **browse_response,
    _out_ ENG_DLNA_HND_OBJECT_LOC *loc_list);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAGetDeviceListSize
* Description   :   API to give the number of devices found in the device discovery session.
*
* Parameters    :   _in_ ULONG session_handle -  session handle for device discovery session
*                   _out_ ULONG *list_size - size of device found list
*
* Returns       : STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAGetDeviceListSize(_in_ ULONG session_handle, _out_ ULONG *list_size);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAGetPartialDeviceInfoWithID
* Description   :   API to get the partial device information from Engine cache
*                   with the device id.
* Parameters    :   _in_ ULONG device_id
*                   _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info- buffer to copy dev info
*
* Returns       :   STATUS
*
*****************************************************************************/

STATUS ENGAPIDLNAGetPartialDeviceInfoWithID(_in_ ULONG device_id,
                            _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAGetPartialDeviceInfoAtIndex
* Description   :   API to get the partial device information from Engine cache
*                   with the list index.
*
* Parameters    :   _in_ ULONG session_handle - handle for device discovery session
*                   _in_ USHORT index - index in the list
*                   _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info - buffer to copy dev info
*
* Returns       :   STATUS
*
*****************************************************************************/

STATUS ENGAPIDLNAGetPartialDeviceInfoAtIndex(_in_ ULONG session_handle,
            _in_ USHORT list_index, _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);


/*****************************************************************************
*
* Function Name :   ENGAPIDLNAGetPartialDeviceInfoFromUDN
* Description   :   API to get the partial device information from Engine cache
*                   with the UDN
*
* Parameters    :   _in_ ULONG session_handle - handle for device discovery session
*                   _in_ UBYTE udn - device UDN
*                   _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info - buffer to copy dev info
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAGetPartialDeviceInfoFromUDN(_in_ ULONG session_handle,
            _in_ UBYTE *udn, _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAFindDeviceInList
* Description   :
* Parameters    :
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAFindDeviceInList(_in_ ULONG session_handle, _in_ ULONG device_number,
                                  _out_ USHORT *list_index);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAGetGetHNDObject
* Description   :   API to get the HND object from Engine cache of browsed objects
*                   with the locator.
*
* Parameters    :   _in_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc - locator to look for
*                       _out_ NAV_OBJECT **nav_object -corresponding HND object
*
* Returns       :   STATUS
*
*****************************************************************************/

STATUS ENGAPIDLNAGetHNDObject(_in_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc,
    _out_ NAV_OBJECT **nav_object);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNARegisterDeviceUpdateHandler
* Description   :   API to Register a handler function for receiving Device status.
*                   Application will be notified with device updation only if this
*                   is registered.
*
* Parameters    :   _in_ DeviceUpdateHandler handler
*
* Returns       :   void
*
*****************************************************************************/
void ENGAPIDLNARegisterDeviceUpdateHandler(_in_ DeviceUpdateHandler handler);

/*****************************************************************************
*
* Function Name : ENGAPIDLNARegisterDeviceDiscoveryStatusHandler
* Description   : Registers a handler function for receiving Device discovery
*                 status update. Application will be notified with device discovery
*                 status only if this is registered.

* Parameters    : _in_ DeviceDiscoveryStatusHandler handler
*
* Returns       : void
*
*****************************************************************************/
void ENGAPIDLNARegisterDeviceDiscoveryStatusHandler(_in_ DeviceDiscoveryStatusHandler handler);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNARegisterBrowseHandler
* Description   :   Registers a handler function for receiving Browser object.
*                   Application will be notified only if this is registered.
* Parameters    :   _in_ BrowseResponseHandler handler
* Returns       :   void
*
*****************************************************************************/
void ENGAPIDLNARegisterBrowseStatusHandler(_in_ BrowseResponseHandler handler);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAFreeBrowseResultSlot
* Description   :   API to release the cache slot used to store the browse results.
* Parameters    :   _in_ USHORT slot_index
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAFreeBrowseResultSlot(_in_ USHORT slot_index);

/*****************************************************************************
*
* Function Name :   ENGAPIDLNAFindHNDObject
* Description   :   Searches for the given object in the given list.
*
*parameters   : _in_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc - object that we look for
*                       _in_ USHORT list_index -index for the list where we need to search
*
* Returns       :   BOOLEAN
*                       TRUE -if found object
*                       FALSE - if not found
*
*****************************************************************************/
BOOLEAN ENGAPIDLNAFindHNDObject(_in_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc,
            _in_ USHORT list_index);

/*****************************************************************************
*
* Function Name :  ENGAPIGetBrowseRequestResponse
* Description   :  To get the Browse results obtained from Navigator on request.
*
* parameters    : _in_ USHORT slot_index -index where the browse result is tored
*                       _out_ ENG_DLNA_BROWSE_RESULT **browse_result -buffer to copy browse result
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIGetBrowseRequestResponse(_in_ USHORT slot_index, _out_ ENG_DLNA_BROWSE_RESULT **browse_result);

/*****************************************************************************
*
* Function Name :  ENGAPIDLNAConfigureDLNASettings
* Description   :  API to set common parameters to configure the UPNP operations, such as
*                       setting the User agent string.
*
* parameters    : ENG_DLNA_SETTINGS *dlna_settings - various configuration parameters
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAConfigureDLNASettings(_in_ ENG_DLNA_SETTINGS *dlna_settings);

/*****************************************************************************
* Function Name :  ENGAPIDLNAQuerySessionProperties
*
* Description   :API to query the session properties for the given session handle.
*
* parameters    :_in_ ENG_DLNA_SESSION_PROP_QUERY_PARAMS *params
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAQuerySessionProperties(_in_ ENG_DLNA_SESSION_PROP_QUERY_PARAMS *params);

/*****************************************************************************
* Function Name :ENGAPIDLNARegisterPlaylistQueryResponseHandler
* Description   :API to register callback Function for PlaylistQuery response.
*
* parameters    :_in_ PlaylistQueryResponseHandler handler
*
* Returns       :   STATUS
*
*****************************************************************************/
void ENGAPIDLNARegisterPlaylistQueryResponseHandler(_in_ PlaylistQueryResponseHandler handler);

/*****************************************************************************
* Function Name :ENGAPIDLNASetLastViewedPosition
* Description   :API to set the content Last viewed position to Mediaserver.
*
* parameters    :_in_ UBYTE *obj_id: Object ID the Media content.
*                _in_ UBYTE *device_UDN: UDN (Universal Device Name) of the
*                           Media server, which shared the content.
*                _in_ ULONG last_viewed_position: Last viewed position of the video content.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNASetLastViewedPosition(_in_ UBYTE *obj_id,
                        _in_ UBYTE *device_UDN, _in_ ULONG last_viewed_position);

/*****************************************************************************
* Function Name :ENGAPIDLNAGetPartialDeviceInfoFromDrmDeviceId
* Description   :API to retrive  Partial infor from drm device id.
\
* parameters    :_in_ UBYTE *drm_device_id drm device id ..
.               _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info - buffer to copy dev info
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAGetPartialDeviceInfoFromDrmDeviceId(_in_ UBYTE *drm_device_id,
    _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

/*****************************************************************************
* Function Name : ENGAPIDLNAGetPartialDeviceInfo
* Description   :   API to get the partial device information from Navigator
*                   with the UDN
*
* Parameters    :   _in_ UBYTE udn - device UDN
*                   _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info - buffer to copy dev info
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAGetPartialDeviceInfo(
                            _in_ UBYTE                      *udn,
                            _out_ NAV_PARTIAL_DEVICE_INFO   *partial_dev_info);


/*****************************************************************************
* Function Name : DLNA_SetDeviceAuthenticationSettings
* Description   : To set device authentication status on run time.
* Parameters    :   [in] NAV_AUTHENTICATION_TYPE authentication_type
* Returns       :   STATUS
*****************************************************************************/
#ifdef ENABLE_IP_CLIENT_ONEWAY
STATUS DLNA_SetDeviceAuthenticationSettings(NAV_AUTHENTICATION_TYPE authentication_type);
#endif

#ifdef FEATURE_MRDVR_SRS_CLIENT
/*****************************************************************************
* Function Name : DLNA_SetBookingServerDetails
* Description   : API to update set Booking server details.
*
* parameters    :
*                 _in_ UBYTE *device_udn: Device UDN identifier.
*
* Returns       : STATUS
*
*****************************************************************************/
STATUS DLNA_SetBookingServerDetails(UBYTE *device_udn);

/*****************************************************************************
* Function Name : ENGAPIDLNACreateRecordSchedule
* Description   : API to update set Booking server details.
*
* parameters    : _out_ LONG *create_rs_status : Booking status.
*                 _in_ LOCATOR *loc : xtv event locator.
*
* Returns       : STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNACreateRecordSchedule(_in_ LOCATOR *loc,
               _in_ XTV_BOOKING_TYPE booking_type, _out_ LONG *create_rs_status);


/*****************************************************************************
* Function Name : ENGAPIDLNADeleteRecordSchedule
* Description   : API to update set Booking server details.
*
* parameters    : _out_ LONG *delete_rs_status : SRS status.
*                 _in_ LOCATOR *loc : in case of event pass xtv prog id (decimal) obtained from browse session.
*                                     in case of series pass signup id (decimal) and cancel option.
*                 _in_ XTV_EVENT_CANCEL_OPTION cancel_option : cancel option
*
* Returns       : STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNADeleteRecordSchedule(_in_ LOCATOR *loc,
                _in_ XTV_EVENT_CANCEL_OPTION cancel_option, _out_ LONG *delete_rs_status);

/*****************************************************************************
* Function Name : ENGAPIDLNAGetBookingLocator
* Description   : Get the locator used for booking
*
* parameters    : _in_ NAV_USER_COOKIE  user_ctx : Unique handle used for booking
*                 _in_ LOCATOR *loc : Locator used for booking with server
*
* Returns       : STATUS
*
*****************************************************************************/
STATUS ENGAPIDLNAGetBookingLocator(NAV_USER_COOKIE user_ctx,
                                   LOCATOR         *src_locator);
#endif  /* FEATURE_MRDVR_SRS_CLIENT */

#endif /* _DLNA_H_ */

