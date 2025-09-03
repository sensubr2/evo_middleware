/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH CORE
*  Task/Module Name    : Navigator
*  File Name               :  navigator_discovery_mgr.h
*  Author                   :   Chandrashekar D kadlajji
*  Originated              :
*
*  Description         : This contains the includes of  Discovery manager implementations of the
*                             Navigator module.
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef NAV_DISCMGR_H_INCLUDED
#define NAV_DISCMGR_H_INCLUDED

#define NAV_MAX_DEVICE_SEARCH_TIMEOUT 5

#ifdef NAV_PROJ_MAX_MRDVR_DEVICES
#define NAV_MAX_MRDVR_DEVICES (NAV_PROJ_MAX_MRDVR_DEVICES)
#else
#define NAV_MAX_MRDVR_DEVICES        10
#endif

#ifdef NAV_PROJ_MAX_MEDIASHARE_DEVICES
#define NAV_MAX_MEDIASHARE_DEVICES (NAV_PROJ_MAX_MEDIASHARE_DEVICES)
#else
#define NAV_MAX_MEDIASHARE_DEVICES   15
#endif

/* ULive01723836 Start */
#ifdef NAV_ENABLE_MEDIACENTER_CHANGES
#define NAV_MAX_MEDIACENTER_DEVICES        10
#endif
/* ULive01723836 End */
/*! type defs*/
/*! @brief Handle to a upnp handle given to Navigator */
/*CQ1256712*/
typedef NAV_ULONG  NAV_UPNP_INSTANCE;

/*! @brief Handle to discovery manager session of the Navigator */
typedef NAV_ULONG NAV_DISCMGR_SESSION_INSTANCE;

typedef NAV_API_STATUS (*DiscStartAuthenticationHdlr) (NAV_UBYTE *ip_address, NAV_USHORT port_num, NAV_UBYTE *udn, NAV_ULONG cookie);

typedef NAV_API_STATUS (*DiscStopAuthenticationHdlr) (NAV_UBYTE *udn);

/*! @brief discovery session states */
typedef enum nav_discovery_state
{
  NAV_DISC_REQUEST_SENT,
  NAV_DEV_UPDATE_DEVICE_ADDED,
  NAV_DEV_UPDATE_DEVICE_REMOVED,
  NAV_DEV_UPDATE_NOTIFICATION_SENT_TO_APP,
  NAV_TIMOEUT_NOTIFICATIN_RECEIVED,
  NAV_DEV_DESCRIPTION_REQUEST_SENT,
  NAV_DEV_DESCRIPTION_PARSING,
  NAV_DISC_RESCAN_SENT,
  NAV_DISC_INVALID_STATE
}NAV_DISCOVERY_STATE;

/* Global Device List */
typedef struct _nav_global_device_list
{
    NAV_STRING_DATA          search_target;
    NAV_USHORT               number_device_filters;
    NAV_STRING_DATA *        device_filter;
    NAV_USHORT               device_count;
    NAV_USHORT               dlna_device_list_indx;
    NAV_USHORT               reference_count;  /* indicates the number of applications referring this list */
    PARAMBAG_PARAMETER_BAG   session_parameters;

}NAV_GLOBAL_DEVICE_LIST;

/*Navigator discovery client call backs*/
typedef struct _nav_disc_client_callbacks
{
    NAV_DeviceDiscoveryCallBackFn               discovery_callback;
    NAV_GetSessionPropertiesCallBackFn         getsessionproperties_callback;
}NAV_DISC_CLIENT_CALLBACKS;

/* Discovery session info*/
typedef struct _nav_disc_session
{
   NAV_DISCMGR_SESSION_INSTANCE  session_id;                    /* Unique number given to application */
   NAV_BOOL                      in_use;             /* status of the session */
   PARAMBAG_PARAMETER_BAG        session_parameters;    /* Search criteria for this session  This actually contains the parameter bag id*/
   NAV_USHORT                    global_dev_list_indx[2]; /*This has two members indicating there may be two list one for server and other for renderer*/
   NAV_UPNP_INSTANCE             upnp_instance; /* upnp instance */
   NAV_DISC_CLIENT_CALLBACKS     client_callbacks; /*Call back function of the clients*/
   NAV_DISCOVERY_STATE           current_state;
   NAV_USER_COOKIE               user_ctx;
   NAV_TMR_HDL                   *tmr_hdl;
   NAV_DEVICE_MONITORED          monitor_mode;
   NAV_BOOL                      observer;
}NAV_DISC_SESSION;

