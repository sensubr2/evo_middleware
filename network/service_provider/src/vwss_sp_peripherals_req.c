/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Peripherals API implementation
*  Task/Module Name    : SP Peripherals Devices
*  File Name           : vwss_sp_peripherals_req.c
*  Author              : Sourav Dutta
*  Originated          : 20-Jan-2017
*
*  Description         : This file provides the interfaces to interact
*                        with Peripheral Devices module
*
******************************************************************************/

#include "stdlib.h"

/* General Includes */
#include "type.h"
#include "apitype.h"
#include "apicagen.h"
#include "locator.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_json.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vws_mem.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vws_platform.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_peripherals.h"
#include "vwss_util.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"


/*parse peripherals request path to identify request type*/
static SYSTEM_STATUS ParsePath(SP_PERIPHERALS_CONTEXT *ctx);
/*init pheripherals context*/
static SYSTEM_STATUS InitialisePeripheralsContext(SP_PERIPHERALS_CONTEXT *ctx);
/*terminate pheripherals context*/
static SYSTEM_STATUS TerminatePeripheralsContext(SP_PERIPHERALS_CONTEXT *ctx);
/*returns FALSE if non numeric character is encountered*/
static BOOLEAN IsNumeric(uint8_t  *key);

SYSTEM_STATUS VWSS_SP_Peripherals_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    int                             str_operation_ret_status = EOK;
    uint8_t                         device_id[CA_STB_MAX_DATA_LENGTH] = {0};
    USHORT                          token_offset = 0;
    uint8_t                         keyword[MAX_STRING_LENG] = {0};
    SP_PERIPHERALS_CONTEXT          ctx = {0};

    VWSS_LOG_FN_ENTRY();

    ctx.status = VWSS_API_STATUS_OK;
    ctx.request_params = request_params;

    /*validate request params*/
    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("invalid request params"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_INFO(("PARAMS Path Length[%d] Path[%s] Mathod[%s]", ctx.request_params->path_length, ctx.request_params->path, ctx.request_params->method));

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialisePeripheralsContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialisePeripheralsContext failed"));
        ctx.status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    /*validate request method*/
    if(ERR_IS_NOTOK(strcmp_s(HTTP_REQ_GET, sizeof(HTTP_REQ_GET), (const char*)request_params->method, &str_operation_ret_status)) || (str_operation_ret_status))
    {
        VWSS_LOG_ERROR(("invalid method"));
        ctx.status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        goto Exit;
    }

    token_offset += VWSS_UTIL_GetTokenFromPath(request_params->path, SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);                /*skiping /devices*/
    token_offset += VWSS_UTIL_GetTokenFromPath((request_params->path + token_offset), SEPERATOR_SLASH, (CA_STB_MAX_DATA_LENGTH - 1), device_id);

    /*validate device id, can be extended for proper device id validation*/
    if (!strnlen_s((const char*)device_id, CA_STB_MAX_DATA_LENGTH))
    {
        VWSS_LOG_ERROR(("invalid device id"));
        ctx.status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        goto Exit;
    }
    /*parse peripherals request path to identify request type*/
    if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("invalid request path"));
        goto Exit;
    }
    /*frame response*/
    if (!SYSTEM_STATUS_IS_OK(ctx.status = VWSS_SP_Peripherals_ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Peripherals_ExecReqAndFrameJSONResp Failed"));
        goto Exit;
    }

Exit:
    if (!SYSTEM_STATUS_IS_OK(ctx.status))
    {
#ifdef ENABLE_REF_API_SUPPORT
        if (!SYSTEM_STATUS_IS_OK(ctx.status = VWS_UTIL_FormRefErrorJson(&ctx.json_resp,ctx.status)))
        {
            VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson Failed"));
        }
#else
        if (!SYSTEM_STATUS_IS_OK(ctx.status = VWS_UTIL_FormVSOErrorJson(&ctx.json_resp, ctx.status)))
        {
            VWSS_LOG_ERROR(("VWS_UTIL_FormVSOErrorJson Failed"));
        }
#endif
    }

    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminatePeripheralsContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminatePeripheralsContext Failed"));
    }

    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS InitialisePeripheralsContext(SP_PERIPHERALS_CONTEXT *ctx)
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

static SYSTEM_STATUS TerminatePeripheralsContext(SP_PERIPHERALS_CONTEXT *ctx)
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

static BOOLEAN IsNumeric(uint8_t  *key)
{
    BOOLEAN isNum = TRUE;

    while(*key)
    {
        if(*key >= '0' && *key <= '9')
        {
            key++;
        }
        else
        {
            isNum = FALSE;
            break;
        }
    }

    return isNum;
}

