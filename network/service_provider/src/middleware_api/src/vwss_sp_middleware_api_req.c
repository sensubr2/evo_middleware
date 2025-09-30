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
*  Task/Module Name    : SP MIDDLEWARE
*  File Name           : vwss_sp_middleware_req.c
*  Author              :
*  Originated          : 29-March-2018
*
*  Description         : This file provides the interfaces needed for internal usage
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

#include "vws_platform.h"
#include "vws_cmn_cfg.h"
#include "vws_mem.h"

#include "apippm.h"
#include "ppm_helper.h"
#include "vwss_sp_middleware_api.h"
#include "vwss_sp_ref_vod_booking.h"

#define VWSS_SAFE_FREE(p)               do { if (NULL != (p)){ VWS_free((p)); (p) = NULL; } } while(0)
#define DECODE_THUMBNAIL_PARAM_COMMAND "command"
#define DECODE_THUMBNAIL_PARAM_FRAMELIMIT "frameLimit"
#define DECODE_THUMBNAIL_PARAM_START_SEGMENT "startSegment"
#define DECODE_THUMBNAIL_PARAM_SEGMENT_COUNT "segmentCount"
#define DECODE_THUMBNAIL_PARAM_DEL_START_SEGMENT "delStartSegment"
#define DECODE_THUMBNAIL_PARAM_DEL_SEGMENT_COUNT "delSegmentCount"

static SYSTEM_STATUS InitialiseMwApiContext(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParsePath(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS VerifyMethodSupport(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParsePayload(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseQueryParam(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS TerminateMwApiContext(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseDownloadProgressParams(SYSTEMUTIL_JSON_Item json_item, SP_MIDDLEWARE_API_CONTEXT *ctx);

#ifdef FEATURE_IP_SUPPORT
static SYSTEM_STATUS ParsePingHost(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS GetRouterAddress(UBYTE *remote_address);
#endif /* FEATURE_IP_SUPPORT */
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
static SYSTEM_STATUS ParseBootstrapQueryParam(SP_MIDDLEWARE_API_CONTEXT *ctx);
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static SYSTEM_STATUS ParseDBInfoQueryParam(SP_MIDDLEWARE_API_CONTEXT *ctx);
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

static SYSTEM_STATUS ParseConnectionState(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseSwDownloadActionPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseDcssTsScanPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseUheServerParam(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseIrKeyReq(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseSwDownloadParams(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);

static SYSTEM_STATUS ParseDecodeThumbnailPayload(SYSTEMUTIL_JSON_Item json_item,
                                                 SP_MIDDLEWARE_API_CONTEXT *ctx);

static SYSTEM_STATUS ParseQrCodeRequestPayload(SYSTEMUTIL_JSON_Item json_item,
                                                 SP_MIDDLEWARE_API_CONTEXT *ctx);

static SYSTEM_STATUS ParseAppMode(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);

static SYSTEM_STATUS ParseAppDataFileStoreReq(SYSTEMUTIL_JSON_Item json_item,
                                            SP_MIDDLEWARE_API_CONTEXT *ctx);

static SYSTEM_STATUS ParseBgTaskPayload(SYSTEMUTIL_JSON_Item json_item,
                                            SP_MIDDLEWARE_API_CONTEXT *ctx);

static SYSTEM_STATUS ParseUserActivityInWifiSettings(SYSTEMUTIL_JSON_Item json_item,
                                            SP_MIDDLEWARE_API_CONTEXT *ctx);

static SYSTEM_STATUS ParseServiceListUpdateParams(SP_MIDDLEWARE_API_CONTEXT *ctx);

typedef int (*DecodeThumbnailCommandComparator)(SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY*, const void *);
static int SelectDecodeThumbnailCommand(const void *key, DecodeThumbnailCommandComparator comparator);

static SYSTEM_STATUS ParseCloudSyncFlagsPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ParseTriggerCloudLogPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx);
typedef struct {
    char    *key;                    /* JSON param key               */
    UBYTE value;
} VWSS_SP_MW_API_KEY_VALUE_MAP;

static VWSS_SP_MW_API_KEY_VALUE_MAP f_platform_dcss_ts_scan_action_map[] = {
    {JSON_MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_START_STR, MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_START},
    {JSON_MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_STOP_STR, MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_STOP}
};

/* Parse REF Device Req Payload */
SP_MW_API_REQ_TYPE_PAYLOAD_PARSER_MAP f_mw_api_req_hander[] = {
        { HTTP_UNDEF,   MIDDLEWARE_API_REQ_TYPE_INVALID,          NULL,            NULL}
#ifdef FEATURE_VOD_DLD_SUPPORT
        ,{ HTTP_PUT,   MIDDLEWARE_API_REQ_TYPE_DOWNLOAD_PROGRESS, ParseDownloadProgressParams, VWSS_SP_REF_VOD_ProcessDownloadProgress}
#endif
#ifdef FEATURE_IP_SUPPORT
        ,{ HTTP_POST,   MIDDLEWARE_API_REQ_TYPE_PING_HOST,  ParsePingHost,   VWSS_SP_Middleware_API_ProcessPingHostReq}
#endif /* FEATURE_IP_SUPPORT */
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_CONNECTION_STATE, ParseConnectionState, VWSS_SP_Middleware_API_ProcessManageConnectionReq}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_ACTION, ParseSwDownloadActionPayload, VWSS_SP_Middleware_API_ProcessSwDownloadAction}
        ,{ HTTP_POST, MIDDLEWARE_API_REQ_TYPE_DECODE_THUMBNAIL, ParseDecodeThumbnailPayload, VWSS_SP_Middleware_API_DecodeThumbnail}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_REMOVE_STORAGE_DEV,  NULL, VWSS_SP_Middleware_API_ProcessStorageDeviceRemovalReq}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_DCSS_TS_SCAN, ParseDcssTsScanPayload, VWSS_SP_Middleware_API_ProcessDcssTSScanReq}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_UHE_SERVER_LIST,  ParseUheServerParam, VWSS_SP_Middleware_API_ProcessUheServerList}
        ,{ HTTP_POST, MIDDLEWARE_API_REQ_TYPE_TRIGGER_DRM_ACTIVATE, NULL, VWSS_SP_Middleware_API_ProcessTriggerDrmActivateReq}
        ,{ HTTP_POST, MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_CONNECTIVITY, NULL, VWSS_SP_Middleware_API_ProcessTriggerCloudConnectivityReq}
        ,{ HTTP_POST, MIDDLEWARE_API_REQ_TYPE_CHECK_CLOUD_SERVER_STATUS, NULL, VWSS_SP_Middleware_API_ProcessCheckCloudServerStatusReq}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_IR_KEY,  ParseIrKeyReq, VWSS_SP_Middleware_API_ProcessIrKeyReq}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_REBOOT_STB, NULL, VWSS_SP_Middleware_API_ProcessResetStb}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_TRIGGER_SWDOWNLOAD, ParseSwDownloadParams, VWSS_SP_Middleware_API_ProcessTriggerSwDownload}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_TRIGGER_SERVICE_LIST_UPDATE, NULL, VWSS_SP_Middleware_API_ProcessTriggerServiceListUpdate}
        ,{ HTTP_POST, MIDDLEWARE_API_REQ_TYPE_ACTIVATE_DEVICE, NULL, VWSS_SP_Middleware_API_ProcessActivateDevice}
        ,{ HTTP_POST, MIDDLEWARE_API_REQ_TYPE_TRIGGER_EMM_PULL, NULL, VWSS_SP_Middleware_API_ProcessTriggerEmmPull}
        ,{ HTTP_POST, MIDDLEWARE_API_REQ_TYPE_QR_CODE, ParseQrCodeRequestPayload, VWSS_SP_Middleware_API_ProcessGenerateQRCode}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_APP_MODE, ParseAppMode, VWSS_SP_Middleware_API_ProcessAppMode}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_APP_DATA_FILE, ParseAppDataFileStoreReq, VWSS_SP_Middleware_API_ProcessAppDataFileStoreReq}
        ,{ HTTP_PUT,  MIDDLEWARE_API_REQ_TYPE_INITIATE_BG_TASK, ParseBgTaskPayload, VWSS_SP_Middleware_API_ProcessTriggerBgTask}
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_AVAILABLE_STATUS, NULL, NULL}
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_BOOTSTRAP, NULL, NULL}
#endif
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_DB_INFO, NULL, NULL}
#endif
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_TIME, NULL, NULL}
#endif
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_SERVICE_LIST_STATUS, NULL, NULL}
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_DEVICE_MODE, NULL, NULL}
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_STATUS, NULL, NULL}
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_XPVR_AD_REPORTING_DIAGNOSTICS, NULL, NULL}
#ifdef ENABLE_THUMBNAIL_SCRUBBING
        ,{ HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_TRICKMODE_DIAGNOSTICS, NULL, NULL}
