/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider CMAF Services
*  Task/Module Name    : SP CMAF Services
*  File Name           : vwss_sp_cmaf_services.c
*  Author                : Vipul Mahajan
*  Originated          : 06-Nov-2015
*
*  Description         : This file provides the interfaces to interact
*                        with the CMAF services module

*
******************************************************************************/

/* standard library includes */
#include <stdlib.h>
#include "time.h"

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

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_cmaf_services.h"

#include "vws_platform.h"
#include "vws_mem.h"

//#define VWSS_LOG_INFO(x) printf("\n[INFO]: "); printf x
//#define VWSS_LOG_ERROR(x) printf("\n[ERROR]: "); printf x

typedef struct _SP_CMAF_REGISTER_NODE_
{
    uint32_t service_id;
    int8_t service[MAX_SERVICE_STR_LEN];
    int8_t ipAddress[MAX_IP_ADDR_STR_LEN];
    int8_t device[MAX_DEVICE_STR_LEN];
    int8_t subnet[MAX_SUBNET_STR_LEN];
    int8_t hostname[MAX_HOSTNAME_STR_LEN];
    int8_t type[MAX_IP_TYPE_STR_LEN];
    int8_t token[MAX_TOKEN_STR_LEN];
    int8_t expiry[MAX_EXPIRY_STR_LEN];
    uint16_t port;
    struct _SP_CMAF_REGISTER_NODE_ *next;
}SP_CMAF_REGISTER_NODE;

extern SYSTEMUTIL_THR_Mutex_t f_pmutex_cmaf_service;

static SP_CMAF_REGISTER_NODE* f_list_node_head;
static uint32_t f_cmaf_service_id;
static uint32_t f_cmaf_registered_service_count;


