/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Reference API implementation
*  Task/Module Name    : REF TEST
*  File Name           : vwss_sp_ref_test_req.c
*  Author              : msuthana
*  Originated          : 26-Sep-2017
*
*  Description         : This file provides the interfaces to interact
*                        with the REF Test API module
*
******************************************************************************/

/*################################# INCLUDE ##############################*/
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* General Includes */
#include "type.h"

/* CMCF Includes */
#include "system_common.h"

#include "vwss_diag.h"
#include "vwss_api_types.h"
#include "systemutil_json.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_ref_test.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*############################ FUNCTION PROTOTYPE #########################*/
static SYSTEM_STATUS InitialiseRefTestContext(SP_REF_TEST_CONTEXT *ctx);
static SYSTEM_STATUS ParsePath(SP_REF_TEST_CONTEXT *ctx);
static SYSTEM_STATUS VerifyMethodSupport(SP_REF_TEST_REQUEST_TYPE request_type, uint8_t *method);
static SYSTEM_STATUS ParseQuery(SP_REF_TEST_CONTEXT *ctx);
static SYSTEM_STATUS ParsePayload(SP_REF_TEST_CONTEXT *ctx);
static SYSTEM_STATUS ExecuteTestRequestAndFrameJSONResp(SP_REF_TEST_CONTEXT *ctx);
static SYSTEM_STATUS TerminateRefTestContext(SP_REF_TEST_CONTEXT *ctx);

/*########################### FUNCTION DEFINITION #########################*/

SYSTEM_STATUS VWSS_SP_Ref_Test_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_REF_TEST_CONTEXT ctx = {request_params, {0}};
    ctx.status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        ctx.status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("VWSS_SP_Ref_Test_ProcessRequest is NULL"));
        goto Exit;
    }

    VWSS_LOG_INFO(("PARAMS PathLength[%d] Path[%s]",
                    ctx.request_params->path_length, ctx.request_params->path));

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseRefTestContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseRefTestContext failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing of URL failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VerifyMethodSupport(ctx.request_type, ctx.request_params->method)))
    {
        VWSS_LOG_ERROR(("unsupported method [%s]",ctx.request_params->method));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParseQuery(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing of query failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ExecuteTestRequestAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("ExecuteTestRequestAndFrameJSONResp failed"));
    }

    if (SYSTEM_STATUS_IS_OK(ctx.status))
    {
        if ((ERR_IS_OK(strcmp_s((const char*)ctx.request_params->method, sizeof(ctx.request_params->method), HTTP_REQ_PUT, &str_operation_ret_status))
                && (!str_operation_ret_status)) ||
            (ERR_IS_OK(strcmp_s((const char*)ctx.request_params->method, sizeof(ctx.request_params->method), HTTP_REQ_DELETE, &str_operation_ret_status))
                && (!str_operation_ret_status))||
            (ERR_IS_OK(strcmp_s((const char*)ctx.request_params->method, sizeof(ctx.request_params->method), HTTP_REQ_POST, &str_operation_ret_status))
                && (!str_operation_ret_status))||
            (ERR_IS_OK(strcmp_s((const char*)ctx.request_params->method, sizeof(ctx.request_params->method), HTTP_REQ_PATCH, &str_operation_ret_status))
                && (!str_operation_ret_status)))
        {
            if (ctx.json_resp.buffer && ctx.json_resp.offset)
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
            }
            else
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

    }
    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        if (!SYSTEM_STATUS_IS_OK(ctx.status = VWS_UTIL_FormRefErrorJson(&ctx.json_resp,ctx.status)))
        {
            VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson failed"));
        }
    }
    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateRefTestContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateRefTestContext failed"));
    }

