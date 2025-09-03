/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : Navigator Internal header file
*  File Name           : Navigator_internal.h
*  Author              : Chandrashekar D Kadlajji
*  Originated          : 05/11/2008
*
*  Description         : All NAV Internal defines, enums, structures and
*                        function prototype
*
******************************************************************************/

#ifndef __INC_NAVIGATOR_INTERNAL__
#define __INC_NAVIGATOR_INTERNAL__

#include <string.h>
#include "ucos.h"

/*!
  *  Navigator Log declarations */

/* Function name declarations only if debug is enabled */

/*lint -e553*/
#if NAV_DEBUG_LEVEL > 0 || defined (ENABLE_IPC_MILESTONE_DBG)
#define NAV_FUNCTION_NAME                     nav_function_name
#define NAV_LOG_DECLARE_FUNCTION(function)    char *nav_function_name = function
#else
#define NAV_FUNCTION_NAME
#define NAV_LOG_DECLARE_FUNCTION(function)
#endif

/*! \brief Internal macros to increase readability. */
#define NAV_TRACE_INFO                      NAV_FILE_NAME, NAV_FUNCTION_NAME, NAV_LINE_NUMBER
#define NAV_TRACE_INFO_FATAL                NAV_TRACE_INFO, NAV_TRACE_FATAL
#define NAV_TRACE_INFO_CRITICAL             NAV_TRACE_INFO, NAV_TRACE_CRITICAL
#define NAV_TRACE_INFO_WARNING              NAV_TRACE_INFO, NAV_TRACE_WARNING
#define NAV_TRACE_INFO_CAUTION              NAV_TRACE_INFO, NAV_TRACE_CAUTION
#define NAV_TRACE_INFO_MILESTONE            NAV_TRACE_INFO, NAV_TRACE_MILESTONE
#define NAV_TRACE_INFO_HIGH_REPORT          NAV_TRACE_INFO, NAV_TRACE_HIGH_REPORT
#define NAV_TRACE_INFO_LOW_REPORT           NAV_TRACE_INFO, NAV_TRACE_LOW_REPORT


/*! \brief Log for function entry. */
#if NAV_DEBUG_LEVEL >= 9
#define NAV_LOG_ENTRY() \
            NAV_LOG_TRACE((NAV_TRACE_INFO, NAV_TRACE_ENTRY, "Entry"))
#else
#define NAV_LOG_ENTRY()
#endif

/*! \brief Logs for function exit with return status. */
#if NAV_DEBUG_LEVEL >= 8
#define NAV_LOG_EXIT() \
            NAV_LOG_TRACE((NAV_TRACE_INFO, NAV_TRACE_ENTRY, "Exit"))

#else
#define NAV_LOG_EXIT(status)
#endif

/*! \brief  Logs for high severity. */
#if NAV_DEBUG_LEVEL >= 6
#define NAV_LOG_HIGH_REPORT(message)     NAV_LOG_TRACE(message)
#else
#define NAV_LOG_HIGH_REPORT(message)
#endif

/*! \brief  Logs for less severity. */
#if NAV_DEBUG_LEVEL >= 5
#define NAV_LOG_LOW_REPORT(message)      NAV_LOG_TRACE(message)
#else
#define NAV_LOG_LOW_REPORT(message)
#endif

/*! \brief  Logs for cautious case. */
#if NAV_DEBUG_LEVEL >= 4
#define NAV_LOG_CAUTION(message)           NAV_LOG_TRACE(message)
#else
#define NAV_LOG_CAUTION(message)
#endif

/*! \brief  Log for warning case. */
#if NAV_DEBUG_LEVEL >= 3
#define NAV_LOG_WARNING(message)           NAV_LOG_TRACE(message)
#else
#define NAV_LOG_WARNING(message)
#endif

/*! \brief  Logs for vital case. */
#if NAV_DEBUG_LEVEL >= 2
#define NAV_LOG_CRITICAL(message)           NAV_LOG_TRACE(message)
#else
#define NAV_LOG_CRITICAL(message)
#endif