/* Interface Declaration */
static SYSTEM_STATUS InitialiseCMAFContext(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS TerminateCMAFContext(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS ParsePath(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS ParsePayload (SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS ParseServiceRegisterPayload(SYSTEMUTIL_JSON_Item json_item,SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS ParseServicePayload(SYSTEMUTIL_JSON_Item json_item,SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS ExecReqAndFrameJSONResp(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS FrameErrorJSONResponse(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorInfo(SP_CMAF_CONTEXT *ctx);
static uint32_t GenerateServiceId(void);
static SYSTEM_STATUS InsertNode(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS DeleteNode(SP_CMAF_CONTEXT *ctx,SP_CMAF_REGISTER_NODE** delete_node);
static SYSTEM_STATUS FindNode(SP_CMAF_CONTEXT *ctx, SP_CMAF_REGISTER_NODE** readNode);
static SYSTEM_STATUS UploadRequestNode(SP_CMAF_CONTEXT *ctx,SP_CMAF_REGISTER_NODE* readNode);
static SYSTEM_STATUS UploadRequestList(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS FindAndUploadRequestNode(SP_CMAF_CONTEXT *ctx);
static SYSTEM_STATUS FindAndUpdateRequestNode(SP_CMAF_CONTEXT *ctx);


/* Interface Defination */

static uint32_t GenerateServiceId(void)
{
    VWSS_LOG_FN_ENTRY();

    ++f_cmaf_service_id;

    if(0 == f_cmaf_service_id)
    {
        ++f_cmaf_service_id;
    }
    else if(0xFFFFFFFFU == f_cmaf_service_id)
    {
        f_cmaf_service_id += 2;
    }
    else
    {
        VWSS_LOG_INFO(("The session handle has been generated"));
    }

    VWSS_LOG_INFO(("Generated handle %d", f_cmaf_service_id));

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return(f_cmaf_service_id);
}

/* For CMAF Ip Register Request, insert node to list */
static SYSTEM_STATUS InsertNode(SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SP_CMAF_REGISTER_NODE *node;
    VWSS_LOG_FN_ENTRY();

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_cmaf_service);
    if(f_cmaf_registered_service_count < VWSS_SP_MAX_CMAF_SERVICES)
    {
        node = (SP_CMAF_REGISTER_NODE*)VWS_calloc(1,sizeof(SP_CMAF_REGISTER_NODE));
        if(node != NULL)
        {
            ctx->service_id = GenerateServiceId();
            node->service_id = ctx->service_id;
            node->port = ctx->payload_params.reg_service.port;
            strcpy(node->service,ctx->payload_params.reg_service.service);
            strcpy(node->device,ctx->payload_params.reg_service.device);
            strcpy(node->ipAddress,ctx->payload_params.reg_service.ipAddress);
            strcpy(node->subnet,ctx->payload_params.reg_service.subnet);
            strcpy(node->hostname,ctx->payload_params.reg_service.hostname);
            strcpy(node->type,ctx->payload_params.reg_service.type);
            strcpy(node->token,ctx->payload_params.reg_service.token);
            strcpy(node->expiry,ctx->payload_params.reg_service.expiry);
            node->next= f_list_node_head;
            f_list_node_head =node;
            f_cmaf_registered_service_count++;
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
         VWSS_LOG_ERROR(("Max services count reached..."));
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_cmaf_service);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* For CMAF Ip Unregister Request, dlete node from list */
static SYSTEM_STATUS DeleteNode(SP_CMAF_CONTEXT *ctx,SP_CMAF_REGISTER_NODE** delete_node)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    SP_CMAF_REGISTER_NODE *curr, *prev;
    VWSS_LOG_FN_ENTRY();
    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_cmaf_service);
    curr=f_list_node_head;
    VWSS_LOG_INFO(("context service_id: %u\n", ctx->service_id));
    while(curr != NULL)
    {
        VWSS_LOG_INFO(("curr service_id: %u\n", curr->service_id));
        if(curr->service_id == ctx->service_id)
        {
            if(curr==f_list_node_head)
            {
                f_list_node_head = curr->next;
            }
            else
            {
                prev->next=curr->next;
            }
            *delete_node = curr;
            f_cmaf_registered_service_count--;
            status = VWSS_API_STATUS_OK;
            break;
        }
        else
        {
            prev=curr;
            curr= curr->next;
        }
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_cmaf_service);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindNode(SP_CMAF_CONTEXT *ctx, SP_CMAF_REGISTER_NODE** read_node)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    SP_CMAF_REGISTER_NODE *curr = f_list_node_head;
    VWSS_LOG_FN_ENTRY();
    *read_node = NULL;
    while(curr != NULL)
    {
        if(curr->service_id== ctx->service_id)
        {
            *read_node = curr;
            status = VWSS_API_STATUS_OK;
            break;
        }
        curr = curr->next;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS InitialiseCMAFContext(SP_CMAF_CONTEXT *ctx)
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

static SYSTEM_STATUS TerminateCMAFContext(SP_CMAF_CONTEXT *ctx)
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

static SYSTEM_STATUS ParsePath(SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    int8_t service_id[MAX_SERVICE_ID_STR_LEN];
    uint32_t count = 0;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("request_params path: %s\n", ctx->request_params->path));

    if (strncmp((char*)ctx->request_params->path, (char*)CMAF_SERVICES_PATH, strlen((char*)CMAF_SERVICES_PATH))==0)
    {
        count = strlen(CMAF_SERVICES_PATH);
        VWSS_LOG_INFO(("request_params path: %s\n", ctx->request_params->path + count));
        if (strncmp((char*)(ctx->request_params->path + count),
                                        (char*)CMAF_PATH_REGISTER, strlen((char*)CMAF_PATH_REGISTER))==0)
        {
            VWSS_LOG_INFO(("CMAF_REQ_TYPE_SERVICE_REGISTER\n"));
            ctx->cmaf_req_type = CMAF_REQ_TYPE_SERVICE_REGISTER;
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            if(ctx->request_params->path[count]==NULL)
            {
                ctx->cmaf_req_type = CMAF_REQ_TYPE_SERVICE_QUERY_ALL;
                status = VWSS_API_STATUS_OK;
            }
            else if(ctx->request_params->path[count]==SEPERATOR_SLASH)
            {
                count++;
                memset(service_id, '\0', sizeof(service_id));
                strcpy(service_id,(char*)(ctx->request_params->path + count));
                ctx->service_id= (uint32_t)atoi(service_id);
                VWSS_LOG_INFO(("service_id [%u]\n",ctx->service_id));

                if(strcmp(ctx->request_params->method, HTTP_REQ_DELETE) == 0)
                {
                    ctx->cmaf_req_type = CMAF_REQ_TYPE_SERVICE_UNREGISTER;
                    VWSS_LOG_INFO(("CMAF_REQ_TYPE_SERVICE_UNREGISTER\n"));
                }
                else if(strcmp(ctx->request_params->method, HTTP_REQ_GET) == 0)
                {
                    ctx->cmaf_req_type = CMAF_REQ_TYPE_SERVICE_QUERY;
                    VWSS_LOG_INFO(("CMAF_REQ_TYPE_SERVICE_QUERY\n"));
                }
                else if(strcmp(ctx->request_params->method, HTTP_REQ_PUT) == 0)
                {
                    ctx->cmaf_req_type = CMAF_REQ_TYPE_SERVICE_UPDATE;
                    VWSS_LOG_INFO(("CMAF_REQ_TYPE_SERVICE_UPDATE\n"));
                }
                status = VWSS_API_STATUS_OK;
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("CMAF_SERVICES_PATH is not matching request path"));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseServiceRegisterPayload(SYSTEMUTIL_JSON_Item json_item,SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (json_item == NULL)
        {
            VWSS_LOG_ERROR(("Invalid Payload in cmaf service register request"));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_REGISTER)
        {
            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SERVICE, (char*)ctx->payload_params.reg_service.service);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get service: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. service: %s", ctx->payload_params.reg_service.service));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_DEVICE, (char*)ctx->payload_params.reg_service.device);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get device string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. device: %s", ctx->payload_params.reg_service.device));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_IP_ADDRESS, (char*)ctx->payload_params.reg_service.ipAddress);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get address string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. address: %s", ctx->payload_params.reg_service.ipAddress));


            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_PORT, (uint32_t*)&ctx->payload_params.reg_service.port);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get port: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. port: %d", ctx->payload_params.reg_service.port));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SUBNET, (char*)ctx->payload_params.reg_service.subnet);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get subnet string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. subnet: %s", ctx->payload_params.reg_service.subnet));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_HOSTNAME, (char*)ctx->payload_params.reg_service.hostname);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get hostname string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. hostname: %s", ctx->payload_params.reg_service.hostname));


            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_TYPE, (char*)ctx->payload_params.reg_service.type);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get type string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. type: %s", ctx->payload_params.reg_service.type));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_TOKEN, (char*)ctx->payload_params.reg_service.token);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get token string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. token: %s", ctx->payload_params.reg_service.token));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_EXPIRY, (char*)ctx->payload_params.reg_service.expiry);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get expiry string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. expiry: %s", ctx->payload_params.reg_service.expiry));
        }
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseServicePayload(SYSTEMUTIL_JSON_Item json_item,SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (json_item == NULL)
        {
            VWSS_LOG_ERROR(("Invalid Payload in cmaf service register request"));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_UPDATE)
        {
            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SERVICE, (char*)ctx->payload_params.reg_service.service);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. service: %s", ctx->payload_params.reg_service.service));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_DEVICE, (char*)ctx->payload_params.reg_service.device);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. device: %s", ctx->payload_params.reg_service.device));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_IP_ADDRESS, (char*)ctx->payload_params.reg_service.ipAddress);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. address: %s", ctx->payload_params.reg_service.ipAddress));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_PORT, (uint32_t*)&ctx->payload_params.reg_service.port);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. port: %d", ctx->payload_params.reg_service.port));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SUBNET, (char*)ctx->payload_params.reg_service.subnet);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. subnet: %s", ctx->payload_params.reg_service.subnet));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_HOSTNAME, (char*)ctx->payload_params.reg_service.hostname);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. hostname: %s", ctx->payload_params.reg_service.hostname));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_TYPE, (char*)ctx->payload_params.reg_service.type);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. type: %s", ctx->payload_params.reg_service.type));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_TOKEN, (char*)ctx->payload_params.reg_service.token);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. token: %s", ctx->payload_params.reg_service.token));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_EXPIRY, (char*)ctx->payload_params.reg_service.expiry);
            if (sys_status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("ParseServiceRegisterPayload. expiry: %s", ctx->payload_params.reg_service.expiry));
            }

            sys_status = VWSS_API_STATUS_OK;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParsePayload (SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;

    VWSS_LOG_FN_ENTRY();

    if(strcmp(ctx->request_params->method, HTTP_REQ_POST) == 0)   /*Not for GET*/
    {
        json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,(char*)ctx->request_params->payload);

        if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_REGISTER)
        {
           sys_status = ParseServiceRegisterPayload(json_item,ctx);
        }

        if (json_item)
        {
            SYSTEMUTIL_JSON_Item_Delete(json_item);
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
        }
    }
    else if(strcmp(ctx->request_params->method, HTTP_REQ_PUT) == 0)   /*Not for GET*/
    {
        json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,(char*)ctx->request_params->payload);

        if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_UPDATE)
        {
           sys_status = ParseServicePayload(json_item,ctx);
        }

        if (json_item)
        {
            SYSTEMUTIL_JSON_Item_Delete(json_item);
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS AddErrorInfo(SP_CMAF_CONTEXT *ctx)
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
                JSON_STRING_MESSAGE, CMAF_INTERNAL_ERROR_MSG)))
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
                JSON_STRING_MESSAGE, CMAF_INVALID_PARAM_MSG)))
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
                JSON_STRING_MESSAGE, CMAF_MANDATORY_PARAM_MSG)))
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
                JSON_STRING_MESSAGE, CMAF_DATA_UNAVAILABLE_MSG)))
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
                JSON_STRING_MESSAGE, CMAF_INTERNAL_ERROR_MSG)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed.."));
            }
            VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_500);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS FrameErrorJSONResponse(SP_CMAF_CONTEXT *ctx)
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

