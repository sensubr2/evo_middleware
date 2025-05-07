/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>
/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"


#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"
#include "content_util.h"
#include "coredbg.h"

#include "ssm_upnp_client.h"

#include "systemalarm.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_client.h"
#include "hnsm_log.h"

#include "hnsm_clnt_avt.h"
#include "hnsm_clnt_cm.h"
#include "hnsm_clnt_session.h"
#include "hnsm_clnt_util.h"
#include "hnsm_mem.h"
#include "hnsm_clnt_util.h"
#include "locator.h"

static HNSM_INT_STATUS HNSMC_UTIL_FormURI(
                                    _HNSM_IN_ UBYTE *device_UDN,
                                    _HNSM_IN_ LOCATOR *locator,
                                    _HNSM_OUT_ UBYTE* content_uri);

static void HNSMC_Util_TimeOut_Callback (
                                _HNSM_IN_ SYSTEMALARM_ALARM_HANDLE handle,
                                _HNSM_IN_ uint32_t user_data_handle);

/****************************************************************************
*
*  Function Name:  HNSMC_TimeOut_Callback
*  Description   :Sends a message on Timeout
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
static void HNSMC_Util_TimeOut_Callback (
                                _HNSM_IN_ SYSTEMALARM_ALARM_HANDLE handle,
                                _HNSM_IN_ uint32_t user_data_handle)
{
    HNSMC_MSG_TIMEOUT_PAYLOAD payload;

    HNSM_DECLARE_FUNCTION("HNSMC_Util_TimeOut_Callback");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Start Timeout alarm : 0x%x", handle));

    payload.timeoutHdl = (SYSTEMALARM_ALARM_HANDLE ) handle;
    payload.sessionHdl = (HNSMC_SESSION_HANDLE ) user_data_handle;

    /* notify the module timer arrived  */
    (void)HNSM_SendMessage(
                    (HNSM_EVENT)HNSMC_EV_ALARM_TIMEOUT,
                    &payload,
                    sizeof(HNSMC_MSG_TIMEOUT_PAYLOAD));

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Time out Posted succesfully"
        "seesion handle: 0x%x",payload.sessionHdl));
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_Util_FormContentUri
*  Description   : Forms Contetnt URI
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_Util_FormContentUri(
                                        _HNSM_IN_ UBYTE* content_identifier,
                                        _HNSM_OUT_ UBYTE* content_uri,
                                        _HNSM_IN_  ULONG buf_size)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    UBYTE   device_UDN[HNSM_UPNP_DEVICE_UDN_LEN] = {0};
    //ULONG device_index = 0;
    LOCATOR locator;
    CU_CONTENT_TYPE type;

    HNSM_DECLARE_FUNCTION("HNSMC_Util_FormContentUri");
    HNSM_LOG_FN_ENTRY();

    do
    {
        if( OK != CU_GetContentReference(content_identifier,CU_GET_REF_TYPE_UDN,device_UDN,HNSM_UPNP_DEVICE_UDN_LEN))
        {
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to retrieve UDN from content_id %s", content_identifier));
            break;
        }
        CU_GetContentType(content_identifier,&type);
        
        if (type == CU_CONTENT_TYPE_PVR)
        {
             locator.loc_type=LOCATOR_TYPE_XTV_EVENT;
             if( OK != CU_GetContentReference(content_identifier,CU_GET_REF_TYPE_PROGRAM_ID,(void *)&(locator.loc.xtv_prog_id),sizeof(ULONG)))
             {
                  HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to retrieve program id reference from content_id %s", content_identifier));
                  break;
             }
        }
        else
        {
             locator.loc_type=LOCATOR_TYPE_DVB_SERVICE;
             if( OK != CU_GetContentReference(content_identifier,CU_GET_REF_TYPE_SERVICE_REF,(void *)&(locator.loc.srv_ref),sizeof(SERVICE_REF)))
             {
                  HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to retrieve Service reference from content_id %s", content_identifier));
                  break;
             }
         }

        hnsm_status = HNSMC_UTIL_FormURI(device_UDN, &locator, content_uri);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Gateway content URo formed is :[%s]", content_uri));
    }while (0);

    HNSM_LOG_FN_EXIT();
    return hnsm_status;

}
/****************************************************************************
*
*  Function Name:  HNSMC_UTIL_FormURI
*  Description   :Forms the URI
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_UTIL_FormURI(
                                    _HNSM_IN_ UBYTE *device_UDN,
                                    _HNSM_IN_ LOCATOR *locator,
                                    _HNSM_OUT_ UBYTE* content_uri)

{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_OK;
    UBYTE ip_address[HNSM_MAX_IP_LEN] = {0};
    UBYTE service_uri[HNSM_MAX_SERV_LEN] = {0};

    HNSM_DECLARE_FUNCTION("HNSMC_UTIL_FormURI");
    HNSM_LOG_FN_ENTRY();

    memset(content_uri,0,sizeof(HNSM_MAX_CONTENT_URI_LEN));

    sprintf((char *)content_uri,(const char *)HNSM_HTTP);

    HNSMC_Device_GetIPAddress(device_UDN,ip_address);

    strcat((char *)content_uri,(const char *)ip_address);
    strcat((char *)content_uri, ":80");

    if(locator->loc_type == LOCATOR_TYPE_DVB_SERVICE)
    {
        strcat((char *)content_uri,(const char *)HNSM_STREAM);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Content URI formed till now: [%s]", content_uri));

        sprintf((char *)service_uri,"%hu.%hu.%hu?cnid=%hu",
                            locator->loc.srv_ref.original_network_id,
                            locator->loc.srv_ref.transport_stream_id,
                            locator->loc.srv_ref.service_id,
                            locator->loc.srv_ref.original_network_id);
                                

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Service URI formed till now: [%s]", service_uri));
    }
    else if(locator->loc_type == LOCATOR_TYPE_XTV_EVENT)
    {
        strcat((char *)content_uri,(const char *)HNSM_PVRSTREAM);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Content URI formed till now: [%s]", content_uri));         
        sprintf((char *)service_uri,"%x",locator->loc.xtv_prog_id);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Service URI formed till now: [%s]", service_uri));

    }

    strcat((char *)content_uri,(const char *)service_uri);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Final content URI URI formed till now: [%s]", content_uri));
    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_Util_InvokeAction
*  Description   :Invokes the Action
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_Util_InvokeAction(
                                        _HNSM_IN_ const HNSMC_Session *session,
                                        _HNSM_IN_ const HNSM_XML_Action *action)
{
    SYSTEMUTIL_XML_Document_t action_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    const BYTE *action_name;
    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    SSM_UPNP_ClientHdl client_handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
    HNSMC_ACTION_RESULT_USER_TAG* action_res = NULL;
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION("HNSMC_Util_InvokeAction");
    HNSM_LOG_FN_ENTRY();

    if(SSM_UPNP_SERVICE_HDL_INVALID == (service_handle = HNSMC_GetServiceHandle(
                                                                    session, action->action_type)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSMC_Util_GetServiceHandle failure"));
    }
    else if(SSM_UPNP_SERVICE_HDL_INVALID == (client_handle = HNSMC_GetClientHandle(session)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSMC_GetClientHandle failure"));
    }
    /* generate the action document */
    else if(HNSM_INT_STATUS_OK  != HNSM_XML_ActionGenerateDoc(
                                                            &action_doc,
                                                            action,
                                                            &action_name,
                                                            (SYSTEMUTIL_CTX_Context)HNSM_Mem_GetContextHandle()))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSM_XML_ActionGenerateDoc failure"));
    }
    else if(NULL == (action_res = (HNSMC_ACTION_RESULT_USER_TAG*)HNSM_Mem_Alloc(sizeof(HNSMC_ACTION_RESULT_USER_TAG))))
    {

        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc failure for user tag of invoke aciton"));
    }
    else
    {
        action_res->action_type = action->action_type;
        action_res->session_handle = session->hnsmc_session_handle;
        action_res->cookie = action->cookie;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to invoke Action on service: User tag provided is actiontype[%x] session_handle[%x] cookie[%x]",
            action_res->action_type,
            action_res->session_handle,
            action_res->cookie));

        sys_status = SSM_UPNP_Client_InvokeAction(
                                        client_handle,
                                        service_handle,
                                        (SSM_UPNP_UserTag)((void*)action_res), /*lint !e923 SSM API requiers user tag from usigned long type session, handle+action type will serve as our user_tag (=cookie) */
                                        action_name,
                                        action_doc,
                                        HNSMC_UpnpActionResultsCallback);/*lint !e923 SSM API requiers user tag from usigned long type*/

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SSM_UPNP_Client_InvokeAction. %s, service_handle=%d, sys_status = 0x%x",
                action_name,
                service_handle,
                sys_status));

        HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", sys_status));
    }

    HNSM_LOG_FN_EXIT();

    return MAP_SYSTEM_STATUS_TO_HNSM_STATUS(sys_status);

}