/*! \brief  Log for deadly case. */
#if NAV_DEBUG_LEVEL >= 1
#define NAV_LOG_FATAL(message)                NAV_LOG_TRACE(message)
#else
#define NAV_LOG_FATAL(message)
#endif

#ifdef ENABLE_IPC_MILESTONE_DBG
#define IPC_MILESTONE_NAV_LOG(message)          NAV_LOG_TRACE(message)
#else
#define IPC_MILESTONE_NAV_LOG(message)
#endif

#ifdef NAV_MEMORY_LEAK_ANALYSIS
#define NAV_PORT_malloc(X)  NAV_PORT_malloc_Dbg((X), __FILE__, __LINE__)
#endif

#define NAV_STRCPY(X,Y)     strcpy((char *)(X), (const char *)(Y))

#define NAV_STRNCPY(X, Y, LEN)  strncpy((char *)(X), (const char *)(Y), (size_t)(LEN))

#define NAV_STRCMP(X,Y)     strcmp((const char *)(X), (const char *)(Y))

#define NAV_STRLEN(X)       strlen((const char *)(X))

#define NAV_STRDUP(X)       strdup((const char *)(X))

#define NAV_FREE(X)         free(X)


/*!
  *  Navigator internal declarations */

/*!
  *  Navigator task related declarations */

#define NAV_TASK_ID                                     (0xFD) /*!< @brief Task Id for Navigator task  */

#define NAV_EV_NEW_WORK                                 (1)  /*!< @brief New work event type  */

#define NAV_EV_SYNC_RETURN                              (2)  /*!< @brief Sync return event type  */

/*!
  *  Navigator session related declarations */

#define NAV_SESSION_MASK                                (0xF0000000) /*!< @brief Mask used to creat Sessions  */

#define NAV_SESSION_UNMASK                              (0X0000FFFF)  /*!< @brief Mask used to decode  Session handler  */

#define NAV_MAX_GLOBAL_DEV_LIST_INDEX                   (2) /*!< @brief This is the maximum number of the global devicelist index for a session now DMS,DMR  */

#ifdef NAV_PROJ_MAX_DISC_SESSIONS
#define NAV_MAX_DISC_SESSIONS (NAV_PROJ_MAX_DISC_SESSIONS)
#else
#define NAV_MAX_DISC_SESSIONS                           (6) /*!< @brief Maximum Discovery Sessions  */
#endif

#ifdef NAV_PROJ_MAX_OBSERVERS
#define NAV_MAX_OBSERVERS (NAV_PROJ_MAX_OBSERVERS)
#else
#define NAV_MAX_OBSERVERS                               (6) /*!< @brief Maximum Discovery Sessions  */
#endif

#define NAV_MAX_BROWSE_SESSIONS                         (8)  /*!< @brief Maximum Browse Sessions */

#define NAV_DEFAULT_MAX_DISCOVERY_RESULTS_PER_SESSION   (50) /*!< @brief maximum results in a discovery
                                                                                                                                                         session. */
#define NAV_DEFAULT_MAX_BROWSE_RESULTS_PER_SESSION      (100) /*!< @brief maximum results in an browse session. */

#define MAX_LEN_OF_FILTER_TYPE_STR              (50)

/*!
  *  Navigator - Default values for parameters */

/*CQ1256712*/

#define NAV_DEVICE_TYPE_MEDIA_GATEWAY                   "EvolutionMediaGateway"        /* UPnP Specific */

#define NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION           2                           /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_CM                     "ConnectionManager"            /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_AVT                    "AVTransport"                   /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_BMS                   "BasicManagement"

#define NAV_DEVICE_TYPE_VIDEOSCAPE                      "Videoscape"        /* UPnP Specific */

#define NAV_DEFUALT_VIDEOSCAPE_DEVICE_VERSION           1                           /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_VSOAPI                 "VSOAPIDevice"            /* UPnP Specific */

#define NAV_DEFUALT_DEVICE_TYPE                         "MediaServer"        /* UPnP Specific */

#define NAV_DEFUALT_MEDIASHARE_DEVICE_VERSION                       1                 /* UPnP Specific */