/* Navigator internal payload for start discovery*/
typedef struct  _nav_discovery_start_param
{
   NAV_OPERATION_HANDLE                  discovery_handle;
   PARAMBAG_PARAMETER_BAG             param_bag;
   NAV_DeviceDiscoveryCallBackFn         discovery_callback;
}NAV_DISCOVERY_START_PL;

/* Navigator internal payload for Rescan discovery*/
typedef struct  _nav_discovery_rescan_param
{
   NAV_OPERATION_HANDLE                  discovery_handle;
}NAV_DISCOVERY_RESCAN_PL;

/* Navigator internal payload for create session response*/
typedef struct  _nav_discovery_create_session_resp
{
   NAV_DISCMGR_SESSION_INSTANCE  sess_hdl;
}NAV_DISCOVERY_CREATE_SESSION_RESP;


/* Navigator internal payload for Get session properties*/
typedef struct _nav_discovery_getsessionproperties_param
{
    NAV_DISC_SESSION *                              session_handle;
    NAV_SESSION_PROPERTY                         *properties;
    NAV_USHORT                                           num_properties_requested;
    NAV_GetSessionPropertiesCallBackFn         getsessionprop_callback;
    NAV_USER_COOKIE                            user_ctx;
}NAV_DISCOVERY_GETSESSIONPROPERTIES_PL;


/* Navigator internal payload for Get session properties response*/
/*CQ1256712: Discovery Service description message response entry */
typedef struct _service_description_entry
{
    NAV_OPERATION_HANDLE session_id;
    NAV_OPERATION_HANDLE service_handle;
    NAV_UBYTE            service_type[NAV_MAX_UDN_LEN];
    NAV_UBYTE            device_udn[NAV_MAX_UDN_LEN];
}NAV_DISCOVERY_SERVICE_DESCRIPTION;

/* Navigator internal payload for create session response*/
typedef struct  _nav_observer_info
{
   NAV_BOOL  in_use;                          /* status of the session */
   NAV_ObserverCallBackFn  observ_cb;
}NAV_OBSERVER_INFO;

typedef enum _disc_device_info_fetch
{
	DEV_INFO_INDEX_0,
	DEV_INFO_INDEX_1,
	DEV_INFO_INDEX_2,
	DEV_INFO_INDEX_3,
    DEV_INFO_INDEX_4 /*CQ01482617*/
}NAV_DISC_DEV_INFO_INDEX;

typedef struct _stop_discovery_hdlr
{
    NAV_DISC_SESSION  * p_session;
    NAV_BOOL observer_flag;
    NAV_DEVICE_MONITORED device_monitored;
}NAV_STOP_DISCOVERY_HDLR;

typedef struct _disc_property_session
{
	NAV_SESSION_PROPERTY *prop_session_list;
	NAV_USHORT prop_req_count;
	NAV_SESSION_PROPERTY *prop_session;
	NAV_GetSessionPropertiesCallBackFn GetParmeterCB;
	NAV_USER_COOKIE user_ctx;
}NAV_DISC_PROP_SESSION;

typedef struct _get_session_prop_opr_hdlr
{
	NAV_DISC_SESSION *p_session;
    NAV_DISC_PROP_SESSION *p_prop_session;
}NAV_DISC_DEVICE_INFO_HDLR;

