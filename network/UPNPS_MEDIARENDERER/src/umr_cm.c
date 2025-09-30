/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    the connection manager service of the UMR (renderer).

 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
/* General includes */
#include <string.h>
#include "type.h"

#include "apitype.h"
#include "api_upnp.h"
#include "apixdbg.h"
#include "coredbg.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "memman_api.h"
#include "semaphore.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"
#include "umr.h"
#include "umr_xml_util.h"
#include "upnp_mgr.h"
#include "umr_cm.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#define UMR_CM_NUM_OF_STATE_VARS               (3)
#define UMR_CM_IP_ADDRESS_LEN                  (20)
#define UMR_CM_SINK_INFO_LEN                   (40)

#define CM_ERR_NONE                            (0)
#define CM_ERR_INVALID_ACTION                  (401)
#define CM_ERR_ACTION_FAILED                   (501)
#define CM_ERR_INVALID_CONN_REF                (706)

#define AVT_UPNP_ACTION_RESPONSE_SIZE          (92U)

/* Connection Manager Service Type attribute Namespace */
#define NSURI_UPNP_CM_V2 (const DOMString)("urn:schemas-upnp-org:service:ConnectionManager:2")

static SSM_UPNP_DeviceHdl f_cm_device_handle = UMR_DEVICE_HDL_INVALID;
static SSM_UPNP_ServiceHdl f_cm_service_handle = UMR_CM_SERVICE_HDL_INVALID;

/* CM Service Enabling/Disabling
    A flag holds status of the CM Service associated Device */
static BOOL f_cm_device_enabled = FALSE;

/* @brief SSM UPNP XML context */
extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;

extern MEMMAN_API_MemoryPoolHandle     *g_umr_pool_handle;

static SYSTEM_STATUS UMR_CM_GetInfo(SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              void* cookie,
                              UBYTE *action_name);

static char *UMR_CM_GetErrorFromCode(const ULONG error_code);

static void UMR_PRV_Get_CM_Info(void *payload);

static void UMR_CM_ActionGetProtocolInfoHandler(UMR_EVENT event, void *payload);

static void UMR_CM_ActionGetCurrentConnectionIdsHandler(UMR_EVENT event, void *payload);