#define NAV_DEFUALT_MRDVR_DEVICE_VERSION                          2                 /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_CDS                    "ContentDirectory"   /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_SRS                    "ScheduledRecording" /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_MEDIASHARE_METADATA    "X_TVersity_Metadata" /* Vendor Specific */

#define NAV_DEFAULT_DEVICE_MODEL_NAME                   "Yes Streamer"

#define NAV_DEFAULT_DEVICE_MODEL_NAME_EX                "Yes Media Share"

#define NAV_DEFUALT_USER_AGENT                          "NDS-Fusion-OS/1.0 UPnP/1.1 YES HD PVR BCM7401-123456"

#define NAV_DEFUALT_ACCEPT_LANGUAGE                     "English"

#define NAV_DEFUALT_SEARCH_TARGET                       "urn:schemas-upnp-org:device:MediaServer:all"  /* UPnP Specific */

#define NAV_DEFUALT_DVER1_SEARCH_TARGET                 "urn:schemas-upnp-org:device:MediaServer:1" /*CQ01461654*/

#define NAV_DEFUALT_DVER2_SEARCH_TARGET                 "urn:schemas-upnp-org:device:MediaServer:2" /*CQ01461654*/

#define NAV_DEFUALT_MEDIAGATEWAY_SEARCH_TARGET          "urn:schemas-upnp-org:device:EvolutionMediaGateway:2"

#define NAV_DEFAULT_VIDEOSCAPE_SEARCH_TARGET            "urn:schemas-cisco-com:device:Videoscape:1"

#define NAV_SEARCH_TARGET_RENDERER                      "urn:schemas-upnp-org:device:MediaRenderer:all"  /* UPnP Specific */

#define NAV_DEFUALT_DISCOVERY_CRITERIA                  (1)     /* DMS */

#define NAV_DEFUALT_NUMBER_OF_DEVICE_FILTERS            (1)

#define NAV_DEFUALT_DISCOVERY_TIMEOUT                   (5)     /* in seconds */

#define NAV_DISCOVERY_TIMEOUT_MARGIN                    (1)     /* in seconds */
#define NAV_DELAY_TO_VERIFY_TIMEOUT                     (60000) /* 1 min*/

#define NAV_DEFUALT_ADVERTISEMENT_TIMEOUT               (1800)  /* in seconds */

#define NAV_DEFUALT_BLOCK_ADVERTISEMENT_FLAG            (0)     /* if set blocks advertisement if navigator client is server */

#define NAV_DEFAULT_BLOCK_DEVICE_UPDATE_NOTIFICATIONS   (0)     /* if set stops device update notifications */

#define NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS            (10)

#define NAV_MAX_SIMULTANEOUS_SETOBJECT_REQUESTS        (10)

#define SET_PARAMETER_PARAM_COUNT                       (2)     /* Set Parameter action params count*/

#define SET_OBJECT_VALUE_COUNT                       (3)     /* Set Parameter action params count*/

#define NAV_MAX_SEARCH_SESSIONS                         (3)     /* Maximum Search Sessions */

#define NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS            (10)

#define NAV_MAX_USER_AGENT_LEN                          (256)   /* CQ1256712: Maximum UA String length */

#define NAV_NUMBER_OF_TICS_PER_SECOND                   (100)   /* CQ1299404: Number of RTC tics per second */

#define NAV_MAX_COPY_STR_LEN                            (255)

/*Navigator String Typecast*/
#define NAV_STR(X)    ((NAV_UBYTE *)(X))

/*Navigator Internal Strings */

#define NAV_ID_STR                          "id"

#define NAV_RES_STR                         "res"

#define NAV_ITEM_STR                        "item"

#define NAV_SIZE_STR                        "size"

#define NAV_RESULT_STR                      "Result"

#define NAV_REF_ID_STR                      "ref_id"

#define NAV_SERVICE_STR                     "service"

#define NAV_BITRATE_STR                     "bitrate"

#define NAV_EXPLICIT_STR                    "explicit"

#define NAV_DURATION_STR                    "duration"

#define NAV_URL_BASE_STR                    "URLBase"

#define NAV_CONTAINER_STR                   "container"

