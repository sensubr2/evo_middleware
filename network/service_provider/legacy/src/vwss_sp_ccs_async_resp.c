/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_sp_ccs_put_resp.c
*  Author              :Naval
*  Originated          : 12 feb 2106
*
*  Description         : This file provides the interfaces to interact
*                        with the CCS module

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
        /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ccs.h"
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
#include "vwss_sp_ccs_async_resp.h"
#include "vwss_ctx_cache.h"



/************************Gloabal variables*****************************/


extern OS_EVENT *APP_EV_QUEUE;
static CCS_ACTION_TEXT f_action_text[VWSS_CCS_ACTION_TOTAL_NUM]=VWSS_CCS_ACTION_TABLE;
static CCS_UI_DIALOG_TYPE f_ui_dialog_type[VWSS_CCS_UI_DIALOG_TOTAL_NUM]=VWSS_CCS_UI_DIALOG_TABLE;


/***************Static functions Declarations*****************************/

static SYSTEM_STATUS AddInputObjectdata(VWS_JSON_Context_t * json_resp, SP_CCS_CACHE * cc_cache );
static SYSTEM_STATUS AddOptionsDataWithAction(VWS_JSON_Context_t * json_resp, SP_CCS_CACHE * cc_cache );
static SYSTEM_STATUS AddCCSErrorInfo(SP_CCS_CACHE * cc_cache);
static SYSTEM_STATUS GetOptionData(void *input);


/*************************************************************************/
SYSTEM_STATUS FrameInputObjectJSONResponse(SP_CCS_CONTEXT *ctx);



SYSTEM_STATUS FrameInputObjectJSONResponse(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD *action_payload = NULL;
    SP_CCS_CACHE * cc_cache = NULL;
    uint32_t cache_index = 0;
    ULONG event=0;

    VWSS_LOG_FN_ENTRY();

    /*sizeof(REMOTE_ACTION_PAYLOAD) is more than 128. So allocate from core heap and pass just the reference and free at handler*/
    action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));

    if(action_payload != NULL)
    {
        action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
        event = EV_VWSS_CCS_UI_DIALOG;
        action_payload->action_type = REMOTE_ACTION_GET_UI_DIALOG;
        status = VWSS_SP_GetCtxCache(&cc_cache,&cache_index);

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
                VWSS_LOG_ERROR(("FrameInputObjectJSONResponse OSQEasyPost  failed to App Q"));
                /*Failure in API, hence data not not posted. So free it here only*/
                APIFree(action_payload);
                action_payload = NULL;
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_SP_ReleaseCtxCacheByIndex(cache_index);
            }
            else
            {
                status=VWSS_API_STATUS_OK;
                ctx->resp_ret_type = CCS_RESPONSE_RETURN_TYPE_ASYNC;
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

    VWSS_LOG_INFO(("FrameInputObjectJSONResponse  Exit  STATUS[0x%x]", status));
    return status;
}


SYSTEM_STATUS VWSS_SP_CCS_UpdateUIDialogAction(LONG request_id, UI_DIALOG_ACTION_PAYLOAD * ui_diaglog_payload)
{
    THREADPOOL_API_JOB_HANDLE job_handle=0;
    STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(VWSS_SP_CopyUIDiaglogActionData(request_id,ui_diaglog_payload)!= VWSS_API_STATUS_OK)
    {
        VWSS_LOG_INFO(("VWSS_SP_CCS_UpdateUIDialogAction failed  Exit	STATUS[0x%x]", status));
        VWSS_SP_ReleaseCtxCacheByRequestId(request_id);
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
#ifdef THREAD_POOL_ENABLE

    (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                THREADPOOL_HIGH_PRIORITY,
                                (THREADPOOL_JOB_FUNC)GetOptionData,
                                (void *)&request_id,
                                NULL,
                                &job_handle);
#else
    status = GetOptionData((void *)&request_id);
    if(status == VWSS_API_STATUS_OK)
    {
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_ERROR;
    }
#endif
    }

    return status;


}


static SYSTEM_STATUS GetOptionData(void *input)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    LONG * longptr = (LONG *) input;
    LONG request_id =0 ;
    SP_CCS_CACHE * cc_cache = NULL;

    VWSS_LOG_FN_ENTRY();

    request_id =  *longptr;

    status = VWSS_SP_GetCtxCacheByRequesId(&cc_cache,request_id);

    if(status == VWSS_API_STATUS_OK)
    {
        VWS_JSON_Clear_Buffer(&cc_cache->json_resp);

        if(cc_cache->data.ui_diag_payload.is_dialog_shown == false)
        {
            cc_cache->status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        }
        else
        {
            cc_cache->status = AddInputObjectdata(&cc_cache->json_resp, cc_cache);
        }

        if(cc_cache->status != VWSS_API_STATUS_OK )
        {
            VWS_JSON_Clear_Buffer(&cc_cache->json_resp);

            if (!SYSTEM_STATUS_IS_OK(status = AddCCSErrorInfo(cc_cache)))
            {
                VWSS_LOG_ERROR(("AddErrorInfo -- failed.."));
            }
        }


        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&cc_cache->json_resp)))
        {
            VWSS_LOG_ERROR(("TermJsonContext failed"));
            status = VWSS_API_STATUS_ERROR;
        }

        VWSS_SP_ReleaseCtxCacheByRequestId(request_id);

    }

    return status;

}