static void UMR_CM_ActionGetCurrentConnectionInfoHandler(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_CM_SetRepsonseToSsm(SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_result,
                                    void* cookie,
                                    const char *action_name,
                                    ULONG err_code);

/*--------------------------------------------
             CM_StartService
--------------------------------------------*/
/*!
    \brief
         CM_StartService starts the CM service by enabling the device

    \param None
    \return SYSTEM_STATUS_OK / SYSTEM_STATUS_NOT_OK
*/
SYSTEM_STATUS CM_StartService(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CM_StartService","ENTRY"));

    /* Enable service only if it is disabled */
    if(f_cm_device_enabled == FALSE)
    {
        if(SSM_STATUS_OK != SSM_UPNP_Device_Enable(
                             f_cm_device_handle,
                             SSM_UPNP_DEFAULT_EXPIRY_TIME ))
        {
            UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CM_StartService","SSM_UPNP_Device_Enable failed !!!"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            /*set the service enable/disable falg */
            f_cm_device_enabled = TRUE;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CM_StartService","EXIT"));

    return l_status;
}

/*--------------------------------------------
             CM_StopService
--------------------------------------------*/
/*!
    \brief
         CM_StopService stops the CM service by disabling the device

    \param None
    \return SYSTEM_STATUS_OK / SYSTEM_STATUS_NOT_OK
*/

SYSTEM_STATUS CM_StopService(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CM_StopService","ENTRY"));

    /* Disable service only if it is enabled */
    if(f_cm_device_enabled == TRUE)
    {
        if(SSM_STATUS_OK != SSM_UPNP_Device_Disable(f_cm_device_handle))
        {
            UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CM_StopService","SSM_UPNP_Device_Disable failed !!!"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            /*set the service enable/disable falg */
            f_cm_device_enabled = FALSE;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CM_StopService","EXIT"));
    return l_status;
}

/*******************************************************************************
* Function      : UMR_CM_Initialise
*
* Description   : Sets all CM Service state variables with the SSM_UPNP module
*                  and adds a Connection Manager Callback with SSM_UPNP
*
* Parameters	: @cm_handle SSM_UPNP_ServiceHdl, CM Service handle
*
* Returns       : SYSTEM_STATUS_OK on success, Other SYSTEM_STATUS value if an error
********************************************************************************/
SYSTEM_STATUS UMR_CM_Initialise(void)
{
    SYSTEM_STATUS l_status    = SYSTEM_STATUS_NOT_OK;
    BOOL umr_cm_device_created = TRUE;
    BOOL umr_cm_service_created = TRUE;
    char *cm_state_var_names[] = {"SourceProtocolInfo",
                                  "SinkProtocolInfo",
                                  "CurrentConnectionIDs"};
    char ipAddressString[UMR_CM_IP_ADDRESS_LEN] = {0}; /* IPv4 address only supported */
    char sink_protocol_info[UMR_CM_SINK_INFO_LEN] = {0};

    (void)UPNP_MGR_GetIPv4AddressAsString(ipAddressString); /* CQ 1274944 */
    sprintf((char *)sink_protocol_info, "internal:%s:*:*", ipAddressString);

    char *value_exp[]           = {".", sink_protocol_info, "0"};

     UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_CM_Initialise", "ENTRY"));

    if(SSM_STATUS_OK != SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaRenderer, &f_cm_device_handle))
    {
        umr_cm_device_created = FALSE;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                    "SSM_UPNP_Device_CreateEx UMR failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_CreateServiceEx(f_cm_device_handle, "umr_cm.xml",
                            "upnp-org", "ConnectionManager", 2, &f_cm_service_handle))
    {
        umr_cm_service_created = FALSE;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                    "SSM_UPNP_Device_CreateServiceEx() CM failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceAction_AddAsyncCallback(f_cm_service_handle,
                                                                NULL,
                                                                UMR_CM_ActionCB))
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                    "SSM_UPNP_Device_ServiceAction_AddAsyncCallback CM failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_Service_SetStateVariablesFromStrings(f_cm_service_handle,
                                                          UMR_CM_NUM_OF_STATE_VARS,
                                                         (const char **)cm_state_var_names,
                                                         (const char **)value_exp))
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                    "SSM_UPNP_Device_Service_SetStateVariablesFromStrings CM failed"));
    }
    else
    {
        l_status = SYSTEM_STATUS_OK;

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                    "CM Module initialised successfully !!"));
    }

    if(SYSTEM_STATUS_OK != l_status)
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                    "CM Module initialisation failed !!"));
        /* Destroying Service & Device */
        if(umr_cm_device_created && umr_cm_service_created)
        {
            if(SSM_STATUS_OK != SSM_UPNP_Device_DestroyService(f_cm_service_handle))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                            "SSM_UPNP_Device_DestroyService() failed !"));
            }
        }

        if(umr_cm_device_created)
        {
            if(SSM_STATUS_OK != SSM_UPNP_Device_Destroy(f_cm_device_handle))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_CM_Initialise", \
                                                            "SSM_UPNP_CMC_Device_Destroy() failed ! "));
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_CM_Initialise", "EXIT ret status 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_CM_Terminate
 *  Description   : This function terminates Connection Manager service of the renderer.
 *
 *  Parameters    : none
 *
 *  Returns       : SYSTEM_STATUS_OK/SSM_STATUS_NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS UMR_CM_Terminate(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_CM_Terminate", "ENTRY"));

    /* Destroy CM Service, Destroy Device */
    if(SSM_STATUS_OK != SSM_UPNP_Device_DestroyService(f_cm_service_handle))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_CM_Terminate", \
                                                        "SSM_UPNP_Device_DestroyService() failed !"));
    }
    /* Destroy UMR_CM Device */
    else if(SSM_STATUS_OK != SSM_UPNP_Device_Destroy(f_cm_device_handle))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_CM_Terminate", \
                                                        "SSM_UPNP_CMC_Device_Destroy() failed ! "));
    }
    else
    {
         l_status = SYSTEM_STATUS_OK;
         UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_CM_Terminate", "CM Service Terminated succefully !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_CM_Terminate", "Status = 0x%X", l_status));

    return l_status;
}