#define NAV_UPDATE_ID_STR                   "UpdateID"

#define NAV_CHILD_CNT_STR                   "childCount"

#define NAV_PARENT_ID_STR                   "parentID"

#define NAV_SEARCHABLE_STR                  "searchable"

#define NAV_RESTRICTED_STR                  "restricted"

#define NAV_RESOLUTION_STR                  "resolution"

#define NAV_SERVICE_ID_STR                  "serviceId"

#define NAV_CONTROL_URL_STR                 "controlURL"

#define NAV_SERVICE_LIST_STR                "serviceList"

#define NAV_SERVICE_TYPE_STR                "serviceType"

#define NAV_MANUFACTURER_STR                "manufacturer"

#define NAV_TOTAL_MATCHES_STR               "TotalMatches"

#define NAV_HTTP_PROTOCOL_STR               "http"

#define NAV_EVENT_SUB_URL_STR               "eventSubURL"

#define NAV_LAST_POSITION_STR               "lastPosition"

#define NAV_PROTOCOL_INFO_STR               "protocolInfo"

#define NAV_LAST_TIME_POS_STR               "lastTimePosition"

#define NAV_NUMBER_RETURNED_STR             "NumberReturned"

#define NAV_LAST_POS_MOST_RECENT_STR        "lastPositionMostRecent"

#define NAV_LAST_TIME_POS_MOST_RECENT_STR   "lastTimePositionMostRecent"


/*Navigator defined UPNP Specific error codes (Ref:upnp.h)*/
#define NAV_EC_SUCCESS                      (0)
#define NAV_EC_INVALID_HANDLE               (-100)
#define NAV_EC_INVALID_PARAM                (-101)
#define NAV_EC_OUTOF_HANDLE                 (-102)
#define NAV_EC_OUTOF_CONTEXT                (-103)
#define NAV_EC_OUTOF_MEMORY                 (-104)
#define NAV_EC_INIT                         (-105)
#define NAV_EC_BUFFER_TOO_SMALL             (-106)
#define NAV_EC_INVALID_DESC                 (-107)
#define NAV_EC_INVALID_URL                  (-108)
#define NAV_EC_INVALID_SID                  (-109)
#define NAV_EC_INVALID_DEVICE               (-110)
#define NAV_EC_INVALID_SERVICE              (-111)
#define NAV_EC_BAD_RESPONSE                 (-113)
#define NAV_EC_BAD_REQUEST                  (-114)
#define NAV_EC_INVALID_ACTION               (-115)
#define NAV_EC_FINISH                       (-116)
#define NAV_EC_INIT_FAILED                  (-117)
#define NAV_EC_URL_TOO_BIG                  (-118)
#define NAV_EC_BAD_HTTPMSG                  (-119)
#define NAV_EC_ALREADY_REGISTERED           (-120)
#define NAV_EC_INVALID_INTERFACE            (-121)
#define NAV_EC_NETWORK_ERROR                (-200)
#define NAV_EC_SOCKET_WRITE                 (-201)
#define NAV_EC_SOCKET_READ                  (-202)
#define NAV_EC_SOCKET_BIND                  (-203)
#define NAV_EC_SOCKET_CONNECT               (-204)
#define NAV_EC_OUTOF_SOCKET                 (-205)
#define NAV_EC_LISTEN                       (-206)
#define NAV_EC_TIMEDOUT                     (-207)
#define NAV_EC_SOCKET_ERROR	                (-208)
#define NAV_EC_FILE_WRITE_ERROR             (-209)
#define NAV_EC_CANCELED                     (-210)
#define NAV_EC_EVENT_PROTOCOL               (-300)
#define NAV_EC_SUBSCRIBE_UNACCEPTED         (-301)
#define NAV_EC_UNSUBSCRIBE_UNACCEPTED       (-302)
#define NAV_EC_NOTIFY_UNACCEPTED            (-303)
#define NAV_EC_INVALID_ARGUMENT             (-501)
#define NAV_EC_FILE_NOT_FOUND               (-502)
#define NAV_EC_FILE_READ_ERROR              (-503)
#define NAV_EC_EXT_NOT_XML                  (-504)
#define NAV_EC_NO_WEB_SERVER                (-505)
#define NAV_EC_OUTOF_BOUNDS	                (-506)
#define NAV_EC_NOT_FOUND	                (-507)
#define NAV_EC_INTERNAL_ERROR               (-911)
#define NAV_SOAP_EC_INVALID_ACTION          (401)
#define NAV_SOAP_EC_INVALID_ARGS            (402)
#define NAV_SOAP_EC_OUT_OF_SYNC             (403)
#define NAV_SOAP_EC_INVALID_VAR             (404)
#define NAV_SOAP_EC_ACTION_FAILED           (501)


