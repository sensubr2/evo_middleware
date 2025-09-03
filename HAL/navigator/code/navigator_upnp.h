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
 *  File Name           :  navigator_upnp.h
 *  Author                :   Chandrashekar D kadlajji
 *  Originated          :
 *
 *  Description         : This contains the Discovery manager implementations of the Navigator module.
 *
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/


#ifndef NAV_UPNP_H_INCLUDED
#define NAV_UPNP_H_INCLUDED

/* UPNP Service action names */
#define NAV_UPNP_ACTION_BROWSE_STRING   "u:Browse"
#define NAV_UPNP_ACTION_SEARCH_STRING   "u:Search"
#define NAV_UPNP_ACTION_SET_LVP         "u:SetLastTimePosition"
#define NAV_UPNP_ACTION_SET_OBJECT_VAL         "u:UpdateObject"
#define NAV_UPNP_ACTION_CREATE_RECORD_SCHEDULE  "u:CreateRecordSchedule"
#define NAV_UPNP_ACTION_DELETE_RECORD_SCHEDULE  "u:DeleteRecordSchedule"
#define NAV_UPNP_ACTION_DESTROY_OBJECT          "u:DestroyObject"
#define NAV_UPNP_ACTION_NDS_DESTROY_OBJECT      "u:X_NDS_DestroyObject"

/* Function Pointer definition for Event Handlers */
typedef NAV_INT32 (*FUNCPTR_EVENT_HANDER)( NAV_INT_PAYLOAD_TYPE payload_type,
                                           void* pHandler_param );

/* Data structure for mapping event types to corresponding event handlers */
typedef enum _service_event_type
{
    NAV_EVENT_TYPE_INVALID,
    NAV_DISCOVERY_ADVERTISEMENT_BYEBYE,
    NAV_DISCOVERY_ADVERTISEMENT_ALIVE,
    NAV_DISCOVERY_ADD_SERVICE,

    NAV_BROWSE_CONTROL_ACTION_COMPLETE,

    NAV_SEARCH_CONTROL_ACTION_COMPLETE,
    NAV_SETOBJECT_CONTROL_ACTION_COMPLETE,
    NAV_CREATE_RECORD_SCHEDULE_ACTION_COMPLETE,
    NAV_DELETE_RECORD_SCHEDULE_ACTION_COMPLETE,
    NAV_DESTROY_OBJECT_ACTION_COMPLETE
}NAV_SERVICE_EVENT_TYPE;

typedef struct eventhndlr_map
{
    NAV_SERVICE_EVENT_TYPE  event_type;
    FUNCPTR_EVENT_HANDER    p_event_hndlr;
} EVENTHNDLR_MAP;
/*RC: rename appln_type to 'device_type' & 'p_start_payload' as 'p_payload'*/
typedef struct _start_discovery_opr_status
{
	NAV_DISCOVERY_START_PL *p_start_payload;
	NAV_DISC_SESSION  *p_session ;
	NAV_DEVICE_MONITORED appln_type;
	NAV_INT32 opr_error_code;
}NAV_DISCOVERY_OPR_HDLR;

typedef struct _start_discovery_rescan_opr_status
{
    NAV_DISCOVERY_RESCAN_PL *p_start_payload;
    NAV_DISC_SESSION  *p_session ;
    NAV_DEVICE_MONITORED appln_type;
    NAV_INT32 opr_error_code;
}NAV_DISCOVERY_RESCAN_OPR_HDLR;
/*CQ01461654*/
typedef struct _device_description_cb_cookie
{
    NAV_OPERATION_HANDLE session_id;
    NAV_UBYTE  device_udn[NAV_MAX_UDN_LEN];
}NAV_DEVICE_DESC_COOKIE;

typedef struct _navigator_action_result_datatype_obj_handle
{
    NAV_ULONG response_handle;
    SYSTEMUTIL_XML_Document_t action_result;
}NAV_ACTION_RESULT_FORMAT_TYPE_OBJECT_HANDLE;

typedef struct _navigator_action_result_format_data
{
    NAV_ACTION_RESULT_FORMAT result_type;

    union _action_result_format_data_structure
    {
        NAV_ACTION_RESULT_FORMAT_TYPE_OBJECT_HANDLE  obj_handle_format;
    }result_data;
}NAV_ACTION_RESULT_FORMAT_DATA;

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UPnPDiscoveryHandler
 *
 ******************************************************************************/
/*!
 *     \brief This is the handler function used to start the Navigator device discovery.
 *              This also invokes the callback function for this session at the end of the operation.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_UPnPDiscoveryHandler(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UpnpUnint
 *
 ******************************************************************************/
/*!
 *     \brief This is the UPNP hander for unit session function .
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_UpnpUnint(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

/******************************************************************************
 *
 *  Function Name : NAV_SOAP_UpnpCallBack
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the UPnP call back function for browse response. This is
 *              called in the UPNP task context.
 *
 *  \return   : None
 ******************************************************************************/