/*******************************************************************************
*  Function     : UMR_CM_ActionCB
*
*  Description  : On a perticular action request from Companion Device this adds
*                  corresponding Handler in CM module to UMR_MESSAGE and posts
*                  message to UMR Task

*  Parameters	: @service_handle, SSM_UPNP_ServiceHdl, CM Service handle
*                  @action_name, char *, CM Action Name requested by Companion Dev
*                  @action_request, SYSTEMUTIL_XML_Node_t, Request Node pointer
*                  @action_result, SYSTEMUTIL_XML_Node_t, Result Node pointer
*                  @cookie, void*, Holds cookie

*  Returns      : No return of STATUS
********************************************************************************/
void UMR_CM_ActionCB(SSM_UPNP_ServiceHdl service_handle,
                                    const char *action_name,
                                    SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_result,
                                    void *cookie)
{
    UMR_CM_PL_ACTION_REQUEST  *payload  = NULL;
    UMR_MESSAGE    msg                  = {UMR_EV_INVALID, NULL, NULL, 0};
    SYSTEM_STATUS  status               = SYSTEM_STATUS_OK;
    LONG           l_action_error_code  = CM_ERR_NONE;

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_CM_ActionCB", "service handle = %d, action_name = %s", service_handle, action_name));

    if((service_handle != UMR_CM_SERVICE_HDL_INVALID) && (service_handle == f_cm_service_handle))
    {
        if ((action_name!=NULL) && (action_request != NULL) && (action_result != NULL))
        {
            payload = (UMR_CM_PL_ACTION_REQUEST *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, sizeof(UMR_CM_PL_ACTION_REQUEST));

            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_CM_ActionCB", "service handle = %d, action_name = %s", service_handle, action_name));

            /* Send an action response if the payload is NULL */
            if((NULL != payload))
            {
                payload->service_handle = service_handle;
                payload->action_request = action_request;
                payload->action_result  = action_result;
                payload->cookie         = cookie;

                strcpy((char *)payload->action_name, (const char *)action_name);

                msg.payload = (void *)payload;

                if((strcmp((const char *)action_name, (const char *)"GetProtocolInfo") == 0))
                {
                    msg.event = UMR_EV_CM_ACTION_GET_PROTOCOL_INFO;
                    msg.handler = (UMR_MESSAGE_HANDLER_CB)UMR_CM_ActionGetProtocolInfoHandler;
                }
                else if((strcmp((const char *)action_name, (const char *)"GetCurrentConnectionIDs") == 0))
                {
                    msg.event = UMR_EV_CM_ACTION_GET_CURR_CONN_IDs;
                    msg.handler = (UMR_MESSAGE_HANDLER_CB)UMR_CM_ActionGetCurrentConnectionIdsHandler;
                }
                else if((strcmp((const char *)action_name, (const char *)"GetCurrentConnectionInfo") == 0))
                {
                    msg.event = UMR_EV_CM_ACTION_GET_CURR_CONN_INFO;
                    msg.handler = (UMR_MESSAGE_HANDLER_CB)UMR_CM_ActionGetCurrentConnectionInfoHandler;
                }
                else
                {
                    /* Invalid ACTION on CM */
                    l_action_error_code = CM_ERR_INVALID_ACTION;
                    status = SYSTEM_STATUS_NOT_OK;

                    /* Free the data storage passed in from CM. */
                    (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)payload);
                    payload = NULL;
                }

                if(SYSTEM_STATUS_OK == status)
                {
                    msg.umr_msg_size = sizeof(UMR_MESSAGE);
                    if(SYSTEM_STATUS_OK != UMR_PostEvent(&msg))/* Posting message to UMR Task */
                    {
                        status = SYSTEM_STATUS_NOT_OK;
                        l_action_error_code = CM_ERR_ACTION_FAILED;
                    }
                }
            }
            else
            {
                /* Memory allocation failed */
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_CM_ActionCB", \
                            "MEMMAN_API_AllocStaticP() Failed to create msg or payload !! "));
                status = SYSTEM_STATUS_NOT_OK;
                l_action_error_code = CM_ERR_ACTION_FAILED;
            }

            /* Notify SSM of action response in case of CM action error scenario. !! */
            if(SYSTEM_STATUS_NOT_OK == status)
            {
                (void)UMR_CM_SetRepsonseToSsm(action_request, action_result, cookie, action_name, l_action_error_code);
            }
        }
        else
        {
            /* Question to Reviewers: What can be done to notify SSM UPNP if inputs are invalid? */
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_CM_ActionCB", "NULL inputs"));
        }
    }
    else
    {
        /* Question to Reviewers: What can be done to notify SSM UPNP if service handle itself is invalid? */
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_CM_ActionCB", "Invalid Service handle"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_CM_ActionCB", "EXIT"));
}


