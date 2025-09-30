/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  File Name           : vwss_sp_ref_devices_async_resp.c
*  Author              :vamsi
*  Originated          : 12 sep 2016
*
*  Description         : This file provides the interfaces to interact
*                        with the ref module

*
******************************************************************************/
       /* standard library includes */
#include "time.h"
#include "sqlite3.h"
        /* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"


#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "ucos.h"
#include "coretask.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

        /* VWSS includes */
#include "vws_mem.h"
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vws_platform.h"
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "service_common.h"
#include "purchase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "istorage.h"
#include "threadpool_api.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_devices_async_resp.h"
#include "vwss_sp_ref_ctx_cache.h"

/************************Gloabal variables*****************************/


extern OS_EVENT *APP_EV_QUEUE;
static REF_DEVICES_ACTION_TEXT f_action_text[VWSS_REF_DEVICES_ACTION_TOTAL_NUM]=VWSS_REF_DEVICES_ACTION_TABLE;
static REF_DEVICES_UI_DIALOG_TYPE f_ui_dialog_type[VWSS_REF_DEVICES_UI_DIALOG_TOTAL_NUM]=VWSS_REF_DEVICES_UI_DIALOG_TABLE;

/* RNC_XMPP_ADPT_Publishnode is declared in ip_xmpp_adpt.h, but not adding this file
   here as it has dependency on too many RNC include files. Could not locate include
   file sysinit_api.h required by rnc.h */
extern SYSTEM_STATUS RNC_XMPP_ADPT_Publishnode(const char *nodeName, const char *nsName,
                const char *nsURL, const char *payloadTitle, const char *messagePayload);

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS AddInputObjectdata(VWS_JSON_Context_t * json_resp, SP_REF_DEVICES_CONTEXT_CACHE * cc_cache );
static SYSTEM_STATUS AddOptionsDataWithAction(VWS_JSON_Context_t * json_resp, SP_REF_DEVICES_CONTEXT_CACHE * cc_cache );
static SYSTEM_STATUS GetOptionData(void *input);


/*************************************************************************/