Exit:
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS VerifyMethodSupport(SP_REF_TEST_REQUEST_TYPE request_type, uint8_t *method)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if(SP_REF_TEST_REQ_TYPE_COMPONENT_TESTING == request_type)
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else if (ERR_IS_OK(strcmp_s(HTTP_REQ_GET, sizeof(HTTP_REQ_GET), (const char*)method,
                 &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        if (SP_REF_TEST_REQ_TYPE_MEMORY_PROFILE == request_type)
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePath(SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    USHORT count = 0;
    uint8_t keyword[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    ctx->request_type = SP_REF_TEST_REQ_TYPE_INVALID;

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                            SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("[1]keyword [%s]",keyword));

        if ((ERR_IS_NOTOK(strcmp_s((const char*)keyword, sizeof(keyword),
            (const char*)REF_TEST, &str_operation_ret_status)))
            || str_operation_ret_status)
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        if (!strnlen_s((char *)keyword, MAX_STRING_LENG))
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                REF_TEST_MEMORY_PROFILE, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
            status = VWSS_API_STATUS_OK;
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("[end]keyword [%s]",keyword));

            if (!strnlen_s((char *)keyword, MAX_STRING_LENG))
            {
                ctx->request_type = SP_REF_TEST_REQ_TYPE_MEMORY_PROFILE;
            }
            else
            {
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
            REF_TEST_COMPONENT_NAME, &str_operation_ret_status))
            && (!str_operation_ret_status))
        {
            status = VWSS_API_STATUS_OK;
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("[end]keyword [%s]",keyword));

            if (!strnlen_s((char *)keyword, MAX_STRING_LENG))
            {
                ctx->request_type = SP_REF_TEST_REQ_TYPE_COMPONENT_TESTING;
                strncpy_s((char *)ctx->payload_params.test_fw_params.component_name,VWS_TEMP_STRING_LENGTH_32B,keyword,strnlen_s((char *)keyword, MAX_STRING_LENG));
            }
            else
            {
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
        }

        memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
        VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("[end]keyword [%s]",keyword));

        /*For the URI to be valid, make sure there is no other keyword in URI*/
        if (strnlen_s((char *)keyword, MAX_STRING_LENG))
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            VWSS_LOG_ERROR(("Invalid URI [%s]",ctx->request_params->path));
        }
    }while(0);

    VWSS_LOG_INFO(("request_type [0x%x]", ctx->request_type));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseQuery(SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    int safec_ret_status = EOK;
    USHORT param_name_len  = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;

    VWSS_LOG_FN_ENTRY();

    switch (ctx->request_type)
    {
    case SP_REF_TEST_REQ_TYPE_MEMORY_PROFILE:
        ctx->profile_type = REF_TEST_UNKOWN_MEMORY_PROFILE;

        if (!ctx->request_params->query || ctx->request_params->query_length < 1)
        {
            VWSS_LOG_FATAL(("Query is NULL/Length is zero Leng:[%d]",
                                ctx->request_params->query_length));

            ctx->profile_type = REF_TEST_ALL_MEMORY_PROFILE;
        }
        else
        {
            VWS_UTIL_ParseRestfulQueryString(ctx->request_params->query,
                                            ctx->request_params->query_length,
                                            &query_offset,
                                            &param_name, &param_name_len,
                                            &param_value, &param_value_len);

            VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

            if (param_value && param_value_len && param_name && param_name_len)
            {
                if (REF_IS_PARAM_PRESENT(param_name, REF_TEST_COMPONENT_NAME,
                    param_name_len, safec_ret_status))
                {
                    if (REF_IS_PARAM_PRESENT(param_value, REF_TEST_COMPONENT_VWS,
                        param_value_len, safec_ret_status))
                    {
                        ctx->profile_type = REF_TEST_VWS_MEMORY_PROFILE;
                    }
                    else if (REF_IS_PARAM_PRESENT(param_value, REF_TEST_COMPONENT_DP,
                        param_value_len, safec_ret_status))
                    {
                        ctx->profile_type = REF_TEST_DP_MEMORY_PROFILE;
                    }
                }
            }
        }

        if (ctx->profile_type == REF_TEST_UNKOWN_MEMORY_PROFILE)
        {
            VWSS_LOG_ERROR(("GetRefTestMemoryProfileQueryType failed"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        break;

    default:
        VWSS_LOG_INFO(("Query not supported for request_type"));
        break;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePayload (SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;

    VWSS_LOG_FN_ENTRY();

    if (!(ctx->request_params->payload) &&
        (ctx->request_params->payload_length == 0))
    {
        VWSS_LOG_ERROR(("Payload is NULL"));
        goto Exit;
    }

    VWSS_LOG_INFO(("PARAMS PayloadLength[%d] Payload[%s]",
        ctx->request_params->payload_length, ctx->request_params->payload));
    json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (char*)ctx->request_params->payload);
    if (json_item)
    {
        sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, REF_DEVICES_DATA_FIELD_NAME,
                                                     (char *)&ctx->payload_params.test_fw_params.data,
                                                     VWS_TEMP_STRING_LENGTH_256B);
        if(sys_status==VWSS_API_STATUS_OK)
        {
            sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, REF_DEVICES_TEST_NAME_FIELD_NAME,
                                                         (char *)&ctx->payload_params.test_fw_params.testname,
                                                         VWS_TEMP_STRING_LENGTH_256B);
        }
        VWSS_LOG_INFO(("test data:%s", ctx->payload_params.test_fw_params.data));
    }
    else
    {
        VWSS_LOG_INFO(("Failed to initialize JSON param"));
        sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

Exit:
    /* Destroy JSON items */
    if (json_item)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        if (sysutil_ctx != NULL)
        {
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
            sysutil_ctx = NULL;
        }
        json_item = NULL;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS InitialiseRefTestContext(SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (VWS_STATUS_OK != VWS_JSON_Context_Init(&ctx->json_resp))
    {
        VWSS_LOG_ERROR(("InitJsonContext failed.."));
    }
    else
    {
        /* Initialise the response */
        ctx->json_resp.respCb = ctx->request_params->response_callback;
        ctx->json_resp.userData = ctx->request_params->user_data;
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS TerminateRefTestContext(SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&ctx->json_resp))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ExecuteTestRequestAndFrameJSONResp(SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    switch (ctx->request_type)
    {
        case SP_REF_TEST_REQ_TYPE_MEMORY_PROFILE:
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_Test_ProcessMemoryProfileRequest(ctx)))
            {
                VWSS_LOG_ERROR(("ProcessMemoryProfileRequest failed"));
            }
            break;

        case SP_REF_TEST_REQ_TYPE_COMPONENT_TESTING:
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_Test_ProcessCompTestRequest(ctx)))
            {
                VWSS_LOG_ERROR(("VWSS_Ref_ProcessCompTestRequest status[0x%x]",status));
            }
            break;

        default:
            VWSS_LOG_ERROR(("Unsupported Method.."));
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
    }

   VWSS_LOG_FN_EXIT(status);
   return status;
}



