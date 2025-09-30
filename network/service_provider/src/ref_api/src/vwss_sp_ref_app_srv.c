/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : App Services
*  Task/Module Name    : SP Application Services
*  File Name           : vwss_sp_App_srv.c
*  Author              : kunal kishor
*  Originated          : 22-06-2017
*
*  Description         : This file provides the interfaces to interact
*                        with the APP services module.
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

    /* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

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
#include "service_common.h"
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include "mgwclient.h"
#endif

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#endif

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
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_app_srv.h"

#include "vws_platform.h"
#include "vws_mem.h"

typedef struct _SP_REF_SERVICE_REGISTER_NODE_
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
    struct _SP_REF_SERVICE_REGISTER_NODE_ *next;
}SP_REF_SERVICE_REGISTER_NODE;

extern SYSTEMUTIL_THR_Mutex_t f_pmutex_app_srv;

static SP_REF_SERVICE_REGISTER_NODE* f_app_srv_list_node_head;
static uint32_t f_app_srv_service_id;
static uint32_t f_app_srv_registered_service_count;


/* Interface Declaration */
static SYSTEM_STATUS InitialiseAppSrvContext(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS TerminateAppSrvContext(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS ParseAppSrvPath(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS ParseAppSrvPayload (SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS ParseAppSrvServicePayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS ExecReqAndFrameJSONResp(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS FrameErrorJSONResponse(SP_REF_APP_SRV_CONTEXT *ctx);
static uint32_t GenerateServiceId(void);
static SYSTEM_STATUS AddServToList(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS DeleteServFromList(SP_REF_APP_SRV_CONTEXT *ctx,SP_REF_SERVICE_REGISTER_NODE** delete_node);
static SYSTEM_STATUS FindServFromList(SP_REF_APP_SRV_CONTEXT *ctx, SP_REF_SERVICE_REGISTER_NODE** readNode);
static SYSTEM_STATUS UploadSrvRequest(SP_REF_APP_SRV_CONTEXT *ctx,SP_REF_SERVICE_REGISTER_NODE* readNode);
static SYSTEM_STATUS UploadRequestList(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS FindAndUploadServRequest(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS FindAndUpdateServRequest(SP_REF_APP_SRV_CONTEXT *ctx);
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static SYSTEM_STATUS GetDiscoverdMediagatewayDevicePayload(SP_REF_APP_SRV_CONTEXT *ctx);
static SYSTEM_STATUS GetMediagatewayDeviceSettingsAndFrameJson(VWS_JSON_Context_t *json_resp, UBYTE *friendly_name);
static SYSTEM_STATUS FillMediagatewayDevices(SP_REF_APP_SRV_CONTEXT *ctx);
#endif

/* Interface Defination */

static uint32_t GenerateServiceId(void)
{
    VWSS_LOG_FN_ENTRY();

    ++f_app_srv_service_id;

    if(0 == f_app_srv_service_id)
    {
        ++f_app_srv_service_id;
    }
    else if(0xFFFFFFFFU == f_app_srv_service_id)
    {
        f_app_srv_service_id += 2;
    }
    else
    {
        VWSS_LOG_INFO(("The session handle has been generated"));
    }

    VWSS_LOG_INFO(("Generated handle %d", f_app_srv_service_id));
    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return(f_app_srv_service_id);
}

/* For AppSrv Ip Register Request, insert node to list */
static SYSTEM_STATUS AddServToList(SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_MEM_ALLOC_FAILED;
    SP_REF_SERVICE_REGISTER_NODE *node;
    VWSS_LOG_FN_ENTRY();

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_app_srv);
    if(f_app_srv_registered_service_count < VWSS_SP_MAX_APP_SRV_SERVICES)
    {
        node = (SP_REF_SERVICE_REGISTER_NODE*)VWS_calloc(1,sizeof(SP_REF_SERVICE_REGISTER_NODE));
        if(node != NULL)
        {
            ctx->service_id = GenerateServiceId();
            node->service_id = ctx->service_id;
            node->port = ctx->payload_params.reg_service.port;

            strcpy_s ((char *)node->service, MAX_SERVICE_STR_LEN,
                (const char *) ctx->payload_params.reg_service.service);

            strcpy_s ((char *)node->device, MAX_DEVICE_STR_LEN,
                (const char *) ctx->payload_params.reg_service.device);

            strcpy_s ((char *)node->ipAddress, MAX_IP_ADDR_STR_LEN,
                (const char *) ctx->payload_params.reg_service.ipAddress);

            strcpy_s ((char *)node->subnet, MAX_SUBNET_STR_LEN,
                (const char *) ctx->payload_params.reg_service.subnet);

            strcpy_s ((char *)node->hostname, MAX_HOSTNAME_STR_LEN,
                (const char *) ctx->payload_params.reg_service.hostname);

            strcpy_s ((char *)node->type, MAX_IP_TYPE_STR_LEN,
                (const char *) ctx->payload_params.reg_service.type);

            strcpy_s ((char *)node->token, MAX_TOKEN_STR_LEN,
                (const char *) ctx->payload_params.reg_service.token);

            strcpy_s ((char *)node->expiry, MAX_EXPIRY_STR_LEN,
                (const char *) ctx->payload_params.reg_service.expiry);

            node->next= f_app_srv_list_node_head;
            f_app_srv_list_node_head =node;
            f_app_srv_registered_service_count++;
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
         VWSS_LOG_ERROR(("Max services count reached..."));
         status = VWSS_API_STATUS_EXCEEDED_COUNT;
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_app_srv);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* For AppSrv Ip Unregister Request, dlete node from list */

static SYSTEM_STATUS DeleteServFromList(SP_REF_APP_SRV_CONTEXT *ctx,SP_REF_SERVICE_REGISTER_NODE** delete_node)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    SP_REF_SERVICE_REGISTER_NODE **head;

    VWSS_LOG_FN_ENTRY();

    SYSTEMUTIL_THR_MutexLock(&f_pmutex_app_srv);
    for (head = &f_app_srv_list_node_head; *head; head = &(*head)->next)
    {
        if ((*head)->service_id == ctx->service_id)
        {
            *delete_node = *head;
            *head = (*delete_node)->next;
            f_app_srv_registered_service_count--;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }

    SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_app_srv);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindServFromList(SP_REF_APP_SRV_CONTEXT *ctx, SP_REF_SERVICE_REGISTER_NODE** read_node)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    SP_REF_SERVICE_REGISTER_NODE *curr = f_app_srv_list_node_head;

    VWSS_LOG_FN_ENTRY();

    *read_node = NULL;
    while (curr != NULL)
    {
        if (curr->service_id == ctx->service_id)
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

static SYSTEM_STATUS InitialiseAppSrvContext(SP_REF_APP_SRV_CONTEXT *ctx)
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

static SYSTEM_STATUS TerminateAppSrvContext(SP_REF_APP_SRV_CONTEXT *ctx)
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

static SYSTEM_STATUS ParseAppSrvPath(SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    int8_t service_id[MAX_SERVICE_ID_STR_LEN];
    USHORT count = 0;
    uint8_t keyword[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("request_params path: %s\n", ctx->request_params->path));
    ctx->req_type = APPSRV_REQ_TYPE_INVALID;

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("[1]keyword [%s]",keyword));

        if((ERR_IS_NOTOK(strcmp_s((const char*)keyword, sizeof(keyword),
            (const char*)VWSS_SP_PATH_APPSRV, &str_operation_ret_status)))
            || str_operation_ret_status)
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            VWSS_LOG_ERROR((" VWSS_SP_REQUEST_APPSRV_PATH not found"));
            break;
        }

        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("[2]keyword [%s]",keyword));

        if (!strnlen_s((char *)keyword, MAX_STRING_LENG))
    {
            ctx->req_type = APPSRV_REQ_TYPE_SRV_QUERY_ALL;
            VWSS_LOG_INFO(("APPSRV_REQ_TYPE_SRV_QUERY_ALL\n"));
            status = VWSS_API_STATUS_OK;
            break;
        }

        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), APP_SRV_PATH_REGISTER,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            VWSS_LOG_INFO(("APPSRV_REQ_TYPE_SRV_REGISTER\n"));
            ctx->req_type = APPSRV_REQ_TYPE_SRV_REGISTER;
            status = VWSS_API_STATUS_OK;
            break;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), APP_SRV_PATH_DISCOVERED_DEVICES,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            VWSS_LOG_INFO(("APPSRV_REQ_TYPE_SRV_DISCOVERED_DEVICES_QUERY\n"));
            ctx->req_type = APPSRV_REQ_TYPE_SRV_DISCOVERED_DEVICES_QUERY;
            status = VWSS_API_STATUS_OK;
            break;
            }
        else
            {
                count++;
                memset_s(service_id,MAX_SERVICE_ID_STR_LEN, '\0', MAX_SERVICE_ID_STR_LEN);

                strcpy_s ((char *)service_id, (rsize_t)MAX_SERVICE_ID_STR_LEN,
                    (const char *) (ctx->request_params->path + count));
                service_id[MAX_SERVICE_ID_STR_LEN-1] = '\0';

                ctx->service_id = (uint32_t)atoi(service_id);
                VWSS_LOG_INFO(("service_id [%u]\n",ctx->service_id));

                if((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method,
                    sizeof(ctx->request_params->method),
                    (const char*)HTTP_REQ_DELETE, &str_operation_ret_status)))
                     && (!str_operation_ret_status))
                {
                    ctx->req_type = APPSRV_REQ_TYPE_SRV_UNREGISTER;
                    VWSS_LOG_INFO(("APPSRV_REQ_TYPE_SRV_UNREGISTER\n"));
                }
                else if((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method,
                    sizeof(ctx->request_params->method),
                    (const char*)HTTP_REQ_GET, &str_operation_ret_status)))
                    && (!str_operation_ret_status))
                {
                    ctx->req_type = APPSRV_REQ_TYPE_SRV_QUERY;
                    VWSS_LOG_INFO(("APPSRV_REQ_TYPE_SRV_QUERY\n"));
                }
                else if((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method,
                    sizeof(ctx->request_params->method),
                    (const char*)HTTP_REQ_PUT, &str_operation_ret_status)))
                    && (!str_operation_ret_status))
                {
                    ctx->req_type = APPSRV_REQ_TYPE_SRV_UPDATE;
                    VWSS_LOG_INFO(("APPSRV_REQ_TYPE_SRV_UPDATE\n"));
                }
                status = VWSS_API_STATUS_OK;
            }
    }while(0);

    VWSS_LOG_INFO(("request type %d\n",ctx->req_type));
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseServiceRegisterPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SERVICE,
                (char*)ctx->payload_params.reg_service.service);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get service: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. service: %s", ctx->payload_params.reg_service.service));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_DEVICE,
                (char*)ctx->payload_params.reg_service.device);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get device string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. device: %s", ctx->payload_params.reg_service.device));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_IP_ADDRESS,
                (char*)ctx->payload_params.reg_service.ipAddress);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get address string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. address: %s", ctx->payload_params.reg_service.ipAddress));


            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_PORT,
                (uint32_t*)&ctx->payload_params.reg_service.port);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get port: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. port: %d", ctx->payload_params.reg_service.port));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SUBNET,
                (char*)ctx->payload_params.reg_service.subnet);
            if (sys_status != VWSS_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("ParseServiceRegisterPayload. Failed to get subnet string: %d", sys_status));
                sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            VWSS_LOG_INFO(("ParseServiceRegisterPayload. subnet: %s", ctx->payload_params.reg_service.subnet));

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_HOSTNAME,
                (char*)ctx->payload_params.reg_service.hostname);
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
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseAppSrvServicePayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SERVICE, (char*)ctx->payload_params.reg_service.service);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. service: %s", ctx->payload_params.reg_service.service));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_DEVICE, (char*)ctx->payload_params.reg_service.device);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. device: %s", ctx->payload_params.reg_service.device));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_IP_ADDRESS, (char*)ctx->payload_params.reg_service.ipAddress);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. address: %s", ctx->payload_params.reg_service.ipAddress));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_PORT, (uint32_t*)&ctx->payload_params.reg_service.port);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. port: %d", ctx->payload_params.reg_service.port));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_SUBNET, (char*)ctx->payload_params.reg_service.subnet);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. subnet: %s", ctx->payload_params.reg_service.subnet));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_HOSTNAME, (char*)ctx->payload_params.reg_service.hostname);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. hostname: %s", ctx->payload_params.reg_service.hostname));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_TYPE, (char*)ctx->payload_params.reg_service.type);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. type: %s", ctx->payload_params.reg_service.type));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_TOKEN, (char*)ctx->payload_params.reg_service.token);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. token: %s", ctx->payload_params.reg_service.token));
            }

            /****/
            sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, JSON_STRING_EXPIRY, (char*)ctx->payload_params.reg_service.expiry);
            if (sys_status == VWSS_API_STATUS_OK)
            {
            VWSS_LOG_INFO(("ParseAppSrvServicePayload. expiry: %s", ctx->payload_params.reg_service.expiry));
            }
            sys_status = VWSS_API_STATUS_OK;
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseAppSrvPayload (SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method),
        (const char*)HTTP_REQ_POST, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,(char*)ctx->request_params->payload);

        if (ctx->req_type == APPSRV_REQ_TYPE_SRV_REGISTER)
        {
           sys_status = ParseServiceRegisterPayload(json_item,ctx);
        }

        if (json_item)
        {
            SYSTEMUTIL_JSON_Item_Delete(json_item);
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
            json_item = NULL;
        }
    }

    if(ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method),
        (const char*)HTTP_REQ_PUT, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,(char*)ctx->request_params->payload);

        if (ctx->req_type == APPSRV_REQ_TYPE_SRV_UPDATE)
        {
           sys_status = ParseAppSrvServicePayload(json_item,ctx);
        }

        if (json_item)
        {
            SYSTEMUTIL_JSON_Item_Delete(json_item);
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
            json_item = NULL;
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS FrameErrorJSONResponse(SP_REF_APP_SRV_CONTEXT *ctx)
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
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_UTIL_FormRefErrorJson(&ctx->json_resp,status)))
    {
        VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson -- failed.."));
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

static SYSTEM_STATUS UploadSrvRequest(SP_REF_APP_SRV_CONTEXT *ctx,SP_REF_SERVICE_REGISTER_NODE* readNode)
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
        JSON_STRING_SERVICE, (const char *)readNode->service)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_DEVICE, (const char *)readNode->device)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_IP_ADDRESS, (const char *)readNode->ipAddress)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_SUBNET, (const char *)readNode->subnet)))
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
        JSON_STRING_HOSTNAME, (const char *)readNode->hostname)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_TYPE, (const char *)readNode->type)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_TOKEN, (const char *)readNode->token)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON -- failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(&ctx->json_resp,
        JSON_STRING_EXPIRY, (const char *)readNode->expiry)))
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


