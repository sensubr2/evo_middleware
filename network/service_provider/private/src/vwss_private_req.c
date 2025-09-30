/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
*  Project Name                 : Service Provider private interface APIs implementation for IPC specific
*  Task/Module Name      : SP REF 
*  File Name                        : vwss_sp_ref_private_req.c
*  Author                             : Senthil Madhavan
*  Originated                       : 20-Feb-2018
*
*  Description                      : This file provides the interfaces to interact with the REF IPC specific apis
*
******************************************************************************/

/*################################# INCLUDE ##############################*/
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"

/* CMCF Includes */
#include "system_common.h"

#include "vwss_diag.h"
#include "vwss_api_types.h"
#include "systemutil_json.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_private_api.h"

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


#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*############################ FUNCTION PROTOTYPE #########################*/
static SYSTEM_STATUS InitialiseRefPrivateContext(SP_REF_PRIVATE_CONTEXT *ctx);
static SYSTEM_STATUS ParsePath(SP_REF_PRIVATE_CONTEXT *ctx);
static SYSTEM_STATUS VerifyMethodSupport(SP_REF_PRIVATE_REQUEST_TYPE request_type, uint8_t *method);
static SYSTEM_STATUS ExecutePrivateRequestAndFrameJSONResp(SP_REF_PRIVATE_CONTEXT *ctx);
static SYSTEM_STATUS TerminateRefPrivateContext(SP_REF_PRIVATE_CONTEXT *ctx);

/*########################### FUNCTION DEFINITION #########################*/

SYSTEM_STATUS VWSS_SP_Ref_Private_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_REF_PRIVATE_CONTEXT ctx = {request_params, {0}};
    ctx.status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        ctx.status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("VWSS_SP_Ref_Private_ProcessRequest is NULL"));
        goto Exit;
    }

    VWSS_LOG_INFO(("PARAMS PathLength[%d] Path[%s]",
                    ctx.request_params->path_length, ctx.request_params->path));

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseRefPrivateContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseRefPrivateContext failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing of URL failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VerifyMethodSupport(ctx.request_type, ctx.request_params->method)))
    {
        VWSS_LOG_ERROR(("unsupported method [%s]",ctx.request_params->method));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ExecutePrivateRequestAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("ExecutePrivateRequestAndFrameJSONResp failed"));
    }

    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        if (!SYSTEM_STATUS_IS_OK(ctx.status = VWS_UTIL_FormRefErrorJson(&ctx.json_resp,ctx.status)))
        {
            VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson failed"));
        }
    }
    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateRefPrivateContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateRefPrivateContext failed"));
    }

Exit:
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS VerifyMethodSupport(SP_REF_PRIVATE_REQUEST_TYPE request_type, uint8_t *method)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s(HTTP_REQ_GET, sizeof(HTTP_REQ_GET), (const char*)method,
                 &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        if ((SP_REF_PRIVATE_REQ_TYPE_DATE_AND_TIME == request_type) ||(SP_REF_PRIVATE_REQ_TYPE_DB_DIRECTORY_NAME == request_type) )
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePath(SP_REF_PRIVATE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    USHORT count = 0;
    uint8_t keyword[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = EOK;
    //UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                            SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("[1]keyword [%s]",keyword));

        if ((ERR_IS_NOTOK(strcmp_s((const char*)keyword, sizeof(keyword),
            (const char*)REF_PRIVATE, &str_operation_ret_status)))
            || str_operation_ret_status)
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        /*get device id*/
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_DEVICE_LENGTH - 1), (uint8_t *)ctx->device_id);

        VWSS_LOG_INFO(("[2]ctx->device_id [%s]",ctx->device_id));

/* Commented to validate device ID check, once IPC passes the device ID properly then it should be 
     enbled */
#if 0
        if(VWSS_API_STATUS_OK != VWSS_UTIL_GetDeviceId(device_id)
            || ERR_IS_NOTOK(strcmp_s((const char *)device_id, sizeof(device_id),\
            (const char*)ctx->device_id, &str_operation_ret_status)))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
#endif /* #if 0 */

        memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
        /* get operation type i.e date and time or DB Directory name */
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_PRIVATE_TIME, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->request_type = SP_REF_PRIVATE_REQ_TYPE_DATE_AND_TIME;
            status = VWSS_API_STATUS_OK;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_PRIVATE_DB_DIRECTORY_NAME, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->request_type = SP_REF_PRIVATE_REQ_TYPE_DB_DIRECTORY_NAME;
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            VWSS_LOG_ERROR(("Invalid URI [%s]",ctx->request_params->path));
        }
    }while(0);

    VWSS_LOG_INFO(("request_type [0x%x]", ctx->request_type));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS InitialiseRefPrivateContext(SP_REF_PRIVATE_CONTEXT *ctx)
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

static SYSTEM_STATUS TerminateRefPrivateContext(SP_REF_PRIVATE_CONTEXT *ctx)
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

static SYSTEM_STATUS ExecutePrivateRequestAndFrameJSONResp(SP_REF_PRIVATE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    switch (ctx->request_type)
    {
        case SP_REF_PRIVATE_REQ_TYPE_DATE_AND_TIME:
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_Private_ProcessDateAndTimeRequest(ctx)))
            {
                VWSS_LOG_ERROR(("DateAndTimeRequest failed"));
            }
            break;

        case SP_REF_PRIVATE_REQ_TYPE_DB_DIRECTORY_NAME:
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_Private_ProcessDirectoryNames(ctx)))
            {
                VWSS_LOG_ERROR(("DirectoryNamesRequest failed"));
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