static SYSTEM_STATUS ParsePath(SP_PERIPHERALS_CONTEXT *ctx)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK;
    USHORT              token_offset = 0;
    uint8_t             keyword[MAX_STRING_LENG] = {0};
    int                 str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_INVALID;

    /*Remove suffixed seperator slashes of the request */
    while (ctx->request_params->path[ctx->request_params->path_length - 2] == SEPERATOR_SLASH)
    {
        ctx->request_params->path[ctx->request_params->path_length - 2]  = '\0';
        ctx->request_params->path_length--;
    }

    token_offset += VWSS_UTIL_GetTokenFromPath(ctx->request_params->path, SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);                   /*skiping /devices*/
    token_offset += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + token_offset), SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);  /*skiping /devices_id*/
    token_offset += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + token_offset), SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
    do
    {
        VWSS_LOG_INFO(("keyword - %s", keyword));
        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_PERIPHERALS, &str_operation_ret_status))
                               && (!str_operation_ret_status))
        {
            ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_PERIPHERALS;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_PERIPHERAL_USB, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
        {
            if (ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_PERIPHERALS)   /*validate /peripherals/peripheralUsb*/
            {
                VWSS_LOG_ERROR(("invalid request path for peripheralUsb"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            else
            {
                ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_USB;
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_USB, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
        {
            if (ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_USB)   /*validate /peripherals/peripheralUsb*/
            {
                VWSS_LOG_ERROR(("invalid request path for peripheralUsb"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            else
            {
                token_offset += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + token_offset), SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                if (*keyword == '\0')
                {
                    ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_USB_DEVICES;/*validate /peripherals/peripheralUsb/usbDevices*/
                }
                else
                {
                    ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_USB_DEVICE;/*validate /peripherals/peripheralUsb/usbDevices/<id>*/
                    if(IsNumeric(keyword))
                    {
                        ctx->usb_device_id = (UBYTE)atoi((const char *)keyword);
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("invalid request path for peripheralUsb"));
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_PARTITIONS, &str_operation_ret_status))
             && (!str_operation_ret_status))
        {
            if (ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_USB_DEVICE)   /*validate /peripherals/peripheralUsb/usbDevices/<id>*/
            {
                VWSS_LOG_ERROR(("invalid request path for partitions"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            else
            {

                token_offset += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + token_offset), SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                if (*keyword == '\0')
                {
                    ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_USB_PARTITIONS; /*validate /peripherals/peripheralUsb/usbDevices/<id>/partitions*/
                }
                else
                {
                    ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_USB_PARTITION;/*validate /peripherals/peripheralUsb/usbDevices/<id>/partitions/partitionId0*/

                    if (IsNumeric(keyword))
                    {
                        ctx->usb_device_partition_id = (UBYTE)atoi((const char *)keyword);
                        /*Currently Supported USB with single partition*/
                        if(ctx->usb_device_partition_id != 0)
                        {
                            VWSS_LOG_ERROR(("invalid request path for partition id"));
                            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                            break;
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("invalid request path for partition id"));
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }
                }
            }
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_PARTITIONS_ROOT, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
        {
            if (ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_USB_PARTITION)   /*validate /peripherals/pUsb/usbDevices/0/partitions/0/root */
            {
                VWSS_LOG_ERROR(("invalid request path for peripheralUsb"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }
            else
            {
                VWSS_LOG_INFO(("request path for %s", SP_DEVICES_PARTITIONS_ROOT));
                ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_USB_CONTENT;

                VWSS_LOG_INFO(("Before Replace request path is %s. len %d", ctx->request_params->path,
                                                      ctx->request_params->path_length));
                VWSS_LOG_INFO(("Before Replace request query is %s. len %d", ctx->request_params->query,
                                                       ctx->request_params->query_length));
                /* Replace %20 with ' ' in path */
                ctx->request_params->path =
                    VWSS_UTIL_UnescapeString(ctx->request_params->path, &(ctx->request_params->path_length));

                /* Replace %20 with ' ' in query */
                if (ctx->request_params->query != NULL)
                {
                    ctx->request_params->query =
                        VWSS_UTIL_UnescapeString(ctx->request_params->query, &(ctx->request_params->query_length));
                }

                VWSS_LOG_INFO(("After Replace request path is %s. len %d", ctx->request_params->path,
                                                      ctx->request_params->path_length));
                VWSS_LOG_INFO(("After Replace request query is %s. len %d", ctx->request_params->query,
                                                       ctx->request_params->query_length));
            }
            break;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_PERIPHERAL_SC, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
        {
            if (ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_PERIPHERALS)   /*validate /peripherals/peripheralSmartCard*/
            {
                VWSS_LOG_ERROR(("invalid request path for peripheralUsb"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            else
            {
                ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_SC;
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_SC, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
        {
            if (ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_PERIPHERAL_SC)   /*validate /peripherals/peripheralSmartCard/smartCard*/
            {
                VWSS_LOG_ERROR(("invalid request path for peripheralUsb"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            else
            {
                ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_SC_DEVICES;
                memset(ctx->peripheral_device_id, 0, MAX_DEVICE_LENGTH);
            }
        }
#ifdef FEATURE_CAM
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), SP_DEVICES_CAM_SLOTS, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
        {
            if(ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_PERIPHERALS)   /*validate /peripherals/camSlots */
            {
                VWSS_LOG_ERROR(("invalid request path for CAM SLOTS"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
            else
            {
                ctx->peripherals_req_type = SP_PERIPHERALS_REQ_TYPE_CAM_SLOTS;
            }
        }
#endif
        else
        {
            if (ctx->peripherals_req_type != SP_PERIPHERALS_REQ_TYPE_SC_DEVICES)
            {
                VWSS_LOG_ERROR(("invalid request path"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }
            else
            {
                strcpy_s((char*)ctx->peripheral_device_id, MAX_DEVICE_LENGTH, (char*)keyword);
            }
            break;
        }
        token_offset += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + token_offset), SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
    }while(*keyword != '\0');

    if ((ctx->peripherals_req_type == SP_PERIPHERALS_REQ_TYPE_SC_DEVICES) && (0 == ctx->peripheral_device_id[0]))
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}