/*!
  *  Navigator - Payload types for the Nav task  */

typedef enum _NAV_INT_payload_type_
{
    NAV_INT_PAYLOAD_TYPE_INVALID,
    NAV_INT_PAYLOAD_TYPE_IP_STATUS,
    NAV_INT_PAYLOAD_TYPE_CREATE_DISC_SESSION,
    NAV_INT_PAYLOAD_TYPE_START_DEVICE_DISCOVERY,
    NAV_INT_PAYLOAD_TYPE_STOP_DEVICE_DISCOVERY,
    NAV_INT_PAYLOAD_TYPE_GET_SESSION_PROPERTIES,
    NAV_INT_PAYLOAD_TYPE_CREATE_BROWSE_SESSION,
    NAV_INT_PAYLOAD_TYPE_BROWSE,
    NAV_INT_PAYLOAD_TYPE_DESTROY,
    NAV_INT_PAYLOAD_TYPE_BROWSE_DESTROY_SESSION,
    NAV_INT_PAYLOAD_TYPE_SET_LVP_AT_SERVER,
    NAV_INT_PAYLOAD_TYPE_SEARCH,
    NAV_INT_PAYLOAD_TYPE_SET_PARAMETER,
    /*CQ1256712: New events for Navigator on SSM_UPNP */
    NAV_INT_PAYLOAD_DISCOVERY_CB_EVENT,
    NAV_INT_PAYLOAD_DISCOVERY_ADD_SERVICE_EVENT,
    NAV_INT_PAYLOAD_BROWSE_CB_EVENT,
    NAV_INT_PAYLOAD_PLAYLIST_SEARCH_CB_EVENT,
    NAV_INT_PAYLOAD_SEARCH_CB_EVENT,
    NAV_INT_PAYLOAD_TYPE_DEVICE_DISCOVERY_TIMEOUT,
    NAV_INT_PAYLOAD_TYPE_CREATE_STREAM_OBJECT,		/*CQ1477913 : RootContainerBrowse*/
    NAV_INT_PAYLOAD_TYPE_INVOKE_STREAM_OBJECT,
    NAV_INT_PAYLOAD_TYPE_DESTROY_STREAM_OBJECT,
    NAV_INT_PAYLOAD_TYPE_DEV_AUTHENTICATION,
    /*Event for SRS client*/
    NAV_INT_PAYLOAD_TYPE_HANDLE_SRS_REQUEST,
    /*Event for CDS client*/
    NAV_INT_PAYLOAD_TYPE_HANDLE_CDS_REQUEST,
    NAV_INT_PAYLOAD_TYPE_DEVICE_DISCOVERY_RESCAN
}NAV_INT_PAYLOAD_TYPE;

typedef struct _nav_param_last_viewed_position
{
   NAV_ULONG            lvp;                                      /* Last viewed position */
   NAV_UBYTE            object_id[NAV_MAX_STR_LEN];               /* DIDL-Lite */
   NAV_ULONG            x_md_service_handle;                      /* UPNP: X_METADATA service handle */
   NAV_ULONG            cds_service_handle;                      /* UPNP: CDS Service Handle */
   NAV_USER_COOKIE      user_ctx;
   NAV_ULONG            client_handle;                            /* upnp client handle */
}NAV_PARAM_LAST_VIEWED_POSITION;


typedef struct _nav_set_param_payload
{
    NAV_OPERATION_HANDLE       session_handle;
    NAV_SET_PARAMETER              set_param_info;
    NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback;
    NAV_USER_COOKIE            user_ctx;
}NAV_SET_PARAM_PAYLOAD;