typedef enum _get_device_info_type
{
	INFO_BY_DEVICE_NUMBER,
	INFO_BY_DEVICE_UDN
}NAV_GET_DEVICE_INFO_TYPE;

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StartDiscovery
 *
 ******************************************************************************/
 /*!
 *     \brief This is the function used to start the Navigator device discovery.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_StartDiscovery ( NAV_IN_OUT NAV_OPERATION_HANDLE *discovery_handle,
                           NAV_IN        PARAMBAG_PARAMETER_BAG param_bag,
                           NAV_IN        NAV_DeviceDiscoveryCallBackFn discovery_callback);

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StartSearch
 *
 ******************************************************************************/
 /*!
 *     \brief This is the function used to stop the Navigator device discovery.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_StopDiscovery ( NAV_IN NAV_OPERATION_HANDLE discovery_handle,
                                                NAV_IN NAV_BOOL disc_stop_flag);

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionProperties
 *
 ******************************************************************************/
 /*!
 *     \brief This is the function used to get the properties of a given session.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
   NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionProperties
                                                               (NAV_IN         NAV_OPERATION_HANDLE  session_handle,
                                                                NAV_IN_OUT  NAV_SESSION_PROPERTY *properties,
                                                                NAV_IN          NAV_USHORT num_properties_requesed,
                                                                NAV_IN          NAV_GetSessionPropertiesCallBackFn GetParmeter_Callback,
                                                                NAV_IN          NAV_USER_COOKIE user_ctx);

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_InvokeCallback
 *
 ******************************************************************************/
 /*!
 *     \brief This function invokes the callbacks of a given session and its details.
 *
 *
 *      \return  Returns void
 ******************************************************************************/
void  NAV_DISCOVERYMGR_InvokeCallback(NAV_DISC_SESSION  *sess_hdl,
                                         NAV_ULONG device_number,
                                         NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                                         NAV_API_TYPE api_type,
                                         NAV_USHORT upnp_error_code);

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ChechForDeviceFilterMatch
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to check if the device filters in the parambag are matching the
 *              filetrs of the global device list.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If all the device filters are matching
 *                           2. NAV_STATUS_NOT_OK - If there is a mismatch in device filter.
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_IsSearchTargetConfigured(PARAMBAG_PARAMETER_BAG sess_param_bag,NAV_UBYTE *search_target,NAV_USHORT *pindex);


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ClearGlobalDevList
 *
 ******************************************************************************/
 /*!
 *     \brief This function clears the global device lis that was used by the session given the index.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If all the device filters are matching
 *                           2. NAV_STATUS_NOT_OK - If there is a mismatch in device filter.
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_ClearGlobalDevList(NAV_USHORT global_dev_index);


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount
 *
 ******************************************************************************/
/*!
 *     \brief This function reduces the reference count of the global device list that was used 
 *       by the session given the index.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesfull
 *                           2. NAV_STATUS_NOT_OK    - if fails
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount(NAV_USHORT global_dev_index);


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ChechIfSessionInUse
 *
 ******************************************************************************/
 /*!
 *     \brief This function checks if the session is in use or already terminated.  .
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_FALSE - If sesion invalid
 *                           2. NAV_TRUE    - if session is in use
 *
 ******************************************************************************/
NAV_BOOL NAV_DISCOVERYMGR_ChechIfSessionInUse(NAV_DISC_SESSION *session_id);

  /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByHandle
 *
 ******************************************************************************/
 /*!
 *     \brief This function decodes the session handle passed and returns the address of
 *              the session slot alloted.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/
 NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByHandle(NAV_IN NAV_OPERATION_HANDLE discovery_session_handle,
                                                       NAV_IN_OUT NAV_DISC_SESSION **sess_hdl);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByTmrHandle
 *
 ******************************************************************************/
 /*!
 *     \brief This function used to get the session hadl given the timer handle.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If able to get the timer handle
 *                           2. NAV_STATUS_NOT_OK - If unable to get the timer handle
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByTmrHandle(NAV_IN NAV_TMR_HDL   tmr_hdl,
                                                        NAV_IN_OUT NAV_DISC_SESSION **sess_hdl);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UpdateSearchTarget
 *
 ******************************************************************************/
 /*!
 *     \brief This function updates the search target for the session id proovided.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesfull
 *                           2. NAV_STATUS_NOT_OK    - if fails
 *
 ******************************************************************************/
NAV_API_STATUS  NAV_DISCOVERYMGR_UpdateSearchTarget(NAV_DISC_SESSION  *sess_hdl,
                                                                                                                     NAV_UBYTE* search_target);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByClntHandle
 *
 ******************************************************************************/
/*!
 *     \brief : This function decodes and returns the discovery session handle
 *
 *     \param[in]:  SSM_UPNP_ClientHdl - UPNP Wrapper Client Handle
 *                  NAV_DISC_SESSION  **- Pointer address of the discovery session
 *
 *     \return :
 *                  NAV_STATUS_OK : On success
 *                  NAV_STATUS_NOT_OK : On failure
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByClntHandle(NAV_OPERATION_HANDLE client_handle,
                                                 NAV_DISC_SESSION **session_handle);/*CQ1256712*/

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByDeviceListIdx
 *
 ******************************************************************************/
