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
*  File Name           : vwss_sp_ccs_req.c
*  Author              : Vamsi Krishna U
*  Originated          : 04-July-2014
*
*  Description         : This file provides the interfaces to interact
*                        with the CCS module

*
******************************************************************************/

/* standard library includes */
#include "time.h"
#include "sqlite3.h"

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"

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

/***************Static Macros*****************************************/

/***************Static Structures**************************************/

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS ParsePath(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS InitialiseCCSContext(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS TerminateCCSContext(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS FrameErrorJSONResponse(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorInfo(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ParsePayload (SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ParseSnapshotPayload(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ParseControlkeyPayload(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ParseSpeedValue(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ParsePositionValue(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ParseVolumeMuteLevel(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ParsePlayoutMainParam(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx);

/******************************************************************************
 *  Function Name : VWSS_SP_CCS_ProcessRequest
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
SYSTEM_STATUS VWSS_SP_CCS_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_CCS_CONTEXT ctx = {request_params, 0};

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

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseCCSContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseCCSContext failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Prasing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VWSS_SP_CCS_ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_CCS_ExecReqAndFrameJSONResp failed"));
    }
    else
    {
        ctx.status = VWSS_API_STATUS_OK;
    }
    if(SYSTEM_STATUS_IS_OK(ctx.status))
    {
    if(strcmp(ctx.request_params->method, HTTP_REQ_PUT) == 0)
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
    if (!SYSTEM_STATUS_IS_OK(ctx.status = FrameErrorJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FrameErrorJSONResponse failed"));
        }
    }
    if(ctx.resp_ret_type != CCS_RESPONSE_RETURN_TYPE_ASYNC)
    {
    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateCCSContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateCCSContext failed"));
    }
    }
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS ParsePath(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT count = 0;
    OPERATING_MODES stb_mode = 0;

    VWSS_LOG_FN_ENTRY();

    if (STRNCMP((char*)ctx->request_params->path, (char*)CCS_PATH_DEVICES, (char *)CCS_PATH_DEVICES))
    {
        count = strlen(CCS_PATH_DEVICES);
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_DEVICE_LENGTH - 1), ctx->device_id);

        if (!strlen((char*)ctx->device_id))
        {
            VWSS_LOG_ERROR(("Invalid Device ID...."));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else if (STRCMP((char*)(ctx->request_params->path + count),
                        CCS_PATH_KEY))
        {
            ctx->ccs_req_type = CCS_REQ_TYPE_CONTROL_KEY;
            status = VWSS_API_STATUS_OK;
        }
        else if (STRCMP((char*)(ctx->request_params->path + count),
                        CCS_PATH_FTISETUP))
        {
            ctx->ccs_req_type = CCS_REQ_TYPE_PLATFORM_FTI_SETUP;
            status = VWSS_API_STATUS_OK;
        }
        else if (OK != APIGetSTBOperatingMode(&stb_mode))
        {
            VWSS_LOG_ERROR(("APIGetSTBOperatingMode Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if(stb_mode == STANDBY_MODE)
        {
             /* If the STB mode is standby return "service unavailable" for any CCS get request*/
            status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
        }
        else if (STRNCMP((char*)(ctx->request_params->path + count),
                                (char*)CCS_PATH_PLAYOUT_MAIN, (char*)CCS_PATH_PLAYOUT_MAIN))
        {
            ctx->ccs_req_type = CCS_REQ_TYPE_MAIN_PLAYOUT;
            count += strlen(CCS_PATH_PLAYOUT_MAIN);
            status = VWSS_API_STATUS_OK;
            if (!STRCMP((char*)(ctx->request_params->path + count), ""))
            {
               if (STRCMP((char*)(ctx->request_params->path + count),
                        CCS_PATH_SPEED))
               {
                   ctx->ccs_req_type = CCS_REQ_TYPE_MAIN_SPEED;
               }
               else if (STRCMP((char*)(ctx->request_params->path + count),
                        CCS_PATH_POSITION))
               {
                  ctx->ccs_req_type = CCS_REQ_TYPE_MAIN_POSITION;
               }
        else if (STRCMP((char*)(ctx->request_params->path + count),
                        CCS_PATH_VOLUME))
            {
                ctx->ccs_req_type = CCS_REQ_TYPE_MAIN_VOLUME;
            }
#ifdef ENABLE_RCE_SUPPORT
               else if(STRCMP((char*)(ctx->request_params->path + count),
                     CCS_PATH_SNAPSHOT))
               {
                  ctx->ccs_req_type = CCS_REQ_TYPE_MAIN_SNAPSHOT;
               }
#endif
               else
               {
                  status = VWSS_API_STATUS_INVALID_PARAMETER;
                  VWSS_LOG_ERROR(("ParsePath -- Invalid PATH : [%s]", ctx->request_params->path));
               }
            }
        }
        else if (STRCMP((char*)(ctx->request_params->path + count),
                        CCS_PATH_UI_DIALOG))
        {
            ctx->ccs_req_type = CCS_REQ_TYPE_UI_DIALOG;
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePayload (SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if(strcmp(ctx->request_params->method, HTTP_REQ_PUT) == 0)   /*Not for GET*/
        {
            if (ctx->ccs_req_type == CCS_REQ_TYPE_PLATFORM_FTI_SETUP)
            {
                /* No payload required for this request type, hence return STATUS_OK */
                break;
            }
            json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,(char*)ctx->request_params->payload);

#ifdef ENABLE_RCE_SUPPORT
            if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_SNAPSHOT)
            {
                sys_status = ParseSnapshotPayload(json_item,ctx);
            }
#endif /* ENABLE_RCE_SUPPORT */

            if(json_item)
            {
                if (ctx->ccs_req_type == CCS_REQ_TYPE_CONTROL_KEY)
                {
                        sys_status = ParseControlkeyPayload(json_item,ctx);
                }
                if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_SPEED)
                {
                        sys_status = ParseSpeedValue(json_item,ctx);
                }
                if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_POSITION)
                {
                        sys_status = ParsePositionValue(json_item,ctx);
                }
                if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_VOLUME)
                {
                    sys_status =ParseVolumeMuteLevel(json_item,ctx);
                }
                if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_PLAYOUT)
                {
                        sys_status =ParsePlayoutMainParam(json_item,ctx);
                }
                if (json_item)
                {
                    SYSTEMUTIL_JSON_Item_Delete(json_item);
                    if (sysutil_ctx != NULL)
                    {
                        VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
                        sysutil_ctx = NULL;
                    }
                    json_item=NULL;
                }
            }
            else
            {
                sys_status=VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
    } while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS InitialiseCCSContext(SP_CCS_CONTEXT *ctx)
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

static SYSTEM_STATUS TerminateCCSContext(SP_CCS_CONTEXT *ctx)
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

static SYSTEM_STATUS FrameErrorJSONResponse(SP_CCS_CONTEXT *ctx)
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

static SYSTEM_STATUS AddErrorInfo(SP_CCS_CONTEXT *ctx)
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
                JSON_STRING_MESSAGE, CCS_INTERNAL_ERROR_MSG)))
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
                JSON_STRING_MESSAGE, CCS_INVALID_PARAM_MSG)))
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
                JSON_STRING_MESSAGE, CCS_MANDATORY_PARAM_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_400);
        break;

        case VWSS_API_STATUS_SERVICE_UNAVAILABLE:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_CODE, VWSS_SP_HTTP_CODE_503)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_STRING_MESSAGE, CCS_SERVICE_UNAVAILABLE_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_503);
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
                JSON_STRING_MESSAGE, CCS_DATA_UNAVAILABLE_MSG)))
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
                JSON_STRING_MESSAGE, CCS_INTERNAL_ERROR_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseSnapshotPayload(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (json_item == NULL)
        {
            VWSS_LOG_ERROR(("invalid Payload in the snapshot request"));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "width", (uint32_t*)&ctx->payload_params.snapshot.width);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseSnapshotPayload. Failed to get width string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParseSnapshotPayload. width: %d\n", ctx->payload_params.snapshot.width));

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "height", (uint32_t*)&ctx->payload_params.snapshot.height);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseSnapshotPayload. Failed to get height string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParseSnapshotPayload. height: %d\n", ctx->payload_params.snapshot.height));

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "format", (char*)&ctx->payload_params.snapshot.format);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseSnapshotPayload. Failed to get format string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParseSnapshotPayload. format: %s\n", ctx->payload_params.snapshot.format));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS ParseControlkeyPayload(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "messagetype", (UBYTE*)&ctx->payload_params.control_key.message_type);

        /*Message_type for Key event is 4*/
        if ( (sys_status != VWSS_API_STATUS_OK) || (ctx->payload_params.control_key.message_type != VWSS_KEY_MSG_TYPE) )
        {
            VWSS_LOG_ERROR(("ParseControlkeyPayload. Failed to get messagetype: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(( "ParseControlkeyPayload.messagetype: %d\n", ctx->payload_params.control_key.message_type));

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "down-flag", (UBYTE*)&ctx->payload_params.control_key.down_flag);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseControlkeyPayload.messagetype. Failed to get down-flag string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParseControlkeyPayload.down_flag: %d\n",ctx->payload_params.control_key.down_flag));

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "key", (uint32_t*)&ctx->payload_params.control_key.key_val);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseControlkeyPayload.key  Failed to get format string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParseControlkeyPayload.key: %d\n", ctx->payload_params.control_key.key_val));

    }while(0);


    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseSpeedValue(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "playbackSpeed", (uint32_t*)&ctx->payload_params.playout_main_put_param.speed);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseSpeedValue  Failed to get format string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        VWSS_LOG_INFO(("ParseSpeedValue: %d\n", ctx->payload_params.playout_main_put_param.speed));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParsePositionValue(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "position", (uint32_t*)&ctx->payload_params.playout_main_put_param.position);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParsepositionValue  Failed to get format string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        VWSS_LOG_INFO(("ParseipositionValue: %d\n", ctx->payload_params.playout_main_put_param.position));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}