SYSTEM_STATUS VWSS_SP_Ref_Devices_FrameInputObjectJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD *action_payload = NULL;
    SP_REF_DEVICES_CONTEXT_CACHE * cc_cache = NULL;
    uint32_t cache_index = 0;
    ULONG event=0;

    VWSS_LOG_FN_ENTRY();

    if(ctx == NULL)
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("VWSS_SP_Ref_Devices_FrameInputObjectJSONResponse ctx is NULL !!!!"));
        return status;
    }
    /*sizeof(REMOTE_ACTION_PAYLOAD) is more than 128. So allocate from core heap and pass just the reference and free at handler*/
    action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));

    if(action_payload != NULL)
    {
        action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
        event = EV_VWSS_CCS_UI_DIALOG;
        action_payload->action_type = REMOTE_ACTION_GET_UI_DIALOG;
        status = VWSS_SP_REF_GetCtxCache(&cc_cache,&cache_index);

        if(status == VWSS_API_STATUS_OK)
        {
            cc_cache->json_resp = ctx->json_resp;
            action_payload->data.value = cc_cache->request_id;

            if(OK != (status =OSQEasyPost((void *)&action_payload,
                                         (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
                                         APP_EV_QUEUE,
                                         (UBYTE)OSGetTaskID(),
                                         (UBYTE)APP_TASK,event)))
            {
                VWSS_LOG_ERROR(("VWSS_SP_Ref_Devices_FrameInputObjectJSONResponse OSQEasyPost  failed to App Q"));
                /*Failure in API, hence data not not posted. So free it here only*/
                APIFree(action_payload);
                action_payload = NULL;
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_SP_REF_ReleaseCtxCacheByIndex(cache_index);
            }
            else
            {
                status=VWSS_API_STATUS_OK;
                ctx->resp_ret_type = REF_DEVICES_RESPONSE_RETURN_TYPE_ASYNC;
            }
        }
        else
        {
            /*Failure in API, hence data not not posted. So free it here only*/
            APIFree(action_payload);
            action_payload = NULL;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Memory allocation failure for action_payload !!!!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_INFO(("VWSS_SP_Ref_Devices_FrameInputObjectJSONResponse  Exit  STATUS[0x%x]", status));
    return status;
}


SYSTEM_STATUS VWSS_SP_Ref_Devices_UpdateUIDialogAction(LONG request_id, UI_DIALOG_ACTION_PAYLOAD * ui_diaglog_payload)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_REF_DEVICES_CONTEXT_CACHE * cc_cache = NULL;
    VWS_JSON_Context_t json = {0};
    LONG *value = NULL;
    THREADPOOL_API_JOB_HANDLE job_handle=0;
    uint32_t cache_index = 0;


    VWSS_LOG_FN_ENTRY();

    if(!ui_diaglog_payload)
    {
        VWSS_LOG_ERROR(("ui_diaglog_payload is NULL !!!!"));
        return VWSS_API_STATUS_ERROR;
    }
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
    /* request_id will be (-1) when EPG send the Async notifications for UI dialogue pop-ups*/
    if(request_id == REF_INVALID_REQUEST_ID)
    {
        /* creating new cached id / request id for cacheing the  ui_diaglog_payload */
        if(VWSS_API_STATUS_OK == VWSS_SP_REF_GetCtxCache(&cc_cache,&cache_index))
        {
        /*In Async notification method JSON context will not be initilised, so we are doing json context init here   */
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json)))
            {
                VWSS_LOG_ERROR(("InitJsonContext failed.."));
                cc_cache = NULL;
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_SP_REF_ReleaseCtxCacheByIndex(cache_index);
            }
            else
            {
                request_id = cc_cache->request_id;
                cc_cache->json_resp = json;
                cc_cache->is_xmpp = TRUE;
                status = VWSS_API_STATUS_OK;
            }
        }
    }

#endif
    if((status != VWSS_API_STATUS_OK)
        || (VWSS_SP_REF_CopyUIDiaglogActionData(request_id,ui_diaglog_payload) != VWSS_API_STATUS_OK))
    {
        VWSS_LOG_INFO(("VWSS_SP_REF_CopyUIDiaglogActionData failed  Exit   STATUS[0x%x]", status));
        VWSS_SP_REF_ReleaseCtxCacheByRequestId(request_id);
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        value = (LONG *)VWS_alloc(sizeof(LONG));
        if(value != NULL)
        {
            *value = request_id;
        }
        else
        {
            VWSS_LOG_ERROR(("Error VWS_alloc failed"));
            status = VWSS_API_STATUS_ERROR;
        }
    }
    if (status == VWSS_API_STATUS_OK)
    {
#ifdef THREAD_POOL_ENABLE

        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                    THREADPOOL_HIGH_PRIORITY,
                                    (THREADPOOL_JOB_FUNC)GetOptionData,
                                    (void *) value,
                                    NULL,
                                    &job_handle);
#else
        status = GetOptionData((void *)value);
#endif
    }

    VWSS_LOG_INFO(("VWSS_SP_Ref_Devices_UpdateUIDialogAction  Exit  STATUS[0x%x]", status));
    return status;
}