#endif
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        ,{ HTTP_PUT, MIDDLEWARE_API_REQ_TYPE_USER_ACTIVITY_WIFI_SETTINGS_STATUS, ParseUserActivityInWifiSettings, VWSS_SP_Middleware_API_ProcessUserActivityWifiSettings}
#endif
        ,{HTTP_PUT, MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_FLAGS, ParseCloudSyncFlagsPayload, VWSS_SP_Middleware_API_ProcessCloudSyncFlagsReq}
        ,{HTTP_POST, MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_LOG, ParseTriggerCloudLogPayload, VWSS_SP_Middleware_API_ProcessTriggerCloudLog}
        ,{HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_CLOUD_LOGGER, NULL, NULL}
        ,{HTTP_UNDEF, MIDDLEWARE_API_REQ_TYPE_VOICE_ASSISTANCE_DIAGNOSTICS, NULL, NULL}
    };

/* Parse REF Middleware Delete Req Payload and handler*/
SP_MW_API_DELETE_REQ_PAYLOAD_PARSER_MAP f_mw_api_delete_req_hander[] = {
    { MIDDLEWARE_API_REQ_TYPE_INVALID,          NULL,            NULL}
    ,{ MIDDLEWARE_API_REQ_TYPE_QR_CODE, NULL, VWSS_SP_Middleware_API_ProcessDeleteQRCode}
};

SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY f_decode_thumbnail_command_map[SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY_COUNT] =
{
    { TND_DECODE   , "decode"  , "DECODE"  },
    { TND_CLEANUP  , "cleanup" , "CLEANUP" },
    { TND_DCANDCL  , "decodeandcleanup" , "DECODEANDCLEANUP" },
    { TND_UNKNOWN  , "unknown" , ""        }, // Last
};

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_MIDDLEWARE_API_CONTEXT ctx = {request_params, {0}};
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

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseMwApiContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseRefDevicesContext failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VerifyMethodSupport(&ctx)))
    {
        VWSS_LOG_ERROR(("unsupported method [%s]",ctx.request_params->method));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParseQueryParam(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing Query failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VWSS_SP_Middlware_API_ExecAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Middlware_API_ExecAndFrameJSONResp failed"));
    }
    else
    {
        ctx.status = VWSS_API_STATUS_OK;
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

    if (!SYSTEM_STATUS_IS_OK(ctx.status = TerminateMwApiContext(&ctx)))
    {
        VWSS_LOG_ERROR(("TerminateMwApiContext failed"));
    }

    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS InitialiseMwApiContext(SP_MIDDLEWARE_API_CONTEXT *ctx)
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

static SYSTEM_STATUS ParsePath(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    USHORT count = 0;
    uint8_t keyword[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    ctx->ref_mw_req_type= MIDDLEWARE_API_REQ_TYPE_INVALID;

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("[1]keyword [%s]",keyword));

        if((ERR_IS_NOTOK(strcmp_s((const char*)keyword, sizeof(keyword),
            MW_REQUEST_API_STARTS_WITH, &str_operation_ret_status)))
                || str_operation_ret_status)
        {
            VWSS_LOG_ERROR(("[1]keyword[%s] not found ",keyword));
            break;
        }

        /* URL would be like i.e middleware/diagnostics */
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("[2]keyword [%s]",keyword));

        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
            MW_REQUEST_API_DIAGNOSTICS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_PING_HOST, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
#ifdef FEATURE_IP_SUPPORT
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_PING_HOST;
                status = VWSS_API_STATUS_OK;
#else
                status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif /* FEATURE_IP_SUPPORT */
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_CLOUD_LOGGER, &str_operation_ret_status))
                      && (!str_operation_ret_status))
            {
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_CLOUD_LOGGER;
                status = VWSS_API_STATUS_OK;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_VOICE_ASSISTANT_DIAG, &str_operation_ret_status))
                      && (!str_operation_ret_status))
            {
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_VOICE_ASSISTANCE_DIAGNOSTICS;
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                /* endpoint which come under diagnostics can be added here */
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
            MW_REQUEST_API_CLIENT, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_BOOTSTRAP, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_BOOTSTRAP;
                status = VWSS_API_STATUS_OK;
#else
                status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
            }
           else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_DBINFO, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_DB_INFO;
                status = VWSS_API_STATUS_OK;
#else
                status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_TIME, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TIME;
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("[request for time]status [%x]",status));
#else
                status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
                VWSS_LOG_INFO(("[supporting non of the above]status [%x]",status));
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */
            }
            else
            {
                /* endpoint which come under client can be added here */
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
            MW_REQUEST_API_DOWNLOAD_PROGRESS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
#ifdef FEATURE_VOD_DLD_SUPPORT
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_DOWNLOAD_PROGRESS;
            status = VWSS_API_STATUS_OK;
#else
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            VWSS_LOG_INFO(("[supporting non of the above]status [%x]",status));
#endif
        }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
            MW_REQUEST_API_USER_WIFI_SETTINGS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_USER_ACTIVITY_WIFI_SETTINGS_STATUS;
            status = VWSS_API_STATUS_OK;
        }
#endif
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
            MW_REQUEST_API_TEST, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            if(EOK != memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword)))
            {
                VWSS_LOG_ERROR(("memset_s failed !!!",keyword));
            }
            else
            {
                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

                if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_CONNECTION_STATE, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
                {
                    ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_CONNECTION_STATE;
                    status = VWSS_API_STATUS_OK;
                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_SW_DOWNLOAD_ACTION, &str_operation_ret_status))
                                    && (!str_operation_ret_status))
                {
                    ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_ACTION;
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_PLATFORM, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_SERVICE_LIST_STATUS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_SERVICE_LIST_STATUS;
                status = VWSS_API_STATUS_OK;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_REMOVE_STORAGE_DEVICE, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_REMOVE_STORAGE_DEV;
                status = VWSS_API_STATUS_OK;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_API_PLATFORM_LNB_SETTINGS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

                if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_API_PLATFORM_LNB_SETTINGS_DCSS_REPROGRAM, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                {
                    ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_DCSS_TS_SCAN;
                    status = VWSS_API_STATUS_OK;
                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_CLOUD_SYNC_STATUS, &str_operation_ret_status))
                          && (!str_operation_ret_status))
                {
                    ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_STATUS;
                    status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    MW_REQUEST_API_CLOUD_SYNC_FLAGS, &str_operation_ret_status))
                          && (!str_operation_ret_status))
                {
                    ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_FLAGS;
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    /* Unexpected keyword here */
                    VWSS_LOG_INFO(("[3] Unexpected keyword [%s]", keyword));
                }
            }
            else
            {
                /*for future use of other platform api*/
            }
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_DEVICE_MODE, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_DEVICE_MODE;
                status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_CONFIGURATION, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("[3]keyword [%s]",keyword));

            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_UHE_SERVER_LIST, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_UHE_SERVER_LIST;
                status = VWSS_API_STATUS_OK;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_HANDLE_IR_KEY, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_IR_KEY;
                status = VWSS_API_STATUS_OK;
            }
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
             MW_REQUEST_API_TRIGGER_DRM_ACTIVATE, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TRIGGER_DRM_ACTIVATE;
                status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
             MW_REQUEST_API_TRIGGER_CLOUD_CONNECTIVITY, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_CONNECTIVITY;
                status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
             MW_REQUEST_API_CHECK_CLOUD_SERVER_STATUS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_CHECK_CLOUD_SERVER_STATUS;
                status = VWSS_API_STATUS_OK;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_REBOOT_STB, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_REBOOT_STB;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_TRIGGER_SWDOWNLOAD, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TRIGGER_SWDOWNLOAD;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_TRIGGER_SERVICE_LIST_UPDATE, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TRIGGER_SERVICE_LIST_UPDATE;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_ACTIVATE_DEVICE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_ACTIVATE_DEVICE;
            status = VWSS_API_STATUS_OK;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_DECODE_THUMBNAIL, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
#ifdef ENABLE_THUMBNAIL_SCRUBBING
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_DECODE_THUMBNAIL;
            status = VWSS_API_STATUS_OK;
#else
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            VWSS_LOG_INFO(("[supporting non of the above]status [%x]",status));
#endif
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_TRIGGER_EMM_PULL, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TRIGGER_EMM_PULL;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_QR_CODE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_QR_CODE;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_APP_MODE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_APP_MODE;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_AD_REPORTING_XPVR_DIAGNOSTICS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_XPVR_AD_REPORTING_DIAGNOSTICS;
            status = VWSS_API_STATUS_OK;
        }
#ifdef ENABLE_THUMBNAIL_SCRUBBING
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_TRICKMODE_DIAGNOSTICS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TRICKMODE_DIAGNOSTICS;
            status = VWSS_API_STATUS_OK;
        }