static SYSTEM_STATUS ParseVolumeMuteLevel(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "level", (UBYTE*)&ctx->payload_params.playout_main_put_param.volume_level);

        if (sys_status != VWSS_API_STATUS_OK )
        {
            VWSS_LOG_ERROR(("ParseVolumeMuteLevel. Failed to get volume level: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(( "ParseVolumeMuteLevel  volume level  %d\n", ctx->payload_params.playout_main_put_param.volume_level));

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "mute", (UBYTE*)&ctx->payload_params.playout_main_put_param.mute);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseVolumeMuteLevel. Failed to get mute status: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO((":parseVolumeMuteLevel mute  %d\n",ctx->payload_params.playout_main_put_param.mute));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS ParsePlayoutMainParam(SYSTEMUTIL_JSON_Item json_item,SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item object=NULL;

    VWSS_LOG_FN_ENTRY();

    do
    {
        object = SYSTEMUTIL_JSON_Object_GetItem(json_item,"instance");
        if(object == NULL)
        {
            VWSS_LOG_ERROR(("ParsePlayoutMainParam. Failed to get json object for instance\n"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        sys_status = VWSS_UTIL_GetItemValueFromJSON(object, "id", (UBYTE*)&ctx->payload_params.playout_main_put_param.instance_id);

        if (sys_status != VWSS_API_STATUS_OK )
        {
            VWSS_LOG_ERROR(("ParsePlayoutMainParam. Failed to get instance id: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(( "ParsePlayoutMainParam  instance id  %s\n", ctx->payload_params.playout_main_put_param.instance_id));

        object=NULL;
        object = SYSTEMUTIL_JSON_Object_GetItem(json_item,"playerState");
        if(object == NULL)
        {
            VWSS_LOG_ERROR(("ParsePlayoutMainParam. Failed to get json object for playerState\n"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        sys_status = VWSS_UTIL_GetItemValueFromJSON(object, "position", (UBYTE*)&ctx->payload_params.playout_main_put_param.position);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParsePlayoutMainParam. Failed to get position: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParsePlayoutMainParam  %d\n",ctx->payload_params.playout_main_put_param.position));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