static SYSTEM_STATUS UploadRequestNode(SP_CMAF_CONTEXT *ctx,SP_CMAF_REGISTER_NODE* readNode)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_SERVICE_ID, readNode->service_id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_SERVICE, readNode->service)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_DEVICE, readNode->device)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_IP_ADDRESS, readNode->ipAddress)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_SUBNET, readNode->subnet)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_PORT, (uint32_t)readNode->port)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_HOSTNAME, readNode->hostname)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_TYPE, readNode->type)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_TOKEN, readNode->token)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_EXPIRY, readNode->expiry)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject -- failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS UploadRequestList(SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_CMAF_REGISTER_NODE* readNode;
    VWSS_LOG_FN_ENTRY();

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_cmaf_service);
    readNode = f_list_node_head;
    do{
        if (!SYSTEM_STATUS_IS_OK(status = UploadRequestNode(ctx,readNode)))
        {
            VWSS_LOG_ERROR(("UploadRequestNode -- failed.."));
            break;
        }
        readNode = readNode->next;

        if(readNode)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter -- failed.."));
            }
        }
    }while(readNode);
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_cmaf_service);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindAndUploadRequestNode(SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_CMAF_REGISTER_NODE* node = NULL;
    VWSS_LOG_FN_ENTRY();

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_cmaf_service);
    if(!SYSTEM_STATUS_IS_OK(status =
        FindNode(ctx, &node)))
    {
        VWSS_LOG_ERROR(("Invalid Service Query.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = UploadRequestNode(ctx,node)))
    {
        VWSS_LOG_ERROR(("UploadRequestNode -- failed.."));
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_cmaf_service);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindAndUpdateRequestNode(SP_CMAF_CONTEXT *ctx)
{
   SYSTEM_STATUS status = VWSS_API_STATUS_OK;
   SP_CMAF_REGISTER_NODE* node = NULL;
   VWSS_LOG_FN_ENTRY();

   (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_cmaf_service);
   if(!SYSTEM_STATUS_IS_OK(status =
      FindNode(ctx, &node)))
   {
      VWSS_LOG_ERROR(("Invalid Service Query.."));
   }
   else
   {
      VWSS_LOG_INFO(("Node found.."));
      if(node->service_id == ctx->service_id)
      {
         if(ctx->payload_params.reg_service.port){node->port = ctx->payload_params.reg_service.port;}
         if(ctx->payload_params.reg_service.service[0] != '\0'){strcpy(node->service,ctx->payload_params.reg_service.service);}
         if(ctx->payload_params.reg_service.device[0] != '\0'){strcpy(node->device,ctx->payload_params.reg_service.device);}
         if(ctx->payload_params.reg_service.ipAddress[0] != '\0'){strcpy(node->ipAddress,ctx->payload_params.reg_service.ipAddress);}
         if(ctx->payload_params.reg_service.subnet[0] != '\0'){strcpy(node->subnet,ctx->payload_params.reg_service.subnet);}
         if(ctx->payload_params.reg_service.hostname[0] != '\0'){strcpy(node->hostname,ctx->payload_params.reg_service.hostname);}
         if(ctx->payload_params.reg_service.type[0] != '\0'){strcpy(node->type,ctx->payload_params.reg_service.type);}
         if(ctx->payload_params.reg_service.token[0] != '\0'){strcpy(node->token,ctx->payload_params.reg_service.token);}
         if(ctx->payload_params.reg_service.expiry[0] != '\0'){strcpy(node->expiry,ctx->payload_params.reg_service.expiry);}
         VWSS_LOG_INFO(("Node updated.."));
      }
   }
   (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_cmaf_service);

   VWSS_LOG_FN_EXIT(status);
   return status;
}


static SYSTEM_STATUS ExecReqAndFrameJSONResp(SP_CMAF_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SP_CMAF_REGISTER_NODE* node = NULL;

    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("VWSS_SP_CCS_ExecReqAndFrameJSONResp Invalid parameters failed.."));
        return status;
    }

    if(strcmp(ctx->request_params->method, HTTP_REQ_POST) == 0)
    {
        if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_REGISTER)
        {
            if(!SYSTEM_STATUS_IS_OK(status = InsertNode(ctx)))
            {
                VWSS_LOG_ERROR(("InsertNode failed.."));
            }
            else
            {
                sprintf(ctx->additionalHeader,"Location: http://cmaf.project.com/cmaf/services/%d\r\nAccess-Control-Expose-Headers: Location\r\n",ctx->service_id);
                VWSS_LOG_INFO(("additionalHeader [%s]",ctx->additionalHeader));
            }
        }
    }
    else if(strcmp(ctx->request_params->method, HTTP_REQ_PUT) == 0)
    {
        if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_UPDATE)
        {
            if (!SYSTEM_STATUS_IS_OK(status = FindAndUpdateRequestNode(ctx)))
            {
                VWSS_LOG_ERROR(("FindAndUpdateRequestNode -- failed.."));
            }
            else
            {
                sprintf(ctx->additionalHeader,"Location: http://cmaf.project.com/cmaf/services/%d\r\nAccess-Control-Expose-Headers: Location\r\n",ctx->service_id);
                VWSS_LOG_INFO(("additionalHeader [%s]",ctx->additionalHeader));
            }
        }
    }
    else if(strcmp(ctx->request_params->method, HTTP_REQ_DELETE) == 0)
    {
        if(ctx->cmaf_req_type != CMAF_REQ_TYPE_SERVICE_UNREGISTER)
        {
            VWSS_LOG_ERROR(("Invalid DELETE request.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = DeleteNode(ctx,&node)))
        {
            VWSS_LOG_ERROR(("DeleteNode Failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject -- failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
            JSON_STRING_SERVICE_ID, ctx->service_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON -- failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_STRING_SERVICE, node->service)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject -- failed.."));
        }
        else
        {
            VWS_free(node);
        }
    }
    else if(strcmp(ctx->request_params->method, HTTP_REQ_GET) == 0 && f_list_node_head != NULL)
    {
        if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_QUERY_ALL)
        {
            if (!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_StartObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_SERVICES)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_StartArray(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartArray -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = UploadRequestList(ctx)))
            {
                VWSS_LOG_ERROR(("UploadRequestList -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_EndArray(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray -- failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_EndObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject -- failed.."));
            }
        }
        else if(ctx->cmaf_req_type == CMAF_REQ_TYPE_SERVICE_QUERY)
        {
            if (!SYSTEM_STATUS_IS_OK(status = FindAndUploadRequestNode(ctx)))
            {
                VWSS_LOG_ERROR(("FindAndUploadRequestNode -- failed.."));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid GET Request.."));
        }
    }

    VWSS_LOG_INFO(("VWSS_SP_CCS_ExecReqAndFrameJSONResp -- Exit  STATUS[0x%x]", status));
    return status;
}


/******************************************************************************
 *  Function Name : VWSS_SP_CMAF_SERVICES_ProcessRequest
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
SYSTEM_STATUS VWSS_SP_CMAF_SERVICES_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_CMAF_CONTEXT ctx = {request_params, 0};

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
        VWSS_LOG_ERROR(("Prasing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_CMAF_ExecReqAndFrameJSONResp failed"));
    }
    else
    {
        ctx.status = VWSS_API_STATUS_OK;
    }
    if(SYSTEM_STATUS_IS_OK(ctx.status))
    {
        if(strcmp(ctx.request_params->method, HTTP_REQ_POST) == 0)
        {
            if(ctx.cmaf_req_type == CMAF_REQ_TYPE_SERVICE_REGISTER)
            {
                ctx.request_params->response_callback(ctx.request_params->user_data,
                              VWSS_SP_HTTP_CODE_200,
                              0,
                              VWSS_SP_CONTENT_TYPE_APPLICATION_JSON,
                              true,
                              ctx.additionalHeader,
                              NULL,
                              0,
                              false);
                VWSS_LOG_INFO(("response_callback 200 OK !!"));
            }
        }

        if(strcmp(ctx.request_params->method, HTTP_REQ_PUT) == 0)
        {
            if(ctx.cmaf_req_type == CMAF_REQ_TYPE_SERVICE_UPDATE)
            {
                ctx.request_params->response_callback(ctx.request_params->user_data,
                              VWSS_SP_HTTP_CODE_200,
                              0,
                              VWSS_SP_CONTENT_TYPE_APPLICATION_JSON,
                              true,
                              ctx.additionalHeader,
                              NULL,
                              0,
                              false);
                VWSS_LOG_INFO(("response_callback 200 OK !!"));
            }
        }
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

/* This function is internal to MW callers */
SYSTEM_STATUS VWSS_SP_CMAF_SERVICES_RegisterService(SP_REGISTER_SERVICE_PARAMS *reg_params,
    ULONG *service_id)
{
    SP_CMAF_CONTEXT ctx = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (NULL != reg_params)
    {
        ctx.payload_params.reg_service = *reg_params;
        status = InsertNode(&ctx);
        if(status == VWSS_API_STATUS_OK)
        {
            *service_id = ctx.service_id;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* This function is internal to MW callers */
SYSTEM_STATUS VWSS_SP_CMAF_SERVICES_DeregisterService(ULONG service_id)
{
    SP_CMAF_CONTEXT ctx = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SP_CMAF_REGISTER_NODE* delete_node = NULL;
    VWSS_LOG_FN_ENTRY();

    ctx.service_id = service_id;
    status = DeleteNode(&ctx, &delete_node);
    VWS_free(delete_node);
    delete_node = NULL;
    VWSS_LOG_FN_EXIT(status);
    return status;
}