typedef struct set_object_handler
{
    NAV_SET_PARAMETER_TYPE obj_type;
    NAV_API_STATUS (* handler)(NAV_INT_PAYLOAD_TYPE type,void *pParam, void *ret_handle);
}SET_OBJECT_HANDLER;

typedef union _nav_parameter
{
   NAV_PARAM_LAST_VIEWED_POSITION  last_viewed_position;

}NAV_PARAMETER;

/* Set Parameter action params*/
typedef struct set_parameter_params
{
    NAV_UBYTE     param_name[SET_PARAMETER_PARAM_COUNT][NAV_MAX_STR_LEN];
    NAV_UBYTE     param_value[SET_PARAMETER_PARAM_COUNT][NAV_MAX_STR_LEN];
}SET_PARAMETER_PARAMS;

/* Set Parameter action params*/
typedef struct set_object_params
{
    NAV_UBYTE     param_name[SET_OBJECT_VALUE_COUNT][NAV_MAX_STR_LEN];
    NAV_UBYTE     param_value[SET_OBJECT_VALUE_COUNT][NAV_MAX_STR_LEN];
}SET_OBJECT_PARAMS;


typedef struct filter_type_string
{
    NAV_PARAM_FILTER_TYPE filter_type;
    NAV_UBYTE             filter_type_string_value[MAX_LEN_OF_FILTER_TYPE_STR];
}FILTER_TYPE_STRING;

/*!
  *  Navigator - Sync return payload for the Nav task  */

typedef struct
{
    NAV_API_STATUS status;
    void *handle;
} NAV_PL_SYNC_RETURN;

/*!
  *  Navigator - Nav task event handler prototype declaration  */

typedef NAV_API_STATUS (*NAV_INT_EventHandler) (NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,void *ret_handle);


/*!
  *  Navigator - Nav task internal payload declaration  */

typedef struct _nav_int_payload_
{
    NAV_INT_PAYLOAD_TYPE type;
    void* pHandler_param;
    NAV_INT_EventHandler handler;
}NAV_INT_PAYLOAD;

/*CQ01461654*/
typedef enum _navigator_operation_state
{
    NAV_STATE_INVALID,
    NAV_STATE_INITIALIZED,
    NAV_STATE_STOPPED,
    NAV_STATE_RUNNING,
    NAV_STATE_MAX
}NAVIGATOR_OPERATION_STATE;

/*****************************************************************************
 *  Function Name : NAV_IsNavigationAllowed
 ****************************************************************************/
/*!
 *  \brief     This function verifies whether low-level stack layers are initialized
 *             or not and then returns corresponding status value to the caller.
 *
 *             Ref: Caller uses this information and decides to either initiate
 *                  with Navigator Operations or stop initiation.
 *                  Possible Operations are:
 *                      Discovery, Browse, Search and Playlist Search
 *
 *  \param [in]  None
 *
 *  \return     NAV_TRUE:  Navigator Operations are allowed
 *              NAV_FALSE: Navigator Operations are not allowed
 *
 *****************************************************************************/
NAV_BOOL NAV_IsNavigationAllowed(void);

/*****************************************************************************
 *  Function Name : NAV_IsClientRegistered
 ****************************************************************************/
/*!
 *  \brief
 *
 *  \param [in]
 *
 *  \return
 *
 *
 *****************************************************************************/
NAV_BOOL NAV_IsClientRegistered(NAV_PARTIAL_DEVICE_INFO *pdevice_info);

OS_EVENT * NAV_GetDiscoverySyncSemaphore(void);

OS_EVENT * NAV_GetBrowseActionSyncSemaphore(void);

OS_EVENT * NAV_GetSearchActionSyncSemaphore(void);

/*CQ01461654*/
void NAV_UpdateNavigatorState(NAVIGATOR_OPERATION_STATE curr_state);

NAVIGATOR_OPERATION_STATE NAV_GetNavigatorState(void);

NAV_BOOL NAV_IsNavigatorRunning(void);

#endif