static SYSTEM_STATUS GetOptionData(void *input)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    LONG *longptr = NULL;
    LONG request_id = 0 ;
    SP_REF_DEVICES_CONTEXT_CACHE * cc_cache = NULL;

    VWSS_LOG_FN_ENTRY();
    if(input != NULL)
    {
        longptr = (LONG *) input;
        request_id = *longptr;
        status = VWSS_SP_REF_GetCtxCacheByRequesId(&cc_cache, request_id);
    }
    else
    {
        VWSS_LOG_ERROR(("Error request_id is NULL"));
        status = VWSS_API_STATUS_ERROR;
    }


    if(status == VWSS_API_STATUS_OK)
    {
        VWS_JSON_Clear_Buffer(&cc_cache->json_resp);

        if(cc_cache->data.ui_diag_payload.is_dialog_shown == false)
        {
            cc_cache->status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
        }
        else
        {
            cc_cache->status = AddInputObjectdata(&cc_cache->json_resp, cc_cache);
        }

        if(cc_cache->status != VWSS_API_STATUS_OK )
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_UTIL_FormRefErrorJson(&cc_cache->json_resp, cc_cache->status)))
            {
                VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson -- failed.."));
            }
        }
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
        /* Call RNC function with JSON string ,size and eventType */
        else if((cc_cache->status == VWSS_API_STATUS_OK) && (cc_cache->is_xmpp == TRUE))
        {
            RNC_XMPP_ADPT_Publishnode(VWSS_REF_DEVICES_NODE_NAME, VWSS_REF_DEVICES_NAMESPACE, VWSS_REF_DEVICES_NAMESPACE_URL,JSON_STRING_DIALOGUE_DISPLAYED, cc_cache->json_resp.buffer);
            VWSS_LOG_INFO(("VWSS_SP_Ref_Devices_UpdateUIDialogAction    json_resp[ %s ]", cc_cache->json_resp.buffer));
        }
#endif
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&cc_cache->json_resp)))
        {
            VWSS_LOG_ERROR(("TermJsonContext failed"));
            status = VWSS_API_STATUS_ERROR;
        }

        VWSS_SP_REF_ReleaseCtxCacheByRequestId(request_id);

    }

    VWS_free(longptr);
    longptr= NULL;
    VWSS_LOG_INFO(("GetOptionData  Exit  STATUS[0x%x]", status));
    return status;

}



static SYSTEM_STATUS AddInputObjectdata(VWS_JSON_Context_t * json_resp, SP_REF_DEVICES_CONTEXT_CACHE * cc_cache )
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
        /*the json field event_type will be added only for xmpp notification*/
    if((status == VWS_STATUS_OK) && (cc_cache->is_xmpp == TRUE))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_EVENTTYPE,JSON_STRING_DIALOGUE_DISPLAYED)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
            status = VWSS_API_STATUS_ERROR;
        }
    }
#endif
    if ((status!= VWS_STATUS_OK)
        || (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_STRING_INPUT_REQUIRED))))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_MESSAGE,(const char*)cc_cache->data.ui_diag_payload.msg_title)))   /*osd message"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_MSG_TYPE,(const char*)f_ui_dialog_type[cc_cache->data.ui_diag_payload.dialog_type].msg_text)))   /*"code" : "Action type"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if(cc_cache->data.ui_diag_payload.no_of_actions > 0 && !SYSTEM_STATUS_IS_OK(status = AddOptionsDataWithAction(json_resp,cc_cache)))
    {
        VWSS_LOG_ERROR(("VWS Adding options failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))                        /* } End of object */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))                        /* } End of object */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        status=VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("AddInputObject  -- Exit  STATUS[0x%x]", status));
    return status;
}





static SYSTEM_STATUS AddOptionsDataWithAction(VWS_JSON_Context_t * json_resp, SP_REF_DEVICES_CONTEXT_CACHE * cc_cache )
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    int i = 0;
    int action_label_count = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_STRING_OPTIONS)))     /*Options : */
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))     /*  [ */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
        status = VWSS_API_STATUS_ERROR;
    }

    for(i=0; i<cc_cache->data.ui_diag_payload.no_of_actions; i++)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))                  /*  { */
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_TYPE_OF_ACTION,(const char*)f_action_text[cc_cache->data.ui_diag_payload.action[i]].msg_text)))   /*osd message"*/
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_MESSAGE,cc_cache->data.ui_diag_payload.action_string + action_label_count)))   /*osd message"*/
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))                        /* } End of object */
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        action_label_count += cc_cache->data.ui_diag_payload.action_string_len;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))     /*  ] */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    VWSS_LOG_INFO(("AddOptionsWithAction  -- Exit  STATUS[0x%x]", status));
    return status;
}