#endif
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                MW_REQUEST_API_APP_DATA_FILE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_APP_DATA_FILE;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        MW_REQUEST_API_INITIATE_BG_TASK, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_INITIATE_BG_TASK;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        MW_REQUEST_API_SW_DOWNLOAD_AVAILABLE_STATUS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_AVAILABLE_STATUS;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        MW_REQUEST_API_TRIGGER_CLOUD_LOG, &str_operation_ret_status))
                            && (!str_operation_ret_status))
        {
            ctx->ref_mw_req_type = MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_LOG;
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            /* endpoint which come under middleware can be added here */
        }
    }while(FALSE);

    VWSS_LOG_INFO(("ref_platform_req_type [0x%x]", ctx->ref_mw_req_type));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS VerifyMethodSupport(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;

    VWSS_LOG_FN_ENTRY();

    if(ctx->request_params->method_code == HTTP_POST)
    {
#ifdef FEATURE_IP_SUPPORT
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_PING_HOST)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif /* FEATURE_IP_SUPPORT */
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TRIGGER_DRM_ACTIVATE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_CONNECTIVITY)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_CHECK_CLOUD_SERVER_STATUS)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_ACTIVATE_DEVICE)
        {
            status = VWSS_API_STATUS_OK;
        }
#ifdef ENABLE_THUMBNAIL_SCRUBBING
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_DECODE_THUMBNAIL)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TRIGGER_EMM_PULL)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_QR_CODE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TRIGGER_CLOUD_LOG)
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else if (ctx->request_params->method_code == HTTP_GET)
    {
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
       if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_BOOTSTRAP)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
       if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_DB_INFO)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
       if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TIME)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_SERVICE_LIST_STATUS)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_DEVICE_MODE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_CONNECTION_STATE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_STATUS)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_UHE_SERVER_LIST)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_XPVR_AD_REPORTING_DIAGNOSTICS)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_AVAILABLE_STATUS)
        {
            status = VWSS_API_STATUS_OK;
        }
#ifdef ENABLE_THUMBNAIL_SCRUBBING
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TRICKMODE_DIAGNOSTICS)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif /* ENABLE_THUMBNAIL_SCRUBBING */
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_APP_DATA_FILE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_CLOUD_LOGGER)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_VOICE_ASSISTANCE_DIAGNOSTICS)
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else if (ctx->request_params->method_code == HTTP_PUT)
    {
#ifdef FEATURE_VOD_DLD_SUPPORT
        if (ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_DOWNLOAD_PROGRESS)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_CONNECTION_STATE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_ACTION)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_REMOVE_STORAGE_DEV)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_DCSS_TS_SCAN)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_UHE_SERVER_LIST)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_IR_KEY)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_REBOOT_STB)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TRIGGER_SWDOWNLOAD)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_TRIGGER_SERVICE_LIST_UPDATE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_APP_MODE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_APP_DATA_FILE)
        {
            status = VWSS_API_STATUS_OK;
        }
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_INITIATE_BG_TASK)
        {
            status = VWSS_API_STATUS_OK;
        }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_USER_ACTIVITY_WIFI_SETTINGS_STATUS)
        {
            status = VWSS_API_STATUS_OK;
        }
#endif
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_FLAGS)
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else if (ctx->request_params->method_code == HTTP_DELETE)
    {
        if(ctx->ref_mw_req_type == MIDDLEWARE_API_REQ_TYPE_QR_CODE)
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePayload (SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    char buf[VWS_TEMP_STRING_LENGTH_256B] = {0};
    ULONG payload_parse_max = 0;
    ULONG payload_parse_idx = 0;

    VWSS_LOG_FN_ENTRY();

    if (( (ctx->request_params->method_code != HTTP_GET) || (ctx->request_params->method_code != HTTP_DELETE) )
        && (ctx->request_params->method_code == f_mw_api_req_hander[ctx->ref_mw_req_type].http_method)
        && (f_mw_api_req_hander[ctx->ref_mw_req_type].payload_parser))
    {
        if ((ctx->request_params->payload == NULL) ||
            (ctx->request_params->payload_length == 0))
        {
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        }
        else
        {
            json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (char*)ctx->request_params->payload);
            if (json_item)
            {
                sys_status = f_mw_api_req_hander[ctx->ref_mw_req_type].payload_parser(json_item, ctx);
            }
            else
            {
                memset_s((void *)buf, VWS_TEMP_STRING_LENGTH_256B, 0, VWS_TEMP_STRING_LENGTH_256B);
                strncpy_s(buf, VWS_TEMP_STRING_LENGTH_256B, ctx->request_params->payload, ctx->request_params->payload_length > (VWS_TEMP_STRING_LENGTH_256B-1) ? (VWS_TEMP_STRING_LENGTH_256B - 1) : ctx->request_params->payload_length);
                VWSS_LOG_ERROR(("No json_item constructed, data = ''' %s '''.", buf));
            }
        }
    }
    else if(ctx->request_params->method_code == HTTP_DELETE)
    {
        payload_parse_max = NELEMENTS(f_mw_api_delete_req_hander);

        for (payload_parse_idx = 0;
            payload_parse_idx < payload_parse_max;
            payload_parse_idx++)
        {
            if (f_mw_api_delete_req_hander[payload_parse_idx].payload_parser &&
                f_mw_api_delete_req_hander[payload_parse_idx].req_type == ctx->ref_mw_req_type)
            {
                json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (char*)ctx->request_params->payload);
                if (json_item)
                {
                    sys_status = f_mw_api_delete_req_hander[payload_parse_idx].payload_parser(json_item, ctx);
                }
                else
                {
                    memset_s((void *)buf, VWS_TEMP_STRING_LENGTH_256B, 0, VWS_TEMP_STRING_LENGTH_256B);
                    strncpy_s(buf, VWS_TEMP_STRING_LENGTH_256B, ctx->request_params->payload, ctx->request_params->payload_length > (VWS_TEMP_STRING_LENGTH_256B-1) ? (VWS_TEMP_STRING_LENGTH_256B - 1) : ctx->request_params->payload_length);
                    VWSS_LOG_ERROR(("No json_item constructed, data = ''' %s '''.", buf));
                }
            }
        }
    }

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

static SYSTEM_STATUS ParseQueryParam(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (ctx->ref_mw_req_type)
    {
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    case MIDDLEWARE_API_REQ_TYPE_BOOTSTRAP:
        sys_status = ParseBootstrapQueryParam(ctx);
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
        break;
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
    case MIDDLEWARE_API_REQ_TYPE_DB_INFO:
        sys_status = ParseDBInfoQueryParam(ctx);
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
        break;
    case MIDDLEWARE_API_REQ_TYPE_TRIGGER_SERVICE_LIST_UPDATE:
        sys_status = ParseServiceListUpdateParams(ctx);
        break;
    default:
        /* No other request type has query parameter */
        break;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS TerminateMwApiContext(SP_MIDDLEWARE_API_CONTEXT *ctx)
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

static SYSTEM_STATUS ParseDownloadProgressParams(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    uint8_t download_id[VWS_TEMP_STRING_LENGTH_64B] = {0};
    uint8_t user_tag[VWS_TEMP_STRING_LENGTH_16B] = {0};
    uint8_t obj_idx = 0;
    uint8_t obj_count = 0;
    SYSTEMUTIL_JSON_Item content_item = NULL;

    VWSS_LOG_FN_ENTRY();
    if( (json_item != NULL ) && ( ctx != NULL ) )
    {
        obj_count = SYSTEMUTIL_JSON_Array_GetSize(json_item);

        if(obj_count != 0)
        {
            ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj = (DOWNLOAD_PROGRESS_PARAMS_OBJ *)VWS_alloc(
                                        sizeof(DOWNLOAD_PROGRESS_PARAMS_OBJ) * obj_count);
            if(ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj != NULL)
            {
                ctx->payload_params.dwnldprgrs_params.num_obj = obj_count;

                for(obj_idx = 0; obj_idx < obj_count; obj_idx++)
                {
                    ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                    if(!(content_item = SYSTEMUTIL_JSON_Array_GetItem((const SYSTEMUTIL_JSON_Item)json_item,obj_idx)))
                    {
                        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetItem Failed"));
                        break;
                    }
                    else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(
                        content_item, MW_REQUEST_API_DOWNLOAD_PROGRESS_ID,
                        (char *)download_id, VWS_TEMP_STRING_LENGTH_64B)))
                    {
                        VWSS_LOG_ERROR(("PARAM \"download_id\" is not passed for item [%d] status[0x%x] ",obj_idx,ret_status));
                        break;
                    }
                    else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(
                        content_item, MW_REQUEST_API_DOWNLOAD_PROGRESS_USERTAG,
                        (char *)user_tag, VWS_TEMP_STRING_LENGTH_16B)))
                    {
                        VWSS_LOG_ERROR(("PARAM \"user_tag\" is not passed for item [%d] status[0x%x] ",obj_idx,ret_status));
                        break;
                    }
                    else
                    {
                        ret_status = (ERR_IS_OK(strcpy_s((char *)ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj[obj_idx].download_id,
                                VWS_TEMP_STRING_LENGTH_64B ,(const char *)download_id)))?
                                VWSS_API_STATUS_OK : VWSS_API_STATUS_ERROR;
                        ret_status |= ((ERR_IS_OK(strcpy_s((char *)ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj[obj_idx].user_tag,
                                VWS_TEMP_STRING_LENGTH_16B ,(const char *)user_tag)))?
                                VWSS_API_STATUS_OK : VWSS_API_STATUS_ERROR);

                        if(ret_status != VWSS_API_STATUS_OK)
                        {
                            VWSS_LOG_ERROR(("ParseDownloadProgressParams String Copying failed"));
                            break;
                        }
                    }

                    VWSS_LOG_INFO(("ParseDownloadProgressParams :item [%d] status[0x%x] downloadId[%s] usertag[%d] ",
                            obj_idx,ret_status, ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj[obj_idx].download_id,
                            ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj[obj_idx].user_tag));
                }
            }
            else
            {
                VWSS_LOG_ERROR(("ParseDownloadProgressParams Memory allocation for downloadprogressparams failed"));
            }
        }

        if(ret_status != VWSS_API_STATUS_OK)
        {
            VWSS_SAFE_FREE(ctx->payload_params.dwnldprgrs_params.downld_prgrs_params_obj);
        }
    }
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}