static SYSTEM_STATUS AddInputObjectdata(VWS_JSON_Context_t * json_resp, SP_CCS_CACHE * cc_cache )
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_STRING_INPUT_REQUIRED)))       /*error : */
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_MESSAGE,cc_cache->data.ui_diag_payload.msg_title)))   /*osd message"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_MSG_TYPE,f_ui_dialog_type[cc_cache->data.ui_diag_payload.dialog_type].msg_text)))   /*"code" : "Action type"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if(cc_cache->data.ui_diag_payload.no_of_actions > 0 && !SYSTEM_STATUS_IS_OK(status = AddOptionsDataWithAction(json_resp,cc_cache)))
    {
        VWSS_LOG_ERROR(("VWS Adding options failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))                        /* } End of error */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))                        /* } End of error */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        status=VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("AddInputObject	-- Exit  STATUS[0x%x]", status));

    return status;

}


static SYSTEM_STATUS AddOptionsDataWithAction(VWS_JSON_Context_t * json_resp, SP_CCS_CACHE * cc_cache )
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

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))	    /*    [ */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }

    for(i=0; i<cc_cache->data.ui_diag_payload.no_of_actions; i++)
    {

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_STRING_ACTION)))	    /*action : */
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))	    /*	[ */
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status =	VWS_JSON_AddString(json_resp,f_action_text[cc_cache->data.ui_diag_payload.action[i]].msg_text)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddString failed."));
            status = VWSS_API_STATUS_ERROR;
        }
		json_resp->firstItem = false;

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status =	VWS_JSON_AddString(json_resp,cc_cache->data.ui_diag_payload.action_string + action_label_count )))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddString failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))     /* ] */
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        action_label_count += cc_cache->data.ui_diag_payload.action_string_len;
    }
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))      /* ] */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("AddOptionsWithAction  -- Exit  STATUS[0x%x]", status));
    return status;

}


static SYSTEM_STATUS AddCCSErrorInfo(SP_CCS_CACHE * cc_cache)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&cc_cache->json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }

    switch (cc_cache->status)
    {
        case VWSS_API_STATUS_ERROR:
        case VWSS_API_STATUS_INTERNAL_SERVER_ERROR:
        case VWSS_API_STATUS_UNKNOWN_ERROR:
            if (!SYSTEM_STATUS_IS_OK(status =
                                     VWS_Format_Uint32_Property_To_JSON(&cc_cache->json_resp,
                                     JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                                         VWS_Format_String_Property_To_JSON(&cc_cache->json_resp,
                                         JSON_STRING_MESSAGE, CCS_INTERNAL_ERROR_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
            }
            VWS_JSON_Set_Http_Status(&cc_cache->json_resp, VWSS_SP_HTTP_CODE_500);
            break;

        case VWSS_API_STATUS_INVALID_PARAMETER:
            if (!SYSTEM_STATUS_IS_OK(status =
                                     VWS_Format_Uint32_Property_To_JSON(&cc_cache->json_resp,
                                     JSON_STRING_CODE, VWSS_SP_HTTP_CODE_400)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                                          VWS_Format_String_Property_To_JSON(&cc_cache->json_resp,
                                          JSON_STRING_MESSAGE, CCS_INVALID_PARAM_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
            }
            VWS_JSON_Set_Http_Status(&cc_cache->json_resp, VWSS_SP_HTTP_CODE_400);
            break;

        case VWSS_API_STATUS_MANDATORY_PARAM_MISSING:
            if (!SYSTEM_STATUS_IS_OK(status =
                                    VWS_Format_Uint32_Property_To_JSON(&cc_cache->json_resp,
                                    JSON_STRING_CODE, VWSS_SP_HTTP_CODE_400)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                                         VWS_Format_String_Property_To_JSON(&cc_cache->json_resp,
                                         JSON_STRING_MESSAGE, CCS_MANDATORY_PARAM_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&cc_cache->json_resp, VWSS_SP_HTTP_CODE_400);
            break;

        case VWSS_API_STATUS_SERVICE_UNAVAILABLE:
            if (!SYSTEM_STATUS_IS_OK(status =
                                     VWS_Format_Uint32_Property_To_JSON(&cc_cache->json_resp,
                                     JSON_STRING_CODE, VWSS_SP_HTTP_CODE_503)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                                         VWS_Format_String_Property_To_JSON(&cc_cache->json_resp,
                                         JSON_STRING_MESSAGE, CCS_SERVICE_UNAVAILABLE_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&cc_cache->json_resp, VWSS_SP_HTTP_CODE_503);
            break;

        case VWSS_API_STATUS_CONTENT_NOT_FOUND:
            VWS_JSON_Set_Http_Status(&cc_cache->json_resp, VWSS_SP_HTTP_CODE_204);
            break;

        default:
        if (!SYSTEM_STATUS_IS_OK(status =
                                 VWS_Format_Uint32_Property_To_JSON(&cc_cache->json_resp,
                                 JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
                                    VWS_Format_String_Property_To_JSON(&cc_cache->json_resp,
                                    JSON_STRING_MESSAGE, CCS_INTERNAL_ERROR_MSG)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
        }
        VWS_JSON_Set_Http_Status(&cc_cache->json_resp, VWSS_SP_HTTP_CODE_500);
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&cc_cache->json_resp)))      /* } */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