/*******************************************************************************
*  Function     : UMR_CM_GetInfo
*
*  Description  : For every CM action this function processes the request and
*                  prepares corresponding XML result document
*
*  Parameters   :  @action_request, SYSTEMUTIL_XML_Node_t, Request Node pointer
*                  @action_result, SYSTEMUTIL_XML_Node_t, Request Node pointer
*                  @cookie, void*, Holds cookie
*                  @action_name, UBYTE *, Action Requested by Device
*
*  Returns      : SYSTEM_STATUS_OK on success, Other SYSTEM_STATUS value if an error
********************************************************************************/
static SYSTEM_STATUS UMR_CM_GetInfo(SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              void* cookie,
                              UBYTE *action_name)
{
    const DOMString l_instance_id   = NULL;
    LONG err_code            = CM_ERR_ACTION_FAILED;
    const BYTE l_token[]            = "u:";
    BYTE *l_action_name             = NULL;
    SYSTEMUTIL_XML_Element_t l_response_element = NULL;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    char ipAddressString[UMR_CM_IP_ADDRESS_LEN] = {0}; /* IPv4 address only supported */
    char sink_protocol_info[UMR_CM_SINK_INFO_LEN] = {0};

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_CM_GetInfo", "ENTRY"));

    l_action_name = MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256U);

