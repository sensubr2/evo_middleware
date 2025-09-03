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
 *  File Name           : navigator_cds_client.c
 *  Author              : Abhijit Pal
 *  Originated          :
 *  Description         : This contains the Browse manager implementations of
 *                      : the Navigator module.
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


#include "systemutil_ctx.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_upnp.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "navigator_cds_internal.h"
#include "navigator_utils.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define DOMStr(x)                       (const NAV_UBYTE *)x

typedef NAV_API_STATUS (*CDSActionHdlrGenericInfoFP)(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);
typedef NAV_API_STATUS (*CDSRequestHandlerFP)(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);

static NAV_API_STATUS GetPartialDeviceInfo(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS GetAcceptLanguageInfo(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS GetActionHandlerGenericInfo(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS IsActionHandlingAllowed(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS FrameAndInvokeCDSAction(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);

static NAV_API_STATUS FrameDestroyObjectRequest(NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);
static void DestroyObjectResponseCb(NAV_OPERATION_HANDLE client_handle,NAV_OPERATION_HANDLE service_handle,
                                    NAV_ULONG cookie,SYSTEM_STATUS ret_status,int32_t error_code,
                                    const char* error_text,SYSTEMUTIL_XML_Document_t action_result);

static NAV_CDS_REQUEST_RESPONSE_UTIL_FUNCS Request_Response_Util_FuncPtrs[] =
{
    {FrameDestroyObjectRequest,DestroyObjectResponseCb}
};

/* Navigator Messages Event Queue */
extern OS_EVENT *NAV_EV_QUEUE;

/************************ Internal FunctionPointer Handlers ************************/

static CDSActionHdlrGenericInfoFP NAV_FP_GetActionHdlrGenericParamInfo[] =
                                                            {
                                                                GetPartialDeviceInfo,
                                                                /*GetAcceptLanguageInfo,*/
                                                                NULL
                                                            };

static CDSRequestHandlerFP NAV_FP_ActionRequestHandling[] =
                                                            {
                                                                GetActionHandlerGenericInfo,
                                                                IsActionHandlingAllowed,
                                                                FrameAndInvokeCDSAction,
                                                                NULL
                                                            };
static void FreeDestroyObjectParams(NAV_DESTROY_OBJECT_PARAMS* destroy_obj_params)
{
    /*Free the memory for rs id*/
    if(destroy_obj_params)
    {
        if(destroy_obj_params->obj_id)
        {
            NAV_PORT_free(destroy_obj_params->obj_id);
        }

        /*Free the memory for the secure key buffer*/
        if((destroy_obj_params->secure_key_len) && (destroy_obj_params->secure_key))
        {
            NAV_PORT_free(destroy_obj_params->secure_key);
        }

        /*Free the memory for storage of delete RS params*/
        NAV_PORT_free(destroy_obj_params);
    }
}

static NAV_API_STATUS ValidateDestroyObjectParams(NAV_DESTROY_OBJECT_PARAMS *destroy_obj_params)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    if(destroy_obj_params->obj_id != NULL)
    {
        status = NAV_STATUS_OK;

        if((destroy_obj_params->secure_key_len != 0) && (destroy_obj_params->secure_key == NULL))
        {
            status = NAV_STATUS_NOT_OK;
        }
    }
    return status;
}

static NAV_DESTROY_OBJECT_PARAMS* DuplicateDestroyObjectParams(NAV_DESTROY_OBJECT_PARAMS* destroy_obj_params)
{
    NAV_DESTROY_OBJECT_PARAMS* clone_destroy_obj_params = NULL;
    NAV_API_STATUS status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("DuplicateDestroyObjectParams");

    if(NULL != (clone_destroy_obj_params = (NAV_DESTROY_OBJECT_PARAMS *)NAV_PORT_malloc(sizeof(NAV_DESTROY_OBJECT_PARAMS))))
    {
        memset(clone_destroy_obj_params, 0, sizeof(NAV_DESTROY_OBJECT_PARAMS));

        if(NULL != (clone_destroy_obj_params->obj_id = (NAV_UBYTE *)NAV_PORT_malloc(strlen((char *)destroy_obj_params->obj_id) + 1)))
        {
            memset(clone_destroy_obj_params->obj_id, '\0', (strlen((char *)destroy_obj_params->obj_id) + 1));
            strcpy((char *)clone_destroy_obj_params->obj_id,(char *)destroy_obj_params->obj_id);
            status = NAV_STATUS_OK;

            if(destroy_obj_params->secure_key_len)
            {

                clone_destroy_obj_params->secure_key = (NAV_UBYTE *)NAV_PORT_malloc(destroy_obj_params->secure_key_len);

                if(clone_destroy_obj_params->secure_key)
                {
                    clone_destroy_obj_params->secure_key_len = destroy_obj_params->secure_key_len;
                    memcpy(clone_destroy_obj_params->secure_key,destroy_obj_params->secure_key,destroy_obj_params->secure_key_len);
                }
                else
                {
                    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Invalid securekey"));
                    status = NAV_STATUS_NOT_OK;
                }
            }
            else
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Invalid securekey length"));
                clone_destroy_obj_params->secure_key = NULL;
                clone_destroy_obj_params->secure_key_len=0;
            }

        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
            status = NAV_STATUS_NOT_OK;
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
        status = NAV_STATUS_NOT_OK;
    }

    if((status != NAV_STATUS_OK) && (clone_destroy_obj_params))
    {
        FreeDestroyObjectParams(clone_destroy_obj_params);
        clone_destroy_obj_params = NULL;
    }

    return clone_destroy_obj_params;
}

static NAV_API_STATUS AllocateMemoryForHdlr(NAV_CDS_ACTION_REQUEST_HANDLER **paction_hdlr)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("AllocateMemoryForHdlr");

    do
    {
        *paction_hdlr = NAV_PORT_malloc(sizeof(NAV_CDS_ACTION_REQUEST_HANDLER));
        if(NULL == *paction_hdlr)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandlerInfo"));
            break;
        }        
        memset(*paction_hdlr, 0, sizeof(NAV_CDS_ACTION_REQUEST_HANDLER));

        (*paction_hdlr)->pdevice_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == (*paction_hdlr)->pdevice_info)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandler PartialDevInfo"));
            break;
        }

        (*paction_hdlr)->paccept_lang = NAV_PORT_malloc(NAV_MAX_STR_LEN);
        if(NULL == (*paction_hdlr)->paccept_lang)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandler AcceptLan"));
            break;
        }
        nav_status = NAV_STATUS_OK;
    }while(loop_cond);


    if(nav_status == NAV_STATUS_OK)
    {
        memset((*paction_hdlr)->pdevice_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset((*paction_hdlr)->paccept_lang, 0, NAV_MAX_STR_LEN);
    }
    return nav_status;
}

