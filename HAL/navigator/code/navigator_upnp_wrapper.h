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
 *  Project Name        : NAVIGATOR
 *  Task/Module Name    :
 *  File Name           :
 *  Author              :
 *  Originated          :
 *
 *  Description         :
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef NAV_UPNP_WRAPPER_H_INCLUDED
#define NAV_UPNP_WRAPPER_H_INCLUDED

#include "ssm_upnp.h"
#include "ssm_upnp_client.h"

typedef struct service_action_response
{

  NAV_OPERATION_HANDLE client_handle;
  NAV_OPERATION_HANDLE service_handle;
  NAV_ULONG cookie;
  NAV_ULONG ret_status;
  NAV_INT32 error_code;
  SYSTEMUTIL_XML_Document_t ActionResult;

}NAV_WRAPPER_ACTION_RESPONSE;

/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_CreateControlPoint
 *
 *******************************************************************************/
/*!
 *  \brief    : This function invokes UPNP Wrapper (SSM_UPNP) interface to create
 *              UPNP Control Point client instancee.
 *
 *  \param[out]: NAV_OPERATION_HANDLE *: Pointer to store UPNP Control Point handle
 *
 *  \return   : UPNP Return code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_CreateControlPoint(NAV_OPERATION_HANDLE * client_handle);


/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_DestroyControlPoint
 *
 *******************************************************************************/
/*!
 *  \brief    : This function invokes UPNP Wrapper (SSM_UPNP) interface to destroys
 *              UPNP Control Point client instancee.
 *
 *  \param[in]: NAV_OPERATION_HANDLE : UPNP Control Point client handle
 *
 *  \return   : UPNP Return code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_DestroyControlPoint(NAV_OPERATION_HANDLE client_handle);


/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_EnableControlPoint
 *
 *******************************************************************************/
/*!
 *  \brief    : This function invokes UPNP Wrapper (SSM_UPNP) interface to enable
 *              UPNP Control Point client operations.
 *
 *  \param[in]: NAV_OPERATION_HANDLE : UPNP Control Point client handle
 *
 *  \return   : UPNP Return code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_EnableControlPoint(NAV_OPERATION_HANDLE client_handle);


/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_DisbleControlPoint
 *
 *******************************************************************************/
/*!
 *  \brief    : This function invokes UPNP Wrapper (SSM_UPNP) interface to disable
 *              UPNP Control Point client operations.
 *
 *  \param[in]: NAV_OPERATION_HANDLE : UPNP Control Point client handle
 *
 *  \return   : UPNP Return code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_DisbleControlPoint(NAV_OPERATION_HANDLE client_handle);


/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_MonitorServices
 *
 *******************************************************************************/
/*!
 *  \brief    : This function calls the upnp wrapper (SSM_UPNP)interfaces to
 *              monitor the specified services.
 *
 *  \param[in]:
 *
 *  \return   : UPNP Return code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_MonitorServices( NAV_UINT32 client_handle,
                                       SSM_UPNP_Client_SubscribeServiceList_cb callback,
                                       const char* device_type,
                                       NAV_UBYTE device_version,
                                       const char* service_type,
                                       NAV_BOOL persistent_query);


/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_InvokeAction
 *
 *******************************************************************************/
/*!
 *  \brief    : This function invokes the UPNP Service action by calling SSM_UPNP
 *              interfaces
 *
 *  \param[in]:
 *
 *  \return   : UPNP Return code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_InvokeAction(NAV_ULONG client_handle,
                                   NAV_ULONG service_handle,
                                   NAV_ULONG user_tag,
                                   const char * action_name,
                                   SYSTEMUTIL_XML_Document_t action_request,
                                   SSM_UPNP_Client_Action_cb callback);


/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_GetDeviceDescription
 *
 *******************************************************************************/
/*!
 *  \brief    : This function invokes the UPNP Wrapper layer service for fetching
 *              device description document
 *
 *  \param[in]:
 *
 *  \return   : NAV_STATUS_OK  : On success
 *              NAV_STATUS_NOT_OK: On failure
 *
 *******************************************************************************/
NAV_API_STATUS NAV_WRAPPER_GetDeviceDescription(NAV_OPERATION_HANDLE client_handle,
                                                NAV_OPERATION_HANDLE service_handle,
                                                NAV_ULONG user_tag,
                                                SSM_UPNP_Client_DeviceDesc_cb deviceDesc_cb);

/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_ConvertErrorCode
 *
 *******************************************************************************/
/*!
 *  \brief    : This function maps SSM error codes into UPNP specific error codes
 *              and returns to the caller.
 *
 *  \param[in]: NAV_INT32 : SSM error code
 *
 *  \return   : NAV_INT32 : UPNP Specific error code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_ConvertErrorCode(NAV_UINT32 ssm_error_code);

/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_GetNavErrorCode
 *
 *******************************************************************************/
/*!
 *  \brief    : This function fetches converts the SSM_UPNP error code to Navigator
 *              specific Error code and returns to the caller.
 *
 *  \param[in]: client_handle : Control Point client handle
 *              sys_code      : SSM_UPNP API error code
 *
 *  \return   : NAV_INT32 error_code: Converted (Navigator specific) error code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_GetNavErrorCode(NAV_OPERATION_HANDLE client_handle, SYSTEM_STATUS api_error_code);


#endif  /* NAV_UPNP_WRAPPER_H_INCLUDED */
