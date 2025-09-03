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
 *  File Name           : navigator_upnp_wrapper.c
 *  Author              : T.Keerthi Kumar
 *  Originated          :
 *
 *  Description         : This file contains Wrapper functions to SSM_UPNP Interface
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  0.1                      Initial Draft                    T.Keerthi Kumar
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
/* Intra module header files */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "systemutil_xml.h"
#include "navigator_port.h"
#include "navigator_xml.h"
#include "navigator_internal.h"
#include "parambagapi.h"
#include "navigator_upnp_wrapper.h"

/* Inter module header files */
#include "ssm_upnp.h"
#include "ssm_upnp_common.h"
#include "ssm_upnp_client.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/********************************** MACROS ************************************/

/*************************** GLOBAL Parameters ********************************/
NAV_OPERATION_HANDLE g_listener_handle;

/************************ Internal Function Prototypes ************************/

/************************ Browse Function Definitions ************************/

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
NAV_INT32 NAV_WRAPPER_CreateControlPoint(NAV_OPERATION_HANDLE * client_handle)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_INT32 ret_value = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_CreateControlPoint");

    sys_status = SSM_UPNP_Client_Create((SSM_UPNP_ClientHdl *)client_handle);
    if(SSM_UPNP_STATUS_OK != sys_status)
    { /* Get UPNP specific error code */
        ret_value = NAV_WRAPPER_ConvertErrorCode(sys_status);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "UPNP Control Point create [Wrapper code:0x%x - UPNP Lib Code:0x%x]",
                        sys_status, ret_value));
    return ret_value;
}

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
NAV_INT32 NAV_WRAPPER_DestroyControlPoint(NAV_OPERATION_HANDLE client_handle)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_INT32 ret_value = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_DestroyControlPoint");
    sys_status = SSM_UPNP_Client_Destroy(client_handle);

    if(SSM_UPNP_STATUS_OK != sys_status)
    {
        ret_value = NAV_WRAPPER_GetNavErrorCode(client_handle, sys_status);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "UPNP Control Point Destroy [Wrapper code:0x%x - UPNP Lib Code:%ld]",
                        sys_status, ret_value));

    return ret_value;
}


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
NAV_INT32 NAV_WRAPPER_EnableControlPoint(NAV_OPERATION_HANDLE client_handle)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_INT32 ret_value = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_EnableControlPoint");

    sys_status = SSM_UPNP_Client_Enable((SSM_UPNP_ClientHdl) client_handle);
    /* Get Navigator Specific status value */
    if(SSM_UPNP_STATUS_OK != sys_status)
    {
        ret_value = NAV_WRAPPER_GetNavErrorCode(client_handle, sys_status);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Enable UPNP Control Point[Wrapper code:0x%x - UPNP Lib Code:%d]",
                        sys_status, ret_value));
    return ret_value;
}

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
NAV_INT32 NAV_WRAPPER_DisbleControlPoint(NAV_OPERATION_HANDLE client_handle)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_INT32 ret_value = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_DisbleControlPoint");

    sys_status = SSM_UPNP_Client_Disable(client_handle);
    /* Get Navigator Specific status value */
    if(SSM_UPNP_STATUS_OK != sys_status)
    {
        ret_value = NAV_WRAPPER_GetNavErrorCode(client_handle, sys_status);
    }


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Disable UPNP Control Point[Wrapper code:0x%x - UPNP Lib Code:0x%x]",
                        sys_status, ret_value));
    return ret_value;
}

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
                                       NAV_BOOL persistent_query)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_INT32 ret_value = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_MonitorServices");
    sys_status = SSM_UPNP_Client_MonitorServices( client_handle, callback, device_type,
                                                  device_version, service_type, (bool)persistent_query);
    /* Get Navigator Specific status value */
    if(SSM_UPNP_STATUS_OK != sys_status)
    {
        ret_value = NAV_WRAPPER_GetNavErrorCode(client_handle, sys_status);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Control Point: monitor services [Wrapper code:0x%x - UPNP Lib Code:0x%x]",
                        sys_status, ret_value));
    return ret_value;
}

/*******************************************************************************
 *
 *  Function Name : NAV_WRAPPER_RescanServices
 *
 *******************************************************************************/
/*!
 *  \brief    : This function calls the upnp wrapper (SSM_UPNP)interfaces to
 *              Rescan the specified services.
 *
 *  \param[in]:
 *
 *  \return   : UPNP Return code
 *
 *******************************************************************************/
