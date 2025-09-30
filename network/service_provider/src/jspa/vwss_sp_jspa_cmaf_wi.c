/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
***********************************************************************
*
* Project Name     : MH_VWS
* Task/Module Name :
* File Name        : vwss_sp_jspa_cmaf_wi.c
* Author           : Prabahar K
* Description      : Provides CMAF JSPA Web intents interfaces for VWS
*
***********************************************************************/
/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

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
#include "systemconfig_private.h"
#include "systemutil_json.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apihdtv.h"
#include "apidlddg.h"
#include "locator.h"
#include "memcfg.h"
#include "apicaprv.h"

#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrintent.h"


/* VWS includes */
#include "vws_json.h"

/* Inter module includes */
#include "content_util.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vws_common.h"
#include "vwss_common.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"
#include "vwss_sp_jspa.h"
#include "vwss_sp_jspa_cmaf.h"
#include "vws_context.h"
#include "vws_mem.h"

static SYSTEM_STATUS CMAFInitJson(VWS_JSON_Context_t *json_resp,
                     VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS CMAFTermJson(VWS_JSON_Context_t *json_resp);
static STATUS HandleStartActivityResponse(UBYTE *json_string,
                     INTENT_STATUS intent_status, void *payload);
static SYSTEM_STATUS CreateJsonErrorPayload(VWS_JSON_Context_t *json_resp, Intent *intent);

SYSTEM_STATUS VWSS_SP_JSPA_HandleCMAFStartActivity(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS            status            = VWSS_API_STATUS_ERROR;
    uint16_t                 http_code         = VWSS_SP_HTTP_CODE_400;
    VWSS_SP_REQUEST_PARAMS * sp_request_params = NULL;
    Intent                   web_intent        = {0};
    int8_t *                 action_ptr        = NULL;
    int8_t *                 type_ptr          = NULL;
    int8_t *                 action_str        = NULL;
    int8_t *                 type_str          = NULL;
    int8_t *                 data_str          = NULL;
    uint8_t                  ret               = 0;
    VWS_JSON_Context_t       json_resp         = {0};
    BOOLEAN send_response = TRUE;


    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("VWSS_SP_JSPA_HandleCMAFStartActivity ... "));

    if (!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }
    do
    {
        if (VWSS_API_STATUS_OK != (CMAFInitJson(&json_resp, request_params)))
        {
            VWSS_LOG_ERROR(("CMAFInitJson failed !!"));
            break;
        }

        if (request_params->query == NULL)
        {
            VWSS_LOG_ERROR(("Query string is NULL !!"));
            send_response = FALSE;
            break;
        }

        action_ptr = (int8_t*) strtok((char*)request_params->query, "&");
        if (action_ptr == NULL)
        {
            VWSS_LOG_ERROR(("Couldnt find any intent action !!"));
            send_response = FALSE;
            break;
        }

        type_ptr = (int8_t*) strtok(NULL, "&");
        if (type_ptr == NULL)
        {
            send_response = FALSE;
            VWSS_LOG_ERROR(("Couldnt find any intent type !!"));
            break;
        }
        VWSS_LOG_INFO(("Parsed intent action[%p] type[%p] ",
            action_ptr, type_ptr));
        VWSS_LOG_INFO(("Str length of action[%d] type[%d] ",
            strlen((const char*)action_ptr), strlen((const char*)type_ptr)));

        ret = strlen((const char*)action_ptr) + 1;
        action_str =(int8_t*) VWS_alloc(ret);
        if (NULL == action_str)
        {
            VWSS_LOG_ERROR((" VWS alloc memory failed !!"));
            break;
        }
        ret = strlen((const char*)type_ptr) + 1;
        type_str =(int8_t*) VWS_alloc(ret);
        if (NULL == type_str)
        {
           VWSS_LOG_ERROR((" VWS alloc memory failed !!"));
           break;
        }

        VWSS_LOG_INFO(("request params payload_length[%d] query_length[%d] path_length[%d]",
            request_params->payload_length, request_params->query_length,
            request_params->path_length));
        data_str =(int8_t*) VWS_alloc(request_params->payload_length + 1);
        if (NULL == data_str)
        {
           VWSS_LOG_ERROR((" VWS alloc memory failed !!"));
           break;
        }

        ret = 0;
        ret = sscanf((const char*)action_ptr, "action=%s", action_str);
        if (ret != 1 )
        {
            VWSS_LOG_ERROR((" Could not find any action field in intent ...failed !!"));
            send_response = FALSE;
            break;
        }

        ret = sscanf((const char*)type_ptr, "type=%s", type_str);
        if (ret != 1 )
        {
            VWSS_LOG_INFO((" Could not find any type field in intent ... !!"));
        }

        if (request_params->payload != NULL)
        {
            memcpy(data_str, request_params->payload, request_params->payload_length);
            data_str[request_params->payload_length] = '\0';
        }
        else
        {
            VWSS_LOG_INFO(("Received null payload in intent request"));
            memset(data_str, 0, sizeof(data_str));
        }

        VWSS_LOG_INFO(("Extracted intent action[%p] type[%p] data[%p] ",
            action_str, type_str, data_str));
        VWSS_LOG_INFO(("Str length of action[%d] type[%d]",
            strlen((const char*)action_str), strlen((const char*)type_str)));

        sp_request_params =(VWSS_SP_REQUEST_PARAMS*) VWS_alloc(sizeof(VWSS_SP_REQUEST_PARAMS));
        if (NULL == sp_request_params)
        {
            VWSS_LOG_ERROR((" VWS alloc memory failed !!"));
            break;
        }

        strcpy((char*)sp_request_params->method, (const char*)request_params->method);
        sp_request_params->path              = (uint8_t *)request_params->path;
        sp_request_params->path_length       = request_params->path_length;
        sp_request_params->query             = (uint8_t *)request_params->query;
        sp_request_params->query_length      = request_params->query_length;
        sp_request_params->payload           = (uint8_t *)request_params->payload;
        sp_request_params->payload_length    = request_params->payload_length;
        sp_request_params->response_callback = request_params->response_callback;
        sp_request_params->user_data         = request_params->user_data;

        web_intent.intentAction = (UBYTE*)action_str;
        web_intent.intentType   = (UBYTE*)type_str;
        web_intent.intentData   = (UBYTE*)data_str;

        status = APPMGRSendWebIntent(&web_intent, (void*)sp_request_params, &HandleStartActivityResponse);

        if (status != OK)
        {
            VWSS_LOG_ERROR((" APPMGRSendWebIntent failed with status [%d]!!", status));
            VWS_free(sp_request_params);
            status = VWSS_API_STATUS_ERROR;
            break;
        }

        http_code = VWSS_SP_HTTP_CODE_200;
        status = VWSS_API_STATUS_OK;
    }while (0);

    if ((http_code != VWSS_SP_HTTP_CODE_200) && (TRUE == send_response))
    {
        if(VWS_STATUS_OK == CreateJsonErrorPayload(&json_resp, &web_intent))
        {
                VWSS_LOG_INFO(("sending response with json resp[%p] resp_length[%d] buf_length[%d] ",
                json_resp.buffer, json_resp.size, json_resp.size));

                request_params->response_callback(request_params->user_data, http_code,
                strlen(json_resp.buffer), VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, json_resp.buffer,
                (strlen(json_resp.buffer) + 1), false);
        }
    }

    if (action_str != NULL)
    {
        VWS_free(action_str);
    }

    if (type_str != NULL)
    {
        VWS_free(type_str);
    }

    if (data_str != NULL)
    {
        VWS_free(data_str);
    }

    CMAFTermJson(&json_resp);

    VWSS_LOG_INFO(("VWSS_SP_JSPA_HandleCMAFStartActivity exiting with status %d", status));
    return status;


}
SYSTEM_STATUS VWSS_SP_JSPA_HandleCMAFIntentResponse(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS      status            = VWSS_API_STATUS_ERROR;
    uint16_t           http_code         = VWSS_SP_HTTP_CODE_400;
    int8_t*            intent_handle_ptr = NULL;
    int8_t*            intent_status_ptr = NULL;
    uint8_t*           data_str          = NULL;
    uint32_t           intent_handle     = 0;
    INTENT_STATUS      intent_status     = INTENT_STATUS_FAILED;
    uint8_t            ret               = 0;
    VWS_JSON_Context_t json_resp         = {0};


    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("VWSS_SP_JSPA_HandleCMAFIntentResponse ... "));

    if (!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }
    do
    {
        if (VWSS_API_STATUS_OK != (CMAFInitJson(&json_resp, request_params)))
        {
            VWSS_LOG_ERROR(("CMAFInitJson failed !!"));
            break;
        }

        if (request_params->query == NULL)
        {
            VWSS_LOG_ERROR(("Query string is NULL !!"));
            break;
        }

        intent_handle_ptr = (int8_t*)strtok((char*)request_params->query, "&");
        if (intent_handle_ptr == NULL)
        {
            VWSS_LOG_ERROR(("Couldnt find any intent handle !!"));
            break;
        }

        intent_status_ptr = (int8_t*)strtok(NULL, "&");
        if (intent_status_ptr == NULL)
        {
            VWSS_LOG_ERROR(("Couldnt find any intent status !!"));
            break;
        }

        VWSS_LOG_INFO(("Parsed params intent_handle[%p] intent_status[%p] ",
            intent_handle_ptr, intent_status_ptr));

        /*extract the intent_handle */
        ret = sscanf((const char*)intent_handle_ptr, "intentHandle=%d", &intent_handle);
        if (ret != 1)
        {
            VWSS_LOG_ERROR(("failed in intent_handle str to int conversion"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        /*extract the intent_status */
        ret = sscanf((const char*)intent_status_ptr, "intentStatus=%d", (uint32_t*)&intent_status);
        if (ret != 1)
        {
            VWSS_LOG_ERROR(("failed in intent_status str to int conversion"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("request params payload length [%d]", request_params->payload_length));
        data_str =(uint8_t*) VWS_alloc(request_params->payload_length + 1);
        if (NULL == data_str)
        {
            VWSS_LOG_ERROR((" VWS alloc memory failed !!"));
            break;
        }

        /* extract the intent data */
        if (request_params->payload != NULL)
        {
            memcpy(data_str, request_params->payload, request_params->payload_length);
            data_str[request_params->payload_length] = '\0';
        }
        else
        {
            VWSS_LOG_INFO(("Received null payload in request"));
            memset(data_str, 0, sizeof(data_str));
        }

        VWSS_LOG_INFO(("Extracted from intentResponse  - intent_handle[0x%x] intent_status[%d] data[%p]",
            intent_handle, intent_status, data_str));

        if (intent_status != INTENT_STATUS_SUCCESS)
        {
            intent_status = INTENT_STATUS_FAILED;
        }
        status =  APPMGRSendWebIntentResponse(data_str, intent_handle, intent_status);

        if (status != OK)
        {
            VWSS_LOG_ERROR(("failed in APPMGRSendWebIntentResponse with status[%d]", status));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        http_code = VWSS_SP_HTTP_CODE_200;
        status = VWSS_API_STATUS_OK;
    }while (0);

    VWS_JSON_StartObject(&json_resp);
    VWS_JSON_EndObject(&json_resp);

    VWSS_LOG_INFO(("sending response with http_code[%d] json resp[%p] resp_length[%d] buf_length[%d] ",
        http_code, json_resp.buffer, json_resp.size, json_resp.size));

    request_params->response_callback(request_params->user_data, http_code,
    strlen(json_resp.buffer), VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, json_resp.buffer,
    (strlen(json_resp.buffer) + 1), false);

    if (data_str != NULL)
    {
        VWS_free(data_str);
    }

    CMAFTermJson(&json_resp);

    VWSS_LOG_INFO(("VWSS_SP_JSPA_HandleCMAFIntentResponse exiting with status %d", status));
    return status;


}
static STATUS HandleStartActivityResponse(UBYTE *json_string,
              INTENT_STATUS intent_status, void *payload)
{
    VWSS_SP_REQUEST_PARAMS *request_params = (VWSS_SP_REQUEST_PARAMS*)(payload);
    uint16_t                http_code      = VWSS_SP_HTTP_CODE_400;
    STATUS                  status         = ERROR;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("HandleStartActivityResponse ..."));
    do
    {
        if (request_params == NULL)
        {
            VWSS_LOG_ERROR(("HandleStartActivityResponse failed as request_params null !!"));
            break;
        }
        if (intent_status == INTENT_STATUS_SUCCESS)
        {
            VWSS_LOG_INFO(("processed intent successfully !!"));
            http_code = VWSS_SP_HTTP_CODE_200;
        }

        VWSS_LOG_INFO(("sending response with json resp[%p] resp_length[%d] http_code[%d] ",
            json_string, (strlen((const char*)json_string) + 1), http_code));

        request_params->response_callback(request_params->user_data, http_code,
          strlen((const char*)json_string), VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, (const char*)json_string,
          (strlen((const char*)json_string) + 1), false);

        VWS_free(request_params);
        status = OK;
    }while (0);


    VWSS_LOG_INFO(("HandleStartActivityResponse exits with status %d ", status));
    return status;

}


static SYSTEM_STATUS CMAFInitJson(VWS_JSON_Context_t *json_resp,
                     VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    /* create context for JSON response creation */
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp)))
    {
        VWSS_LOG_ERROR(("CMAFInitJson failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb = request_params->response_callback;
        json_resp->userData = request_params->user_data;

        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMAFTermJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    status = VWS_JSON_Context_Term(json_resp);

    VWSS_LOG_FN_EXIT( status);

    return status;
}

static SYSTEM_STATUS CreateJsonErrorPayload(VWS_JSON_Context_t *json_resp, Intent *intent)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();
    do
    {
        if(!json_resp || !intent)
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload :failed, Invalid Args,json_resp=%p, intent =%p",json_resp, intent));
            break;
        }
        if(VWS_STATUS_OK != (status= VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_JSON_StartObject failed !!"));
            break;
        }
        if(VWS_STATUS_OK != (status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_INTENT_ACTION,(char *)intent->intentAction)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_Format_String_Property_To_JSON for JSON_FIELD_INTENT_ACTION failed !!"));
            break;
        }
        if(VWS_STATUS_OK != (status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_INTENT_TYPE,(char *)intent->intentType?intent->intentType:"")))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_Format_String_Property_To_JSON for JSON_FIELD_INTENT_TYPE failed !!"));
            break;
        }
        if(VWS_STATUS_OK!= (status = VWS_JSON_AddItem(json_resp, JSON_FIELD_INTENT_DATA)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_JSON_AddItem for JSON_FIELD_INTENT_DATA failed !!"));
            break;
        }
        if(VWS_STATUS_OK!= (status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_JSON_StartObject failed !!"));
            break;
        }
        if(VWS_STATUS_OK!= (status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ERROR_CODE,APPMGR_INTENT_FAILURE_REASON_NO_MATCH_ERROR_CODE)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_Format_String_Property_To_JSON  for JSON_FIELD_ERROR_CODE failed !!"));
            break;
        }
        if(VWS_STATUS_OK!= (status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ERROR_DESC,APPMGR_INTENT_FAILURE_REASON_NO_MATCH)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_Format_String_Property_To_JSON for JSON_FIELD_ERROR_DESC failed !!"));
            break;
        }
        if(VWS_STATUS_OK!= (status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_JSON_EndObject failed !!"));
            break;
        }
        if(VWS_STATUS_OK!= (status =VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("CreateJsonErrorPayload: VWS_JSON_EndObject failed !!"));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT( status);

    return status;
    }