static void DestroyActionRequestParams(NAV_CDS_ACTION_REQUEST_DETAILS *action_req_params)
{
    if(action_req_params->parameter_bag != PARAMBAG_INVALID_HANDLE)
    {
        PARAMBAG_API_ParameterBagDestroy(action_req_params->parameter_bag);
    }

    switch(action_req_params->request_params.request_type)
    {
        case NAV_CDS_DESTROY_OBJECT:
            FreeDestroyObjectParams(action_req_params->request_params.request_data.destroy_object_params.params);
            break;
    }
    NAV_PORT_free(action_req_params);
}


static NAV_API_STATUS ValidateCDSActionResponseNode(SYSTEMUTIL_XML_Node_t action_response,NAV_UBYTE *action_response_name)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE *upnp_cds_uri_root = (NAV_UBYTE *)"urn:schemas-upnp-org:service:ContentDirectory:";
    NAV_UBYTE *ns = NULL;
    NAV_UBYTE *el_name = NULL;
    NAV_UBYTE uri_root_len = 0;

    ns = (NAV_UBYTE *)SYSTEMUTIL_XML_Node_getNamespaceURI(action_response);
    if (ns != NULL)
    {
        uri_root_len = strlen((char *)upnp_cds_uri_root);
        if (strncmp((char *)upnp_cds_uri_root,(char *)ns, uri_root_len) == 0)
        {
            el_name = (NAV_UBYTE *)SYSTEMUTIL_XML_Node_getLocalName(action_response);
        }

        if (el_name != NULL)
        {
            if(strncmp((char *)action_response_name, (char *)el_name, strlen((char *)action_response_name)) == 0)
            {
                status = NAV_STATUS_OK;
            }
        }
    }
    return status;
}