#ifdef FEATURE_IP_SUPPORT
static SYSTEM_STATUS ParsePingHost(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    UBYTE remote_host_name[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE remote_host_address[VWS_TEMP_STRING_LENGTH_64B] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, MW_API_PING_HOST_NAME,
        (char *)remote_host_name, VWS_TEMP_STRING_LENGTH_64B)))
    {
        VWSS_LOG_ERROR(("PARAM \"hostName\" is not passed status[0x%x] ",ret_status));
    }
    else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetItemValueFromJSON(
            json_item, MW_API_PING_MAX_RETRIES,
            (void *)&ctx->payload_params.ping_params.max_retries)))
    {
        VWSS_LOG_ERROR(("PARAM \"maxRetries\" is not passed status[0x%x] ",ret_status));
    }
    else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetItemValueFromJSON(
            json_item, MW_API_PING_TIMEOUT,
            (void *)&ctx->payload_params.ping_params.timeout)))
    {
        VWSS_LOG_ERROR(("PARAM \"timeout\" is not passed status[0x%x] ",ret_status));
    }
    else
    {
        ret_status = VWSS_API_STATUS_OK;
    }

    if (ERR_IS_OK(strcmp_s((const char *)remote_host_name,
        VWS_TEMP_STRING_LENGTH_64B, MW_API_PING_ROUTER,
        &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        if(!SYSTEM_STATUS_IS_OK(ret_status = GetRouterAddress(remote_host_address)))
        {
            VWSS_LOG_ERROR(("Router address invalid status[0x%x] ",ret_status));
        }
        else
        {
            ret_status = (ERR_IS_OK(strcpy_s((char *)ctx->payload_params.ping_params.host_name,
                VWS_TEMP_STRING_LENGTH_64B ,(const char *)remote_host_address)))?
                VWSS_API_STATUS_OK : VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else
    {
        ret_status = (ERR_IS_OK(strcpy_s((char *)ctx->payload_params.ping_params.host_name,
            VWS_TEMP_STRING_LENGTH_64B ,(const char *)remote_host_name)))?
            VWSS_API_STATUS_OK : VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_INFO(("ParsePingHost : status[0x%x] hostName[%s] maxRetries[%d] timeout[%d] ",
        ret_status, ctx->payload_params.ping_params.host_name,
        ctx->payload_params.ping_params.max_retries, ctx->payload_params.ping_params.timeout));

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS GetRouterAddress(UBYTE *remote_address)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    UBYTE temp_ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    IP_VERSION version = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK == ENGAPIStorageGetIPParameter(IP_PARAMETER_DEFAULT_GATEWAY, temp_ip_address, &version))
    {
        if (version == IP_VERSION_IPV4 )
        {
            sprintf((char *)remote_address, "%d.%d.%d.%d",
              temp_ip_address[0], temp_ip_address[1], temp_ip_address[2], temp_ip_address[3]);
            ret_status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}
#endif /* FEATURE_IP_SUPPORT */

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
static SYSTEM_STATUS ParseBootstrapQueryParam(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    USHORT query_offset = 0U;
    USHORT param_name_len  = 0U;
    USHORT param_value_len = 0U;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    int safec_ret_status = EOK;
    ULONG parse_val = 0;

    VWSS_LOG_FN_ENTRY();

    if (!ctx->request_params->query || ctx->request_params->query_length < 1)
    {
        VWSS_LOG_FATAL(("Query is NULL/Length is zero Leng:[%d]",
                             ctx->request_params->query_length));
    }
    else
    {
        ctx->payload_params.bootstrap_params.manufacturer_id = 0;
        ctx->payload_params.bootstrap_params.model_id = 0;
        ctx->payload_params.bootstrap_params.hardware_id = 0;
        do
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
                if (sscanf((char *)param_value, "%u", (ULONG *)&parse_val) == 1)
                {
                    if (REF_IS_PARAM_PRESENT(param_name, MW_API_BOOTSTRAP_MANUFACTURER_ID,
                                             param_name_len, safec_ret_status))
                    {
                        ctx->payload_params.bootstrap_params.manufacturer_id = (UBYTE)parse_val;
                        VWSS_LOG_INFO(("Process parameter[%s] Value = %u ",MW_API_BOOTSTRAP_MANUFACTURER_ID,parse_val));
                    }
                    else if (REF_IS_PARAM_PRESENT(param_name, MW_API_BOOTSTRAP_MODEL_ID,
                                             param_name_len, safec_ret_status))
                    {
                        ctx->payload_params.bootstrap_params.model_id =(UBYTE) parse_val;
                        VWSS_LOG_INFO(("Process parameter[%s] Value = %u ",MW_API_BOOTSTRAP_MODEL_ID,parse_val));
                    }
                    else if (REF_IS_PARAM_PRESENT(param_name, MW_API_BOOTSTRAP_HARDWARE_ID,
                                             param_name_len, safec_ret_status))
                    {
                        ctx->payload_params.bootstrap_params.hardware_id = (UBYTE)parse_val;
                        VWSS_LOG_INFO(("Process parameter[%s] Value = %u ",MW_API_BOOTSTRAP_HARDWARE_ID,parse_val));
                    }
                }
            }
        }while (query_offset + 1 < ctx->request_params->query_length);

        if((ctx->payload_params.bootstrap_params.manufacturer_id != 0) &&
            (ctx->payload_params.bootstrap_params.hardware_id != 0) &&
            (ctx->payload_params.bootstrap_params.model_id != 0))
        {
            ret_status = VWSS_API_STATUS_OK;

        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static SYSTEM_STATUS ParseDBInfoQueryParam(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    USHORT query_offset = 0U;
    USHORT param_name_len  = 0U;
    USHORT param_value_len = 0U;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;

    VWSS_LOG_FN_ENTRY();

    if (!ctx->request_params->query || ctx->request_params->query_length < 1)
    {
        VWSS_LOG_FATAL(("Query is NULL/Length is zero Leng:[%d]",
                             ctx->request_params->query_length));
    }
    else
    {
        ctx->payload_params.dbinfo_params.lang_code[0] = '\0';
        do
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
                if ((IS_PARAM_PRESENT(param_name, MW_API_DBINFO_QUERY_LANGUAGE, param_name_len)) &&
                                            (param_value_len < MW_API_DBINFO_MAX_QUERY_LANGUAGE_LENGTH))
                {
                    if(ERR_IS_OK(strncpy_s((char *)ctx->payload_params.dbinfo_params.lang_code,
                        sizeof(ctx->payload_params.dbinfo_params.lang_code), (const char *)param_value, param_value_len)))
                    {
                        ctx->payload_params.dbinfo_params.lang_code[param_value_len] = '\0';
                        VWSS_LOG_INFO(("Process parameter::Language Code [%s]", ctx->payload_params.dbinfo_params.lang_code));
                    }
                    else
                    {
                        ret_status = VWSS_API_STATUS_ERROR;
                    }
                }
            }
        }while (query_offset + 1 < ctx->request_params->query_length);

        if(ctx->payload_params.dbinfo_params.lang_code [0] != '\0')
        {
            ret_status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

static SYSTEM_STATUS ParseConnectionState(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    UBYTE connection_state[VWS_TEMP_STRING_LENGTH_64B] = {0};
    int str_operation_ret_status = EOK;
    bool persist_state = false;

    VWSS_LOG_FN_ENTRY();

    /*extract mandatory param 'connectionState'*/
    if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, MW_REQUEST_API_CONNECTION_STATE,
        (char *)connection_state, VWS_TEMP_STRING_LENGTH_64B)))
    {
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("PARAM \"connectionState\" is not passed status[0x%x] ",ret_status));
    }
    else
    {
        if (ERR_IS_OK(strcmp_s((const char *)connection_state,
        VWS_TEMP_STRING_LENGTH_64B, MW_API_CONNECTION_STATE_CONNECTED,
        &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.connection_params.enable_connection = TRUE;
        }
        else if (ERR_IS_OK(strcmp_s((const char *)connection_state,
        VWS_TEMP_STRING_LENGTH_64B, MW_API_CONNECTION_STATE_DISCONNECTED,
        &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.connection_params.enable_connection = FALSE;
        }
        else
        {
            ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

        /*extract optional param 'persistState'*/
        ctx->payload_params.connection_params.persist_state = FALSE;
        if(SYSTEM_STATUS_IS_OK(ret_status)
           &&
           SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON( json_item,
                                        MW_REQUEST_API_PERSIST_STATE,
                                        &persist_state))
           &&
           persist_state == true)
        {
            ctx->payload_params.connection_params.persist_state = TRUE;
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseSwDownloadActionPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS   ret_status = VWSS_API_STATUS_OK;
    UBYTE           download_action[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE           snooze_time_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    int             str_operation_ret_status = EOK;
    USHORT          hour = 0;
    USHORT          minute = 0;

    VWSS_LOG_FN_ENTRY();

    /*extract mandatory param 'action'*/
    if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                                                MW_API_SW_DOWNLOAD_ACTION,
                                                (char *)download_action,
                                                VWS_TEMP_STRING_LENGTH_32B)))
    {
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("PARAM \"action\" is not passed status[0x%x] ",ret_status));
    }
    else
    {
        if (ERR_IS_OK(strcmp_s((const char *)download_action,
        VWS_TEMP_STRING_LENGTH_32B, MW_API_SW_DOWNLOAD_ACTION_TRIGGER_EMM,
        &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.sw_dwld_action_params.download_command = SW_DOWNLOAD_ACTION_TRIGGER_EMM;
            if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(json_item,
                                                MW_API_SW_DOWNLOAD_TYPE,
                                                &(ctx->payload_params.sw_dwld_action_params.download_type))))
            {
                VWSS_LOG_WARN(("Download_type is not passed !!"));
                ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON( json_item,
                                                MW_API_SW_DOWNLOAD_VERSION,
                                                &(ctx->payload_params.sw_dwld_action_params.download_version))))
            {
                VWSS_LOG_WARN(("Version is not passed !!"));
                ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        else if (ERR_IS_OK(strcmp_s((const char *)download_action,
        VWS_TEMP_STRING_LENGTH_32B, MW_API_SW_DOWNLOAD_ACTION_RESET_EMM,
        &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.sw_dwld_action_params.download_command = SW_DOWNLOAD_ACTION_RESET_EMM;
        }
        else if (ERR_IS_OK(strcmp_s((const char *)download_action,
        VWS_TEMP_STRING_LENGTH_32B, MW_API_SW_DOWNLOAD_ACTION_SNOOZE_TIME,
        &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.sw_dwld_action_params.download_command = SW_DOWNLOAD_ACTION_SNOOZE_TIME;
            if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON( json_item,
                                                MW_API_SW_DOWNLOAD_ACTION_SNOOZE_DURATION,
                                                &(ctx->payload_params.sw_dwld_action_params.snooze_duration))))
            {
                VWSS_LOG_WARN(("EMM snooze duration is not passed !!"));
                ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else if (ctx->payload_params.sw_dwld_action_params.snooze_duration == 0)
            {
                VWSS_LOG_WARN(("EMM snooze duration is 0"));
                ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
   }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseDcssTsScanPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE dcss_ts_scan_action[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION,
        (char *)dcss_ts_scan_action, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Param \"action\" is not passed"));
    }
    else
    {
        /* Map the string in to a int value and assign it to the ctx */
        json_parse_max = NELEMENTS(f_platform_dcss_ts_scan_action_map);

        /* Fill DCSS Reprogram action requested */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)dcss_ts_scan_action,
                VWS_TEMP_STRING_LENGTH_16B,
                (const char *)f_platform_dcss_ts_scan_action_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.dcss_ts_scan_action =
                     f_platform_dcss_ts_scan_action_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseUheServerParam(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;

    VWSS_LOG_FN_ENTRY();
    if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_TYPE,
                                        (const BYTE *)ctx->payload_params.server_params.server_type,
                                        VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Error parsing Server Type param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_SCHEME,
                                        (const BYTE *)ctx->payload_params.server_params.scheme,
                                        sizeof(ctx->payload_params.server_params.scheme))))
    {
        VWSS_LOG_ERROR(("Error parsing Server Scheme param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_NAME,
                                        (const BYTE *)ctx->payload_params.server_params.name,
                                        sizeof(ctx->payload_params.server_params.name))))
    {
        VWSS_LOG_ERROR(("Error parsing Server Name param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_PORT_NUMBER,
                                        &ctx->payload_params.server_params.portnum)))
    {
        VWSS_LOG_ERROR(("Error parsing Server Port Number param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_USER_INFO,
                                        (const BYTE *)ctx->payload_params.server_params.userinfo,
                                        sizeof(ctx->payload_params.server_params.userinfo))))
    {
        VWSS_LOG_ERROR(("Error parsing Server User Info param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_CONNECT_TIMEOUT,
                                        &ctx->payload_params.server_params.connect_timeout)))
    {
        VWSS_LOG_ERROR(("Error parsing Server Timeout param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetItemValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_TRANSFER_TIMEOUT,
                                        &ctx->payload_params.server_params.transfer_timeout)))
    {
        VWSS_LOG_ERROR(("Error parsing Server Type param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_TIME_ZONE,
                                        (const BYTE *)ctx->payload_params.server_params.timezone,
                                        sizeof(ctx->payload_params.server_params.timezone))))
    {
        VWSS_LOG_ERROR(("Error parsing Server Timezone param!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON( json_item,
                                        VWSC_SERVER_CONFIG_USE_PC_CTAP,
                                        &ctx->payload_params.server_params.use_pc_ctap)))
    {
        VWSS_LOG_ERROR(("Error parsing Server PC CTAP param!!"));
    }
    else
    {
        ret_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseIrKeyReq(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON( json_item,
                                        MW_API_DISABLE_ALL_IR_KEY,
                                        &(ctx->payload_params.ir_key_params.disable_all_ir_key))))
    {
        VWSS_LOG_ERROR(("Error parsing IR Key params!!"));
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (ctx->payload_params.ir_key_params.disable_all_ir_key)
    {
        /* disable_all_ir_key==FALSE indicates all IR keys are allowed*/
        /* todo: added as part of infrastructure development, to disable specific keys */
        if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON( json_item,
                                        MW_API_DISABLE_EXPLICIT_IR_KEY,
                                        &ctx->payload_params.ir_key_params.disable_explicit_ir_key)))
        {
            /* ignore if the param not present & block all IR keys*/
            VWSS_LOG_ERROR(("Error parsing disable all IR Key params!!"));
        }
        else if(ctx->payload_params.ir_key_params.disable_explicit_ir_key)
        {
            VWSS_LOG_ERROR(("Block explicit set of IR Keys"));
            /****  todo: add specific keys to be blocked. Usage example below
            Unblock All Keys:
                {
                    "disableAllIrKey":0
                }
            Block All Keys:
                {
                    "disableAllIrKey":1
                }
            Block Specific Keys:
                {
                    "disableAllIrKey":1,
                    "disableExplicitIrKey": 1,
                    "disableExplicitIrKeyList" : [ {"ir_key":"HDI_EV_IR_KEY_TV"}, {"ir_key":"HDI_EV_IR_KEY_MENU"} ]
                }
            ****/
        }
    }
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseSwDownloadParams(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS   ret_status = VWSS_API_STATUS_OK;
    UBYTE           snooze_time_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT          hour = 0;
    USHORT          minute = 0;
    uint32_t        random_duration = 0;
    uint32_t        default_delay = 0;
    LONG            offset_seconds = 0;
    UBYTE           offset_hour = 0;

    VWSS_LOG_FN_ENTRY();

    /* If Version or download type is not present in the payload we will take default parameters for both
    *  This is to support Unicast implementation to trigger sw download  without payload */
    if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON( json_item,
                                        MW_API_SW_DOWNLOAD_TYPE,
                                        &(ctx->payload_params.sw_dwld_params.download_type))))
    {
        VWSS_LOG_WARN(("Download_type is not passed !!"));
        ctx->payload_params.sw_dwld_params.default_params = TRUE;
    }
    else if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON( json_item,
                                        MW_API_SW_DOWNLOAD_VERSION,
                                        &(ctx->payload_params.sw_dwld_params.sw_dwld_version))))
    {
        VWSS_LOG_WARN(("Version is not passed !!"));
        ctx->payload_params.sw_dwld_params.default_params = TRUE;
    }
    else
    {
        ctx->payload_params.sw_dwld_params.default_params = FALSE;
    }

    /* Extract optional parameter */
    if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON( json_item,
                                        MW_API_SW_DOWNLOAD_USE_EMM_DATA,
                                        &(ctx->payload_params.sw_dwld_params.use_emm_data))))
    {
        VWSS_LOG_WARN(("Use EMM data is not passed !!"));
        ctx->payload_params.sw_dwld_params.use_emm_data = FALSE;
    }

    if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON( json_item,
                                        MW_API_SW_DOWNLOAD_SNOOZE_TIME,
                                        (const BYTE *)snooze_time_str,
                                        VWS_TEMP_STRING_LENGTH_8B)))
    {
        VWSS_LOG_WARN(("EMM snooze time is not passed !!"));
        ctx->payload_params.sw_dwld_params.snooze_time = 0;
    }
    else
    {
        /* Time will be in 'hh:mm' format local time. Convert it to UTC time in milli seconds */
        if(2 == sscanf(snooze_time_str, "%hu:%hu", &hour, &minute))
        {
            /* Convert local time to UTC time based on local offset value.
               If offset is not available, use local time. */
            if (OK == APIGetLocalTimeOffsetSeconds(&offset_seconds))
            {
                if (offset_seconds > 0)
                {
                    /* Convert offset to hour and subtract from local time */
                    offset_hour = offset_seconds/SECONDS_PER_HOUR;
                    if (hour < offset_hour)
                    {
                        hour = HOURS_PER_DAY - (offset_hour - hour);
                    }
                    else
                    {
                        hour -= offset_hour;
                    }
                }
            }
            /* Convert hours to milli seconds */
            ctx->payload_params.sw_dwld_params.snooze_time = hour * SECONDS_PER_HOUR * MILLISECS_PER_SEC;

            /* Convert minutes to milli seconds */
            ctx->payload_params.sw_dwld_params.snooze_time += minute * SECONDS_PER_MINUTE * MILLISECS_PER_SEC;

            /* Add snooze randomization time received as milli seconds */
            if(OK != ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_RANDOM_DELAY_SWDL_SNOOZE, &random_duration))
            {
                /* on failure, use default random delay */
                CLIENT_getActionDelayDuration(CLIENT_ID_RANDOM_DELAY_SWDL_SNOOZE, &default_delay);
                random_duration = ((rand() % default_delay) * MILLISECS_PER_SEC);
            }
            ctx->payload_params.sw_dwld_params.snooze_time += random_duration;
        }
        else
        {
            VWSS_LOG_WARN(("Invalid EMM snooze time passed !!"));
            ctx->payload_params.sw_dwld_params.snooze_time = 0;
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static int SelectDecodeThumbnailCommand(const void *key, DecodeThumbnailCommandComparator comparator)
{
    int loop_count = 0;
    int idx = SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY_COUNT-1;

    for (loop_count = 0; loop_count < SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY_COUNT; loop_count++)
    {
        if (comparator(&f_decode_thumbnail_command_map[loop_count], key) == 0)
        {
            idx = loop_count;
            break;
        }
    }

    return idx;
}

static int CommandComparator(SP_REF_DECODE_THUMBNAIL_PARAMS_COMMAND_MAP_ENTRY* entry, const void *key)
{
    int str_op_status = EOK;

    /* compare the key('command' from the payload) with the  command in f_decode_thumbnail_command_map */
    if (ERR_IS_OK(strcmp_s((const char*)key, VWS_TEMP_STRING_LENGTH_32B, entry->command, &str_op_status))
        && (str_op_status == EOK))
    {
        return 0;
    }

    return 1;
}

static SYSTEM_STATUS ParseDecodeThumbnailPayload(SYSTEMUTIL_JSON_Item json_item,
                                                 SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE tn_decode_command[VWS_TEMP_STRING_LENGTH_32B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int index = 0;

    VWSS_LOG_FN_ENTRY();

    ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
    snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_COMMAND);

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, DECODE_THUMBNAIL_PARAM_COMMAND,
        (char *)tn_decode_command, VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("Param \"command\" is not passed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else
    {
        index = SelectDecodeThumbnailCommand((void*)tn_decode_command, CommandComparator);
        ctx->payload_params.thumbnail_params.command = f_decode_thumbnail_command_map[index].id;
        ctx->payload_params.thumbnail_params.is_valid_param = TRUE;
        VWSS_LOG_INFO(("Identified Command = \"%s\".", f_decode_thumbnail_command_map[index].command));

        switch (f_decode_thumbnail_command_map[index].id)
        {
            case TND_DCANDCL:
            {
                if (!SYSTEM_STATUS_IS_OK(ret_status= VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                                        DECODE_THUMBNAIL_PARAM_DEL_START_SEGMENT,
                                                        (void *)&ctx->payload_params.thumbnail_params.del_start_segment,
                                                        SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
                {
                    snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_DEL_START_SEGMENT);
                    VWSS_LOG_ERROR(("PARAM \"delStartSegment\" is not passed status[0x%x] ",ret_status));
                    ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
                else if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                                        DECODE_THUMBNAIL_PARAM_DEL_SEGMENT_COUNT,
                                                        (void *)&ctx->payload_params.thumbnail_params.del_segment_count,
                                                        SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
                {
                    snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_DEL_SEGMENT_COUNT);
                    VWSS_LOG_ERROR(("PARAM \"delSegmentCount\" is not passed status[0x%x] ",ret_status));
                    ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    VWSS_LOG_INFO(("TND_DCANDCL: parameters delStartSegment and delSegmentCount are valid"));
                    status = VWSS_API_STATUS_OK;
                }
                /* Intentional. Do not break here. */
            }

            case TND_DECODE:
            {
                if (ctx->payload_params.thumbnail_params.is_valid_param)
                {
                    if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                                                                             DECODE_THUMBNAIL_PARAM_FRAMELIMIT,
                                                                                             (void *)&ctx->payload_params.thumbnail_params.frame_limit,
                                                                                             SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
                    {
                        snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_FRAMELIMIT);
                        VWSS_LOG_ERROR(("PARAM \"frameLimit\" is not passed status[0x%x] ",ret_status));
                        ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(ret_status= VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                                                                                DECODE_THUMBNAIL_PARAM_START_SEGMENT,
                                                                                                (void *)&ctx->payload_params.thumbnail_params.start_segment,
                                                                                                SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
                    {
                        snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_START_SEGMENT);
                        VWSS_LOG_ERROR(("PARAM \"startSegment\" is not passed status[0x%x] ",ret_status));
                        ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                                                                                      DECODE_THUMBNAIL_PARAM_SEGMENT_COUNT,
                                                                                                      (void *)&ctx->payload_params.thumbnail_params.segment_count,
                                                                                                      SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
                    {
                        snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_SEGMENT_COUNT);
                        VWSS_LOG_ERROR(("PARAM \"segmentCount\" is not passed status[0x%x] ",ret_status));
                        ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        VWSS_LOG_INFO(("TND_DECODE: parameters frameLimit, startSegment, segmentCount are valid"));
                        status = VWSS_API_STATUS_OK;
                    }
                }
                break;
            }

            case TND_CLEANUP:
            {
                if (!SYSTEM_STATUS_IS_OK(ret_status= VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                                        DECODE_THUMBNAIL_PARAM_DEL_START_SEGMENT,
                                                        (void *)&ctx->payload_params.thumbnail_params.del_start_segment,
                                                        SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
                {
                    snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_DEL_START_SEGMENT);
                    VWSS_LOG_ERROR(("PARAM \"delStartSegment\" is not passed status[0x%x] ",ret_status));
                    ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
                else if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                                        DECODE_THUMBNAIL_PARAM_DEL_SEGMENT_COUNT,
                                                        (void *)&ctx->payload_params.thumbnail_params.del_segment_count,
                                                        SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
                {
                    snprintf(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, DECODE_THUMBNAIL_PARAM_DEL_SEGMENT_COUNT);
                    VWSS_LOG_ERROR(("PARAM \"delSegmentCount\" is not passed status[0x%x] ",ret_status));
                    ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    VWSS_LOG_INFO(("TND_CLEANUP: parameters delStartSegment and delSegmentCount are valid"));
                    status = VWSS_API_STATUS_OK;
                }
                break;
            }

            default:
            {
                VWSS_LOG_ERROR(("Unknown command (\"%s\") received.", tn_decode_command));
                ctx->payload_params.thumbnail_params.command = TND_UNKNOWN;
                ctx->payload_params.thumbnail_params.is_valid_param = FALSE;
                strncpy_s(ctx->payload_params.thumbnail_params.error_param, VWS_TEMP_STRING_LENGTH_64B, tn_decode_command, VWS_TEMP_STRING_LENGTH_64B);
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseQrCodeRequestPayload(SYSTEMUTIL_JSON_Item json_item,
                                                 SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item sub_root = NULL;
    UBYTE *qr_data = NULL;

    VWSS_LOG_FN_ENTRY();

    do
    {
        qr_data = (UBYTE *) VWS_alloc(VWS_TEMP_STRING_LENGTH_2048B);
        if(qr_data == NULL)
        {
            ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ParseQrCodeRequestPayload Memory allocation for qr_data failed status[0x%x] ", ret_status));
            break;
        }
        memset_s((void *)qr_data, VWS_TEMP_STRING_LENGTH_2048B, 0, VWS_TEMP_STRING_LENGTH_2048B);
        memset_s((void *)&ctx->payload_params.qr_code_params, sizeof(SP_REF_GENERATE_QR_CODE_PARAMS), 0, sizeof(SP_REF_GENERATE_QR_CODE_PARAMS));

        if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(json_item, MW_REQUEST_API_DATA_TO_GENERATE_QR_CODE,
                                                                            (char *)qr_data, VWS_TEMP_STRING_LENGTH_2048B)))
        {
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("ParseQrCodeRequestPayload: PARAM qrCodeData is not passed status[0x%x] ", ret_status));
            break;
        }
        else if( (ctx->payload_params.qr_code_params.qr_data_length = strnlen_s(qr_data,VWS_TEMP_STRING_LENGTH_2048B) ) == 0)
        {
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("ParseQrCodeRequestPayload: PARAM qrCodeData data is not passed status[0x%x] ", ret_status));
            break;
        }
        ctx->payload_params.qr_code_params.qr_data_length += 1;/* for Null termination without this last character will be missing */
        if( (ctx->payload_params.qr_code_params.qr_data =
            (UBYTE *) VWS_alloc(ctx->payload_params.qr_code_params.qr_data_length) ) == NULL )
        {
            ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ParseQrCodeRequestPayload Memory allocation for qrCodeData status[0x%x] ", ret_status));
            break;
        }
        else
        {
            VWSS_LOG_INFO(("ParseQrCodeRequestPayload parse is successful"));
            memset_s((void *)ctx->payload_params.qr_code_params.qr_data, ctx->payload_params.qr_code_params.qr_data_length, 0, ctx->payload_params.qr_code_params.qr_data_length);
            strncpy_s((char *)ctx->payload_params.qr_code_params.qr_data,ctx->payload_params.qr_code_params.qr_data_length ,
                      (const char *)qr_data,ctx->payload_params.qr_code_params.qr_data_length);
        }

        /*for sub structure in payload - Network Config TS Parameter */
        if (!(sub_root = SYSTEMUTIL_JSON_Object_GetItem(json_item, MW_REQUEST_API_QR_IMAGE_DIMENSION)))
        {
            ctx->payload_params.qr_code_params.qr_image_width = 0;
            ctx->payload_params.qr_code_params.qr_image_height = 0;
            VWSS_LOG_WARN(("key value :[%s] is not present to get sub root", MW_REQUEST_API_QR_IMAGE_DIMENSION));
        }
        else
        {
            /* Get the image width information which is not mandatory */
            if(!SYSTEM_STATUS_IS_OK( VWSS_UTIL_GetTypeSafeItemValueFromJSON( sub_root, MW_REQUEST_API_QR_IMAGE_DIMENSION_WIDTH,
                                                    (void *)&ctx->payload_params.qr_code_params.qr_image_width,
                                                    SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
            {
                VWSS_LOG_WARN(("ParseQrCodeRequestPayload: qr code Width is not passed...!"));
                ctx->payload_params.qr_code_params.qr_image_width = 0;
            }

            /* Get the image height information which is not mandatory */
            if(!SYSTEM_STATUS_IS_OK( VWSS_UTIL_GetTypeSafeItemValueFromJSON( sub_root, MW_REQUEST_API_QR_IMAGE_DIMENSION_HEIGHT,
                                                    (void *)&ctx->payload_params.qr_code_params.qr_image_height,
                                                    SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)))
            {
                VWSS_LOG_WARN(("ParseQrCodeRequestPayload: qr code height is not passed...!"));
                ctx->payload_params.qr_code_params.qr_image_height = 0;
            }
        }
    }while(FALSE);

    if(qr_data != NULL)
    {
        VWS_free(qr_data);
        qr_data = NULL;
    }
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseAppMode(SYSTEMUTIL_JSON_Item json_item, SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    UBYTE app_mode[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(json_item, MW_REQUEST_API_APP_MODE,
                                                                        (char *)app_mode, VWS_TEMP_STRING_LENGTH_16B)))
    {
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("PARAM \"appMode\" is not passed status[0x%x] ", ret_status));
    }
    else
    {
        ret_status = (ERR_IS_OK(strcpy_s((char *)ctx->payload_params.app_mode_params.app_mode,
                                         VWS_TEMP_STRING_LENGTH_16B ,(const char *)app_mode)))?
        VWSS_API_STATUS_OK : VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* This function shall parse the data file passed by app and update the ctx*/
static SYSTEM_STATUS ParseAppDataFileStoreReq(SYSTEMUTIL_JSON_Item json_item, SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item sub_root = NULL;
    UBYTE app_data_param_name[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE app_data_param_value[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE *app_data_param_value_addr = NULL;
    USHORT data_file_size = 0;
    ULONG app_data_param_value_len = 0;
    USHORT app_data_file_line_count;
    ULONG name_idx = 0;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("ParseAppDataFileStoreReq ctx->ref_mw_req_type [%x]",ctx->ref_mw_req_type));

    do
    {
        memset_s((void *)&ctx->payload_params.app_data_file_params, sizeof(SP_REF_APP_DATA_FILE_PARAMS), 0, sizeof(SP_REF_APP_DATA_FILE_PARAMS));

        /* Allocate memory to copy the file name Assumption file name can't be more than 256 Bytes. */
        if( (ctx->payload_params.app_data_file_params.app_data_file_name =
            (UBYTE *) VWS_alloc(VWS_TEMP_STRING_LENGTH_256B) ) == NULL )
        {
            ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ParseAppDataFileStoreReq Memory allocation failed status[0x%x]", ret_status));
            break;
        }
        memset_s((void *)ctx->payload_params.app_data_file_params.app_data_file_name, VWS_TEMP_STRING_LENGTH_256B, 0, VWS_TEMP_STRING_LENGTH_256B);

        if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(json_item, MW_REQUEST_API_APP_DATA_FILE_NAME,
                                                                            (char *)ctx->payload_params.app_data_file_params.app_data_file_name, VWS_TEMP_STRING_LENGTH_256B)))
        {
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("ParseAppDataFileStoreReq: PARAM App data file name is not passed status [0x%x] ", ret_status));
            break;
        }
        /* Get the number of entries sent by application in the PUT request to update the file*/
        else if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetItemValueFromJSON(json_item, MW_REQUEST_API_APP_DATA_ENTRIES_COUNT,
                (void *)&app_data_file_line_count)))
        {
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("ParseAppDataFileStoreReq: PARAM App data file entry count is not passed status[0x%x] ", ret_status));
            break;
        }
        else if ( app_data_file_line_count <= 0 )
        {
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("ParseAppDataFileStoreReq: PARAM App data file entry count [%d] is not valid status[0x%x] ",
                            app_data_file_line_count, ret_status));
            break;
        }
        else if (!(sub_root = SYSTEMUTIL_JSON_Object_GetItem(json_item, MW_REQUEST_API_APP_DATA_STRING)))
        {
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x] to get sub root", MW_REQUEST_API_APP_DATA_STRING, ret_status));
        }
        else
        {
            VWSS_LOG_INFO(("ParseAppDataFileStoreReq: PARAM App data file name value pair entry count is [%d]",
                            app_data_file_line_count));

            /* Allocating the maximum size with each line length considered as VWS_TEMP_STRING_LENGTH_64B */
            data_file_size  = (app_data_file_line_count * VWS_TEMP_STRING_LENGTH_64B);
            if ( ( ctx->payload_params.app_data_file_params.app_data_file = (UBYTE *)VWS_alloc(data_file_size) ) == NULL )
            {
                ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("ParseAppDataFileStoreReq Memory allocation for APP data failed status[0x%x] ", ret_status));
                break;
            }
            memset_s( (void *)ctx->payload_params.app_data_file_params.app_data_file, data_file_size, 0, data_file_size);

            app_data_param_value_addr = ctx->payload_params.app_data_file_params.app_data_file;

            /* loop through the data list */
            for (name_idx = 0; name_idx < app_data_file_line_count; name_idx++)
            {
                memset_s( (void *)app_data_param_name, VWS_TEMP_STRING_LENGTH_64B, 0, VWS_TEMP_STRING_LENGTH_64B);
                sprintf((char*)app_data_param_name,"%s%d", MW_REQUEST_API_APP_DATA_ENTRIE_NAME,name_idx);

                if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(sub_root, (const char *)app_data_param_name,
                                                                                    (char *)app_data_param_value, VWS_TEMP_STRING_LENGTH_64B)))
                {
                    ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                    VWSS_LOG_ERROR(("PARAM \"%s\" is not passed for item [%d] status[0x%x]",app_data_param_name,name_idx,ret_status));
                    break;
                }
                VWSS_LOG_ERROR(("PARAM Name \"%s\" value \"%s\"", app_data_param_name, app_data_param_value));
                app_data_param_value_len = strnlen_s((const char *)app_data_param_value, VWS_TEMP_STRING_LENGTH_64B);
                memcpy_s(app_data_param_value_addr, data_file_size, app_data_param_value, app_data_param_value_len);
                app_data_param_value_addr += app_data_param_value_len;
                *app_data_param_value_addr = NEW_LINE;/* end of the line for each entry*/
                app_data_param_value_addr ++;/* point to next copying location */
                app_data_param_value_len++;
                ctx->payload_params.app_data_file_params.app_data_file_length += app_data_param_value_len;
                app_data_param_value_len = 0;
            }
            VWSS_LOG_INFO(("ParseAppDataFileStoreReq parse is successful"));
        }
    }while(FALSE);

    /* If there is error in parsing release the memory */
    if(ret_status != VWSS_API_STATUS_OK)
    {
        if(ctx->payload_params.app_data_file_params.app_data_file_name != NULL)
        {
            VWS_free(ctx->payload_params.app_data_file_params.app_data_file_name);
            ctx->payload_params.app_data_file_params.app_data_file_name = NULL;
        }
        if(ctx->payload_params.app_data_file_params.app_data_file != NULL)
        {
            VWS_free(ctx->payload_params.app_data_file_params.app_data_file);
            ctx->payload_params.app_data_file_params.app_data_file = NULL;
        }
        ctx->payload_params.app_data_file_params.app_data_file_length = 0;
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/* This function shall parse the data file passed by app and update the ctx*/
static SYSTEM_STATUS ParseBgTaskPayload(SYSTEMUTIL_JSON_Item json_item, SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    UBYTE *action = NULL;
    int str_operation_ret_status = EOK;
    uint8_t obj_count = 0;
    uint8_t obj_idx = 0;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    SYSTEMUTIL_JSON_Item item = NULL;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("ctx->ref_mw_req_type [%x]",ctx->ref_mw_req_type));
    ctx->payload_params.bg_action_params.bg_actions = BG_ACTION_UNDEF_MASK;

    /*extract mandatory param 'actions'*/
    if (VWSS_API_STATUS_OK != (VWSS_UTIL_GetItemValueFromJSON(json_item,
                                                MW_API_BG_ACTION_PARAM,
                                                (void *)&item)))
    {
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("\"actions\" not passed for BG task"));
    }
    if (!(obj_count = SYSTEMUTIL_JSON_Array_GetSize(item)))
    {
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("\"actions\" array size is zero"));
    }

    for (obj_idx = 0; obj_idx < obj_count; obj_idx++)
    {
        json_array_item = SYSTEMUTIL_JSON_Array_GetItem(item, obj_idx);
        if (NULL != json_array_item)
        {
            if(NULL != (action = (unsigned char*)SYSTEMUTIL_JSON_Item_GetString(json_array_item)))
            {
                if (ERR_IS_OK(strcmp_s((const char *)action,
                VWS_TEMP_STRING_LENGTH_32B, MW_API_BG_ACTION_FETCH_TPA_VERSION,
                &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->payload_params.bg_action_params.bg_actions |= BG_ACTION_FETCH_TPA_VERSION_MASK;
                    ret_status = VWSS_API_STATUS_OK;
                }
                else
                {
                    ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
                    VWSS_LOG_ERROR(("PARAM \"actions\" could not find expected value : %s", action));
                    break;
                }
            }
            else
            {
                ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("PARAM \"actions\" could not find value"));
                break;
            }
        }
        else
        {
            ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("PARAM \"actions\" array item could not be fetched"));
            break;
        }
    }

    return ret_status;
}

