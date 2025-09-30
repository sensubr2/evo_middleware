/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Target message Services
*  Task/Module Name    : SP TMS
*  File Name           : vwss_sp_tms_req.c
*  Author              : Senthil Nathan D
*  Originated          : 21-July-2015
*
*  Description         : This file provides the interfaces to interact
*                        with the TMS module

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

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_tms.h"
#include "vws_platform.h"

/***************Static Macros*****************************************/

/***************Static Structures**************************************/

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS ParsePath(SP_TMS_CONTEXT *ctx);
static SYSTEM_STATUS ParsePayload (SP_TMS_CONTEXT *ctx);
static void GetQueryStringParams(const UBYTE *query, USHORT query_len, USHORT *offset,
                                   const UBYTE **name, USHORT *name_len,
                                   const UBYTE **value, USHORT *value_len);
static SYSTEM_STATUS ParseQueryString(SP_TMS_CONTEXT *ctx);
static SYSTEM_STATUS InitialiseTMSContext(SP_TMS_CONTEXT *ctx);
static SYSTEM_STATUS TerminateTMSContext(SP_TMS_CONTEXT *ctx);
static SYSTEM_STATUS FrameErrorJSONResponse(SP_TMS_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorInfo(SP_TMS_CONTEXT *ctx);
/******************************************************************************
 *  Function Name : VWSS_SP_TMS_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_TMS_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_TMS_CONTEXT ctx = {request_params, 0};

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is NULL"));
        return VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("PARAMS PathLength[%d] Path[%s]\n  \
                    QueryLength[%d] Query[%s]\n \
                    PayloadLength[%d] Payload[%s]",
                    ctx.request_params->path_length, ctx.request_params->path,
                    ctx.request_params->query_length, ctx.request_params->query,
                    ctx.request_params->payload_length, ctx.request_params->payload));

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseTMSContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseTMSContext failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Prasing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VWSS_SP_TMS_ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_TMS_ExecReqAndFrameJSONResp failed"));
    }
    else
    {
        ctx.status = VWSS_API_STATUS_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
		if (!SYSTEM_STATUS_IS_OK(ctx.status = FrameErrorJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FrameErrorJSONResponse failed"));
        }
    }
    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateTMSContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateTMSContext failed"));
    }
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS ParsePath(SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;

    VWSS_LOG_FN_ENTRY();

    if (STRNCMP((char*)ctx->request_params->path, (char*)TMS_PATH_TMS, (char*)TMS_PATH_TMS))
    {
       if (STRNCMP((char*)(ctx->request_params->path + strlen(TMS_PATH_TMS)),
                                (char*)TMS_PATH_OTT_REGISTRATION, (char*)TMS_PATH_OTT_REGISTRATION))
        {
            ctx->tms_req_type = TMS_REQ_TYPE_OTT_REGISTRATION;
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePayload (SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(strcmp(ctx->request_params->method, HTTP_REQ_GET) == 0)
    {
        sys_status = ParseQueryString(ctx);
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static void GetQueryStringParams(const UBYTE *query, USHORT query_len, USHORT *offset,
                                   const UBYTE **name, USHORT *name_len,
                                   const UBYTE **value, USHORT *value_len)
{
    *name_len = 0;
    *value_len = 0;

    for (; ((*offset) < query_len) && query[*offset]=='&'; (*offset)++); /* skip & */

    *name = query + (*offset);
    for (; (*offset) < query_len && query[*offset] && query[*offset] != '=' && query[*offset] != '&'; (*offset)++, (*name_len)++);

    if (query[*offset] == '=')
    {
        (*offset)++;
        *value = query + (*offset);
        for (; ((*offset) < query_len) && query[*offset] && query[*offset] != '&'; (*offset)++, (*value_len)++);
    }
    else
    {
        (*offset)++;
        *value = 0;
    }
}


static SYSTEM_STATUS ParseQueryString(SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    uint16_t            query_offset = 0U;
    uint16_t            param_name_len  = 0U;
    uint16_t            param_value_len = 0U;
    const uint8_t       *param_name = NULL;
    const uint8_t       *param_value = NULL;
    uint8_t             *in_param_val = NULL;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (ctx->request_params->query == NULL)
        {
            VWSS_LOG_ERROR(("ParseQueryString query null \n"));
            break;
        }

        GetQueryStringParams(ctx->request_params->query,
            ctx->request_params->query_length,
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
            ctx->host_ID = 0;
            break;
        }
        else
        {
            in_param_val = (UBYTE *)VWS_alloc(param_value_len);

            if(in_param_val == NULL)
            {
                VWSS_LOG_ERROR(("ParseQueryString VWS_alloc() Failed \n"));
                sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            strncpy((char*)(in_param_val), (const char*)param_value, param_value_len);

            if (IS_PARAM_PRESENT((char *)param_name, TMS_HOST_ID, (size_t)param_name_len))
            {
                if (sscanf((char *)in_param_val, "%u", &ctx->host_ID) != 1)
                {
                    VWSS_LOG_ERROR(("Invalid hostid parameter"));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                    VWS_free(in_param_val);
                    break;
                }
            }
            VWS_free(in_param_val);
            in_param_val = NULL;
        }

    } while ((query_offset + 1) < ctx->request_params->query_length);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS InitialiseTMSContext(SP_TMS_CONTEXT *ctx)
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
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS TerminateTMSContext(SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS FrameErrorJSONResponse(SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_Clear_Buffer(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_Clear_Buffer Failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_ERROR)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = AddErrorInfo(ctx)))
    {
        VWSS_LOG_ERROR(("AddErrorInfo -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject -- failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddErrorInfo(SP_TMS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (ctx->status)
    {
        case VWSS_API_STATUS_ERROR:
        case VWSS_API_STATUS_INTERNAL_SERVER_ERROR:
        case VWSS_API_STATUS_UNKNOWN_ERROR:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_MESSAGE, TMS_INTERNAL_ERROR_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
        break;

        case VWSS_API_STATUS_INVALID_PARAMETER:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_CODE, VWSS_SP_HTTP_CODE_400)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_MESSAGE, TMS_INVALID_PARAM_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_400);
        break;

        case VWSS_API_STATUS_MANDATORY_PARAM_MISSING:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_CODE, VWSS_SP_HTTP_CODE_400)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_MESSAGE, TMS_MANDATORY_PARAM_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_400);
        break;

        case VWSS_API_STATUS_CONTENT_NOT_FOUND:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_MESSAGE, TMS_DATA_UNAVAILABLE_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
        break;

        default:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_CODE, VWSS_SP_HTTP_CODE_500)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_MESSAGE, TMS_INTERNAL_ERROR_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}