static void FreeResponseAndRequestParams(NAV_WRAPPER_ACTION_RESPONSE *action_response)
{
    NAV_CDS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_CDS_ACTION_REQUEST_DETAILS *)action_response->cookie;

    /*Destroy the action result document*/
    NAV_XML_DestroyDocument(action_response->ActionResult);

    /*Free up the pResponse payload memory*/
    NAV_PORT_free(action_response);

    /*Free the memory used for params to create the request*/
    DestroyActionRequestParams(action_req_params);
}

static NAV_BOOL MatchRequestResponseDeviceInfo(NAV_CDS_ACTION_REQUEST_DETAILS *action_req_params,
                                               NAV_OPERATION_HANDLE client_handle,
                                               NAV_OPERATION_HANDLE service_handle)
{
    NAV_PARTIAL_DEVICE_INFO *device_info = NULL;
    NAV_BOOL device_response_matched = FALSE;

    NAV_LOG_DECLARE_FUNCTION("MatchRequestResponseDeviceInfo");

    if(NULL != (device_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
    {
        memset(device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(NAV_STATUS_OK == NAV_COMMON_GetAggParamFromParamBag(action_req_params->parameter_bag,
                                                    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                    device_info))
        {
            /*Validate the client handle and the service handle and the rs_params*/
            if((device_info->cds_service_handle == service_handle) &&
               (device_info->upnp_wrap_client_handle == client_handle))
            {
                device_response_matched = TRUE;
            }
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_COMMON_GetAggParamFromParamBag Failed."));
        }

        NAV_PORT_free(device_info);
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
    }

    return device_response_matched;
}


static NAV_API_STATUS InvokeCDSAction(NAV_CDS_ACTION_REQUEST_HANDLER * phdlr_info,ActionResponseCb resp_cb_func)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("InvokeCDSAction");
    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Invoking CDS action: %s",phdlr_info->action_name));

    phdlr_info->action_status = NAV_WRAPPER_InvokeAction(phdlr_info->pdevice_info->upnp_wrap_client_handle,
                                                         phdlr_info->pdevice_info->cds_service_handle,
                                                         (NAV_ULONG)phdlr_info->p_action_req_details,
                                                         (const char *)phdlr_info->action_name,
                                                         phdlr_info->xml_action_request,
                                                         (SSM_UPNP_Client_Action_cb)resp_cb_func);

    if( NAV_EC_SUCCESS == phdlr_info->action_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Successfully initiated %s Action...",phdlr_info->action_name));
        nav_status = NAV_STATUS_OK;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"UPNP Invoke action failed [%d], Action: %s",phdlr_info->action_status,
                                                                                             phdlr_info->action_name));
    }
    return nav_status;
}

static NAV_API_STATUS FrameAndInvokeCDSAction(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,
                                              NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("FrameAndInvokeCDSAction");
    NAV_CDS_REQUEST_RESPONSE_UTIL_FUNCS *frame_respcb_fptrs = NULL;

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"FrameAndInvokeCDSAction called, Request Type: %d",req_params->request_params.request_type));

    frame_respcb_fptrs = &(Request_Response_Util_FuncPtrs[req_params->request_params.request_type]);

    if(frame_respcb_fptrs->frame_xml_func(phdlr_info) == NAV_STATUS_OK)
    {
        nav_status = InvokeCDSAction(phdlr_info,frame_respcb_fptrs->action_response_cb);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed to frame %s request",phdlr_info->action_name));
    }
    return nav_status;
}



