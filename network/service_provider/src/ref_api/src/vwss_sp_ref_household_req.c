/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO/NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Service Provider Referemce API implementation
*  Task/Module Name     : sp ref household
*  File Name                   : vwss_sp_ref_household_req.c
*  Author                       : Sourav Dutta
*  Originated                  : 18-July-2016
*
*  Description         : This file provides the interfaces to interact with the REF household module
*
******************************************************************************/
    /* standard library includes */
#include "time.h"
    /* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemutil_json.h"

#include "apicagen.h"
#include "locator.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vws_mem.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_ref_household.h"
#include "vws_platform.h"
#include "vwss_util.h"
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "tms.h"
#endif
#include "dpa_json_ref_common.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

static SYSTEM_STATUS InitialiseRefHouseholdContext(SP_REF_HOUSEHOLD_CONTEXT *ctx);
static SYSTEM_STATUS TerminateRefHouseholdContext(SP_REF_HOUSEHOLD_CONTEXT *ctx);
static SYSTEM_STATUS RefHouseholdParsePath(SP_REF_HOUSEHOLD_CONTEXT *ctx);
static SYSTEM_STATUS VerifyRefHouseholdQuerySupport(SP_REF_HOUSEHOLD_CONTEXT *ctx);
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
static SYSTEM_STATUS ParseQueryString(SP_REF_HOUSEHOLD_CONTEXT *ctx);
#endif

SYSTEM_STATUS VWSS_SP_Ref_Household_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_REF_HOUSEHOLD_CONTEXT ctx = {request_params, {0}};
    int str_operation_ret_status  = 0;
    char *err_data_buffer = NULL;
    uint32_t err_data_value =NULL;

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("invalid request params"));
        return VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("request params - pathLength[%d] path[%s]\n  \
                queryLength[%d] query[%s]\n \
                payloadLength[%d] payload[%s]",
                ctx.request_params->path_length, ctx.request_params->path,
                ctx.request_params->query_length, ctx.request_params->query,
                ctx.request_params->payload_length, ctx.request_params->payload));
    do{
        if (!SYSTEM_STATUS_IS_OK(InitialiseRefHouseholdContext(&ctx)))
        {
            VWSS_LOG_ERROR(("InitialiseRefHouseholdContext failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(RefHouseholdParsePath(&ctx)))
        {
            VWSS_LOG_ERROR(("Path parsing failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(VerifyRefHouseholdQuerySupport(&ctx)))
        {
            VWSS_LOG_ERROR(("unsupported method [%s]",ctx.request_params->method));
            break;
        }
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
        if(ctx.req_type == REF_HOUSEHOLD_REQ_TYPE_CREDENTIALS)
        {
            /*Just an additional check to avoid query string parsing for any query other than credentials.*/
            if (!SYSTEM_STATUS_IS_OK(ctx.status = ParseQueryString(&ctx)))
            {
                VWSS_LOG_ERROR(("ParseQueryString failed !!!!"));
                break;
            }
        }
#endif

        switch(ctx.req_type)
        {
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
            case REF_HOUSEHOLD_REQ_TYPE_CREDENTIALS:
                if (!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ExecReqAndFrameJSONResp(&ctx)))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_Ref_Household_ExecReqAndFrameJSONResp failed"));
                }
                break;