/* Example for how the request action XML would look like.
    <?xml version="1.0" encoding="utf-8"?>
    <u:xmlns:u="http://www.w3.org/2000/xmlns/">
        <u:GetProtocolInfoResponse xmlns:u="urn:schemas-upnp-org:service:ConnectionManager:2">
            <Source>.</Source>
            <Sink>tuner:*,dvb:*,PROG:*</Sink>
        </u:GetProtocolInfoResponse>
    </u>
*/

    if((action_name != NULL) && (l_action_name != NULL))
    {
        (void)strcpy((char *)l_action_name, (char *)l_token);
        (void)strcat((char *)l_action_name, (char *)action_name);
        (void)strcat((char *)l_action_name, "Response");

        (void)UPNP_MGR_GetIPv4AddressAsString(ipAddressString); /* CQ 1274944 */
        sprintf((char *)sink_protocol_info, "internal:%s:*:*", ipAddressString);

        /*Format response to SSM */
        if (!SYSTEM_STATUS_IS_OK(UMR_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)action_result,
                                                                        &l_response_element,
                                                                         (const DOMString)l_action_name,
                                                                         "http://www.w3.org/2000/xmlns/",
                                                                         (const DOMString)"xmlns:u",
                                                                         NSURI_UPNP_CM_V2
                                                                         )))
        {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendNewChildElementNS"));
        }
        else if(strcmp("GetProtocolInfo", (const char*)action_name) == 0)
        {
            /*set up XML document for response */
            if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                      (const DOMString)"Source",
                                                                      (const DOMString)" "))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            }
            else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                           (const DOMString)"Sink",
                                                                           (const DOMString)sink_protocol_info ))
            {
               UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            }
            else
            {
                l_status = SYSTEM_STATUS_OK;
                err_code = CM_ERR_NONE;
            }
        }
        else if(strcmp("GetCurrentConnectionIDs", (const char*)action_name) == 0)
        {
            /*set up XML document for response */
            if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                      (const DOMString)"ConnectionIDs",
                                                                      (const DOMString)"0" ))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
            }
            else
            {
                l_status = SYSTEM_STATUS_OK;
                err_code = CM_ERR_NONE;
            }
        }
        else if(strcmp("GetCurrentConnectionInfo", (const char*)action_name) == 0)
        {
            l_instance_id =  UMR_XML_UTIL_Str_GetChildNodeValue(action_request,(const DOMString)("ConnectionID"));
            if(l_instance_id != NULL)
            {
                if(strcmp("0", (const char*)l_instance_id) == 0)
                {
                    /*set up XML document for response */
                    if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                              (const DOMString)"RcsID",
                                                                              (const DOMString)"0" ))
                    {
                       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    }
                    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                                   (const DOMString)"AVTransportID",
                                                                                   (const DOMString)"0" ))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    }
                    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                                   (const DOMString)"ProtocolInfo",
                                                                                   (const DOMString)sink_protocol_info ))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    }
                    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                                   (const DOMString)"PeerConnectionManager",
                                                                                   (const DOMString)"" ))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    }
                    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                                   (const DOMString)"PeerConnectionID",
                                                                                   (const DOMString)"-1" ))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    }
                    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                                   (const DOMString)"Direction",
                                                                                   (const DOMString)"Input" ))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    }
                    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
                                                                                   (const DOMString)"Status",
                                                                                   (const DOMString)"OK" ))
                    {
                       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                    }
                    else
                    {
                        l_status = SYSTEM_STATUS_OK;
                        err_code = CM_ERR_NONE;
                    }
                }
                else
                {
                    err_code = CM_ERR_INVALID_CONN_REF;
                }

                /* CQ 1479510 */
                MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)l_instance_id);
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Action request not supported."));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_GetInfo","Could not find action_name or l_action_name node."));
    }

    (void)UMR_CM_SetRepsonseToSsm(action_request, action_result, cookie, (const char *)action_name, err_code);

    if(l_action_name != NULL)
    {
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void*)l_action_name);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_CM_GetInfo", "EXIT Status = 0x%X ", l_status));

    return l_status;
}

/*******************************************************************************
*  Function    : UMR_PRV_Get_CM_Info
*                                                                              *
*  Description  : For every CM action this function processes the request and
                  prepares corresponding XML result document                   *
                                                                               *
*  Parameters   : @payload, void *, Request Action Message payload
*
********************************************************************************/
static void UMR_PRV_Get_CM_Info(void *payload)
{
    UMR_CM_PL_ACTION_REQUEST *cm_payload        = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_PRV_Get_CM_Info", "ENTRY"));

    cm_payload = (UMR_CM_PL_ACTION_REQUEST *)payload;

    if(NULL != cm_payload)
    {
        if(SYSTEM_STATUS_OK != UMR_CM_GetInfo(cm_payload->action_request,
                                  cm_payload->action_result,
                                  (void*)cm_payload->cookie,
                                  (UBYTE *)cm_payload->action_name))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_PRV_Get_CM_Info","UMR_CM_GetInfo Failed !"));
        }
        else
        {
            /* MISRA */
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_PRV_Get_CM_Info","UMR_CM_GetInfo SUCCESS !"));
        }

        /* Free the data storage passed in from CM Callback. */
        (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)cm_payload);
        cm_payload = NULL;
    }
    else
    {
        /* MISRA */
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_PRV_Get_CM_Info","cm_payload Is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_PRV_Get_CM_Info", "EXIT"));
}