/*This function passes the payload for user activity in wifi settings*/
static SYSTEM_STATUS ParseUserActivityInWifiSettings(SYSTEMUTIL_JSON_Item json_item, SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON( json_item,
                                        MW_API_USER_ACTIVITY_WIFI_SETTINGS,
                                        &(ctx->payload_params.user_activity_wifi_settings.is_user_active))))
    {
        VWSS_LOG_ERROR(("Error parsing user activity in wifi settings!!"));
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
#else
    ret_status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif /* FEATURE_WIFI_AUTO_SWITCH_SUPPORT */

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*This function parses the query params passed in MIDDLEWARE_API_REQ_TYPE_TRIGGER_SERVICE_LIST_UPDATE */
static SYSTEM_STATUS ParseServiceListUpdateParams(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    UBYTE profile_type[VWS_TEMP_STRING_LENGTH_16B] = {0};
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;
    USHORT query_offset = 0U;
    USHORT param_name_len  = 0U;
    USHORT param_value_len = 0U;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;

    VWSS_LOG_FN_ENTRY();

    /* By default use existing profile itself if query param not sent in the request. */
    ctx->payload_params.svc_list_update_params.use_existing_profile_type = TRUE;
    ctx->payload_params.svc_list_update_params.is_adults_profile = FALSE;

     if (!ctx->request_params->query || ctx->request_params->query_length < 1)
     {
         VWSS_LOG_FATAL(("Query is NULL/Length is zero Leng:[%d]",
                              ctx->request_params->query_length));
     }
     else
     {
         do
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
                 if ((IS_PARAM_PRESENT(param_name, MW_REQUEST_API_PROFILE_TYPE, param_name_len)) &&
                                             (param_value_len < VWS_TEMP_STRING_LENGTH_16B))
                 {

                     if(ERR_IS_OK(strncpy_s((char *)profile_type,
                         sizeof(profile_type), (const char *)param_value, param_value_len)))
                     {
                         ctx->payload_params.svc_list_update_params.use_existing_profile_type = FALSE;

                         profile_type[param_value_len] = '\0';
                         VWSS_LOG_INFO(("Process parameter::profileType [%s]", profile_type));

                         if(ERR_IS_OK(strcasecmp_s((const char*)MW_REQUEST_API_PROFILE_TYPE_ADULTS, MW_REQUEST_API_PROFILE_TYPE_ADULTS_LENGTH,
                             (const char*)profile_type, &str_operation_ret_status))
                             && (!str_operation_ret_status))
                         {
                             VWSS_LOG_INFO(("found profileType as Adults"));
                             ctx->payload_params.svc_list_update_params.is_adults_profile = TRUE;
                         }
                         else
                         {
                             VWSS_LOG_INFO(("found profileType as NOT Adults"));
                         }
                     }
                     else
                     {
                         VWSS_LOG_ERROR(("Failed to copy profileType param value using strncpy_s"));
                     }
                 }
             }
         }while (query_offset + 1 < ctx->request_params->query_length);
     }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;

}