#endif
            case REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN:
            case REF_HOUSEHOLD_REQ_TYPE_PURCHASE_PIN:
                /* As of now purchase PIN is same as parental PIN */
                /* No separate implementation for purchase PIN, unsing same parental PIN API */
                if (!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ValidateAndUpdatePin(&ctx, REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN)))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_Ref_Household_ValidateAndUpdateParentalPin failed"));
                }
                break;

            case REF_HOUSEHOLD_REQ_TYPE_ADULT_PIN:
                if (!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_ValidateAndUpdatePin(&ctx, REF_HOUSEHOLD_REQ_TYPE_ADULT_PIN)))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_Ref_Household_ValidateAndUpdateAdultPin failed"));
                }
                break;

            case REF_HOUSEHOLD_REQ_TYPE_PIN_STATUS:
                if (!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_Household_GetPinStatus(&ctx, REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN)))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_Ref_Household_GetPinStatus failed"));
                }
                break;

            default:
                ctx.status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
        }
    }while(0);
    if (VWSS_API_STATUS_OK != ctx.status)
    {
        if ((REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN == ctx.req_type) ||
           (REF_HOUSEHOLD_REQ_TYPE_PURCHASE_PIN == ctx.req_type))
        {
            if (VWSS_API_STATUS_INVALID_PIN == ctx.status)
            {
                err_data_buffer = REF_HOUSEHOLD_JSON_STRING_RETRIES_LEFT;
                err_data_value = ctx.retries_left;
            }
            else if (VWSS_API_STATUS_PIN_MAX_RETRIES_EXCEEDED == ctx.status)
            {
                err_data_buffer = REF_HOUSEHOLD_JSON_STRING_TIME_LEFT;
                err_data_value = ctx.time_left;
            }

            if (!SYSTEM_STATUS_IS_OK(ctx.status = VWS_UTIL_FormRefErrorJsonEx(
                                    &ctx.json_resp, ctx.status, err_data_buffer,
                                    &err_data_value)))
            {
                VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJsonEx failed"));
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(ctx.status = VWS_UTIL_FormRefErrorJson(
                                                   &ctx.json_resp, ctx.status)))
        {
            VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson failed"));
        }
    }
    else
    {
        /*return time left and retry count as json format*/
        if(REF_HOUSEHOLD_REQ_TYPE_PIN_STATUS  == ctx.req_type)
        {
            ctx.request_params->response_callback(ctx.request_params->user_data,
                                              VWSS_SP_HTTP_CODE_200,
                                              ctx.json_resp.size + ctx.json_resp.offset,
                                              "application/json",
                                              true,
                                              NULL,
                                              ctx.json_resp.buffer,
                                              ctx.json_resp.offset,
                                              false);
        } /*Handling for POST method only bcoz there is no json response in success case*/
        else if ((ERR_IS_OK(strcmp_s((const char*)ctx.request_params->method, sizeof(ctx.request_params->method),
            HTTP_REQ_POST, &str_operation_ret_status)) &&(str_operation_ret_status == 0)))
        {
            ctx.request_params->response_callback(ctx.request_params->user_data,
                                      VWSS_SP_HTTP_CODE_200,
                                      0,
                                      NULL,
                                      true,
                                      NULL,
                                      NULL,
                                      0,
                                      false);
        }
        VWSS_LOG_INFO(("response_callback 200 OK !!"));
    }
    if (!SYSTEM_STATUS_IS_OK(TerminateRefHouseholdContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateRefHouseholdContext failed"));
    }
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}


/*Init context JSON*/
static SYSTEM_STATUS InitialiseRefHouseholdContext(SP_REF_HOUSEHOLD_CONTEXT *ctx)
{
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("InitJsonContext failed"));
        ctx->status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        /* Initialise the response */
        ctx->json_resp.respCb = ctx->request_params->response_callback;
        ctx->json_resp.userData = ctx->request_params->user_data;
        ctx->status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(ctx->status);
    return ctx->status;
}

static SYSTEM_STATUS VerifyRefHouseholdQuerySupport(SP_REF_HOUSEHOLD_CONTEXT *ctx)
{
    VWSS_LOG_FN_ENTRY();

    ctx->status = VWSS_API_STATUS_OK;

    if (REF_HOUSEHOLD_REQ_TYPE_CREDENTIALS == ctx->req_type)
    {
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
        if (HTTP_GET != ctx->request_params->method_code)
        {
            ctx->status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        }
#else
        ctx->status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif
    }

    VWSS_LOG_FN_EXIT(ctx->status);
    return ctx->status;
}


/*Terminate context JSON*/
static SYSTEM_STATUS TerminateRefHouseholdContext(SP_REF_HOUSEHOLD_CONTEXT *ctx)
{
    VWSS_LOG_FN_ENTRY();

    ctx->status = VWSS_API_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        ctx->status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(ctx->status);
    return ctx->status;
}