/*!
 *     \brief : This function is used to get the session details from session ID
 *
 *     \param[in]:  disc_session_index **- discovery session index
 *                  NAV_DISC_SESSION  **- Pointer address of the discovery session
 *
 *     \return :
 *                  NAV_STATUS_OK : On success
 *                  NAV_STATUS_NOT_OK : On failure
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByDeviceListIdx(NAV_USHORT disc_session_index,
                                                      NAV_DISC_SESSION **p_session);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_AddParambagInfo
 *
 ******************************************************************************/
 /*!
 *     \brief This function updates the parambag info for the session id provided.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesfull
 *                           2. NAV_STATUS_NOT_OK    - if fails
 *
 ******************************************************************************/
NAV_API_STATUS  NAV_DISCOVERYMGR_AddParambagInfo(NAV_DISC_SESSION  *sess_hdl);


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetDiscoveryParambag
 *
 ******************************************************************************/
/*!
 *     \brief This is the function used to start the Navigator device discovery.
 *
 *   \param[in] session_handle - Discovery handle of successfully started discovery
 *                                 session.
 *   \param[out] param_bag  -  Parameter bag containing discovery parameters.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful
 *                           2. NAV_STATUS_NOT_OK - if discovery handle is invalid
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetDiscoveryParambag(NAV_OPERATION_HANDLE session_handle,
                                                     PARAMBAG_PARAMETER_BAG *param_bag);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_SetObserver
 *
 ******************************************************************************/
/*!
 *   \brief This is the function used to set the observer for discovery sessions.
 *
 *  \param[in] discovery_session_handle - Handle to the search session to be closed.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                   1. NAV_STATUS_ASYNC - If succesful and result will be returned asynchronously
 *                   2. NAV_STATUS_NOT_OK - If stop discovery failed.
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_SetObserver(NAV_ObserverCallBackFn ObserverCB,
                                            PARAMBAG_PARAMETER_BAG param_bag );

/******************************************************************************
 *
 *  Function Name : get_max_num_devices
 *
 ******************************************************************************/
/*!
 *     \brief : This function gets the maximum number devices for that session
 *
 *     \param[in]:  NAV_DISC_SESSION  **- Pointer address of the discovery session
 *
 *     \return :
 *                  number of devices for particular session
 ******************************************************************************/
NAV_UBYTE get_max_num_devices(NAV_DISC_SESSION *session_handle);


 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DeInitControlPoint
 *
 ******************************************************************************/
/*!
 *  \brief      This function performs the cleanup operations required to destroy
 *              UPNP CP instance.
 *
 *  \return     None
 *
 ******************************************************************************/
void NAV_DISCOVERYMGR_DeInitControlPoint(NAV_OPERATION_HANDLE cp_handle, NAV_DEVICE_MONITORED monitor_mode);

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetStartAuthenticationHandler
 *
 ******************************************************************************/
/*!
 *  \brief      This function is used to get the start authentiation handler
 *              depending upon the device type.
 *
 *  \return     NAV_API_STATUS
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetStartAuthenticationHandler(NAV_IN NAV_DEVICE  *p_device,
                     NAV_IN_OUT DiscStartAuthenticationHdlr* p_start_auth_hdlr);

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetStopAuthenticationHandler
 *
 ******************************************************************************/
/*!
 *  \brief      This function is used to get the stop authentiation handler
 *              depending upon the device type.
 *
 *  \return     NAV_API_STATUS
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetStopAuthenticationHandler(NAV_IN NAV_DEVICE  *p_device,
                     NAV_IN_OUT DiscStopAuthenticationHdlr* p_stop_auth_hdlr);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DiscoveryRescan
 *
 ******************************************************************************/
/*!
 *  \brief      This function is used to Discovery Rescan.
 *
 *  \return     NAV_API_STATUS
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_DiscoveryRescan (NAV_OPERATION_HANDLE *session_handle);

#endif /* NAV_DISCMGR_H_INCLUDED */