void NAV_SOAP_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                            NAV_OPERATION_HANDLE service_handle,
                            NAV_ULONG cookie,
                            SYSTEM_STATUS ret_status,
                            int32_t error_code,
                            const char* error_text,
                            SYSTEMUTIL_XML_Document_t action_result );/*CQ1256712*/

/*******************************************************************************
 *
 *  Function Name : NAV_SOAP_Playlist_UpnpCallBack
 *
 *******************************************************************************/
/*!
 *  \brief    :This is a callback function from UPnP for playlist use-case
 *
 *******************************************************************************/
NAV_INT32 NAV_SOAP_Playlist_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                          NAV_OPERATION_HANDLE service_handle,
                                          NAV_ULONG cookie,
                                          SYSTEM_STATUS ret_status,
                                          int32_t error_code,
                                          const char* error_text,
                                          SYSTEMUTIL_XML_Document_t action_result );/*CQ1256712*/

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_UpnpCallBack
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *******************************************************************************/
void NAV_SEARCHMGR_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                 NAV_OPERATION_HANDLE service_handle,
                                 NAV_ULONG cookie,
                                 SYSTEM_STATUS ret_status,
                                 int32_t error_code,
                                 const char* error_text,
                                 SYSTEMUTIL_XML_Document_t action_result );/*CQ1256712*/

/*******************************************************************************
*
*  Function Name : NAV_SOAP_Playlist_ProcessUpnpResponse
*
*******************************************************************************/
/*!
*  \brief    :This function processes the response received for particular
*             playlist request
*
*  \param[in]: payload_type *  - Type of payload
*  \param[in]: pHandler_param  - Payload sent by upnp callback function
*
*   \return Other  NAV_STATUS_NOT_OK value if an error occured.
*   \return           NAV_STATUS_INVALID_PARAMS, invalid parameters
*   \return         NAV_STATUS_NOT_OK - if success
*
*******************************************************************************/
NAV_API_STATUS NAV_SOAP_Playlist_ProcessUpnpResponse(NAV_INT_PAYLOAD_TYPE payload_type,
                                                void* pHandler_param, void *ret_handle);


/*******************************************************************************
*
*  Function Name : NAV_DISCOVERYMGR_GetDevFilters
*
*******************************************************************************/
/*!
*  \brief    :This function takes parameter bag and returns device type currently
*             being monitored
*
*  \param[in]: parmbag  - discovery parameter bag
*
*   \return : type of devices currently monitored
*
*******************************************************************************/

NAV_DEVICE_MONITORED NAV_DISCOVERYMGR_GetDevFilters(PARAMBAG_PARAMETER_BAG parmbag);

/*******************************************************************************
*
*  Function Name : NAV_SetObjValue
*
*******************************************************************************/
/*!
*  \brief    :This function takes parameter bag and returns device type currently
*             being monitored
*
*  \param[in]: parmbag  - discovery parameter bag
*
*   \return : type of devices currently monitored
*
*******************************************************************************/
NAV_API_STATUS NAV_SetObjValue(NAV_OPERATION_HANDLE       session_handle,
                                NAV_SET_PARAMETER *set_param_info,
                                NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                NAV_USER_COOKIE            user_ctx);

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetControlPointHandle
 *
 ******************************************************************************/
/*!
 *  \brief  This function returns Control Point handle created for Discovery operation
 *
 ******************************************************************************/
NAV_OPERATION_HANDLE NAV_DISCOVERYMGR_GetControlPointHandle(NAV_DEVICE_MONITORED monitor_mode);/*CQ1461654*/

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_SetControlPointHandle
 *
 ******************************************************************************/
/*!
 *  \brief  This function updates the ControlPoint param handle managed at Navigator
 *
 ******************************************************************************/
void NAV_DISCOVERYMGR_SetControlPointHandle(NAV_OPERATION_HANDLE cp_handle, NAV_DEVICE_MONITORED monitor_mode);/*CQ1461654*/
#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
/*CQ1477913 : RootContainerBrowse*/
/******************************************************************************
 *
 *  Function Name : NAV_SOAP_UpnpCallBack
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the UPnP call back function for browse response. This is
 *              called in the UPNP task context.
 *
 *  \return   : None
 ******************************************************************************/
void NAV_StreamObj_SOAP_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                            NAV_OPERATION_HANDLE service_handle,
                            NAV_ULONG cookie,
                            SYSTEM_STATUS ret_status,
                            int32_t error_code,
                            const char* error_text,
                            SYSTEMUTIL_XML_Document_t action_result );/*CQ1256712*/
#endif

/*ULive01723356*/
NAV_ACTION_RESULT_FORMAT NAV_ACTION_GetResultFormat(PARAMBAG_PARAMETER_BAG pbag_handle);
NAV_API_STATUS NAV_ACTION_SetResultFormatToObjHandle(PARAMBAG_PARAMETER_BAG pbag_handle);
NAV_API_STATUS NAV_DISCOVERYMGR_UPnPRescanHandler(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr);
#endif