/*Parse household path */
static SYSTEM_STATUS RefHouseholdParsePath(SP_REF_HOUSEHOLD_CONTEXT *ctx)
{
    USHORT count = 0;
    UBYTE keyword[MAX_STRING_LENG] = {0};
    ctx->status = VWSS_API_STATUS_OK;
    ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_INVALID;
    int str_operation_ret_status  = 0;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    /*validate method is GET/POST, other than those method are not allowed*/
    if (!(ctx->request_params->method_code == HTTP_POST ||
              ctx->request_params->method_code == HTTP_GET))
    {
        VWSS_LOG_ERROR(("Invalid method"));
        ctx->status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        return ctx->status;
    }

    do{
        (void)memset_s((void*)keyword, MAX_STRING_LENG, '\0', MAX_STRING_LENG);

        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        /*validate request for household*/
        if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_REQ_HOUSEHOLD,
            &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            /*get device id*/
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_DEVICE_LENGTH - 1), ctx->household_id);

            if (!strnlen_s((const char*)ctx->household_id,MAX_DEVICE_LENGTH))
            {
                VWSS_LOG_ERROR((" Invalid Household ID or House hold id is missing"));
                ctx->status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetDeviceId(device_id) ||
                    ERR_IS_NOTOK(strcmp_s((const char *)device_id, CA_STB_MAX_DATA_LENGTH,
                            (const char*)ctx->household_id, &str_operation_ret_status)))
            {
                VWSS_LOG_ERROR((" Getting device ID failed"));
                /* Getting device id failed/strcmp_s failed due to constraint failure */
                ctx->status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else if (str_operation_ret_status)
            {
                if(ERR_IS_NOTOK(strcmp_s( (const char*)ctx->household_id, CA_STB_MAX_DATA_LENGTH,REF_HOUSEHOLD_ME, &str_operation_ret_status))
                    ||(str_operation_ret_status != 0))
                {
                    VWSS_LOG_ERROR((" String operation failed"));
                    /*house hold id in URI does not match even "me" */
                    ctx->status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }
            }

        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_REQ_HOUSEHOLD_PINS,
                &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_INVALID;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_REQ_HOUSEHOLD_NOTIFICATIONS,
                &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_INVALID;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_REQ_HOUSEHOLD_CREDENTIALS,
                &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_CREDENTIALS;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_REQ_HOUSEHOLD_PARENTAL_PIN,
                &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_REQ_HOUSEHOLD_PURCHASE_PIN,
                &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_PURCHASE_PIN;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword,sizeof(keyword),REF_REQ_HOUSEHOLD_ADULT_PIN,
                &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_ADULT_PIN;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword,sizeof(keyword),REF_REQ_HOUSEHOLD_PIN_STATUS,
                &str_operation_ret_status)) && (str_operation_ret_status == 0))
        {
            ctx->req_type = REF_HOUSEHOLD_REQ_TYPE_PIN_STATUS;
        }
        else
        {
            if (strnlen_s((void*)keyword,MAX_STRING_LENG))
            {
                VWSS_LOG_ERROR(("Invalid resource requested"));
                ctx->status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }
            break;
        }

    }while(count < (ctx->request_params->path_length - 1));

    VWSS_LOG_FN_EXIT(ctx->status);
    return ctx->status;
}

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
static SYSTEM_STATUS ParseQueryString(SP_REF_HOUSEHOLD_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    size_t query_offset = 0U;
    size_t param_name_len  = 0U;
    size_t param_value_len = 0U;
    const char *param_name = NULL;
    const char *param_value = NULL;
    uint8_t *in_param_val = NULL;
    uint16_t tms_host_id = TMS_INVALID_HOST_ID;
    int safec_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (ctx->request_params->query == NULL)
        {
            VWSS_LOG_ERROR(("ParseQueryString query null \n"));
            break;
        }

        VWSS_Parse_Restful_Query_String((const char *)ctx->request_params->query,
                                    (size_t)ctx->request_params->query_length,
                                    &query_offset,
                                    &param_name,
                                    &param_name_len,
                                    &param_value,
                                    &param_value_len);

        VWSS_LOG_INFO(("Process parameter :"
            "len=%u name=\"%s\" \n"
            "value_len=%u value=\"%s\" \n",
            param_name_len, param_name, param_value_len, param_value));

        if ((!param_name) || (!param_name_len) || (!param_value) || (!param_value_len))
        {
            ctx->host_id = 0;
            break;
        }
        else
        {
            in_param_val = (UBYTE *)VWS_alloc(param_value_len + 1);

            if(in_param_val == NULL)
            {
                VWSS_LOG_ERROR(("ParseQueryString VWS_alloc() Failed \n"));
                sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            strncpy_s((char*)(in_param_val), param_value_len+1, (const char*)param_value, param_value_len);

            if (REF_IS_PARAM_PRESENT(param_name, REF_HOUSEHOLD_TMS_HOST_ID,
                    (size_t)param_name_len, safec_ret_status))
            {
                if (sscanf((char *)in_param_val, "%u", (unsigned int*)&ctx->host_id) != 1)
                {
                    VWSS_LOG_ERROR(("Invalid hostid parameter"));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                    VWS_free(in_param_val);
                    break;
                }
                else
                {
                    TMS_GetHostId(&tms_host_id);
                    if ((tms_host_id != TMS_INVALID_HOST_ID) && (ctx->host_id == tms_host_id))
                    {
                        sys_status = VWSS_API_STATUS_OK;
                    }
                    else
                    {
                        sys_status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
                    }
                }
            }
            VWS_free(in_param_val);
            in_param_val = NULL;
        }

    } while ((query_offset + 1) < ctx->request_params->query_length);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}
#endif /*ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT*/


