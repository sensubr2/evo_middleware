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
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP REF PLATFORM
*  File Name           : vwss_sp_ref_platform_req.c
*  Author              : Anusha K
*  Originated          : 11-July-2017
*
*  Description         : This file provides the interfaces to interact
*                        with the REF platform module
*
******************************************************************************/

#include <stdlib.h>

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemutil_json.h"

/* APP ENGINE INCLUDES */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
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
#include "content_util.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"
#include "storage.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_json.h"
#include "dpa_json_util.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_util.h"
#include "vws_ref_error.h"
#include "vwss_sp_ref_platform.h"

#include "vws_platform.h"
#include "vws_cmn_cfg.h"


static SYSTEM_STATUS InitialiseRefPlatformContext(SP_REF_PLATFORM_CONTEXT *ctx);
static SYSTEM_STATUS ParsePath(SP_REF_PLATFORM_CONTEXT *ctx);
static SYSTEM_STATUS VerifyMethodSupport(uint8_t *method);
static SYSTEM_STATUS ParsePayload(SP_REF_PLATFORM_CONTEXT *ctx);
static SYSTEM_STATUS ParseStorageType(SYSTEMUTIL_JSON_Item json_item,SP_REF_PLATFORM_CONTEXT *ctx);
static SYSTEM_STATUS ValidateIPAddressofClient(VWSS_SP_REQUEST_PARAMS *params);
static SYSTEM_STATUS TerminateRefPlatformContext(SP_REF_PLATFORM_CONTEXT *ctx);

#define LOCAL_HOST "127.0.0.1"

SYSTEM_STATUS VWSS_SP_Ref_Platform_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_REF_PLATFORM_CONTEXT ctx = {request_params, {0}};
    ctx.status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is invalid"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_INFO(("PARAMS PathLength[%d] Path[%s]\n  \
                    PayloadLength[%d] Payload[%s]",
                    ctx.request_params->path_length, ctx.request_params->path,
                    ctx.request_params->payload_length, ctx.request_params->payload));

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseRefPlatformContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseRefDevicesContext failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VerifyMethodSupport(ctx.request_params->method)))
    {
        VWSS_LOG_ERROR(("unsupported method [%s]",ctx.request_params->method));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VWSS_SP_Ref_Platform_ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_REF_DEVICES_ExecReqAndFrameJSONResp failed"));
    }
    else
    {
        ctx.status = VWSS_API_STATUS_OK;
    }
    if(SYSTEM_STATUS_IS_OK(ctx.status))
    {
        if(ERR_IS_OK(strcmp_s((const char*)ctx.request_params->method, sizeof(ctx.request_params->method), HTTP_REQ_PUT, &str_operation_ret_status))
                && (!str_operation_ret_status))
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
    if(ctx.resp_ret_type != REF_PLATFORM_RESPONSE_RETURN_TYPE_ASYNC)
    {
        if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateRefPlatformContext(&ctx)))
        {
            VWSS_LOG_ERROR(("TerminateRefPlatformContext failed"));
        }
    }
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}


static SYSTEM_STATUS InitialiseRefPlatformContext(SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&ctx->json_resp)))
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
static SYSTEM_STATUS ValidateIPAddressofClient(VWSS_SP_REQUEST_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE dstip[MAX_IP_ADDR_LEN] = {0};
    UBYTE temp_ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    IP_VERSION version = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(VWS_STATUS_OK != VWSC_HTTPSERVER_GetClientIPFromConnection(
                        params->user_data,
                        (char *)dstip,
                        MAX_IP_ADDR_LEN))
    {
        VWSS_LOG_ERROR(("Not able to fetch the client IP address"));
    }
    else
    {
        if((ERR_IS_NOTOK(strcmp_s((const char*)dstip, sizeof(dstip), (const char*)LOCAL_HOST, &str_operation_ret_status)))
            || str_operation_ret_status)
        {
            if (OK == ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp_ip_address, &version))
            {
                if((ERR_IS_NOTOK(strcmp_s((const char*)dstip, sizeof(dstip), (const char*)temp_ip_address, &str_operation_ret_status)))
                    || str_operation_ret_status)
                {
                    status = VWSS_API_STATUS_FORBIDDEN;
                }
                else
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}
static SYSTEM_STATUS ParsePath(SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    USHORT count = 0;
    uint8_t keyword[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    ctx->ref_platform_req_type= REF_PLATFORM_REQ_TYPE_INVALID;

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("[1]keyword [%s]",keyword));

        if((ERR_IS_NOTOK(strcmp_s((const char*)keyword, sizeof(keyword), (const char*)REF_PLATFORM, &str_operation_ret_status)))
                || str_operation_ret_status)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
        status = ValidateIPAddressofClient(ctx->request_params);
        if(status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_INFO(("Client request from this IP isn't allowed"));
            break;
        }

        /* get operation type i.e storage/ factoryDefault */
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("[2]keyword [%s]",keyword));

        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_PLATFORM_STORAGE, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_PLATFORM_STORAGE_FORMAT, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_platform_req_type = REF_PLATFORM_REQ_TYPE_STORAGE_FORMAT;
            }
            else
            {
                status = VWSS_API_STATUS_FORMAT_INVALID_PARAM;
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_PLATFORM_FACTORYRESET, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_platform_req_type = REF_PLATFORM_REQ_TYPE_FACTORYRESET;
        }
        else
        {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }while(0);

    VWSS_LOG_INFO(("ref_platform_req_type [0x%x]", ctx->ref_platform_req_type));
    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS VerifyMethodSupport(uint8_t *method)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS ParsePayload (SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,(char*)ctx->request_params->payload);

    switch (ctx->ref_platform_req_type)
    {
        case REF_PLATFORM_REQ_TYPE_STORAGE_FORMAT:
            if (!json_item)
                sys_status = VWSS_API_STATUS_FORMAT_INVALID_PARAM;
            else
                sys_status = ParseStorageType(json_item,ctx);
            break;
        case REF_PLATFORM_REQ_TYPE_FACTORYRESET:
            if (json_item)
                sys_status = VWSS_API_STATUS_FACTORY_RESET_INVALID_PARAM;
            break;
        default:
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
    }
    /* Destroy JSON items */
    if(json_item)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_item);
        if (sysutil_ctx != NULL)
        {
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
            sysutil_ctx = NULL;
        }
        json_item=NULL;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS ParseStorageType(SYSTEMUTIL_JSON_Item json_item,SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    char storagetype[VWS_TEMP_STRING_LENGTH_32B] = {0};/*to extract speed from payload*/
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_REF_PLATFORM_STORAGETYPE,
                     (void *)&storagetype, VWS_TEMP_STRING_LENGTH_32B);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get 'storagetype'status :[0x%x]", sys_status));
            break;
        }
        VWSS_LOG_INFO(("storagetype:[%s]", storagetype));

        /*check if passed storagetype is syntactically correct */
        if (ERR_IS_OK(strcmp_s((const char *)storagetype, VWS_TEMP_STRING_LENGTH_32B,
                (const char *)REF_PLATFORM_STORAGE_INTERNAL, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
            if(ERR_IS_NOTOK(strcpy_s((char *)ctx->storage_type, VWS_TEMP_STRING_LENGTH_32B,
                (const char *)storagetype)))
                sys_status = VWSS_API_STATUS_ERROR;
        }
        else
        {
                sys_status = VWSS_API_STATUS_FORMAT_INVALID_PARAM;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS TerminateRefPlatformContext(SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

