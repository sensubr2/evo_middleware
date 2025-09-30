/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider CMAF 1.0 REST API's
*  Task/Module Name    : SP CMAF 1.0
*  File Name           : vwss_sp_cmaf_1_0_req.c
*  Author              : Prabahar Karnamaharajan
*  Originated          : 08-Feb-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the CMAF module

*
******************************************************************************/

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
#include "vwss_sp_cmaf_1_0.h"
#include "vws_platform.h"
#include "vws_mem.h"

/***************Static Macros*****************************************/

/***************Static Structures**************************************/

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS ParsePath(SP_CMAF_1_0_CONTEXT *ctx);
static SYSTEM_STATUS ParsePayload (SP_CMAF_1_0_CONTEXT *ctx);
static SYSTEM_STATUS ParseConfigureKeysPayload(SYSTEMUTIL_JSON_Item json_item, SP_CMAF_1_0_CONTEXT *ctx);
static SYSTEM_STATUS GetStringFromJson(SYSTEMUTIL_JSON_Item json_payload,
                                             const char *get_item,
                                             char **destination);
static SYSTEM_STATUS GetNumberArrayFromJson(SYSTEMUTIL_JSON_Item json_payload,
                                             uint16_t keys_count,
                                             uint32_t **keys_list);
static SYSTEM_STATUS InitialiseCMAFContext(SP_CMAF_1_0_CONTEXT *ctx);
static SYSTEM_STATUS TerminateCMAFContext(SP_CMAF_1_0_CONTEXT *ctx);
static SYSTEM_STATUS FrameErrorJSONResponse(SP_CMAF_1_0_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorInfo(SP_CMAF_1_0_CONTEXT *ctx);


/******************************************************************************
 *  Function Name : VWSS_SP_CMAF_1_0_ProcessRequest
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
SYSTEM_STATUS VWSS_SP_CMAF_1_0_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_CMAF_1_0_CONTEXT ctx = {0};

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is NULL"));
        return VWSS_API_STATUS_ERROR;
    }
    ctx.request_params = request_params;
    VWSS_LOG_INFO(("PARAMS method[%s] PathLength[%d] Path[%s]\n  \
                    QueryLength[%d] Query[%s]\n \
                    PayloadLength[%d] Payload[%s]", ctx.request_params->method,
                    ctx.request_params->path_length, ctx.request_params->path,
                    ctx.request_params->query_length, ctx.request_params->query,
                    ctx.request_params->payload_length, ctx.request_params->payload));

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseCMAFContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseCMAFContext failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp failed"));
    }
    else
    {
        ctx.status = VWSS_API_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(ctx.status))
    {
        ctx.request_params->response_callback(ctx.request_params->user_data,
                                VWSS_SP_HTTP_CODE_200,
                                strlen(ctx.json_resp.buffer),
                                VWSS_SP_CONTENT_TYPE_APPLICATION_JSON,
                                true,
                                NULL,
                                ctx.json_resp.buffer,
                                (strlen(ctx.json_resp.buffer) + 1),
                                false);

        VWSS_LOG_INFO(("response_callback 200 OK !!"));

    }

    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
        if (!SYSTEM_STATUS_IS_OK(ctx.status = FrameErrorJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FrameErrorJSONResponse failed"));
        }
    }
    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateCMAFContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateCMAFContext failed"));
    }
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS ParsePath(SP_CMAF_1_0_CONTEXT *ctx)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_INVALID_PARAMETER;
    uint32_t       count  = 0;

    VWSS_LOG_FN_ENTRY();

    if(STRCMP((char*)ctx->request_params->method, (char*)HTTP_REQ_GET))
    {
         if (STRNCMP((char*)ctx->request_params->path, (char*)CMAF_1_0_PATH_CMAF, (char*)CMAF_1_0_PATH_CMAF))
        {
            count = strlen(CMAF_1_0_PATH_CMAF);

            VWSS_LOG_INFO(("request_params path: %s", ctx->request_params->path + count));

            if (STRNCMP((char*)(ctx->request_params->path + count),
                    (char*)CMAF_1_0_PATH_LIST, (char*)CMAF_1_0_PATH_LIST))
            {
                VWSS_LOG_INFO(("CMAF_1_0_REQ_TYPE_LIST_ALL"));

                ctx->cmaf_req_type = CMAF_1_0_REQ_TYPE_LIST_ALL;

                count += strlen((char*)CMAF_1_0_PATH_LIST) + 1;
                /* if path continues more than '/cmaf/applications/' mark it as
                   a specific app request.
                 */
                if(ctx->request_params->path_length > count)
                {
                    VWSS_LOG_INFO(("CMAF_1_0_REQ_TYPE_LIST"));

                    ctx->cmaf_req_type = CMAF_1_0_REQ_TYPE_LIST;
                }

                status = VWSS_API_STATUS_OK;


            }

        }
    }
    else if((STRCMP((char*)ctx->request_params->method, (char*)HTTP_REQ_POST))  ||
            (STRCMP((char*)ctx->request_params->method, (char*)HTTP_REQ_PUT)))
    {
        if (STRNCMP((char*)ctx->request_params->path, (char*)CMAF_1_0_PATH_CMAF, (char*)CMAF_1_0_PATH_CMAF))
        {
            count = strlen(CMAF_1_0_PATH_CMAF);

            VWSS_LOG_INFO(("request_params path: %s", ctx->request_params->path + count));

            if (STRNCMP((char*)(ctx->request_params->path + count),
                (char*)CMAF_1_0_PATH_CONFIGURE_KEYS,
                (char*)CMAF_1_0_PATH_CONFIGURE_KEYS))
            {
                VWSS_LOG_INFO(("CMAF_1_0_REQ_TYPE_CONFIGURE_KEYS"));

                ctx->cmaf_req_type = CMAF_1_0_REQ_TYPE_CONFIGURE_KEYS;
                status = VWSS_API_STATUS_OK;
            }
        }
     }
     else
     {
         VWSS_LOG_ERROR(("ParsePath received unknown http method[%s] ",
            (char*)ctx->request_params->method));
     }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePayload (SP_CMAF_1_0_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;

    VWSS_LOG_FN_ENTRY();

    if((STRCMP((char*)ctx->request_params->method, (char*)HTTP_REQ_POST)) ||
       (STRCMP((char*)ctx->request_params->method, (char*)HTTP_REQ_PUT)))   /*Not for GET*/
    {
        json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (char*)ctx->request_params->payload);

        if(ctx->cmaf_req_type == CMAF_1_0_REQ_TYPE_CONFIGURE_KEYS)
        {
            sys_status = ParseConfigureKeysPayload(json_item, ctx);
            VWSS_LOG_INFO(("ParseConfigureKeysPayload returns status,%x", sys_status));
        }
        if (json_item)
        {
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
        }
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS ParseConfigureKeysPayload(SYSTEMUTIL_JSON_Item json_item, SP_CMAF_1_0_CONTEXT *ctx)
{
    SYSTEM_STATUS              sys_status   = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item       keylist_item = NULL;
    SYSTEMUTIL_JSON_Item_Type  get_type     = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;


    VWSS_LOG_FN_ENTRY();

    do
    {
        if (json_item == NULL)
        {
            VWSS_LOG_ERROR(("Invalid Payload in cmaf configure keys request"));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        sys_status = GetStringFromJson(json_item, JSON_STRING_PACKAGE_ID,
            (char**)&(ctx->payload_params.configure_keys.package_id));
        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseConfigureKeysPayload Failed to get packageId: %x", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        sys_status = GetStringFromJson(json_item, JSON_STRING_APPLICATION_ID,
            (char**)&(ctx->payload_params.configure_keys.application_id));
        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseConfigureKeysPayload Failed to get applicationId: %x", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        VWSS_LOG_INFO(("ParseConfigureKeysPayload packageId: %p applicationId: %p",
            ctx->payload_params.configure_keys.package_id,
            ctx->payload_params.configure_keys.application_id));

        if ((keylist_item = SYSTEMUTIL_JSON_Object_GetItem(json_item, JSON_STRING_KEYS_LIST)) == NULL)
        {
            VWSS_LOG_ERROR(("ParseConfigureKeysPayload couldnt find item %s ", JSON_STRING_KEYS_LIST));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if ((get_type = SYSTEMUTIL_JSON_Item_GetType(keylist_item)) != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            VWSS_LOG_ERROR(("ParseConfigureKeysPayload  keylist is not found to be array type, type %d ", get_type));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        ctx->payload_params.configure_keys.keys_count = SYSTEMUTIL_JSON_Array_GetSize(keylist_item);

        sys_status = GetNumberArrayFromJson(keylist_item, ctx->payload_params.configure_keys.keys_count,
            &(ctx->payload_params.configure_keys.keys_list));
        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("GetNumberArrayFromJson Failed to get keys from array, status %x", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}
static SYSTEM_STATUS GetStringFromJson(SYSTEMUTIL_JSON_Item json_payload,
                                             const char *get_item,
                                             char **destination)
{
    SYSTEM_STATUS              sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item       json_item  = NULL;
    SYSTEMUTIL_JSON_Item_Type  get_type   = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    const char                *str_value  = NULL;
    uint32_t                   str_length = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(json_payload, get_item)) == NULL)
        {
            VWSS_LOG_ERROR(("GetStringFromJson couldnt find item %s ", get_item));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if ((get_type = SYSTEMUTIL_JSON_Item_GetType(json_item)) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
        {
            VWSS_LOG_ERROR(("GetStringFromJson item is not string type, itemType %d ", get_type));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if ((str_value = SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
        {
            VWSS_LOG_ERROR(("GetStringFromJson item value is null"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if ((str_length = strlen(str_value)) <= 0)
        {
            VWSS_LOG_ERROR(("GetStringFromJson string length is not greater than zero"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if ((*destination = (char*)VWS_alloc(str_length + 1)) == NULL)
        {
            VWSS_LOG_ERROR(("GetStringFromJson calloc failed, size %d", str_length + 1));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        memcpy(*destination, str_value, str_length);
        (*destination)[str_length] = '\0';

        VWSS_LOG_INFO(("GetStringFromJson got [%p] for item [%s]",*destination, get_item));
        sys_status = VWSS_API_STATUS_OK;

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS GetNumberArrayFromJson(SYSTEMUTIL_JSON_Item json_payload,
                                             uint16_t keys_count,
                                             uint32_t **keys_list)
{
    SYSTEM_STATUS              sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item_Type  get_type   = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    SYSTEMUTIL_JSON_Item       key_item   = 0;
    uint32_t                   indx       = 0;


    VWSS_LOG_FN_ENTRY();
    if(keys_count != 0)
    {
        *keys_list = (uint32_t*) VWS_alloc(keys_count * sizeof(uint32_t));
        if(*keys_list != NULL)
        {
            for(indx = 0; indx < keys_count; indx++)
            {
                key_item = SYSTEMUTIL_JSON_Array_GetItem(json_payload, indx);
                if((get_type = SYSTEMUTIL_JSON_Item_GetType(key_item)) != SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)
                {
                    VWSS_LOG_ERROR(("GetNumberArrayFromJson failed in item type, index %d item_type[%d]",
                        indx, get_type));
                    sys_status = VWSS_API_STATUS_ERROR;
                    break;
                }
                (*keys_list)[indx] = SYSTEMUTIL_JSON_Item_GetUInt32(key_item);
                VWSS_LOG_INFO(("GetNumberArrayFromJson got key_value[%d] for index[%d] ",
                    (*keys_list)[indx], indx));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("GetNumberArrayFromJson failed to allocate memory, size %d ",
                (keys_count * sizeof(uint32_t))));
            sys_status = VWSS_API_STATUS_ERROR;
        }
    }
    else
    {
        VWSS_LOG_INFO(("GetNumberArrayFromJson got keys_count[%d] ", keys_count));
        *keys_list = NULL;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS InitialiseCMAFContext(SP_CMAF_1_0_CONTEXT *ctx)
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
        ctx->cmaf_req_type = CMAF_1_0_REQ_TYPE_INVALID;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS TerminateCMAFContext(SP_CMAF_1_0_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    if(ctx->cmaf_req_type == CMAF_1_0_REQ_TYPE_CONFIGURE_KEYS)
    {
        if(ctx->payload_params.configure_keys.package_id != NULL)
        {
            VWS_free(ctx->payload_params.configure_keys.package_id);
            ctx->payload_params.configure_keys.package_id = NULL;
        }

        if(ctx->payload_params.configure_keys.application_id != NULL)
        {
            VWS_free(ctx->payload_params.configure_keys.application_id);
            ctx->payload_params.configure_keys.application_id = NULL;
        }

        if(ctx->payload_params.configure_keys.keys_list != NULL)
        {
            VWS_free(ctx->payload_params.configure_keys.keys_list);
            ctx->payload_params.configure_keys.keys_list = NULL;
        }
        ctx->payload_params.configure_keys.keys_count = 0;

    }

    ctx->cmaf_req_type = CMAF_1_0_REQ_TYPE_INVALID;

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS FrameErrorJSONResponse(SP_CMAF_1_0_CONTEXT *ctx)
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
        VWS_JSON_AddItem(&ctx->json_resp, JSON_ERROR_FIELD_ERROR)))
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

static SYSTEM_STATUS AddErrorInfo(SP_CMAF_1_0_CONTEXT *ctx)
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
                JSON_ERROR_FIELD_CODE, VWSS_SP_HTTP_CODE_500)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_MESSAGE, VWSS_SP_HTTP_CODE_500_STRING)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
        break;

        case VWSS_API_STATUS_INVALID_PARAMETER:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_CODE, VWSS_SP_HTTP_CODE_400)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_MESSAGE, VWSS_SP_HTTP_CODE_400_INVALID_PARAM_STRING)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_400);
        break;

        case VWSS_API_STATUS_MANDATORY_PARAM_MISSING:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_CODE, VWSS_SP_HTTP_CODE_400)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_MESSAGE, VWSS_SP_HTTP_CODE_400_MISSING_PARAM_STRING)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_400);
        break;

        case VWSS_API_STATUS_CONTENT_NOT_FOUND:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_CODE, VWSS_SP_HTTP_CODE_404)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_MESSAGE, VWSS_SP_HTTP_CODE_404_STRING)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
        break;

        default:
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_CODE, VWSS_SP_HTTP_CODE_500)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_ERROR_FIELD_MESSAGE, VWSS_SP_HTTP_CODE_500_STRING)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