static NAV_API_STATUS ProcessDestroyObjectResponse(NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_WRAPPER_ACTION_RESPONSE *action_response = (NAV_WRAPPER_ACTION_RESPONSE *)pHandler_param;
    NAV_CDS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_CDS_ACTION_REQUEST_DETAILS *)action_response->cookie;
    NAV_UBYTE *action_response_xml = NULL;

    NAV_LOG_DECLARE_FUNCTION("ProcessDestroyObjectResponse");

    if((action_response->ret_status == SSM_UPNP_STATUS_OK)&&(action_response->error_code == NAV_EC_SUCCESS))
    {
        /*For debug*/
        action_response_xml = NAV_XML_ConvertDocToString(action_response->ActionResult);
        if(action_response_xml)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Response XML Length: %d XML: \n%s",NAV_STRLEN(action_response_xml),action_response_xml));
            NAV_XML_FreeDOMString(action_response_xml);
        }

        /*Validate the Action Response xml*/
        status = ValidateCDSActionResponseNode((SYSTEMUTIL_XML_Node_t)action_response->ActionResult,
                                               (NAV_UBYTE *)"u:DestroyObjectResponse");
        if(status != NAV_STATUS_OK)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_WARNING,"DestroyObject response XML invalid"));
        }
    }
    /*Notify the client with the details*/
    action_req_params->request_params.request_data.destroy_object_params.callback(action_response->error_code,action_req_params->user_ctx);

    /*Free the response and the request params stored in the response data structure*/
    FreeResponseAndRequestParams(action_response);

    return status;
}


static void DestroyObjectResponseCb(NAV_OPERATION_HANDLE client_handle,NAV_OPERATION_HANDLE service_handle,
                                    NAV_ULONG cookie,SYSTEM_STATUS ret_status,int32_t error_code,const char* error_text,
                                    SYSTEMUTIL_XML_Document_t action_result)
{
    /*Cookie passed is the Request Params which were passed as user tag*/
    NAV_CDS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_CDS_ACTION_REQUEST_DETAILS *)cookie;
    NAV_WRAPPER_ACTION_RESPONSE *response = NULL;
    NAV_INT_PAYLOAD nav_task_payload = {0};
    OS_STATUS os_status = OS_FAILURE;

    NAV_LOG_DECLARE_FUNCTION("DestroyObjectResponseCb");

    if(action_req_params)
    {
        if(TRUE != MatchRequestResponseDeviceInfo(action_req_params,client_handle,service_handle))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Validate the client handle and the service handle has failed."));
        }
        else if(NULL != (response = NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE))))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"DestroyObjectResponseCb."));

            memset(response, 0, sizeof(NAV_WRAPPER_ACTION_RESPONSE));

            response->ActionResult = action_result;
            response->client_handle = client_handle;
            response->service_handle = service_handle;
            response->cookie = cookie;
            response->error_code = error_code;
            response->ret_status = ret_status;

            /*Post the response to Navigator Task*/
            nav_task_payload.type = NAV_DESTROY_OBJECT_ACTION_COMPLETE;
            nav_task_payload.pHandler_param = response;
            nav_task_payload.handler = ProcessDestroyObjectResponse;

            os_status = OSQEasyPost(&nav_task_payload,
                                    sizeof(NAV_INT_PAYLOAD),
                                    NAV_EV_QUEUE,
                                    OSGetTaskID(),
                                    NAV_TASK_ID,
                                    NAV_EV_NEW_WORK);
            if(os_status != OS_NO_ERR)
            {
                /*Message posting failed. Notify the action status to the client. As the message posting has failed,
                  the response details cannot be given*/
                action_req_params->request_params.request_data.destroy_object_params.callback(NAV_EC_INTERNAL_ERROR,action_req_params->user_ctx);

                /*Free the response and the request params stored in the response data structure*/
                FreeResponseAndRequestParams(response);
            }
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));

            /* Memory allocation failed. Notify the action status to the client. As the message posting has failed,
            the response details cannot be given*/
            action_req_params->request_params.request_data.destroy_object_params.callback(NAV_EC_INTERNAL_ERROR,action_req_params->user_ctx);

            /*Destroy the action result document*/
            NAV_XML_DestroyDocument(action_result);

            /*Free the memory used for params to create the record schedule*/
            DestroyActionRequestParams(action_req_params);
        }
    }
     NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"DestroyObjectResponseCb  Exit"));
}