static SYSTEM_STATUS ParseCloudSyncFlagsPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS   ret_status = VWSS_API_STATUS_OK;
    bool            profile_flag = false;

    VWSS_LOG_FN_ENTRY();

    /* extract param 'profile' */
    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON(json_item,
                                        MW_REQUEST_API_PROFILE,
                                        &profile_flag)))
    {
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("PARAM profile is not passed status[0x%x] ", ret_status));
    }
    else
    {
        ctx->payload_params.cloud_sync_flags_params.sync_flags_feature = SP_REF_CLOUD_SYNC_FLAGS_PROFILE;
        ctx->payload_params.cloud_sync_flags_params.profile_flag = (profile_flag ? TRUE : FALSE);
    }
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseTriggerCloudLogPayload(SYSTEMUTIL_JSON_Item json_item,
                                       SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS   ret_status = VWSS_API_STATUS_OK;
    uint8_t         scenario_name[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();
    if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                                            MW_REQUEST_API_TRIGGER_CLOUD_LOG_SCENARIO_NAME,
                                            (char *)scenario_name, VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetStringValueFromJSON failed status:[0x%x]", ret_status));
    }
    else
    {
        VWSS_LOG_INFO(("scenario_name:%s", scenario_name));
        ret_status = (ERR_IS_OK(strcpy_s((char *)ctx->payload_params.trigger_cloud_log_params.scenario_name,
                                 VWS_TEMP_STRING_LENGTH_32B ,(const char *)scenario_name)))?
                                 VWSS_API_STATUS_OK : VWSS_API_STATUS_ERROR;
    }
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