NAV_INT32 NAV_WRAPPER_RescanServices( NAV_UINT32 client_handle)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_INT32 ret_value = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_RescanServices");
    sys_status = SSM_UPNP_ClientRescanServices(client_handle);
    /* Get Navigator Specific status value */
    if(SSM_UPNP_STATUS_OK != sys_status)
    {
        ret_value = NAV_WRAPPER_GetNavErrorCode(client_handle, sys_status);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Control Point: Rescan services [Wrapper code:0x%x - UPNP Lib Code:0x%x]",
                        sys_status, ret_value));
    return ret_value;
}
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
NAV_INT32 NAV_WRAPPER_InvokeAction(NAV_ULONG client_handle, NAV_ULONG service_handle, NAV_ULONG user_tag,
                                   const char * action_name, SYSTEMUTIL_XML_Document_t action_request,
                                   SSM_UPNP_Client_Action_cb callback)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_INT32 ret_value = NAV_EC_SUCCESS;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_InvokeAction");

    /* Invoke UPNP Wrapper (SSM_UPNP) service action */
    sys_status = SSM_UPNP_Client_InvokeAction(client_handle, service_handle, user_tag,
                                              action_name, action_request, (SSM_UPNP_Client_Action_cb)callback);
    /* Get Navigator Specific status value */
    if(SSM_UPNP_STATUS_OK != sys_status)
    {
        ret_value = NAV_WRAPPER_GetNavErrorCode(client_handle, sys_status);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Invoke UPNP Wrapper Service Action [Wrapper code:0x%x - UPNP Lib Code:0x%x]",
                        sys_status, ret_value));
    return ret_value;
}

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
                                                SSM_UPNP_Client_DeviceDesc_cb deviceDesc_cb)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_GetDeviceDescription");
    sys_status = SSM_UPNP_Client_GetDeviceDesc(client_handle, service_handle,
                                               NAV_XML_GetContextHandle(),
                                               user_tag, deviceDesc_cb);
    if(SSM_STATUS_OK != sys_status)
    {
       NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "Failed to initiate Desc document request with SSM UPNP [error:0x%x]",sys_status));
       nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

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
NAV_INT32 NAV_WRAPPER_GetNavErrorCode(NAV_OPERATION_HANDLE client_handle, SYSTEM_STATUS api_error_code)
{
    SYSTEM_EXCEPTION_Type ssm_exception;
    NAV_INT32 error_code = NAV_EC_INTERNAL_ERROR;

    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_GetNavErrorCode");

    if(SSM_STATUS_OK == SSM_UPNP_Client_GetLastUpnpException(client_handle, &ssm_exception))
    {
        if(SYSTEM_EXCEPTION_TYPE_UNDEF == ssm_exception)
            ssm_exception = (SYSTEM_EXCEPTION_Type) api_error_code;

        error_code = NAV_WRAPPER_ConvertErrorCode((NAV_UINT32)ssm_exception);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "SSM API Code:0x%x (StatusCode: 0x%x) - SSM Exception Code:0x%x - UPNP Code:%d",
                        api_error_code, SYSTEM_STATUS_GET_STATUS(api_error_code), ssm_exception, error_code));

    return error_code;
}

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
NAV_INT32 NAV_WRAPPER_ConvertErrorCode(NAV_UINT32 ssm_error_code)
{
    NAV_INT32 upnp_error_code = NAV_EC_INTERNAL_ERROR;
    NAV_LOG_DECLARE_FUNCTION("NAV_WRAPPER_ConvertErrorCode");

    switch(ssm_error_code)
    {
        case SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DESC:
            {
                upnp_error_code = NAV_EC_INVALID_DESC;
            } break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_URL:
            {
                upnp_error_code = NAV_EC_INVALID_URL;
            }break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SID:
            {
                upnp_error_code = NAV_EC_INVALID_SID;
            }break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DEVICE:
            {
                upnp_error_code = NAV_EC_INVALID_DEVICE;
            }break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SERVICE:
            {
                upnp_error_code = NAV_EC_INVALID_SERVICE;
            }break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_BAD_RESPONSE:
            {
                upnp_error_code = NAV_EC_BAD_RESPONSE;
            }break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_BAD_HTTPMSG:
            {
                upnp_error_code = NAV_EC_BAD_HTTPMSG;
            }break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_INTERFACE:
            {
                upnp_error_code = NAV_EC_INVALID_INTERFACE;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_NETWORK_ERROR:
            {
                upnp_error_code = NAV_EC_NETWORK_ERROR;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT:
            {
                upnp_error_code = NAV_EC_TIMEDOUT;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_CANCELED:
            {
                upnp_error_code = NAV_EC_CANCELED;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_EVENT_PROTOCOL:
            {
                upnp_error_code = NAV_EC_EVENT_PROTOCOL;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_SUBSCRIBE_UNACCEPTED:
            {
                upnp_error_code = NAV_EC_SUBSCRIBE_UNACCEPTED;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_UNSUBSCRIBE_UNACCEPTED:
            {
                upnp_error_code = NAV_EC_UNSUBSCRIBE_UNACCEPTED;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_NOTIFY_UNACCEPTED:
            {
                upnp_error_code = NAV_EC_NOTIFY_UNACCEPTED;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_401_INVALID_ACTION:
            {
                upnp_error_code = NAV_SOAP_EC_INVALID_ACTION;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_402_INVALID_ARGS:
            {
                upnp_error_code = NAV_SOAP_EC_INVALID_ARGS;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_403_OUT_OF_SYNC:
            {
                upnp_error_code = NAV_SOAP_EC_OUT_OF_SYNC;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_404_INVALID_VAR:
            {
                upnp_error_code = NAV_SOAP_EC_INVALID_VAR;
            } break;

        case  SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_501_ACTION_FAILED:
            {
                upnp_error_code = NAV_SOAP_EC_ACTION_FAILED;
            } break;

        case SYSTEM_EXCEPTION_TYPE_UNDEF:
            {
                upnp_error_code = NAV_EC_SUCCESS;
            } break;

        case SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR:
        default:
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Default Case: 0x%x", ssm_error_code));

                upnp_error_code = NAV_EC_INTERNAL_ERROR;
            }
        }

    return upnp_error_code;
}