static NAV_API_STATUS FrameDestroyObjectRequest(NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE *action_request_xml = NULL;
    SYSTEMUTIL_XML_Element_t xml_element = NULL;
    NAV_BOOL is_secure = NAV_FALSE;
    NAV_DESTROY_OBJECT_PARAMS* destroy_obj_params = phdlr_info->p_action_req_details->request_params.request_data.destroy_object_params.params;

    NAV_LOG_DECLARE_FUNCTION("FrameDestroyObjectRequest");
    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Framing destroy object XML"));

    /*Check if any secure key is passed*/
    is_secure = (destroy_obj_params->secure_key_len != 0)?NAV_TRUE:NAV_FALSE;

    /*Copy the action name*/
    NAV_STRCPY(phdlr_info->action_name,(is_secure == NAV_TRUE)?NAV_UPNP_ACTION_NDS_DESTROY_OBJECT:NAV_UPNP_ACTION_DESTROY_OBJECT);

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Creating XML for action: %s. XML handle: %#X",phdlr_info->action_name,phdlr_info->xml_action_request));

    if(NAV_STATUS_OK != (status = NAV_XML_CreateDocument(&(phdlr_info->xml_action_request))))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_CreateDocument failed. status: (0x%08x)",status));
    }
    else if(NAV_STATUS_OK != (status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)phdlr_info->xml_action_request,
                                                 DOMStr(phdlr_info->action_name),
                                                 DOMStr(NAV_XML_ATTR_NS_NAME_STR),
                                                 DOMStr(NAV_XML_ATTR_NS_CDS_VALUE_STR),
                                                 &xml_element)))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_AppendNewChildElementNS failed. status: (0x%08x)",status));
    }
    else if(NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)xml_element,
                                                           DOMStr("ObjectID"),
                                                           DOMStr(destroy_obj_params->obj_id),
                                                           &xml_element)))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Adding Object ID: %s",destroy_obj_params->obj_id));
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_AppendChildElementAndTextNode failed. status: (0x%08x)",status));
    }
    else if(is_secure == NAV_TRUE)
    {
        status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)xml_element,
                                                       DOMStr("SecureKey"),
                                                       DOMStr(destroy_obj_params->secure_key),
                                                       &xml_element);
    }

    if(status != NAV_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Framing XML failed"));
        NAV_XML_DestroyDocument(phdlr_info->xml_action_request);
    }
    else
    {
        /*For debug*/
        action_request_xml = NAV_XML_ConvertDocToString(phdlr_info->xml_action_request);
        if(action_request_xml)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Request XML Length: %d XML: \n%s",NAV_STRLEN(action_request_xml),action_request_xml));
            NAV_XML_FreeDOMString(action_request_xml);
        }
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Return status: %d",status));
    return status;
}