static SYSTEM_STATUS UploadRequestList(SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_REF_SERVICE_REGISTER_NODE* readNode;
    VWSS_LOG_FN_ENTRY();

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_app_srv);
    readNode = f_app_srv_list_node_head;
    do{
        if (!SYSTEM_STATUS_IS_OK(status = UploadSrvRequest(ctx,readNode)))
        {
            VWSS_LOG_ERROR(("UploadSrvRequest -- failed.."));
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
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_app_srv);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindAndUploadServRequest(SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_REF_SERVICE_REGISTER_NODE* node = NULL;
    VWSS_LOG_FN_ENTRY();

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_app_srv);
    if(!SYSTEM_STATUS_IS_OK(status = FindServFromList(ctx, &node)))
    {
        VWSS_LOG_ERROR(("Invalid Service Query.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = UploadSrvRequest(ctx,node)))
    {
        VWSS_LOG_ERROR(("UploadSrvRequest -- failed.."));
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_app_srv);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindAndUpdateServRequest(SP_REF_APP_SRV_CONTEXT *ctx)
{
   SYSTEM_STATUS status = VWSS_API_STATUS_OK;
   SP_REF_SERVICE_REGISTER_NODE* node = NULL;
   VWSS_LOG_FN_ENTRY();

   (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_app_srv);
   if(!SYSTEM_STATUS_IS_OK(status = FindServFromList(ctx, &node)))
   {
      VWSS_LOG_ERROR(("Invalid Service Query.."));
   }
   else
   {
      VWSS_LOG_INFO(("Node found.."));
      if(node->service_id == ctx->service_id)
      {
         if(ctx->payload_params.reg_service.port){node->port = ctx->payload_params.reg_service.port;}

         if(ctx->payload_params.reg_service.service[0] != '\0')
         {
            strcpy_s ((char *)node->service, MAX_SERVICE_STR_LEN,
                (const char *) ctx->payload_params.reg_service.service);
         }

         if(ctx->payload_params.reg_service.device[0] != '\0')
         {
            strcpy_s ((char *)node->device, MAX_DEVICE_STR_LEN,
                (const char *) ctx->payload_params.reg_service.device);
         }

         if(ctx->payload_params.reg_service.ipAddress[0] != '\0')
         {
            strcpy_s ((char *)node->ipAddress, MAX_IP_ADDR_STR_LEN,
                (const char *) ctx->payload_params.reg_service.ipAddress);
         }

         if(ctx->payload_params.reg_service.subnet[0] != '\0')
         {
            strcpy_s ((char *)node->subnet, MAX_SUBNET_STR_LEN,
                (const char *) ctx->payload_params.reg_service.subnet);
         }

         if(ctx->payload_params.reg_service.hostname[0] != '\0')
         {
            strcpy_s ((char *)node->hostname, MAX_HOSTNAME_STR_LEN,
                (const char *) ctx->payload_params.reg_service.hostname);
         }

         if(ctx->payload_params.reg_service.type[0] != '\0')
         {
            strcpy_s ((char *)node->type, MAX_IP_TYPE_STR_LEN,
                (const char *) ctx->payload_params.reg_service.type);
         }

         if(ctx->payload_params.reg_service.token[0] != '\0')
         {
            strcpy_s ((char *)node->token, MAX_TOKEN_STR_LEN,
                (const char *) ctx->payload_params.reg_service.token);
         }

         if(ctx->payload_params.reg_service.expiry[0] != '\0')
        {
            strcpy_s ((char *)node->expiry, MAX_EXPIRY_STR_LEN,
                (const char *) ctx->payload_params.reg_service.expiry);
        }
         VWSS_LOG_INFO(("Node updated.."));
      }
   }
   (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_app_srv);

   VWSS_LOG_FN_EXIT(status);
   return status;
}

static SYSTEM_STATUS ExecReqAndFrameJSONResp(SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status = EOK;
    SP_REF_SERVICE_REGISTER_NODE* node = NULL;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method),
        (const char*)HTTP_REQ_POST, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if (ctx->req_type == APPSRV_REQ_TYPE_SRV_REGISTER)
        {
            if(!SYSTEM_STATUS_IS_OK(status = AddServToList(ctx)))
            {
                VWSS_LOG_ERROR(("AddServToList failed.."));
            }
            else
            {
                sprintf(ctx->additionalHeader,"Location: http://AppSrv.project.com/cmaf/services/%d\r\nAccess-Control-Expose-Headers: Location\r\n",ctx->service_id);
                VWSS_LOG_INFO(("additionalHeader [%s]",ctx->additionalHeader));
            }
        }
    }
    else if (ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method),
        (const char*)HTTP_REQ_PUT, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if (ctx->req_type == APPSRV_REQ_TYPE_SRV_UPDATE)
        {
            if (!SYSTEM_STATUS_IS_OK(status = FindAndUpdateServRequest(ctx)))
            {
                VWSS_LOG_ERROR(("FindAndUpdateServRequest -- failed.."));
            }
            else
            {
                sprintf(ctx->additionalHeader,"Location: http://cmaf.project.com/cmaf/services/%d\r\nAccess-Control-Expose-Headers: Location\r\n",ctx->service_id);
                VWSS_LOG_INFO(("additionalHeader [%s]",ctx->additionalHeader));
            }
        }
    }
    else if (ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method),
        (const char*)HTTP_REQ_DELETE, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if (ctx->req_type != APPSRV_REQ_TYPE_SRV_UNREGISTER)
        {
            VWSS_LOG_ERROR(("Invalid DELETE request.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = DeleteServFromList(ctx,&node)))
        {
            VWSS_LOG_ERROR(("DeleteServFromList Failed.."));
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
            JSON_STRING_SERVICE, (const char *)node->service)))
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
    else if (ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method),
        (const char*)HTTP_REQ_GET, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if ((ctx->req_type == APPSRV_REQ_TYPE_SRV_QUERY_ALL) && (f_app_srv_list_node_head != NULL))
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
        else if((ctx->req_type == APPSRV_REQ_TYPE_SRV_QUERY) && (f_app_srv_list_node_head != NULL))
        {
            if (!SYSTEM_STATUS_IS_OK(status = FindAndUploadServRequest(ctx)))
            {
                VWSS_LOG_ERROR(("FindAndUpdateServRequest -- failed.."));
            }
        }else  if (ctx->req_type == APPSRV_REQ_TYPE_SRV_DISCOVERED_DEVICES_QUERY)
        {
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
            if (!SYSTEM_STATUS_IS_OK(status = GetDiscoverdMediagatewayDevicePayload(ctx)))
            {
                VWSS_LOG_ERROR(("GetDiscoverdMediagatewayDevicePayload -- failed.."));
            }
#endif
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid GET Request.."));
        }
    }

    VWSS_LOG_INFO(("VWSS_SP_CCS_ExecReqAndFrameJSONResp -- Exit  STATUS[0x%x] method %s",
        status, ctx->request_params->method));
    return status;
}


/******************************************************************************
 *  Function Name : VWSS_SP_APP_SRV_ProcessRequest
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
SYSTEM_STATUS VWSS_SP_APP_SRV_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_REF_APP_SRV_CONTEXT ctx = {request_params, 0};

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

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseAppSrvContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseAppSrvContext failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParseAppSrvPath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParseAppSrvPayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Prasing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_AppSrv_ExecReqAndFrameJSONResp failed"));
    }
    else
    {
        ctx.status = VWSS_API_STATUS_OK;
    }
    if(SYSTEM_STATUS_IS_OK(ctx.status))
    {
        if(strcmp(ctx.request_params->method, HTTP_REQ_POST) == 0)
        {
            if(ctx.req_type == APPSRV_REQ_TYPE_SRV_REGISTER)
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
            if(ctx.req_type == APPSRV_REQ_TYPE_SRV_UPDATE)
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
    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateAppSrvContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateAppSrvContext failed"));
    }
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

/* This function is internal to MW callers */
SYSTEM_STATUS VWSS_SP_APP_SRV_RegisterService(SP_REF_REGISTER_SERVICE_PARAMS *reg_params,
    ULONG *service_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SP_REF_APP_SRV_CONTEXT ctx = {0};

    VWSS_LOG_FN_ENTRY();

    if (NULL != reg_params)
    {
        ctx.payload_params.reg_service = *reg_params;
        status = AddServToList(&ctx);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* This function is internal to MW callers */
SYSTEM_STATUS VWSS_SP_APP_SRV_DeregisterService(ULONG service_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SP_REF_APP_SRV_CONTEXT ctx = {0};
    SP_REF_SERVICE_REGISTER_NODE* delete_node = NULL;
    VWSS_LOG_FN_ENTRY();

    ctx.service_id = service_id;
    status = DeleteServFromList(&ctx, &delete_node);
    VWS_free(delete_node);
    delete_node = NULL;

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static SYSTEM_STATUS GetDiscoverdMediagatewayDevicePayload(SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                         JSON_REF_DEVICE_DEVICES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for discover device failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for discover device failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = FillMediagatewayDevices(ctx)))
    {
        VWSS_LOG_ERROR(("FillMediagatewayDevices failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray for discover device failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for discover device failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetMediagatewayDeviceSettingsAndFrameJson(VWS_JSON_Context_t *json_resp, UBYTE *friendly_name)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICE_SETTINGS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                           JSON_REF_DEVICE_DISPLAY_NAME,
                                          (const char *)friendly_name)))
    {
        VWSS_LOG_ERROR(("JSON_REF_DEVICE_DISPLAY_NAME for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Settings failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillMediagatewayDevices(SP_REF_APP_SRV_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    MGW_DEVICE_INFO mgw_device_info[MAX_MGW_DEVICE_DISCOVERED_SUPPORTED] = {{0}};
    ULONG device_cnt = MAX_MGW_DEVICE_DISCOVERED_SUPPORTED; /*max Device list allocated */
    ULONG idx;

    if ((OK == ENGAPIMGWClientGetDiscoveredDevices(&(mgw_device_info[0]), &device_cnt))
    && (device_cnt != 0))
    {
        for (idx = 0; idx < device_cnt; idx++)
        {
            VWSS_LOG_ERROR(("drm device id.%s", mgw_device_info[idx].drm_device_id));
            VWSS_LOG_ERROR(("friendly name .%s", mgw_device_info[idx].friendly_name));

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for discover device failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                         JSON_FIELD_ID,
                                         (const char *)mgw_device_info[idx].drm_device_id)))
            {
                VWSS_LOG_ERROR(("GetDeviceIDAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_TYPE, (const char *)"STB-GATEWAY")))
            {
                VWSS_LOG_ERROR(("GetStbTypeAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = GetMediagatewayDeviceSettingsAndFrameJson(&ctx->json_resp,
                mgw_device_info[idx].friendly_name)))
            {
                VWSS_LOG_ERROR(("GetMediagatewayDeviceSettingsAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for discover device failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#endif /*FEATURE_MEDIA_GATEWAY_CLIENT*/

