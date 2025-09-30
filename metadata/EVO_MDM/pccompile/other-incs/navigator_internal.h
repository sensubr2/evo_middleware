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


/*!
  *  Navigator Log declarations */

/* Function name declarations only if debug is enabled */

#if NAV_DEBUG_LEVEL > 0
#define NAV_FUNCTION_NAME                                 nav_function_name
#define NAV_LOG_DECLARE_FUNCTION(function)    char *nav_function_name = function
#else
#define NAV_FUNCTION_NAME
#define NAV_LOG_DECLARE_FUNCTION(function)
#endif

/*! \brief Internal macros to increase readability. */
#define NAV_TRACE_INFO                      NAV_FILE_NAME,NAV_FUNCTION_NAME, NAV_LINE_NUMBER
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

#define NAV_MAX_DISC_SESSIONS                           (6)  /*!< @brief Maximum Discovery Sessions  */

#define NAV_MAX_OBSERVERS                               (6)  /*!< @brief Maximum Discovery Sessions  */

#define NAV_MAX_BROWSE_SESSIONS                         (8)       /*!< @brief Maximum Browse Sessions */

#define NAV_DEFAULT_MAX_DISCOVERY_RESULTS_PER_SESSION   (50) /*!< @brief maximum results in a discovery
                                                                                                                                                         session. */
#define NAV_DEFAULT_MAX_BROWSE_RESULTS_PER_SESSION      (100) /*!< @brief maximum results in an browse session. */

#define MAX_LEN_OF_FILTER_TYPE_STR              (50)

/*!
  *  Navigator - Default values for parameters */

/*CQ1256712*/
#define NAV_DEFUALT_DEVICE_TYPE                         "MediaServer"        /* UPnP Specific */

#define NAV_DEFUALT_DEVICE_VERSION                       "*"                 /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_CDS                    "ContentDirectory"   /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_SRS                    "ScheduledRecording" /* UPnP Specific */

#define NAV_DEFUALT_SERVICE_TYPE_MEDIASHARE_METADATA    "X_TVersity_Metadata" /* Vendor Specific */

#define NAV_DEFAULT_DEVICE_MODEL_NAME                   "Yes Streamer"

#define NAV_DEFAULT_DEVICE_MODEL_NAME_EX                "Yes Media Share"

#define NAV_DEFUALT_USER_AGENT                          "NDS-Fusion-OS/1.0 UPnP/1.1 YES HD PVR BCM7401-123456"

#define NAV_DEFUALT_ACCEPT_LANGUAGE                     "English"

/*CQ1256712: MRDVR_PH1_FIXES*/
#define NAV_DEFUALT_SEARCH_TARGET                       "urn:schemas-upnp-org:device:MediaServer:all"  /* UPnP Specific */

#define NAV_SEARCH_TARGET_RENDERER                      "urn:schemas-upnp-org:device:MediaRenderer:1"  /* UPnP Specific */

#define NAV_DEFUALT_DISCOVERY_CRITERIA                  (1)     /* DMS */

#define NAV_DEFUALT_NUMBER_OF_DEVICE_FILTERS            (1)

#define NAV_DEFUALT_DISCOVERY_TIMEOUT                   (5)     /* in seconds */

#define NAV_DELAY_TO_VERIFY_TIMEOUT                     (60000) /* 1 min*/

#define NAV_DEFUALT_ADVERTISEMENT_TIMEOUT               (1800)  /* in seconds */

#define NAV_DEFUALT_BLOCK_ADVERTISEMENT_FLAG            (0)     /* if set blocks advertisement if navigator client is server */

#define NAV_DEFAULT_BLOCK_DEVICE_UPDATE_NOTIFICATIONS   (0)     /* if set stops device update notifications */

#define NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS            (3)

#define SET_PARAMETER_PARAM_COUNT                       (2)     /* Set Parameter action params count*/


#define NAV_MAX_SEARCH_SESSIONS                         (3)     /* Maximum Search Sessions */

#define NAV_MAX_SIMULTANEOUS_SEARCH_REQUESTS            (9)

#define NAV_MAX_USER_AGENT_LEN                          (256)   /* CQ1256712: Maximum UA String length */

#define NAV_NUMBER_OF_TICS_PER_SECOND                   (100)   /* CQ1256712: Number of RTC tics per second */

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
    NAV_INT_PAYLOAD_TYPE_BROWSE_DESTROY_SESSION,
    NAV_INT_PAYLOAD_TYPE_SET_LVP_AT_SERVER,
    NAV_INT_PAYLOAD_TYPE_SEARCH,
    /*CQ1256712: New events for Navigator on SSM_UPNP */
    NAV_INT_PAYLOAD_DISCOVERY_CB_EVENT,
    NAV_INT_PAYLOAD_DISCOVERY_ADD_SERVICE_EVENT,
    NAV_INT_PAYLOAD_BROWSE_CB_EVENT,
    NAV_INT_PAYLOAD_PLAYLIST_SEARCH_CB_EVENT,
    NAV_INT_PAYLOAD_SEARCH_CB_EVENT

}NAV_INT_PAYLOAD_TYPE;

typedef struct _nav_param_last_viewed_position
{
   NAV_ULONG            lvp;                                      /* Last viewed position */  
   NAV_UBYTE            object_id[NAV_MAX_STR_LEN];               /* DIDL-Lite */
   NAV_ULONG            x_md_service_handle;                      /* UPNP: X_METADATA service handle */
   NAV_USER_COOKIE      user_ctx;
   NAV_ULONG            client_handle;                            /* upnp client handle */  

}NAV_PARAM_LAST_VIEWED_POSITION;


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


/*****************************************************************************
 *  Function Name : NAV_UpdateUPNPStatus
 ****************************************************************************/
/*!
 *  \brief     This function returns/updates the UPNP Status to caller function.
 *
 *  \param [in]  None
 *
 *  \return     NAV_TRUE: UPNP is initialized or started
 *              NAV_FALSE: UPNP Library is not initialized or stopped
 *
 *****************************************************************************/
NAV_BOOL NAV_GetUPNPStatus(void); /*CQ1256712*/

/*****************************************************************************
 *  Function Name : NAV_UpdateUPNPStatus
 ****************************************************************************/
/*!
 *  \brief     This function updates UPNP status notifications (started/stopped.
 *             Status notifications are received from registered UPNP Wrapper
 *             (here SSM_UPNP).
 *
 *  \param [in]  upnp_flag: UPNP started / stopped boolean flag.
 *
 *  \return     None
 *
 *****************************************************************************/
void NAV_UpdateUPNPStatus(NAV_BOOL upnp_flag); /*CQ1256712*/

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
NAV_BOOL NAV_IsNavigationAllowed(void); /*CQ1256712*/

#endif