static NAV_API_STATUS IsActionHandlingAllowed(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,
                                              NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("IsActionHandlingAllowed");
    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"IsActionHandlingAllowed called"));
    do
    {
        if(NAV_IsNavigationAllowed() != NAV_TRUE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"%s is not allowed",req_params->request_params.request_type));
            break;
        }
        if(NAV_IsClientRegistered(phdlr_info->pdevice_info) != NAV_TRUE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Navigator Client is not registered"));
            break;
        }
        nav_status = NAV_STATUS_OK;
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d",nav_status));
    return nav_status;
}


static NAV_API_STATUS GetPartialDeviceInfo(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,
                                           NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_COMMON_GetAggParamFromParamBag(req_params->parameter_bag,
                                                    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                    phdlr_info->pdevice_info);
    return nav_status;
}


static NAV_API_STATUS GetAcceptLanguageInfo(NAV_CDS_ACTION_REQUEST_DETAILS *req_params,
                                            NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER param_acpt_lang;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetAcceptLanguageInfo");

    param_acpt_lang.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
    param_acpt_lang.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
    param_acpt_lang.data.string_data.string = phdlr_info->paccept_lang;

    pbag_status = PARAMBAG_API_GetParameter(req_params->parameter_bag, &param_acpt_lang, 1);
    if((PARAMBAG_STATUS_OK == pbag_status)&&(PARAMBAG_PARAMETER_VALID == param_acpt_lang.validity))
    {
        nav_status = NAV_STATUS_OK;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Parambag Fetching failed: %d", pbag_status));
    }
    return nav_status;
}

static NAV_API_STATUS GetActionHandlerGenericInfo(NAV_CDS_ACTION_REQUEST_DETAILS *request_params,
                                                  NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;
    NAV_LOG_DECLARE_FUNCTION("GetActionHandlerGenericInfo");

    while((NAV_FP_GetActionHdlrGenericParamInfo[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_GetActionHdlrGenericParamInfo[l_count](request_params, phdlr_info);
        l_count++;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d [%d]", nav_status, l_count));
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static void DestroyCDSRequestHandlerInfo(NAV_CDS_ACTION_REQUEST_HANDLER * paction_hdlr_info)
{
    if(NULL != paction_hdlr_info)
    {
        if(NULL != paction_hdlr_info->pdevice_info)
        {
            NAV_PORT_free(paction_hdlr_info->pdevice_info);
        }

        if(NULL != paction_hdlr_info->paccept_lang)
        {
            NAV_PORT_free(paction_hdlr_info->paccept_lang);
        }
        NAV_PORT_free(paction_hdlr_info);
    }
}

static void NotifyActionHandlerStatus(NAV_CDS_ACTION_REQUEST_DETAILS *p_req_params)
{
    NAV_INT32 action_status = NAV_EC_CANCELED;

    if(p_req_params->request_params.request_type == NAV_CDS_DESTROY_OBJECT)
    {
        p_req_params->request_params.request_data.destroy_object_params.callback(action_status,p_req_params->user_ctx);
    }
}

static NAV_API_STATUS CreateCDSRequestHandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_CDS_ACTION_REQUEST_HANDLER *paction_hdlr_info = NULL;
    NAV_CDS_ACTION_REQUEST_DETAILS *req_params = (NAV_CDS_ACTION_REQUEST_DETAILS *)pParam;
    NAV_UBYTE l_index = 0;

    NAV_LOG_DECLARE_FUNCTION("CreateCDSRequestHandler");
    NAV_LOG_ENTRY();

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"CreateCDSRequestHandler called"));

    status = AllocateMemoryForHdlr(&paction_hdlr_info);
    if(status == NAV_STATUS_OK)
    {
        paction_hdlr_info->p_action_req_details = req_params;
    }

    while((NAV_FP_ActionRequestHandling[l_index] != NULL) && (NAV_STATUS_OK == status))
    {
        status = NAV_FP_ActionRequestHandling[l_index](req_params,paction_hdlr_info);
        l_index++;
    }

    if(NAV_STATUS_OK != status)
    {
        /*Error happened while processing the request. So call the client callback from here itself*/
        NotifyActionHandlerStatus(req_params);

        if(paction_hdlr_info->xml_action_request != NULL)
        {
            NAV_XML_DestroyDocument(paction_hdlr_info->xml_action_request);
        }	
        DestroyActionRequestParams(req_params);
    }

    DestroyCDSRequestHandlerInfo(paction_hdlr_info);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d",status));
    NAV_LOG_EXIT();
    return status;
}

static NAV_API_STATUS ProcessDestroyObjectAction(PARAMBAG_PARAMETER_BAG param_bag,
                                                 NAV_DESTROY_OBJECT_PARAMS* destroy_obj_params,
                                                 NAV_DestroyObjectResponseCb CallBackFn,
                                                 NAV_USER_COOKIE user_ctx)
{
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_CDS_ACTION_REQUEST_DETAILS *event_payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;

    NAV_LOG_DECLARE_FUNCTION("ProcessDestroyObjectAction");

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    if(NULL != (event_payload = NAV_PORT_malloc(sizeof(NAV_CDS_ACTION_REQUEST_DETAILS))))
    {
        memset(event_payload, 0, sizeof(NAV_CDS_ACTION_REQUEST_DETAILS));

        event_payload->parameter_bag = param_bag;
        event_payload->user_ctx = user_ctx;
        event_payload->request_params.request_type = NAV_CDS_DESTROY_OBJECT;
        event_payload->request_params.request_data.destroy_object_params.params = destroy_obj_params;
        event_payload->request_params.request_data.destroy_object_params.callback = CallBackFn;

        nav_task_payload.type = NAV_INT_PAYLOAD_TYPE_HANDLE_CDS_REQUEST;
        nav_task_payload.pHandler_param = (void *)event_payload;
        nav_task_payload.handler = CreateCDSRequestHandler;

        os_status = OSQEasyPost(&nav_task_payload, sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE, OSGetTaskID(),NAV_TASK_ID, NAV_EV_NEW_WORK);
        if(OS_NO_ERR == os_status)
        {
            status = NAV_STATUS_ASYNC;
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Message posted to NAV task For Destroy Object"));
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Posting Event NAV_INT_PAYLOAD_TYPE_HANDLE_CDS_REQUEST failed (OS status: %d)",
                        os_status));
            NAV_PORT_free(event_payload);
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
    }

    return status;
}