/****************************************************************************
*
*  Function Name:  HNSMC_Util_SetAlaram
*  Description   :Sets the Alarm
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
void HNSMC_Util_SetAlaram( _HNSM_IN_OUT_ SYSTEMALARM_ALARM_HANDLE *time_out_alarm_hdl,
                     _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle, 
                     _HNSM_IN_ ULONG time_out)
{
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    SYSTEM_STATUS sys_status;

    HNSM_DECLARE_FUNCTION("HNSMC_Util_SetAlaram");

    if ((time_out_alarm_hdl != NULL) && (hnsmc_session_handle != HNSM_SESSION_HANDLE_ILLEGAL))
    {

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Start. clnt session_handle: 0x%x,"
                    " *time_out_alarm_hdl %u timeout: %u",
                    hnsmc_session_handle,
                    *time_out_alarm_hdl, 
                    time_out));

        /*cancel the old timer before starting the new timer*/
        HNSMC_Util_CancelAlarm(time_out_alarm_hdl);

        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t ) hnsmc_session_handle;
        alarm_info.alarm_data.rel_info.callback = (SYSTEMALARM_Callback)HNSMC_Util_TimeOut_Callback;
        alarm_info.alarm_data.rel_info.timeout = (time_out * 1000u); /*convert from seconds to mili*/
        alarm_info.alarm_data.rel_info.is_repeating = false;

        sys_status = SYSTEMALARM_Set(&alarm_info, time_out_alarm_hdl);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"failed to set alarm"));
            *time_out_alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
        else
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Set Timeout alarm : 0x%x ",
                *time_out_alarm_hdl));
        }
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_Util_CancelAlarm
*  Description   : cancel the alram the Alarm
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
void HNSMC_Util_CancelAlarm(_HNSM_IN_ SYSTEMALARM_ALARM_HANDLE *time_out_alarm_hdl)
{
    SYSTEM_STATUS sys_status;

    HNSM_DECLARE_FUNCTION("HNSMC_Util_CancelAlarm");

    if (*time_out_alarm_hdl != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        sys_status = SYSTEMALARM_Cancel(*time_out_alarm_hdl);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"failed to cancel alarmHdl:%d", *time_out_alarm_hdl));
        }
        else
        {
            *time_out_alarm_hdl =  SYSTEMALARM_HANDLE_ILLEGAL;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Cancel Timeout alarm : 0x%x",
            time_out_alarm_hdl));
    }
}
/****************************************************************************
*
*  Function Name:  HNSMC_Util_BMSInvokeAction
*  Description   :Invokes the BMS Action
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_Util_BMSInvokeAction(
                                        _HNSM_IN_ const UBYTE *device_udn,
                                        _HNSM_IN_ const HNSM_XML_Action *action)
{
    SYSTEMUTIL_XML_Document_t action_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    const BYTE *action_name;
    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    SSM_UPNP_ClientHdl client_handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
    HNSMC_ACTION_RESULT_USER_TAG* action_res = NULL;
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION("HNSMC_Util_BMSInvokeAction");
    HNSM_LOG_FN_ENTRY();

    if(SSM_UPNP_SERVICE_HDL_INVALID == (service_handle = HNSMC_GetBMSServiceHandle(
                                                                    device_udn)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSMC_GetBMSServiceHandle failure"));
    }
    else if(SSM_UPNP_SERVICE_HDL_INVALID == (client_handle = HNSMC_GetBMSClientHandle(device_udn)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSMC_GetClientHandle failure"));
    }
    /* generate the action document */
    else if(HNSM_INT_STATUS_OK  != HNSM_XML_ActionGenerateDoc(
                                                            &action_doc,
                                                            action,
                                                            &action_name,
                                                            (SYSTEMUTIL_CTX_Context)HNSM_Mem_GetContextHandle()))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSM_XML_ActionGenerateDoc failure"));
    }
    else if(NULL == (action_res = (HNSMC_ACTION_RESULT_USER_TAG*)HNSM_Mem_Alloc(sizeof(HNSMC_ACTION_RESULT_USER_TAG))))
    {

        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc failure for user tag of invoke aciton"));
    }
    else
    {
        action_res->action_type = action->action_type;
        action_res->session_handle = action->params.service_list_update.service_list_update_id;
        action_res->cookie = action->cookie;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to invoke Action on service: User tag provided is actiontype[%x] session_handle[%x] cookie[%x]",
            action_res->action_type,
            action_res->session_handle,
            action_res->cookie));

        sys_status = SSM_UPNP_Client_InvokeAction(
                                        client_handle,
                                        service_handle,
                                        (SSM_UPNP_UserTag)((void*)action_res), /*lint !e923 SSM API requiers user tag from usigned long type session, handle+action type will serve as our user_tag (=cookie) */
                                        action_name,
                                        action_doc,
                                        HNSMC_UpnpActionResultsCallback);/*lint !e923 SSM API requiers user tag from usigned long type*/

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SSM_UPNP_Client_InvokeAction. %s, service_handle=%d, sys_status = 0x%x",
                action_name,
                service_handle,
                sys_status));

        HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", sys_status));
    }

    HNSM_LOG_FN_EXIT();

    return MAP_SYSTEM_STATUS_TO_HNSM_STATUS(sys_status);

}