/*******************************************************************************
*  Function     : UMR_CM_ActionGetProtocolInfoHandler
*
*  Description  : Get the requested protcol info
*
*  Parameters   : @payload, void *, Request Action Message payload
*               :   event is put as a param to maintain sync with design doc.
*******************************************************************************/
static void UMR_CM_ActionGetProtocolInfoHandler(UMR_EVENT event, void *payload)
{
    UMR_PRV_Get_CM_Info(payload);
}

/*******************************************************************************
*  Function     : UMR_CM_ActionGetCurrentConnectionIdsHandler
*
*  Description  : Get the requested current connection id.
*
*  Parameters   : @payload, void *, Request Action Message payload
*               :   event is put as a param to maintain sync with design doc.
********************************************************************************/
static void UMR_CM_ActionGetCurrentConnectionIdsHandler(UMR_EVENT event, void *payload)
{
    UMR_PRV_Get_CM_Info(payload);
}

/*******************************************************************************
*  Function     : UMR_CM_ActionGetCurrentConnectionInfoHandler
*                                                                              *
*  Description  : Get the requested current connection info.
                                                                               *
*  Parameters   : @payload, void *, Request Action Message payload
*               :   event is put as a param to maintain sync with design doc.
********************************************************************************/
static void UMR_CM_ActionGetCurrentConnectionInfoHandler(UMR_EVENT event, void *payload)
{
    UMR_PRV_Get_CM_Info(payload);
}

static char *UMR_CM_GetErrorFromCode(const ULONG error_code)
{
    char *rval = "UNKNOWN";

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_GetErrorFromCode", "error_code = 0x%X", error_code));
    switch(error_code)
    {
        case CM_ERR_NONE:
            rval = "ACTION_SUCCESS";
            break;

        case CM_ERR_INVALID_ACTION:
            rval = "ERROR_INVALID_ACTION";
            break;

        case CM_ERR_ACTION_FAILED:
            rval = "ERROR_ACTION_FAILED";
            break;

        case CM_ERR_INVALID_CONN_REF:
            rval = "ERROR_INVALID_CONN_REF";
            break;

        default:
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GetErrorFromCode", "default error_code = %d", error_code));
            break;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_GetErrorFromCode", "rval = %s", rval));
    return rval;
}

static SYSTEM_STATUS UMR_CM_SetRepsonseToSsm(SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_result,
                                    void* cookie,
                                    const char *action_name,
                                    ULONG err_code)
{
    SYSTEM_STATUS status  = SYSTEM_STATUS_NOT_OK;
    char    *error_text   = "ERROR_UNKNOWN";

    if( f_cm_service_handle != UMR_CM_SERVICE_HDL_INVALID)
    {
        error_text = UMR_CM_GetErrorFromCode(err_code);
        /*Notify SSM of action results */
        if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( f_cm_service_handle,
                                                                  action_name,
                                                                  action_request,
                                                                  action_result,
                                                                  (int32_t *)&err_code,
                                                                  &error_text,
                                                                  cookie ))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_CM_SetRepsonseToSsm", \
                    "ERROR: FATAL: Failed notify SSM of action error!"));
        }
        else
        {
            status = SYSTEM_STATUS_OK;
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_CM_SetRepsonseToSsm", \
            "ERROR: FATAL: umr_avt_handle is invalid. Cant Notify SSM Upnp !"));
    }

    return status;
}