NAV_API_STATUS NAV_DestroyObject(PARAMBAG_PARAMETER_BAG src_param_bag,
                                 NAV_DESTROY_OBJECT_PARAMS *destroy_obj_params,
                                 NAV_DestroyObjectResponseCb CallBackFn,
                                 NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG dst_param_bag = PARAMBAG_INVALID_HANDLE;
    NAV_DESTROY_OBJECT_PARAMS* dst_destroy_obj_params = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DestroyObject");

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Entry"));

    if(ValidateDestroyObjectParams(destroy_obj_params) == NAV_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Destroy Object Params are valid"));
        /*Copy the server device info from the caller*/
        PARAMBAG_API_CopyParamBag(&dst_param_bag,src_param_bag);
        if(dst_param_bag != PARAMBAG_INVALID_HANDLE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Destination Parambag created"));
            dst_destroy_obj_params = DuplicateDestroyObjectParams(destroy_obj_params);
            if(dst_destroy_obj_params != NULL)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Destroy Object Param duplicated"));
                status = ProcessDestroyObjectAction(dst_param_bag,dst_destroy_obj_params,CallBackFn,user_ctx);
            }
        }

        if(status != NAV_STATUS_ASYNC)
        {
            if(dst_param_bag != PARAMBAG_INVALID_HANDLE)
            {
                PARAMBAG_API_ParameterBagDestroy(dst_param_bag);
            }
            if(dst_destroy_obj_params)
            {
                FreeDestroyObjectParams(dst_destroy_obj_params);
            }
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Destroy Object Params are invalid"));
    }
    return status;
}

